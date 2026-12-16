/*
 * Playtest: two computer players (core/bot.c) play every level with many seeds and with
 * several kinds of player, and the program writes a report in Markdown.
 *
 *   msnt_playtest [seeds] [report.md]     (default 100 seeds, report on stdout)
 *
 * It ends with exit status 1 if a level cannot be cleared often enough by the experienced
 * players, so CI notices when a change makes a level impossible or much harder.
 * Every run is deterministic: level, persona and seed give the same game every time, and the
 * report names the seeds of the runs that went wrong so they can be looked at.
 *
 * PLAYTEST_PHONE=1 plays every person as on a phone (platform/web/pad.html): the left thumb has
 * ← → ↓ ↙ ↘ (a slanted one is ↓ and an arrow at once) and the right thumb Hoppa and Anfall, one
 * button each at a time, so Hoppa goes with no Anfall; a thumb takes a moment to move from one
 * button to the next, and the press reaches the screen a little later, through the relay
 * (PLAYTEST_PHONE_LAG and PLAYTEST_PHONE_TAP change those). PLAYTEST_PHONE=2: without ↙ ↘.
 * The computer (as companion, or the help that holds back or shows the way) plays as before.
 *
 * PLAYTEST_LEVEL=n plays only level n (1 is the first).
 * PLAYTEST_PAIR=1 plays Lasse and Stina, 2 Majken and Stina (docs/FIGURER.md), 3 all three;
 * 0, the default, Lasse and Majken.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "campaign.h"
#include "bot.h"

#define BUCKET 250 /* px per column in the map of lost horses */
#define MAX_BUCKETS 64
#define MIN_CLEAR_PCT 80 /* experienced players must clear a level this often */
#define CHILD_HARD_PCT 60 /* a level a small child clears less often than this is listed as hard */
#define STUCK_STEPS (5 * STEPS_PER_SECOND)
#define MAX_BAD 8

enum { OUT_CLEAR, OUT_LOST, OUT_DAWN, OUT_COUNT };
static const char *const OUTCOME[OUT_COUNT] = { "klarad", "game over", "gryning" };

typedef struct {
    int runs, outcome[OUT_COUNT];
    long clear_steps, night_steps, night_full;
    int horses_lost, rests, almost, sounds, flowers, bouquets, berries, stuck, crashes;
    int hurt_at[MAX_BUCKETS];
    double closest;
    uint32_t bad_seeds[MAX_BAD];
    int bad_count;
} stats_t;

static game_state S;
static int phone; /* PLAYTEST_PHONE=1: people play on phones */
static int trace; /* PLAYTEST_TRACE=1: print every lost horse with what was around */
static int pair; /* PLAYTEST_PAIR: the figures who play (PAIR_*) */
static const char *fig_name(int idx)
{
    int32_t t = pair_figure(pair, idx);
    return t == CHAR_LASSE ? "Lasse" : t == CHAR_STINA ? "Stina" : "Majken";
}

static void trace_hurt(const bot_persona *ps, uint32_t seed, int step, int k, input_t in)
{
    const player_t *p = &S.players[k];
    int i, best = -1;
    fx bd = FX(30000);
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &S.creatures[i];
        fx d = e->x - p->b.x;
        if (d < 0) d = -d;
        if (e->active && d < bd) { bd = d; best = i; }
    }
    printf("%s seed %u step %d %s x %d y %d vy %d ground %d cool %d in %02x", ps->name, (unsigned)seed, step,
           fig_name(k), FX_INT(p->b.x), FX_INT(p->b.y), FX_INT(p->b.vy * STEPS_PER_SECOND), p->b.ground,
           p->cool, in);
    if (best >= 0) {
        const creature_t *e = &S.creatures[best];
        printf("  creature %d type %d x %d y %d stun %d", best, e->type, FX_INT(e->x), FX_INT(e->y), e->stun);
    }
    printf("\n");
}

/* ---------- a phone in the hand ---------- */
#define PHONE_LAG_MAX 16
static int phone_lag = 3; /* steps (60 ms) from the touch to the screen: the relay and the touch itself (PLAYTEST_PHONE_LAG) */
#define PHONE_MOVE 3 /* steps a thumb needs to slide from one button to another */
static int phone_tap = 4; /* the shortest press a thumb makes, in steps (80 ms; PLAYTEST_PHONE_TAP) */
typedef struct {
    input_t lag[PHONE_LAG_MAX];
    int head;
    input_t want; /* what the player wanted last step */
    input_t last[2]; /* the button each thumb (left, right) is on or going to */
    int since[2]; /* steps since it let go of it */
    int move[2]; /* steps left while the thumb slides to another button */
    input_t from[2]; /* the button it slides from: what both share stays down on the way */
    int tap[2]; /* steps the button it came to stays down at least */
} phone_t;

/* One thumb over its buttons (a button may be two keys at once: a slanted arrow). It holds one
   at a time: one just wanted before the one it is on, else the one it is on, else the first.
   Going to another button soon after the last one takes a moment of sliding; when it gets there
   it presses at least a short tap, even if the wish was shorter. */
static input_t thumb(phone_t *ph, int t, input_t want, const input_t *order, int n)
{
    input_t pick = 0, fresh = want & ~ph->want;
    int i;
    if (ph->move[t]) { /* on its way */
        if (--ph->move[t] > 0) return ph->from[t] & ph->last[t];
        ph->tap[t] = phone_tap;
        ph->since[t] = 0;
        return ph->last[t];
    }
    if (ph->tap[t] > 0) {
        ph->tap[t]--;
        if ((want & ph->last[t]) != ph->last[t]) return ph->last[t];
    }
    for (i = 0; i < n && !pick; i++)
        if ((want & order[i]) == order[i] && (order[i] & fresh)) pick = order[i];
    for (i = 0; i < n && !pick; i++)
        if ((want & order[i]) == order[i] && order[i] == ph->last[t]) pick = order[i];
    for (i = 0; i < n && !pick; i++)
        if ((want & order[i]) == order[i]) pick = order[i];
    if (!pick) { ph->since[t]++; return 0; }
    if (pick != ph->last[t] && ph->last[t] && ph->since[t] < 2 * PHONE_MOVE) {
        ph->from[t] = ph->since[t] ? 0 : ph->last[t];
        ph->last[t] = pick;
        ph->move[t] = PHONE_MOVE;
        return ph->from[t] & pick;
    }
    ph->last[t] = pick;
    ph->since[t] = 0;
    return pick;
}

static input_t phone_input(phone_t *ph, input_t want)
{
    /* the left thumb: ← → ↓ ↙ ↘ (↓ and an arrow at once), or without ↙ ↘ with PLAYTEST_PHONE=2 */
    static const input_t LEFT_ORDER[] = { IN_DOWN | IN_RIGHT, IN_DOWN | IN_LEFT, IN_DOWN, IN_RIGHT, IN_LEFT },
                         RIGHT_ORDER[] = { IN_ATTACK, IN_JUMP };
    input_t out, held;
    held = (phone != 2 ? thumb(ph, 0, want, LEFT_ORDER, 5) : thumb(ph, 0, want, LEFT_ORDER + 2, 3)) |
           thumb(ph, 1, want, RIGHT_ORDER, 2);
    ph->want = want;
    out = ph->lag[ph->head];
    ph->lag[ph->head] = held;
    ph->head = (ph->head + 1) % phone_lag;
    return out;
}

/* the texts core/ride.c's crash() sends: every crash on a ride (raft, cart, wheelbarrow, drop) */
static int crash_text(int32_t id)
{
    return (id >= STR_RIDE_ROCK && id <= STR_RIDE_LOG) || (id >= STR_CART_RAS && id <= STR_CART_VITTRA) ||
           (id >= STR_BARROW_FENCE && id <= STR_BARROW_LINE) || id == STR_DROP_HIT;
}

static void run(const level_t *lv, const bot_persona *ps, const bot_persona *partner, uint32_t seed, stats_t *st)
{
    bot_t bot[NUM_PLAYERS];
    phone_t ph[NUM_PLAYERS];
    int kinds = 0, bouquet = 0;
    int k, step, outcome = OUT_DAWN, prev_horses[NUM_PLAYERS], since_progress = 0, stuck_counted = 0;
    fx best = 0;
    {
        carry_t c;
        memset(&c, 0, sizeof c);
        c.pair = pair;
        game_init_carry(&S, lv, seed, &c);
    }
    int aid_row = ps == &BOT_SMALL_CHILD && (partner == &BOT_SHY || partner == &BOT_EXPERIENCED);
    /* one person and the computer: as on the web, the computer plays every other figure */
    int alone = ps != &BOT_COMPANION && (partner == &BOT_COMPANION || aid_row);
    int computer[NUM_PLAYERS];
    memset(ph, 0, sizeof ph);
    for (k = 0; k < S.player_count; k++) {
        bot_init(&bot[k], k == PLAYER_MAJKEN && partner ? partner : ps, k, seed);
        /* the computer's help (bot_aid_persona) other than as a companion: with three, it plays
           both figures the small child does not, and stays with the child */
        if (k > 0 && aid_row) {
            bot_init(&bot[k], partner, k, seed + (uint32_t)k);
            bot_follow(&bot[k], 0);
        } else if (k > 1 && alone) /* the trio: the companion plays the third too (it stays with the person below) */
            bot_init(&bot[k], partner, k, seed + (uint32_t)k);
        computer[k] = bot[k].persona == &BOT_COMPANION || (k > 0 && alone);
        prev_horses[k] = S.players[k].horses;
    }
    /* the trio: the third plays as the first. With a companion, the companions (one or two)
       stay with the one who is not, as the computer does on the web with one person */
    for (k = 0; k < S.player_count; k++) {
        int j;
        if (bot[k].persona != &BOT_COMPANION || S.player_count < 3) continue;
        for (j = 0; j < S.player_count; j++)
            if (bot[j].persona != &BOT_COMPANION) {
                bot_follow(&bot[k], j);
                break;
            }
    }
    for (step = 0; step < S.night_full + STEPS_PER_SECOND; step++) {
        input_t in[NUM_PLAYERS];
        int i, prev_berries = 0, berries = 0;
        for (i = 0; i < MAX_PICKUPS; i++)
            if (S.pickups[i].active && S.pickups[i].kind == PICKUP_BERRY) prev_berries++;
        for (k = 0; k < S.player_count; k++) {
            in[k] = bot_input(&bot[k], &S);
            if (phone && !computer[k]) in[k] = phone_input(&ph[k], in[k]); /* (only people hold phones) */
        }
        game_step(&S, in);
        for (i = 0; i < MAX_PICKUPS; i++)
            if (S.pickups[i].active && S.pickups[i].kind == PICKUP_BERRY) berries++;
        st->berries += prev_berries - berries;

        for (i = 0; i < S.event_count; i++) {
            const game_event *e = &S.events[i];
            if (e->type != EV_TEXT) continue;
            if (crash_text(e->id)) {
                int b = FX_INT(S.ride_z) / BUCKET;
                st->crashes++;
                if (b >= 0 && b < MAX_BUCKETS) st->hurt_at[b]++;
            }
            if (e->id == STR_ALMOST) st->almost++;
            if (e->id >= STR_FLOWER_0 && e->id <= STR_FLOWER_6) kinds |= 1 << (e->id - STR_FLOWER_0);
            if (e->id == STR_ALL_FLOWERS) bouquet = 1;
        }
        for (k = 0; k < S.player_count; k++) {
            const player_t *p = &S.players[k];
            if (p->horses < prev_horses[k]) {
                int b = FX_INT(p->b.x) / BUCKET;
                if (trace) trace_hurt(ps, seed, step, k, in[k]);
                st->horses_lost += prev_horses[k] - p->horses;
                if (b >= 0 && b < MAX_BUCKETS && lv->kind != LEVEL_RIDE) /* (a ride counts its crashes by ride_z above) */
                    st->hurt_at[b] += prev_horses[k] - p->horses;
                if (p->resting) st->rests++;
            }
            prev_horses[k] = p->horses;
            if (!S.moss.ending) {
                double d = (S.moss.b.x - p->b.x) / 65536.0;
                if (d < 0) d = -d;
                if (d < st->closest) st->closest = d;
            }
        }
        if (!S.ride) { /* standing still where the level wants it is not being stuck */
            fx lead = S.players[player_front(&S)].b.x; /* (in the trio Stina may be ahead) */
            if (lead > best + FX(20)) {
                best = lead;
                since_progress = 0;
            } else if (++since_progress > STUCK_STEPS && !S.moss.ending && !S.encounter && !S.rade.meet && !S.ring.meet && !S.troll.on && !S.kulle.on && !stuck_counted) {
                st->stuck++;
                stuck_counted = 1;
                if (trace) /* where they stood still, and what was around */
                {
                    fprintf(stderr, "stuck %s seed %u step %d:", ps->name, (unsigned)seed, step);
                    for (k = 0; k < S.player_count; k++)
                        fprintf(stderr, " %s x %d y %d rest %d horses %d", fig_name(k), FX_INT(S.players[k].b.x), FX_INT(S.players[k].b.y),
                                S.players[k].resting, S.players[k].horses);
                    fprintf(stderr, "\n");
                }
            }
        }
        if (S.cleared) { outcome = OUT_CLEAR; break; }
        if (S.lost) { outcome = OUT_LOST; break; }
        if (S.dawn) { outcome = OUT_DAWN; break; }
    }
    st->runs++;
    st->outcome[outcome]++;
    st->night_steps += S.night;
    st->night_full = S.night_full;
    if (outcome == OUT_CLEAR) st->clear_steps += step;
    else if (st->bad_count < MAX_BAD) st->bad_seeds[st->bad_count++] = seed;
    st->sounds += S.sounds_found;
    st->bouquets += bouquet;
    for (k = 0; k < FLOWER_KINDS; k++)
        if (kinds & (1 << k)) st->flowers++;
}

static int pct(int a, int b) { return b ? (a * 100 + b / 2) / b : 0; }

static void report(FILE *f, const char *level_name, const level_t *lv, const bot_persona *ps, const bot_persona *partner,
                   const stats_t *st)
{
    int i, buckets = lv->length / BUCKET + 1, top = 0;
    if (partner) fprintf(f, "### %s, %s som %s, %s som %s\n\n", level_name, ps->name, fig_name(0), partner->name, fig_name(1));
    else fprintf(f, "### %s, %s\n\n", level_name, ps->name);
    fprintf(f, "| | |\n| --- | --- |\n");
    fprintf(f, "| Körningar | %d |\n", st->runs);
    for (i = 0; i < OUT_COUNT; i++)
        fprintf(f, "| %s | %d (%d %%) |\n", OUTCOME[i], st->outcome[i], pct(st->outcome[i], st->runs));
    if (st->outcome[OUT_CLEAR])
        fprintf(f, "| Tid till nära-fångsten | %.1f s |\n",
                st->clear_steps / (double)st->outcome[OUT_CLEAR] / STEPS_PER_SECOND);
    fprintf(f, "| Natten som gick åt | %.1f %% av regionens %ld s |\n", st->night_steps * 100.0 / st->runs / st->night_full,
            st->night_full / STEPS_PER_SECOND);
    if (lv->kind == LEVEL_RIDE) {
        fprintf(f, "| Krascher per körning | %.2f |\n", st->crashes / (double)st->runs);
        fprintf(f, "| Stulna ljud per körning | %.2f |\n", st->sounds / (double)st->runs);
        if (st->bad_count) {
            fprintf(f, "| Frön som inte klarade banan | ");
            for (i = 0; i < st->bad_count; i++) fprintf(f, "%s%u", i ? ", " : "", (unsigned)st->bad_seeds[i]);
            fprintf(f, " |\n");
        }
        fprintf(f, "\nKrascher längs färdbanan (%d enheter per stapel):\n\n```\n", BUCKET);
    } else {
    fprintf(f, "| Förlorade dalahästar per körning | %.2f |\n", st->horses_lost / (double)st->runs);
    fprintf(f, "| Hämtade andan per körning | %.2f |\n", st->rests / (double)st->runs);
    fprintf(f, "| \"Nästan!\" per körning | %.2f |\n", st->almost / (double)st->runs);
    fprintf(f, "| Stulna ljud per körning | %.2f |\n", st->sounds / (double)st->runs);
    fprintf(f, "| Sorters blommor per körning | %.2f av 7 |\n", st->flowers / (double)st->runs);
    fprintf(f, "| Hel bukett (sju sorter) | %d %% av körningarna |\n", pct(st->bouquets, st->runs));
    fprintf(f, "| Smultron per körning | %.2f |\n", st->berries / (double)st->runs);
    fprintf(f, "| Fastnade (5 s utan framsteg) | %d körningar |\n", st->stuck);
    fprintf(f, "| Närmast Mosslurven | %.0f px |\n", st->closest);
    if (st->bad_count) {
        fprintf(f, "| Frön som inte klarade banan | ");
        for (i = 0; i < st->bad_count; i++) fprintf(f, "%s%u", i ? ", " : "", (unsigned)st->bad_seeds[i]);
        fprintf(f, " |\n");
    }
    fprintf(f, "\nFörlorade dalahästar längs banan (%d px per stapel):\n\n```\n", BUCKET);
    }
    for (i = 0; i < buckets && i < MAX_BUCKETS; i++)
        if (st->hurt_at[i] > top) top = st->hurt_at[i];
    for (i = 0; i < buckets && i < MAX_BUCKETS; i++) {
        int n = top ? (st->hurt_at[i] * 40 + top - 1) / top : 0, j;
        fprintf(f, "%5d ", i * BUCKET);
        for (j = 0; j < n; j++) fputc('#', f);
        fprintf(f, " %d\n", st->hurt_at[i]);
    }
    fprintf(f, "```\n\n");
}

int main(int argc, char **argv)
{
    /* one persona for both, or Lasse's persona and the companion (one person and the computer) */
    static const bot_persona *const PERSONAS[][2] = {
        { &BOT_EXPERIENCED, 0 }, { &BOT_GREEDY, 0 }, { &BOT_BEGINNER, 0 }, { &BOT_CHILD, 0 },
        { &BOT_BEGINNER, &BOT_COMPANION }, { &BOT_CHILD, &BOT_COMPANION },
        { &BOT_COMPANION, &BOT_CHILD }, /* the computer as Lasse, with a child as Majken */
        { &BOT_HUMAN_CALM, &BOT_HUMAN_EAGER }, /* two people: one calm, one eager */
        { &BOT_SMALL_CHILD, &BOT_COMPANION }, /* a small child alone with the computer */
        { &BOT_SMALL_CHILD, &BOT_SHY }, /* ... the computer holding back (the help "går bara bakom") */
        { &BOT_SMALL_CHILD, &BOT_EXPERIENCED }, /* ... the computer showing the way ("visar vägen") */
        { &BOT_HUMAN_CALM, &BOT_SMALL_CHILD }, /* a parent as Lasse with a small child as Majken */
    };
    /* the small child's results, for the list of the levels too hard for small children */
    int child_pct[2][64], want;
    int seeds = argc > 1 ? atoi(argv[1]) : 100, l, p, failed = 0;
    FILE *f = argc > 2 ? fopen(argv[2], "w") : stdout;
    trace = getenv("PLAYTEST_TRACE") != NULL;
    pair = getenv("PLAYTEST_PAIR") ? atoi(getenv("PLAYTEST_PAIR")) : 0;
    if (pair < 0 || (pair >= PAIR_COUNT && pair != PAIR_ALL)) pair = 0;
    phone = getenv("PLAYTEST_PHONE") ? atoi(getenv("PLAYTEST_PHONE")) : 0;
    if (getenv("PLAYTEST_PHONE_LAG")) phone_lag = atoi(getenv("PLAYTEST_PHONE_LAG"));
    if (getenv("PLAYTEST_PHONE_TAP")) phone_tap = atoi(getenv("PLAYTEST_PHONE_TAP"));
    if (phone_lag < 1) phone_lag = 1;
    if (phone_lag > PHONE_LAG_MAX) phone_lag = PHONE_LAG_MAX;
    if (!f || seeds <= 0) {
        fprintf(stderr, "usage: msnt_playtest [seeds] [report.md]\n");
        return 2;
    }
    if (pair == PAIR_ALL) fprintf(f, "# Provspelning: %s, %s och %s\n\n", fig_name(0), fig_name(1), fig_name(2));
    else fprintf(f, "# Provspelning: %s och %s\n\n", fig_name(0), fig_name(1));
    fprintf(f, "Två datorspelare (core/bot.c) spelar varje bana med %d frön. Spelartyperna är \"van\" (reagerar på 80 ms, "
               "missar sällan ett väsen, anfaller), \"girig\" (plockar allt) och \"nybörjare\" (reagerar på 240 ms, missar "
               "vart femte väsen och stannar ibland) och \"barn\" (som nybörjaren, men missar vart fjärde väsen och anfaller "
               "aldrig, utan hoppar bara). \"medspelare\" är datorn som spelar med en person: den går strax bakom "
               "personen, anfaller bara väsen som kommer nära och lämnar dem framför personen åt personen. "
               "\"lugn människa\" och \"ivrig människa\" spelar som människor: de ser bara bilden, reagerar på 140–360 ms "
               "olika varje gång, stannar och hoppar lite fel, förstår pusslen först när de har läst Tomtens tips eller "
               "misslyckats några gånger, väntar ibland på varandra och springer ibland ifrån, och blir slarvigare mot "
               "slutet av natten. Den lugna läser tipsen och är försiktig; den ivriga skummar dem, plockar allt och "
               "chansar. Varje körning slutar med nära-fångsten, game over "
               "eller gryningen.\n\n", seeds);
    for (l = 0; l < LEVEL_COUNT; l++) {
        level_t lv;
        char name[32];
        if (getenv("PLAYTEST_LEVEL") && atoi(getenv("PLAYTEST_LEVEL")) != l + 1) continue; /* one level (1 is the first) */
        if (level_load(&lv, LEVELS[l].data, *LEVELS[l].size) != 0) {
            fprintf(stderr, "level %d does not load\n", l);
            return 2;
        }
        snprintf(name, sizeof name, "Bana %d (region %d)", l + 1, (int)LEVELS[l].region);
        for (p = 0; p < (int)(sizeof PERSONAS / sizeof PERSONAS[0]); p++) {
            stats_t st;
            uint32_t seed;
            memset(&st, 0, sizeof st);
            st.closest = 1e9;
            for (seed = 1; seed <= (uint32_t)seeds; seed++) run(&lv, PERSONAS[p][0], PERSONAS[p][1], seed, &st);
            report(f, name, &lv, PERSONAS[p][0], PERSONAS[p][1], &st);
            fprintf(stderr, "%s, %s%s%s: %d %% klarade\n", name, PERSONAS[p][0]->name, PERSONAS[p][1] ? " + " : "",
                    PERSONAS[p][1] ? PERSONAS[p][1]->name : "", pct(st.outcome[OUT_CLEAR], st.runs));
            if (PERSONAS[p][0] == &BOT_SMALL_CHILD && PERSONAS[p][1] == &BOT_COMPANION && l < 64) /* (not the other help levels) */
                child_pct[0][l] = pct(st.outcome[OUT_CLEAR], st.runs);
            if (PERSONAS[p][1] == &BOT_SMALL_CHILD && l < 64) child_pct[1][l] = pct(st.outcome[OUT_CLEAR], st.runs);
            if (PERSONAS[p][0] == &BOT_EXPERIENCED && pct(st.outcome[OUT_CLEAR], st.runs) < MIN_CLEAR_PCT) {
                fprintf(stderr, "  under %d %%: banan är för svår eller går inte att klara\n", MIN_CLEAR_PCT);
                failed = 1;
            }
        }
    }
    /* the levels a small child finds hardest, the hardest first (only a report: no failure) */
    fprintf(f, "## Svårast för små barn\n\n\"litet barn\" spelar som en människa men långsamt och ojämnt (300–600 ms), stannar ofta "
               "och tittar, hoppar ofta lite fel, anfaller aldrig och förstår ett pussel först efter länge. Banor där barnet "
               "klarar sig under %d %% av gångerna, med datorn som medspelare eller med en förälder som Lasse:\n\n", CHILD_HARD_PCT);
    fprintf(f, "| Bana | Med datorn | Med en förälder |\n|---|---|---|\n");
    for (want = 0; want < 101; want++) /* the percent, from 0 up */
        for (l = 0; l < LEVEL_COUNT && l < 64; l++) {
            int worst = child_pct[0][l] < child_pct[1][l] ? child_pct[0][l] : child_pct[1][l];
            char nm[8];
            if (worst != want || worst >= CHILD_HARD_PCT || (getenv("PLAYTEST_LEVEL") && atoi(getenv("PLAYTEST_LEVEL")) != l + 1)) continue;
            campaign_level_name(l, nm);
            fprintf(f, "| %s | %d %% | %d %% |\n", nm, child_pct[0][l], child_pct[1][l]);
            fprintf(stderr, "svår för små barn: bana %s (%d %% med datorn, %d %% med en förälder)\n", nm, child_pct[0][l], child_pct[1][l]);
        }
    fprintf(f, "\n");
    if (f != stdout) fclose(f);
    return failed;
}
