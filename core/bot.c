/* The computer player. See bot.h. */
#include <string.h>
#include "bot.h"

const bot_persona BOT_EXPERIENCED = { "van", 4, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
const bot_persona BOT_BEGINNER = { "nybörjare", 12, 20, 0, 1, 8, 0, 0, 0, 0, 0, 0, 0, 0 };
const bot_persona BOT_GREEDY = { "girig", 6, 8, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
const bot_persona BOT_CHILD = { "barn", 12, 25, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0 };
const bot_persona BOT_COMPANION = { "medspelare", 6, 3, 1, 1, 0, -70, 110, 0, 0, 0, 0, 0, 0 };
/* name, reaction, miss %, greed, attack, dawdle %, lead, attack range, human, reaction_hi, aim
   error, reading s, tries, shy */
const bot_persona BOT_HUMAN_CALM = { "lugn människa", 9, 10, 1, 1, 6, 0, 0, 1, 15, 8, 2, 2, 0 };
const bot_persona BOT_SMALL_CHILD = { "litet barn", 15, 30, 0, 0, 15, 0, 0, 1, 30, 26, 8, 4, 0 };
const bot_persona BOT_HUMAN_EAGER = { "ivrig människa", 7, 16, 2, 1, 2, 0, 0, 1, 13, 14, 4, 3, 0 };
const bot_persona BOT_SHY = { "bakom", 6, 3, 1, 1, 0, -70, 110, 0, 0, 0, 0, 0, 1 };

const bot_persona *bot_aid_persona(int aid)
{
    return aid == BOT_AID_BEHIND ? &BOT_SHY : aid == BOT_AID_LEAD ? &BOT_EXPERIENCED : &BOT_COMPANION;
}

#define KNOW_STONES 1 /* Lasse lifts stones: steps, and the plate at the gate */
#define KNOW_TOWER 2 /* the stone with Majken on it */

#define SEE_AHEAD 160 /* creatures closer than this in front count as a danger */
#define ATTACK_RANGE 260
#define SEED_REACH 190 /* Majken's dandelion: about where the lead seed stops */
#define WAVE_REACH 300 /* Stina's wave */
#define JUMP_AT 70 /* jump over a creature this far in front */
#define PARTNER_LEAD 320 /* wait when this far ahead of the other player */
#define FOLLOW_SLACK 80 /* a follower walks on when this much further behind than its stop */
#define SHOW_AHEAD 220 /* a companion goes no further ahead of the other to work a puzzle: it shows it */
#define SHOW_SEE 600 /* it shows a gate still down this far ahead of the other */
#define OTHER_STUCK TICKS(4000) /* the other has come no further this long: the companion goes ahead and clears the way */
#define STUCK_AHEAD 200 /* (and then follows this much further ahead) */
#define SHY_WAIT TICKS(30000) /* a shy one helps when the other has come no further this long */
#define SHY_NIGHT 55 /* (and helps anyway from this much of the region's night on) */
#define SHY_MOVED 300 /* (coming further: this many px past where it was, past the puzzle it helped with) */
#define PICKUP_RANGE 220
#define HORSE_OFF_BEFORE 70 /* jumps off Bäckahästen this far before the water */

/* everything it knows of a level, as at its start */
static void bot_clear(bot_t *b)
{
    const bot_persona *persona = b->persona;
    int32_t idx = b->idx, follow = b->follow, knows = b->knows;
    rng_t rng = b->rng;
    memset(b, 0, sizeof *b);
    b->persona = persona;
    b->idx = idx;
    b->rng = rng;
    b->follow = follow;
    b->knows = knows; /* what it has understood of the puzzles it keeps */
    b->last_danger = -1;
    b->cart_seen = b->cart_skip = -1;
    b->target = -1;
    b->ignore_x = -100000;
}

void bot_init(bot_t *b, const bot_persona *persona, int idx, uint32_t seed)
{
    memset(b, 0, sizeof *b);
    b->persona = persona;
    b->idx = idx;
    b->follow = -1;
    bot_clear(b);
    {
        /* mixed well, so that two players with seeds next to each other do not think alike */
        uint32_t h = seed * 2654435761u + (uint32_t)idx * 0x9e3779b9u + 1u;
        h ^= h >> 16;
        h *= 0x85ebca6bu;
        h ^= h >> 13;
        h *= 0xc2b2ae35u;
        h ^= h >> 16;
        rng_seed(&b->rng, h);
    }
}

void bot_follow(bot_t *b, int idx) { b->follow = idx; }

/* the other one it reckons with: the one it follows, or the nearest other (with two, the other) */
static int other_of(const bot_t *b, const game_state *s)
{
    if (b->follow >= 0 && b->follow < s->player_count && b->follow != b->idx) return b->follow;
    return player_other(s, b->idx);
}

static fx absx(fx v) { return v < 0 ? -v : v; }

/* ---- human-like players ---- */

/* What a human-like player sees: the picture (the Mac's, the narrowest), a little past its edges. */
static int sees(const bot_t *b, const game_state *s, fx x)
{
    fx left;
    if (!b->persona->human) return 1;
    left = game_seen_left(s);
    return x > left - FX(20) && x < left + FX(VIEW_SEEN_W + 20);
}

/* Late in the region's night a human-like player gets careless: up to half as much again. */
static int32_t miss_now(const bot_t *b, const game_state *s)
{
    int32_t m = b->persona->miss_pct;
    if (b->persona->human) m += m * game_region_night_percent(s) / 200;
    return m;
}

/* The stones in the picture: it remembers where they lie. */
static void human_look(bot_t *b, const game_state *s)
{
    int i;
    if (!b->persona->human) return;
    for (i = 0; i < s->stone_count && i < 32; i++)
        if (sees(b, s, s->stones[i].x)) b->seen_stones |= 1u << i;
}

/* Reading Tomtens tips, and now and then a new mood: how far ahead it lets itself get, and how
   far off it stops and jumps. */
static void human_think(bot_t *b, const game_state *s)
{
    const bot_persona *ps = b->persona;
    string_id tip;
    if (!ps->human) return;
    tip = game_hud_message(s);
    if (tip == STR_STONE_TIP || tip == STR_TOWER_TIP) {
        if ((int32_t)tip != b->read_tip) {
            b->read_tip = tip;
            b->reading = 0;
        }
        if (++b->reading >= ps->read_s * STEPS_PER_SECOND) b->knows |= tip == STR_STONE_TIP ? KNOW_STONES : KNOW_TOWER;
    } else {
        b->reading = 0;
        b->read_tip = STR_NONE;
    }
    if (--b->lead_t <= 0) {
        b->lead_now = rng_range(&b->rng, 160, 521);
        b->lead_t = rng_range(&b->rng, 3 * STEPS_PER_SECOND, 7 * STEPS_PER_SECOND + 1);
        b->aim = rng_range(&b->rng, -ps->aim_err, ps->aim_err + 1);
    }
}

static int human_knows(const bot_t *b, int what) { return !b->persona->human || (b->knows & what); }

/* Would this creature touch a player standing at x, y (the touch test in actors.c)? */
static int in_the_way(const creature_t *e, fx y)
{
    return absx((y - FX(30)) - (e->y - FX(12))) < FX(34 + 10);
}

static int guarded(const game_state *s, const pickup_t *f)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        if (e->active && !e->gone && e->stun <= 0 && !CREATURE_FLIES(e) && absx(e->x - f->x) < FX(90) &&
            absx(e->y - f->y) < FX(20))
            return 1;
    }
    return 0;
}

/* Is there a pickup next to this creature that a greedy player wants? */
static int wanted_near(const game_state *s, const player_t *p, const creature_t *e)
{
    int i;
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *f = &s->pickups[i];
        int want = f->kind == PICKUP_BERRY ? p->horses < MAX_HORSES : !(s->flowers & (1 << f->flower));
        if (f->active && want && absx(e->x - f->x) < FX(90) && absx(e->y - f->y) < FX(20)) return 1;
    }
    return 0;
}

/* the key, a wave or a dandelion's lead seed still out: one at a time (docs/FIGURER.md) */
static int shots_out(const game_state *s, int idx)
{
    int i, n = 0;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        const projectile_t *q = &s->projectiles[i];
        if (q->active && q->owner == idx && (q->type != PROJ_SEED || q->lead)) n++;
    }
    return n;
}

/* ---- the water: hop from pad to pad, landing when the next one is up ---- */

/* Does pad `lily` (or the far bank, -1) carry through the steps from..to from now? The pads
   follow the beat, so the bot can look ahead like a player who hears the music. */
static int carries(const game_state *s, int lily, int32_t from, int32_t to)
{
    int32_t t;
    if (lily < 0) return 1;
    /* a moss mat does not follow the beat: waiting only sinks it, so one that is up will do */
    if (s->lilies[lily].beat == LILY_SOFT) return s->lilies[lily].depth <= GUNGFLY_HOLD_DEPTH / 2;
    for (t = from; t <= to; t++)
        if (lily_depth((s->tick + t) * lily_tempo(s, &s->lilies[lily]), s->lilies[lily].beat) > LILY_SOLID_DEPTH) return 0;
    return 1;
}

static int32_t ride_delay(const bot_t *b);

/* Near water it decides alone: returns 1 and the keys in *in. `move` 0: it would stand. */
static int cross_water(bot_t *b, const game_state *s, const player_t *p, int move, input_t *in)
{
    const body_t *me = &p->b;
    int w, i, on = -1, next = -1;
    int32_t delay = ride_delay(b); /* a human-like one's own reaction time, as bot_input delays it */
    fx edge, aim;
    for (w = 0; w < s->water_count; w++)
        if (me->x < FX(s->waters[w].x1) && me->x > FX(s->waters[w].x0 - 120)) break;
    if (w >= s->water_count) {
        b->aim_x = 0;
        b->hop = 0; /* (the last hop ended on the bank: not a hop on its way at the next water) */
        return 0;
    }
    /* the pad it is on (or over), and the end of its footing */
    edge = FX(s->waters[w].x0);
    for (i = 0; i < s->lily_count; i++) {
        const lily_t *l = &s->lilies[i];
        if (l->x < s->waters[w].x0 || l->x >= s->waters[w].x1) continue;
        if (me->x >= FX(l->x - PLATFORM_EDGE) && me->x <= FX(l->x + l->w + PLATFORM_EDGE)) {
            on = i;
            edge = FX(l->x + l->w);
        }
    }
    /* the next footing: the first pad beyond it, or the far bank */
    for (i = 0; i < s->lily_count; i++) {
        const lily_t *l = &s->lilies[i];
        if (FX(l->x) >= edge && l->x < s->waters[w].x1 && (next < 0 || l->x < s->lilies[next].x)) next = i;
    }
    aim = next >= 0 ? FX(s->lilies[next].x + s->lilies[next].w / 2) : FX(s->waters[w].x1 + 40);
    if (!me->ground) {
        /* in the air: steer for the middle of where it took off for */
        fx v = me->vx, ahead;
        /* a hop it did not plan (off a log, over a creature): down on the bank, not in the water */
        if (!b->aim_x) b->aim_x = me->x < FX(s->waters[w].x0) ? FX(s->waters[w].x0 - 30) : aim;
        /* where it would stop if it braked from now on, so it lands without sliding off */
        ahead = me->x + (fx)((int64_t)v * (v < 0 ? -v : v) / (2 * DECEL_AIR));
        *in = ahead < b->aim_x - FX(6) ? IN_RIGHT : ahead > b->aim_x + FX(6) ? IN_LEFT : 0;
        return 1;
    }
    if (b->hop && b->jump_hold > 0) {
        *in = IN_RIGHT; /* a hop is on its way (the reaction time) */
        return 1;
    }
    if (b->hop && b->persona->human) {
        /* a slow one lets go of jump before the press has come through its reaction time: the
           hop is still on its way, and planning anew now would have it fly from a standstill */
        for (i = 1; i <= delay; i++)
            if (b->queue[(b->head + BOT_MAX_DELAY - i) % BOT_MAX_DELAY] & IN_JUMP) {
                *in = IN_RIGHT;
                return 1;
            }
    }
    b->hop = 0;
    b->jump_hold = 0; /* a jump meant for something else: not here at the water */
    b->aim_x = 0;
    if (on < 0 && (me->x < edge - FX(60) || !move)) return 0; /* still on the bank: as usual */
    {
        const char_tuning *t = body_tuning(me);
        fx land_lo = next >= 0 ? FX(s->lilies[next].x + 8) : FX(s->waters[w].x1 + 8);
        fx land_hi = next >= 0 ? FX(s->lilies[next].x + s->lilies[next].w - 8) : FX(s->waters[w].x1 + 400);
        fx x = me->x, v = me->vx, takeoff = me->x, vmax = fx_max(t->walk_max, me->vx); /* running keeps its speed */
        int32_t air = 2 * t->jump / GRAVITY, step, landing = -1, cross;
        fx stop = me->vx > 0 ? (fx)(((int64_t)me->vx * me->vx) / (2 * DECEL_GROUND)) : 0;
        /* if it decided to hop now: it walks on for its reaction time, then flies. Where would
           the flight come down, at the most and at the least, and when? */
        for (step = 0; step < delay + air; step++) {
            v = fx_min(v + (step < delay ? ACCEL_GROUND : ACCEL_AIR), vmax);
            x += v;
            if (step == delay - 1) takeoff = x;
            if (step >= delay && x >= land_lo && landing < 0) landing = step + 1;
        }
        if (landing >= 0 && landing < delay + air - 2) landing = delay + air; /* it can brake and come down later */
        cross = (int32_t)((land_hi - land_lo) / t->walk_max) + delay; /* then over it to its edge */
        /* (and the jump must come before it walks off its footing) */
        if (landing >= 0 && x - FX(40) <= land_hi + FX(40) && takeoff <= edge - FX(3) &&
            carries(s, next, landing - 4, landing + (next >= 0 ? cross : 0)) &&
            (on < 0 || s->lilies[on].beat == LILY_SOFT || carries(s, on, 0, delay))) {
            *in = IN_RIGHT;
            b->jump_hold = 14;
            b->hop = 1;
            b->aim_x = next >= 0 ? (land_lo + land_hi) / 2 : aim;
        } else {
            /* wait for the beat near the edge: far enough back that the run-up during its
               reaction time does not take it over the edge */
            fx runup = 0, rv = 0, wait;
            for (step = 0; step < delay; step++) {
                rv = fx_min(rv + ACCEL_GROUND, t->walk_max);
                runup += rv;
            }
            wait = edge - runup - FX(6);
            if (me->x + stop < wait) *in = IN_RIGHT;
            else if (me->vx > 0 && me->x + stop > wait + FX(4)) *in = IN_LEFT; /* braking */
            else if (me->vx <= 0 && me->x > wait + FX(3)) *in = IN_LEFT; /* back a little */
            else *in = 0;
        }
    }
    return 1;
}

/* ---- deep water without pads: Lasse carries Majken over on his shoulders ---- */

#define DEEP_SEE 200 /* gets ready this far before deep water */
#define DEEP_WAIT 50 /* Lasse waits for her this far before the edge */
#define DEEP_BEHIND 60 /* the trio's other one waits for her turn this far behind him */

/* The deep water (no pads in it) in front of or under x, or -1. */
static int deep_water_at(const game_state *s, fx x)
{
    int w, i;
    for (w = 0; w < s->water_count; w++) {
        const water_t *wa = &s->waters[w];
        if (x < FX(wa->x0 - DEEP_SEE) || x >= FX(wa->x1 + 30)) continue;
        for (i = 0; i < s->lily_count; i++)
            if (s->lilies[i].x >= wa->x0 && s->lilies[i].x < wa->x1) break;
        if (i == s->lily_count) return w;
    }
    return -1;
}

/* The players by what their figures can (figure.h); with no such figure, the slot Lasse or
   Majken has in the first pair. */
static int fig_or(const game_state *s, uint32_t what, int idx) { int k = who_can(s, what); return k < 0 ? idx : k; }
static int carrier(const game_state *s) { return fig_or(s, CAN_CARRY, 0); }
static int rider(const game_state *s) { return fig_or(s, CAN_RIDE, 1); }
static int lifter(const game_state *s) { return fig_or(s, CAN_LIFT, 0); }
static int pusher(const game_state *s) { return fig_or(s, CAN_PUSH, 1); }
/* the one who shoots from afar: Majken's sling or Stina's whistle (docs/FIGURER.md) */
#define RANGED (KIT_SLING | KIT_WHISTLE)
static int slinger(const game_state *s) { return fig_or(s, RANGED, 1); }
/* The key is swung close (docs/FIGURER.md): one with it attacks from inside this, not from afar */
#define SWING_AT FX(KEY_REACH - 8)
static int swings(const bot_t *b, const game_state *s) { return player_can(s, b->idx, KIT_KEY); }
/* how far off a ranged one attacks a creature: the persona's, but the dandelion goes less far */
static fx shot_range(const bot_t *b, const game_state *s, const bot_persona *ps)
{
    int r = ps->attack_range ? ps->attack_range : ATTACK_RANGE;
    if (player_can(s, b->idx, KIT_SLING) && r > SEED_REACH) r = SEED_REACH;
    return FX(r);
}

/* ---- a hölje with no bridge (the brave setting, docs/planer/PLAN_DROMBRON.md) ---- */

#define HOLJE_SEE 200 /* it goes to wait when this near a hölje */
#define HOLJE_WAIT 50 /* it waits this far before the edge */

static input_t walk_to(const body_t *me, fx x, fx near);

/* Nobody gets over a hölje awake: on the bank before it, it stands still until Maran comes, and
   in her dream it runs over the mist as over any pads. Returns 1 and the keys in *in. */
#define HOLJE_OUT 80 /* nor one this far out over it (the wisp's figure eight; a frog on the edge does) */
#define HOLJE_BEHIND 100 /* a väsen further behind than this does not stop the wait for Maran */
static int holje_wait(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int w, i;
    if (!s->mara_ok || s->dream) return 0;
    for (w = 0; w < s->water_count; w++) {
        const water_t *wa = &s->waters[w];
        if (me->x < FX(wa->x0 - HOLJE_SEE) || me->x >= FX(wa->x1)) continue;
        for (i = 0; i < s->lily_count; i++)
            if (s->lilies[i].beat == LILY_HOLE && s->lilies[i].x >= wa->x0 && s->lilies[i].x < wa->x1) break;
        if (i == s->lily_count) continue;
        /* a väsen close by is dealt with first: it would not let them stand still. One that keeps
           well behind (a frog hopping to and fro back there) is not: a child, who never strikes,
           would go to meet it again and again, and Maran would never come */
        for (i = 0; i < MAX_CREATURES; i++) {
            const creature_t *e = &s->creatures[i];
            if (e->active && !e->gone && fx_abs(e->x - me->x) < FX(250) && e->x > me->x - FX(HOLJE_BEHIND) &&
                e->x < FX(wa->x0 + HOLJE_OUT)) /* (well out over the hölje it does not stop them either) */
                return 0;
        }
        b->aim_x = 0;
        b->hop = 0;
        b->jump_hold = 0;
        if (p->riding) /* off the shoulders, to the side: Maran wants each standing still */
            *in = (input_t)(((s->tick & 1) ? IN_JUMP : 0) | (me->x < FX(wa->x0 - HOLJE_WAIT) ? IN_RIGHT : IN_LEFT));
        else if (!me->ground) *in = 0;
        else *in = walk_to(me, FX(wa->x0 - HOLJE_WAIT), FX(6));
        return 1;
    }
    return 0;
}

/* Who is to be carried over deep water that ends at x1. With three: the one already up on his
   shoulders, or of those still before it the one the bots follow (a person goes first), or else
   the first of them. (Who follows nobody goes itself: the others may be waiting for it.) */
static int passenger(const bot_t *b, const game_state *s, fx x1)
{
    int k, c = carrier(s), best = -1;
    if (s->player_count <= 2) return rider(s);
    if (player_rider(s, c) >= 0) return player_rider(s, c);
    for (k = 0; k < s->player_count; k++) {
        const player_t *q = &s->players[k];
        if (k == c || !player_can(s, k, CAN_RIDE) || q->resting || q->bubble || q->b.x >= x1) continue;
        if (best < 0 || k == (b->follow < 0 ? b->idx : b->follow)) best = k;
    }
    return best < 0 ? rider(s) : best;
}

/* Near deep water it decides alone: returns 1 and the keys in *in. */
static int carry_over(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const player_t *l = &s->players[carrier(s)], *m;
    int w = deep_water_at(s, p->b.x), up = player_rider(s, carrier(s)), k;
    fx x0, x1;
    /* up on his shoulders a little before it (a companion Lasse stays behind her): on to it */
    if (w < 0 && (p->riding || (p == l && up >= 0))) w = deep_water_at(s, p->b.x + FX(DEEP_SEE));
    /* she is near it: he goes and waits by the edge, not behind her (as a companion would) */
    for (k = 0; k < s->player_count && w < 0 && player_can(s, b->idx, CAN_CARRY); k++)
        if (player_can(s, k, CAN_RIDE)) w = deep_water_at(s, s->players[k].b.x);
    if (w < 0 || s->encounter) {
        /* carried somewhere else: down again (every other step, so it is a fresh press) */
        if (player_can(s, b->idx, CAN_RIDE) && p->riding && !b->jump_hold) {
            *in = (s->tick & 1) ? IN_DOWN : 0;
            return 1;
        }
        return 0;
    }
    x0 = FX(s->waters[w].x0);
    x1 = FX(s->waters[w].x1);
    m = &s->players[passenger(b, s, x1)];
    if (player_can(s, b->idx, CAN_CARRY)) {
        fx wait = x0 - FX(DEEP_WAIT);
        if (up >= 0 || l->wading) *in = IN_RIGHT; /* through, slowly; nothing else */
        else if (p->b.x >= x1) return 0; /* over: as usual */
        else if (m->b.x >= x1 && !m->resting) return 0; /* she is over already (thrown, on a platform): to the edge, until a bubble takes him after her */
        else if (p->b.x < wait - FX(8)) *in = IN_RIGHT;
        else if (p->b.x > wait + FX(8)) *in = IN_LEFT;
        else *in = p->b.dir < 0 ? IN_RIGHT : 0; /* waits for her, facing the water */
        return 1;
    }
    /* Majken */
    if (p->riding) {
        *in = p->b.x >= x1 + FX(30) && (s->tick & 1) ? IN_DOWN : 0; /* off on the far bank */
        return 1;
    }
    if (p->b.x >= x1) return 0;
    if (p != m || l->b.x >= x1) {
        /* not her turn (the trio), or left on the bank: she keeps behind them, until a bubble
           takes her after them */
        *in = p->b.ground ? walk_to(&p->b, x0 - FX(DEEP_WAIT + DEEP_BEHIND), FX(8)) : 0;
        return 1;
    }
    if (!p->b.ground) {
        /* steer onto his shoulders */
        fx dx = l->b.x - p->b.x;
        *in = dx > FX(4) ? IN_RIGHT : dx < FX(-4) ? IN_LEFT : 0;
        return 1;
    }
    {
        fx dx = l->b.x - p->b.x;
        int ready = l->b.ground && fx_abs(l->b.vx) < FX(1) / 8 && !l->resting && !l->bubble && l->hurt <= 0;
        if (dx > FX(10)) *in = IN_RIGHT;
        else if (dx < FX(-10)) *in = IN_LEFT;
        else *in = 0;
        if (ready && fx_abs(dx) < FX(30) && fx_abs(p->b.vx) < FX(2) && !m->remount) {
            *in |= IN_JUMP;
            b->jump_hold = 0;
        }
        if (fx_abs(dx) <= FX(10) && fx_abs(p->b.vx) > 0) *in &= (input_t)~(IN_LEFT | IN_RIGHT);
    }
    return 1;
}

/* ---- the meeting with Näcken: out to the islet, then the key in the silence ---- */

#define NACK_BOT_SHOOT 240 /* without the key: the dandelion or the whistle from this close */

/* the nearest singing frog of the choir is within what this one shoots */
static int choir_in_reach(const bot_t *b, const game_state *s, const body_t *me)
{
    int i;
    fx reach = FX(player_can(s, b->idx, KIT_SLING) ? SEED_REACH + 40 : WAVE_REACH); /* (the dandelion: from the islet's edge) */
    for (i = 0; i < NACK_FROGS; i++) {
        int c = s->nack.choir[i];
        if (c >= 0 && s->creatures[c].active && !s->creatures[c].gone && s->creatures[c].stun <= 0 && fx_abs(me->x - s->creatures[c].x) < reach + FX(20))
            return 1;
    }
    return 0;
}
static input_t encounter_decide(bot_t *b, const game_state *s, const player_t *p)
{
    const body_t *me = &p->b;
    input_t in = 0;
    int i, can_attack = p->cool == 0 && !p->attack;
    fx islet0 = FX(s->waters[0].x1), islet1 = FX(s->waters[1].x0);
    fx spot = player_can(s, b->idx, KIT_KEY) ? islet1 - FX(28) : islet1 - FX(70), close = FX(30000);
    if (me->x < islet0 - FX(6)) {
        /* over the pads as in a level */
        if (cross_water(b, s, p, 1, &in)) {
            if (b->jump_hold > 0 && --b->jump_hold > 0) in |= IN_JUMP;
            return in;
        }
        return IN_RIGHT;
    }
    if (b->jump_hold > 0 && --b->jump_hold > 0) return IN_JUMP; /* a full jump over a note */
    if (!me->ground) return 0;
    if (me->x < spot - FX(8)) in |= IN_RIGHT;
    else if (me->x > spot + FX(8)) in |= IN_LEFT;
    else if (me->dir < 0) in |= IN_RIGHT; /* turn to face him */
    /* the nearest note coming at it */
    for (i = 0; i < MAX_PROJECTILES; i++) {
        const projectile_t *n = &s->projectiles[i];
        fx dx = n->x - me->x;
        if (n->active && n->type == PROJ_NOTE && dx > FX(-10) && dx < close) close = dx;
    }
    /* the frog choir on the bank behind: one who reaches them from her spot (Stina's wave; the
       dandelion goes less far) turns and knocks them under, and still hops over the notes that
       come at her back */
    if (player_can(s, b->idx, RANGED) && nack_choir_sings(s) && choir_in_reach(b, s, me)) {
        if (close < FX(30 + 2 * b->persona->reaction) && close > FX(-40)) {
            b->jump_hold = 12;
            return IN_JUMP;
        }
        /* a cone reaches them from her spot: she only turns round (a tap, so she does not run
           off the islet into the water) */
        if (me->dir > 0) return (s->tick & 3) == 0 ? IN_LEFT : 0;
        return p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0 ? IN_ATTACK : 0;
    }
    if (player_can(s, b->idx, KIT_KEY) || (who_can(s, KIT_KEY) < 0 && b->idx == 0)) {
        /* (without the key, Majken and Stina: the first rides the pad out and shoots from it) */
        /* the key is swung close (docs/FIGURER.md): in the silence out on the pad that drifts
           to him, and the swing when it is near; back to the islet before he plays again. A
           beginner is sometimes slow to notice the silence. */
        const lily_t *pad = s->nack.pad >= 0 ? &s->lilies[s->nack.pad] : 0;
        int on = nack_on_pad(s, b->idx), silent = s->nack.phase == NACK_SILENT;
        if (silent && s->nack.t == 1)
            b->dawdle = rng_chance(&b->rng, (uint32_t)b->persona->miss_pct, 100) ? STEPS_PER_SECOND : 0;
        if (b->dawdle > 0) b->dawdle--;
        else if (pad && silent && !on) {
            fx mid = FX(pad->x + pad->w / 2);
            in = me->x < mid ? IN_RIGHT : IN_LEFT;
            if (me->x > islet1 - FX(20) && me->x < FX(pad->x) && FX(pad->x) > islet1 + FX(2)) in |= IN_JUMP; /* a gap: hop */
            return in;
        } else if (on) {
            fx mid = FX(pad->x + pad->w / 2);
            in = 0;
            if (!silent) return IN_LEFT | IN_JUMP; /* home to the islet before it goes under */
            if (me->x < mid - FX(6)) in |= IN_RIGHT;
            else if (me->x > mid + FX(6)) in |= IN_LEFT;
            else if (me->dir < 0) in |= IN_RIGHT;
            if (can_attack && me->dir > 0 && shots_out(s, b->idx) == 0 &&
                FX(NACK_X) - me->x < (player_can(s, b->idx, KIT_KEY) ? FX(KEY_REACH + NACK_HIT_DX - 10) : FX(NACK_BOT_SHOOT)))
                in |= IN_ATTACK;
            return in;
        }
        /* hop over a note that gets close */
        if (close < FX(30 + 2 * b->persona->reaction) && close > FX(6)) {
            in |= IN_JUMP;
            b->jump_hold = 12;
        }
    } else if (!player_can(s, b->idx, KIT_SLING) && close < FX(30 + 2 * b->persona->reaction) && close > FX(6)) {
        in |= IN_JUMP; /* Stina's wave goes straight ahead, under a note that comes high: over it */
        b->jump_hold = 12;
    } else if (b->persona->attack && close < FX(300) && can_attack && me->dir > 0 && shots_out(s, b->idx) == 0) {
        in |= IN_ATTACK; /* Majken shoots the notes down, Stina drowns them out */
    } else if (who_can(s, KIT_KEY) < 0 && s->nack.phase == NACK_SILENT && b->persona->attack && can_attack && me->dir > 0 &&
               shots_out(s, b->idx) == 0) {
        in |= IN_ATTACK; /* no key: at him, in the silence */
    } else if (close < FX(30 + 2 * b->persona->reaction) && close > FX(6)) {
        in |= IN_JUMP;
        b->jump_hold = 12;
    }
    return in;
}

/* Skogsrået's meeting: one holds her eyes, the other goes round behind her and throws at her
   hollow back; whoever she draws holds back. A bot takes the side of her the other player is
   not on, so with a person it does the part the person leaves. */
static input_t rade_decide(bot_t *b, const game_state *s, const player_t *p)
{
    const rade_t *r = &s->rade;
    const body_t *me = &p->b;
    const player_t *o = &s->players[other_of(b, s)];
    int side = me->x < r->x ? -1 : 1, want, to_her = r->x > me->x ? 1 : -1, can;
    fx spot, dx;
    input_t in = 0;
    if (r->victim == b->idx) return side < 0 ? IN_LEFT : IN_RIGHT; /* hold back */
    if (r->phase == RADE_HURT || r->phase == RADE_GIVEN || r->phase == RADE_TURN) return 0;
    if (r->phase == RADE_LISTEN || o->resting || o->bubble) want = -r->face; /* her back is free */
    else want = o->b.x < r->x ? 1 : -1;
    spot = fx_clamp(r->x + want * (swings(b, s) ? FX(KEY_REACH / 2 + 8) : FX(want == -r->face ? 110 : 160)), FX(30), FX(s->level_length - 30));
    dx = spot - me->x;
    if (dx > FX(12)) in |= IN_RIGHT;
    else if (dx < FX(-12)) in |= IN_LEFT;
    else if (me->dir != to_her) in |= to_her > 0 ? IN_RIGHT : IN_LEFT; /* turn to face her */
    /* every persona throws here, as at Näcken: the meeting cannot be done without */
    can = p->cool == 0 && !p->attack &&
          shots_out(s, b->idx) == 0;
    if (can && side == -r->face && me->dir == to_her && absx(r->x - me->x) < (swings(b, s) ? SWING_AT : FX(200)) &&
        (r->phase == RADE_SING || r->phase == RADE_LISTEN || r->phase == RADE_RISE))
        in |= IN_ATTACK;
    if (player_can(s, b->idx, CAN_CARRY) && player_rider(s, b->idx) >= 0) in &= (input_t)~IN_ATTACK;
    return in;
}

/* In a level: whoever Skogsrået draws holds back, and the other goes to take their hand, or
   throws at her on the way. 0 if she draws nobody. */
static int rade_help(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const rade_t *r = &s->rade;
    const body_t *me = &p->b;
    const body_t *o = &s->players[other_of(b, s)].b;
    int to_her = r->x > me->x ? 1 : -1;
    if (r->victim < 0) return 0;
    if (r->victim == b->idx) {
        *in = r->x > me->x ? IN_LEFT : IN_RIGHT;
        return 1;
    }
    if (absx(o->x - me->x) > FX(600)) return 0;
    *in = o->x < me->x ? IN_LEFT : IN_RIGHT;
    if (b->persona->attack && p->cool == 0 && !p->attack && me->dir == to_her && absx(r->x - me->x) < (swings(b, s) ? SWING_AT : FX(220)) &&
        shots_out(s, b->idx) == 0)
        *in |= IN_ATTACK;
    if (player_can(s, b->idx, CAN_CARRY) && player_rider(s, b->idx) >= 0) *in &= (input_t)~IN_ATTACK;
    return 1;
}

/* Lyktgubbarnas ringdans: one carries the lantern and, when the dance stops, walks under the
   lantern men one after another; the other waits by them, and when the lantern shows the
   right one, throws at it. Neither knows more than a player sees: while they dance the bot
   does not follow the right one, it only reads faces in the lantern's light. */
/* stand off a little from the lantern man at (x, y), face him and strike (the trio's ring) */
static input_t ring_strike(bot_t *b, const game_state *s, const player_t *p, fx x, fx y)
{
    const body_t *me = &p->b;
    input_t in = 0;
    int side = me->x < x ? -1 : 1;
    fx target = x + side * (swings(b, s) ? FX(KEY_REACH / 2) : FX(RING_BOT_THROW)), dx;
    if (absx(target - me->x) < FX(24) || !me->ground) {
        int to = x > me->x ? 1 : -1;
        fx hand = me->y - FX(swings(b, s) ? (KEY_HAND_Y + KEY_THROW_Y) / 2 + 10 : SEED_HAND_Y);
        fx slack = FX(swings(b, s) ? 36 : 16);
        if (me->dir != to) return to > 0 ? IN_RIGHT : IN_LEFT;
        if (me->ground && hand - y > slack - FX(2)) return IN_JUMP;
        if (absx(hand - y) <= slack && p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0) in |= IN_ATTACK;
        if (!me->ground) in |= IN_JUMP;
        return in;
    }
    dx = target - me->x;
    if (dx > FX(10)) in |= IN_RIGHT;
    else if (dx < FX(-10)) in |= IN_LEFT;
    return in;
}

static input_t ring_decide(bot_t *b, const game_state *s, const player_t *p)
{
    const ring_t *r = &s->ring;
    const body_t *me = &p->b;
    int i, holder = s->lantern_holder, right = -1;
    fx target = FX(RING_CX), lx[RING_LIGHTS], ly[RING_LIGHTS], dx;
    input_t in = 0;
    if (p->riding) return (s->tick & 1) ? IN_JUMP : 0; /* off his shoulders: each needs a place of its own */
    for (i = 0; i < RING_LIGHTS; i++) ring_light(s, i, &lx[i], &ly[i]);
    if (holder < 0) {
        /* the lantern lies: the nearer one takes it */
        const body_t *o = &s->players[other_of(b, s)].b;
        if (holder == -1 && absx(s->lantern_x - me->x) <= absx(s->lantern_x - o->x)) target = s->lantern_x;
        else target = s->lantern_x + FX(b->idx ? -70 : 70);
    } else if (holder == b->idx) {
        if (r->phase == RING_STOP) {
            /* under each in turn, from the left */
            int order[RING_LIGHTS], k, n = (int)(r->t / RING_BOT_LOOK) % RING_LIGHTS;
            for (i = 0; i < RING_LIGHTS; i++) order[i] = i;
            for (i = 1; i < RING_LIGHTS; i++)
                for (k = i; k > 0 && lx[order[k - 1]] > lx[order[k]]; k--) { int t = order[k]; order[k] = order[k - 1]; order[k - 1] = t; }
            target = lx[order[n]];
        }
    } else if (s->player_count > 2) {
        /* the trio: two whistles, two places apart, so the lantern never shows both at once. It
           remembers those it has seen in this stop, and the two who strike share them: the one
           on the left takes the left one. One already hit is left; the other one both go for. */
        int w[2], n = 0, left_one = 1;
        if (r->phase != RING_STOP) b->ring_seen = 0;
        for (i = 0; i < RING_LIGHTS; i++)
            if (ring_revealed(s, i) && (i == r->right || i == (r->right + 2) % RING_LIGHTS)) b->ring_seen |= 1 << i;
        for (i = 0; i < RING_LIGHTS && n < 2; i++)
            if ((b->ring_seen & (1 << i)) && i != r->picked) w[n++] = i;
        for (i = 0; i < s->player_count; i++)
            if (i != b->idx && i != holder && s->players[i].b.x < me->x) left_one = 0;
        if (n == 2) right = (lx[w[0]] < lx[w[1]]) == left_one ? w[0] : w[1];
        else if (n == 1) right = w[0];
        if (r->phase == RING_STOP && right >= 0) return ring_strike(b, s, p, lx[right], ly[right]);
        target = FX(RING_CX) + FX(left_one ? -60 : 60);
    } else {
        for (i = 0; i < RING_LIGHTS; i++)
            if (ring_revealed(s, i) && i == r->right) right = i;
        if (r->phase == RING_STOP && right >= 0) {
            /* stand off a little and face it */
            int side = me->x < lx[right] ? -1 : 1;
            target = lx[right] + side * (swings(b, s) ? FX(KEY_REACH / 2) : FX(RING_BOT_THROW));
            if (absx(target - me->x) < FX(24) || !me->ground) {
                int to = lx[right] > me->x ? 1 : -1;
                /* the swing sweeps from over his head down to his knees: aim its middle */
                fx hand = me->y - FX(swings(b, s) ? (KEY_HAND_Y + KEY_THROW_Y) / 2 + 10 : SEED_HAND_Y);
                fx slack = FX(swings(b, s) ? 36 : 16);
                if (me->dir != to) return to > 0 ? IN_RIGHT : IN_LEFT;
                /* a high one: jump, and throw at the top of the jump */
                if (me->ground && hand - ly[right] > slack - FX(2)) return IN_JUMP;
                if (absx(hand - ly[right]) <= slack && p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0) in |= IN_ATTACK;
                if (!me->ground) in |= IN_JUMP;
                return in;
            }
        } else {
            target = FX(RING_CX) + FX(b->idx ? -60 : 60);
        }
    }
    dx = target - me->x;
    if (dx > FX(10)) in |= IN_RIGHT;
    else if (dx < FX(-10)) in |= IN_LEFT;
    return in;
}

/* ---- Berget: stones, gates and caves ---- */

/* the nearest closed gate ahead of x, within `within`, that stops a body with its feet at y */
static int gate_ahead(const game_state *s, fx x, fx y, fx within)
{
    int g, best = -1;
    for (g = 0; g < s->gate_count; g++) {
        fx gx = FX(s->gates[g].x);
        if (!gate_closed(s, g) || y <= FX(s->gates[g].top) + FX_ONE || gx <= x || gx - x > within) continue;
        if (s->gates[g].bottom && y > FX(s->gates[g].bottom) + FX_ONE) continue; /* up on a shelf, over its head */
        if (best < 0 || gx < FX(s->gates[best].x)) best = g;
    }
    return best;
}

/* the stone lying at the foot of gate g, or -1 */
static int stone_at_foot(const game_state *s, int g)
{
    int i;
    fx gx = FX(s->gates[g].x);
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder < 0 && st->ground && st->x > gx - FX(70) && st->x < gx) return i;
    }
    return -1;
}

/*
 * Berget's split ways: a shelf of rock with a way along its top and one along the ground under
 * it, each shut by gates whose plates lie on the other way. Majken takes the shelf and Lasse the
 * ground (unless the other player already took that way). On its way each stands on any plate
 * that opens a gate the other is still behind, holds one that does not stay up until the other
 * is through, and waits at a gate still down for the other to open it.
 */
static input_t walk_to(const body_t *me, fx x, fx near);
#define SPLIT_WAIT 36 /* it waits this far before a gate */
#define SPLIT_THROUGH 40 /* the other is through a gate this far past it */

/* which way a body takes: 1 up on the shelf, 0 the ground under it */
static int on_shelf(const shelf_t *sh, const body_t *b)
{
    return b->y <= FX(sh->y) + FX_ONE;
}

/* the gate is on the way at this height (feet at y) */
static int gate_on_way(const gate_t *gt, const shelf_t *sh, int up)
{
    return up ? gt->bottom == sh->y : gt->bottom == 0 && gt->top >= sh->y + sh->h;
}

static int split_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b, *other = &s->players[other_of(b, s)].b;
    const shelf_t *sh;
    const platform_t *step;
    fx end, block;
    int up, i, g;
    if (!s->shelf_count) return 0;
    sh = &s->shelves[0];
    end = FX(sh->x + sh->w);
    up = on_shelf(sh, me) && me->x > FX(sh->x) - FX(2);
    /* the trio: the other it works the plates for is the nearest on the other way (two may take
       the same way); with nobody on the other way yet, the nearest */
    if (s->player_count > 2) {
        fx best = FX(30000);
        for (i = 0; i < s->player_count; i++) {
            const body_t *ob = &s->players[i].b;
            int ob_up = on_shelf(sh, ob) && ob->x > FX(sh->x) - FX(2);
            if (i == b->idx || s->players[i].resting || s->players[i].bubble || ob_up == up) continue;
            if (ob->x < FX(sh->x) - FX(2) || fx_abs(ob->x - me->x) >= best) continue;
            best = fx_abs(ob->x - me->x);
            other = ob;
        }
    }
    if (me->x >= end || other->x >= end + FX(200)) return 0; /* together again past it */
    step = 0;
    if (!up && !me->ground && b->split_step) {
        *in = me->x < FX(b->split_step) ? IN_RIGHT : 0; /* over the step it jumped for, then down onto it */
        return 1;
    }
    if (!up) {
        /* below: pick a way. Majken up unless the other is up there already, Lasse below unless
           the other took the ground */
        int other_in = other->x > FX(sh->x) && other->x < end; /* (past it the other is on no way) */
        int want_up = b->idx != big_one(s) ? !(other_in && on_shelf(sh, other)) : other_in && !on_shelf(sh, other);
        if (s->player_count > 2 && want_up) {
            /* the trio: one already through a gate on the ground stays on the ground. (The one
               up there may have come down at the end, and nobody is on the other way: it must not
               go back to the steps through the gates shut behind it.) */
            for (g = 0; g < s->gate_count; g++)
                if (gate_on_way(&s->gates[g], sh, 0) && FX(s->gates[g].x) < me->x) want_up = 0;
        }
        if (want_up) {
            /* the step up to climb next: a top a jump reaches, starting a little ahead */
            for (i = 0; i < s->platform_count; i++) {
                const platform_t *pl = &s->platforms[i];
                if (FX(pl->y) >= me->y - FX(4) || FX(pl->y) < me->y - FX(62) || pl->x > sh->x) continue;
                if (FX(pl->x + pl->w) < me->x + FX(10) || FX(pl->x) > me->x + FX(400)) continue;
                if (!step || pl->x < step->x) step = pl;
            }
            if (!step && me->x > FX(sh->x - 300)) {
                *in = IN_LEFT; /* in under it already: back out to the steps */
                b->jump_hold = 0;
                return 1;
            }
        }
        if (!step && me->x < FX(sh->x)) return 0; /* walks in under it as anywhere */
    }
    if (up || (me->ground && !step)) b->split_step = 0;
    if (!up && step) {
        fx at = FX(step->x - 24);
        if (me->x < at - FX(6)) {
            *in = walk_to(me, at, FX(6));
        } else if (!b->jump_hold) {
            *in = IN_JUMP | IN_RIGHT; /* (the jump comes after its reaction time: it waits for it) */
            b->split_step = step->x + 24;
        } else {
            *in = 0;
        }
        b->jump_hold = (*in & IN_JUMP) != 0;
        return 1;
    }
    /* the next gate on its way still down */
    block = end;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        if (gate_on_way(gt, sh, up) && gate_closed(s, g) && FX(gt->x) > me->x && FX(gt->x) < block) block = FX(gt->x);
    }
    /* a plate on its own way before that, for a gate on the other way the other is behind */
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *pl = &s->plates[i];
        const gate_t *gt;
        fx mid = FX((pl->x0 + pl->x1) / 2);
        int behind = 0;
        if (pl->gate < 0 || pl->gate >= s->gate_count || mid < FX(sh->x) || mid > block) continue;
        if ((pl->y == sh->y) != up) continue;
        for (g = 0; g < s->gate_count; g++) /* one it overran is still worth going back to, unless a gate shut between */
            if (gate_on_way(&s->gates[g], sh, up) && gate_closed(s, g) && FX(s->gates[g].x) > mid && FX(s->gates[g].x) < me->x) behind = 1;
        if (behind) continue;
        gt = &s->gates[pl->gate];
        if (gate_on_way(gt, sh, up)) continue;
        if (pl->latch ? !gate_closed(s, pl->gate) : other->x > FX(gt->x + SPLIT_THROUGH)) continue;
        *in = walk_to(me, mid, FX(4));
        return 1;
    }
    if (block < end) {
        *in = walk_to(me, block - FX(SPLIT_WAIT), FX(6));
        return 1;
    }
    if (up && other->x < end - FX(300)) {
        *in = walk_to(me, end - FX(60), FX(6)); /* waits up there at the end for the other */
        return 1;
    }
    return 0;
}

/* One press of ↓ for the stone, and then none until it has gone through the reaction time and
   the stone has answered: a second press would lift it again, or set it down the wrong way. */
static input_t hands_down(bot_t *b)
{
    int32_t delay = ride_delay(b), i; /* (a human-like one's own reaction time) */
    if (b->hands_wait > 0) return 0;
    if (b->persona->human) {
        /* its reaction time may have grown since the press: not while one is still on its way */
        for (i = 1; i <= delay; i++)
            if (b->queue[(b->head + BOT_MAX_DELAY - i) % BOT_MAX_DELAY] & IN_DOWN) {
                b->hands_wait = 4;
                return 0;
            }
    }
    b->hands_wait = delay + 4;
    return IN_DOWN;
}

static input_t walk_to(const body_t *me, fx x, fx near)
{
    fx dx = x - me->x;
    return dx > near ? IN_RIGHT : dx < -near ? IN_LEFT : 0;
}

/* a ↓ it decided that still waits out its reaction time */
static int queued_down(const bot_t *b)
{
    int i;
    for (i = 0; i < BOT_MAX_DELAY; i++)
        if (b->queue[i] & IN_DOWN) return 1;
    return 0;
}
#define FENCE_RUN 220 /* her run starts this far before it (a gärdesgård, a wedged stone) */
#define FENCE_SLIDE_AT 50 /* ↓ this far before it */
#define STUCK_RUN 140 /* the run at a wedged stone */

/* A short run from the side she is on, and a slide tackle into a wedged stone (Majken) */
static input_t slide_into_stone(bot_t *b, const game_state *s, const player_t *p, const stone_t *st)
{
    const body_t *me = &p->b;
    int side = me->x > st->x ? 1 : -1;
    fx from = st->x + side * FX(STONE_W / 2 + BODY_HALF_W + 6), d = (me->x - from) * side; /* d: how far out */
    input_t out = side > 0 ? IN_RIGHT : IN_LEFT, at = side > 0 ? IN_LEFT : IN_RIGHT;
    (void)s;
    if (b->retreat) {
        if (d > FX(STUCK_RUN)) b->retreat = 0;
        return out;
    }
    if (d <= FX(2)) {
        b->retreat = 1;
        return out;
    }
    if (p->slide > 0 || queued_down(b)) return at; /* into it, or the ↓ is on its way */
    if (d - fx_abs(me->vx) * (b->persona->human && b->delay ? b->delay : b->persona->reaction) < FX(FENCE_SLIDE_AT) &&
        fx_abs(me->vx) > fx_mul(body_tuning(me)->walk_max, SLIDE_MIN_SPEED_MUL) && p->cool <= 0)
        return at | IN_DOWN; /* (where she will be when the ↓ arrives after her reaction time) */
    return at;
}

/* With the key there too: a wedged stone someone has been by STONE_HELP_TICKS, and still wedged
   (a small child as Lasse): Majken slides it loose (core/stone.c) */
static int unstick_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    int i;
    if (!player_can(s, b->idx, KIT_SLING) || player_can(s, b->idx, KIT_KEY) || p->riding || (!p->b.ground && p->slide <= 0)) return 0;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (!st->stuck || st->holder >= 0 || st->stuck_t < STONE_HELP_TICKS || fx_abs(st->x - p->b.x) > FX(600)) continue;
        if (fx_abs(st->y - p->b.y) > FX(STONE_H + STONE_LOOSEN_DY)) continue; /* not on her level */
        *in = slide_into_stone(b, s, p, st);
        return 1;
    }
    return 0;
}

/* Lasse fetches the stones the map wants somewhere, carries them there and sets them down. */
static int stone_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int i, best = -1;
    if (!human_knows(b, KNOW_STONES)) return 0;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder != lifter(s)) continue;
        if (st->goal_x) {
            fx stand = FX(st->goal_x - STONE_PUT + (b->persona->human ? b->aim / 2 : 0)); /* a person puts it about there */
            *in = walk_to(me, stand, FX(5));
            /* set down only standing still and facing on: ↓ comes after the reaction time,
               and a turn in between would put it behind him */
            if (!*in && me->ground) *in = me->dir < 0 ? IN_RIGHT : fx_abs(me->vx) < VEL(40) ? hands_down(b) : 0;
        } else {
            *in = me->ground ? hands_down(b) : 0;
        }
        return 1;
    }
    if (player_rider(s, b->idx) >= 0) return 0;
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        /* deal with it first (in a cave it is met close by, quietly) */
        if (e->active && e->stun <= 0 && !CREATURE_FLIES(e) && fx_abs(e->x - me->x) < FX(220) && in_cave(s, e->x) < 0) return 0; /* (a crow up there he does not wait for) */
    }
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (!st->goal_x || st->holder >= 0 || !st->ground || fx_abs(st->x - FX(st->goal_x)) <= FX(14)) continue;
        if (FX(st->goal_x) < me->x - FX(300) || st->x < me->x - FX(700) || st->x > me->x + FX(900)) continue;
        if (!sees(b, s, st->x) && !(b->seen_stones & (1u << i))) continue; /* one passed is remembered */
        if (best < 0 || fx_abs(st->x - me->x) < fx_abs(s->stones[best].x - me->x)) best = i;
    }
    if (best < 0) return 0;
    {
        const stone_t *st = &s->stones[best];
        if (st->stuck && !player_can(s, b->idx, KIT_KEY)) {
            /* wedged, and no key in the pair: a slide tackle into it (Majken) */
            *in = slide_into_stone(b, s, p, st);
            return 1;
        }
        if (st->stuck) {
            /* wedged: a belly flop beside it, from the side he comes from */
            fx stand = st->x + (me->x < st->x ? -FX(50) : FX(50));
            if (!me->ground) {
                *in = me->vy > 0 && !p->pound ? IN_DOWN : 0;
                return 1;
            }
            *in = walk_to(me, stand, FX(8));
            if (!*in && fx_abs(me->vx) < VEL(40)) b->jump_hold = 10, *in = IN_JUMP;
            return 1;
        }
        if (me->ground && st->y - me->y > FX(6) && fx_abs(st->x - me->x) < FX(STONE_W)) {
            /* up on it: off the nearer side first, or he steps to and fro on top of it */
            *in = me->x >= st->x ? IN_RIGHT : IN_LEFT;
            return 1;
        }
        *in = walk_to(me, st->x, FX(14));
        if (!*in && me->ground && fx_abs(st->y - me->y) <= FX(6)) *in = hands_down(b);
        else if (!*in) *in = IN_RIGHT; /* not level with it: step along */
    }
    return 1;
}

/*
 * The tower: a latched plate up on a ledge, higher than Majken reaches from his shoulders,
 * whose gate is still down. She stands on a stone, Lasse lifts it with her on it and carries
 * her under the plate, and she jumps up onto the ledge and stands on the plate until the roots
 * are up for good. Whoever the other one is (a person, or a bot), each side does its part.
 */
#define TOWER_NEAR 700 /* the tower is worked on from this far before its gate */
#define TOWER_CLIMB 1000 /* b->climb while she jumps onto the stone (cliffs use gate + 1) */
#define TOWER_UP 1001 /* b->climb while she jumps from the stone he carries up onto the ledge */

/* the latched plate on a ledge whose gate is down ahead of x (or that she is up on), or -1 */
static int tower_ahead(const game_state *s, fx x)
{
    int i;
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *pl = &s->plates[i];
        fx gx;
        if (!pl->latch || pl->y >= s->ground_y || pl->gate < 0 || !gate_closed(s, pl->gate)) continue;
        gx = FX(s->gates[pl->gate].x);
        if (x < gx && gx - x < FX(TOWER_NEAR)) return i;
    }
    return -1;
}

/* the ledge the plate lies on */
static const platform_t *tower_ledge(const game_state *s, const plate_t *pl)
{
    int i;
    for (i = 0; i < s->platform_count; i++) {
        const platform_t *p = &s->platforms[i];
        if (p->y == pl->y && p->x <= pl->x0 && p->x + p->w >= pl->x1) return p;
    }
    return 0;
}

static int majken_on_stone(const game_state *s, const stone_t *st)
{
    const body_t *m = &s->players[pusher(s)].b;
    return m->ground && fx_abs(m->x - st->x) < FX(STONE_W / 2 + PLATFORM_EDGE) && fx_abs(m->y - (st->y - FX(STONE_H))) < FX_ONE;
}

/* the stone to climb: the one she stands on, else the nearest lying on the ground before the
   ledge (where Lasse sets it down, goal_x) */
static int tower_stone(const game_state *s, const platform_t *ledge, fx x)
{
    int i, best = -1;
    for (i = 0; i < s->stone_count; i++)
        if (majken_on_stone(s, &s->stones[i])) return i;
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *st = &s->stones[i];
        if (st->holder >= 0 || !st->ground || st->y < FX(s->ground_y) - FX_ONE) continue;
        if (st->x < FX(ledge->x - 300) || st->x > FX(ledge->x + ledge->w)) continue;
        if (best < 0 || fx_abs(st->x - x) < fx_abs(s->stones[best].x - x)) best = i;
    }
    return best;
}

static int tower_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    const plate_t *pl;
    const platform_t *ledge;
    fx mid;
    int t = tower_ahead(s, me->x), i, st;
    if (!human_knows(b, KNOW_TOWER)) return 0;
    if (t < 0) {
        /* up on the ledge already (past the gate's x is not possible from below) */
        for (i = 0; i < s->plate_count && t < 0; i++) {
            const plate_t *q = &s->plates[i];
            if (q->latch && q->y < s->ground_y && q->gate >= 0 && gate_closed(s, q->gate) && fx_abs(me->y - FX(q->y)) < FX_ONE && me->ground &&
                (ledge = tower_ledge(s, q)) != 0 && me->x >= FX(ledge->x - PLATFORM_EDGE) && me->x <= FX(ledge->x + ledge->w + PLATFORM_EDGE))
                t = i;
        }
        if (t < 0) return 0;
    }
    pl = &s->plates[t];
    ledge = tower_ledge(s, pl);
    if (!ledge) return 0;
    mid = FX((pl->x0 + pl->x1) / 2);
    if (player_can(s, b->idx, CAN_PUSH)) {
        if (me->ground && fx_abs(me->y - FX(pl->y)) < FX_ONE) {
            *in = walk_to(me, mid, FX(4)); /* up: onto the plate, and stay until the roots are up */
            b->climb = 0;
            return 1;
        }
        if (!me->ground) {
            if (b->climb == TOWER_UP) {
                *in = 0; /* straight up through the ledge, and down onto it */
                return 1;
            }
            if (b->climb != TOWER_CLIMB) return 0;
            /* jumping onto the stone: straight up, then over it and down onto it */
            st = tower_stone(s, ledge, me->x);
            *in = st >= 0 && me->y < s->stones[st].y - FX(STONE_H + 4) && s->stones[st].holder < 0 ? walk_to(me, s->stones[st].x, FX(3)) : 0;
            return 1;
        }
        b->climb = 0;
        st = tower_stone(s, ledge, me->x);
        if (st < 0) {
            *in = walk_to(me, FX(ledge->x - 160), FX(8)); /* wait for a stone */
            return 1;
        }
        if (majken_on_stone(s, &s->stones[st])) {
            const stone_t *sn = &s->stones[st];
            *in = 0;
            if (sn->holder == lifter(s) && s->players[lifter(s)].b.ground &&
                me->x > FX(ledge->x + 20) && me->x < FX(ledge->x + ledge->w - 20)) {
                *in = IN_JUMP; /* under the ledge, as high as he carries: up */
                b->climb = TOWER_UP;
            } else if (sn->holder < 0) {
                *in = walk_to(me, sn->x, FX(4)); /* in the middle of it, and wait for him to lift it */
            }
            return 1;
        }
        if (s->stones[st].holder >= 0) {
            *in = 0;
            return 1;
        }
        {
            fx sx = s->stones[st].x;
            if (fx_abs(me->x - (sx - FX(32))) < FX(5) && fx_abs(me->vx) < VEL(40)) {
                *in = IN_JUMP; /* straight up beside it */
                b->climb = TOWER_CLIMB;
            } else {
                *in = walk_to(me, sx - FX(32), FX(3));
            }
        }
        return 1;
    }
    /* Lasse */
    for (i = 0; i < s->stone_count; i++) {
        const stone_t *sn = &s->stones[i];
        if (sn->holder != lifter(s)) continue;
        if (!majken_on_stone(s, sn)) return 0; /* she is off it: stone_work sets it down */
        *in = walk_to(me, mid, FX(4)); /* carry her under the plate */
        return 1;
    }
    st = tower_stone(s, ledge, me->x);
    if (st < 0) return 0; /* stone_work fetches it */
    {
        const stone_t *sn = &s->stones[st];
        if (!majken_on_stone(s, sn)) {
            if (sn->goal_x && fx_abs(sn->x - FX(sn->goal_x)) > FX(14)) return 0; /* not there yet */
            *in = walk_to(me, sn->x - FX(90), FX(6)); /* out of her way */
            return 1;
        }
        *in = walk_to(me, sn->x - FX(30), FX(3));
        if (!*in && me->ground && fx_abs(sn->y - me->y) <= FX(6)) *in = hands_down(b);
        return 1;
    }
}

/*
 * A heap with a crack at its foot, its plate on the far side: Majken crawls through (↓ from a
 * little before it) and stands on the plate until the heap is up for good; Lasse waits (that is
 * gate_work's waiting at a gate with a plate).
 */
#define CRACK_NEAR 400 /* she sees to the heap from this far */
static int crack_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int g;
    if (!player_can(s, b->idx, CAN_CRAWL)) return 0;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        const plate_t *pl;
        fx gx = FX(gt->x), half = FX(gt->crack + BODY_HALF_W), mid;
        if (!gt->crack || gt->plate < 0 || !gate_closed(s, g)) continue;
        pl = &s->plates[gt->plate];
        mid = FX((pl->x0 + pl->x1) / 2);
        if (me->x < gx - half - FX(CRACK_NEAR) || me->x > mid + FX(60)) continue;
        if (me->x < gx - half - FX(40)) {
            *in = IN_RIGHT; /* up to it */
            if (s->players[other_of(b, s)].b.x < me->x - FX(300)) return 0; /* (he first comes along) */
        } else if (me->x < gx + half) {
            *in = IN_RIGHT | IN_DOWN; /* down, and in */
        } else {
            *in = walk_to(me, mid, FX(4)); /* out, onto the plate, and stay */
            if (!*in && me->ground && pl->chime) *in = hands_down(b); /* a sound place: play it */
        }
        return 1;
    }
    return 0;
}

/*
 * A gärdesgård with its gate, the gate's plate on the far side: Majken takes a run and slide
 * tackles under it (↓ pressed at speed); stopped at it, she backs off for a new run. Past it she
 * stands on the plate until the gate is open for good; Lasse waits at it (gate_work).
 */
/* an awake creature on the ground this close: it is dealt with first (jumped over, shot) */
static int creature_near(const game_state *s, fx x, fx within)
{
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        if (e->active && !e->gone && e->stun <= 0 && !CREATURE_FLIES(e) && fx_abs(e->x - x) < within) return 1;
    }
    return 0;
}

static int fence_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int g, react = b->persona->human && b->delay ? b->delay : b->persona->reaction;
    if (!player_can(s, b->idx, CAN_CRAWL)) return 0;
    for (g = 0; g < s->gate_count; g++) {
        const gate_t *gt = &s->gates[g];
        const plate_t *pl;
        fx gx = FX(gt->x), mid, left = FX(gt->x - GATE_W / 2 - BODY_HALF_W);
        if (!gt->fence || gt->plate < 0 || !gate_closed(s, g)) continue;
        pl = &s->plates[gt->plate];
        mid = FX((pl->x0 + pl->x1) / 2);
        if (me->x < gx - FX(CRACK_NEAR) || me->x > mid + FX(200)) continue; /* (a slide may carry her well past the plate) */
        if (me->x <= gx && p->slide <= 0 && creature_near(s, me->x, FX(180))) return 0; /* that first: the run waits */
        if (me->x > gx) {
            /* out, onto the plate, and stay: out of a slide she brakes against her speed */
            fx dx = mid - me->x;
            if (fx_abs(dx) < FX(50) && fx_mul(dx, me->vx) > 0 && fx_abs(me->vx) > VEL(40)) *in = me->vx > 0 ? IN_LEFT : IN_RIGHT;
            else *in = walk_to(me, mid, FX(10));
        } else if (figure_size(me->type) == 0) {
            *in = IN_RIGHT | (me->x > left - FX(30) ? IN_DOWN : 0); /* Stina: on all fours under it */
        } else if (p->slide > 0 || queued_down(b)) {
            *in = IN_RIGHT; /* under it, or the ↓ is on its way */
        } else if (b->retreat) {
            *in = IN_LEFT; /* back for a new run */
            if (me->x < left - FX(FENCE_RUN)) b->retreat = 0;
        } else if (me->x >= left - FX(2)) {
            b->retreat = 1; /* stopped at it */
            *in = IN_LEFT;
        } else if (me->x + me->vx * react > left - FX(FENCE_SLIDE_AT) && me->vx > fx_mul(body_tuning(me)->walk_max, SLIDE_MIN_SPEED_MUL) && p->cool <= 0) {
            /* (where it will be when the ↓ arrives after its reaction time) */
            *in = IN_RIGHT | IN_DOWN;
        } else {
            *in = IN_RIGHT;
            if (me->x < left - FX(FENCE_RUN) && s->players[other_of(b, s)].b.x < me->x - FX(300)) return 0; /* (he first comes along) */
        }
        return 1;
    }
    return 0;
}

/* Kullen: a sound place not played, just ahead, whose gate is down: go and stand at it and
   press ↓ once. One past a heap is Majken's (crack_work). */
static int chime_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int i;
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        /* deal with it first (one who never attacks only waits for it to go, and may wait for ever) */
        if (b->persona->attack && e->active && e->stun <= 0 && !CREATURE_FLIES(e) && fx_abs(e->x - me->x) < FX(220)) return 0;
    }
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *pl = &s->plates[i];
        fx mid = FX((pl->x0 + pl->x1) / 2);
        if (!pl->chime || pl->rung || pl->gate < 0 || !gate_closed(s, pl->gate)) continue;
        /* (one walked past while busy is gone back to, while its gate is still ahead) */
        if (FX(s->gates[pl->gate].x) < me->x || FX(pl->x0) > me->x + FX(500) || crack_between(s, me->x, mid)) continue;
        if (mid > me->x && gate_ahead(s, me->x, me->y, mid - me->x) >= 0) continue; /* the way there first */
        if (!sees(b, s, mid)) continue;
        *in = walk_to(me, mid, FX(6));
        if (!*in && me->ground) *in = hands_down(b);
        return 1;
    }
    return 0;
}

/* At a closed gate: wait at one with a plate (the stone opens it), climb a cliff from the stone
   at its foot. 0 if no gate is in the way. */
static int gate_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int g = gate_ahead(s, me->x, me->y, FX(150)), st;
    fx gx, sx;
    int gg = (b->climb > 0 ? b->climb : -b->climb) - 1;
    /* (the tower's marks, TOWER_CLIMB and TOWER_UP, are not cliffs: a jump the tower no longer
       answers for, its gate open or she woke far from it, is forgotten here) */
    if (!me->ground && b->climb && gg < s->gate_count) {
        /* in the air: from the ground straight up, then onto the stone; from the stone straight
           up, then over the top of the cliff */
        st = stone_at_foot(s, gg);
        if (b->climb > 0 && st >= 0)
            *in = me->y < s->stones[st].y - FX(STONE_H + 4) ? walk_to(me, s->stones[st].x, FX(3)) : 0;
        else
            *in = IN_RIGHT; /* pressing on the cliff: over the top at full speed */
        return 1;
    }
    b->climb = 0;
    if (g < 0) return 0;
    gx = FX(s->gates[g].x);
    if (b->persona->human) {
        /* one who has not understood it yet jumps at it, a few times, and then thinks */
        const plate_t *pl = s->gates[g].plate >= 0 ? &s->plates[s->gates[g].plate] : 0;
        int need = pl && pl->latch && pl->y < s->ground_y ? KNOW_TOWER : KNOW_STONES;
        if (!(b->knows & need) && (pl || stone_at_foot(s, g) < 0)) {
            if (!me->ground) {
                *in = IN_RIGHT;
                return 1;
            }
            if (b->trying) {
                b->trying = 0;
                if (++b->tried >= b->persona->tries) {
                    b->knows |= need;
                    b->tried = 0;
                    b->dawdle = rng_range(&b->rng, STEPS_PER_SECOND, 2 * STEPS_PER_SECOND + 1); /* hm … */
                    *in = 0;
                    return 1;
                }
            }
            *in = walk_to(me, gx - FX(40), FX(10));
            if (!*in && b->dawdle <= 0) {
                *in = IN_RIGHT | IN_JUMP;
                b->trying = 1;
            }
            if (b->dawdle > 0) b->dawdle--;
            return 1;
        }
    }
    if (s->gates[g].plate >= 0) {
        if (s->players[other_of(b, s)].b.x < me->x - FX(250) && !s->gates[g].crack) return 0; /* the other one first */
        *in = walk_to(me, gx - FX(s->gates[g].crack + 70), FX(8));
        return 1;
    }
    st = stone_at_foot(s, g);
    if (st < 0) {
        *in = walk_to(me, gx - FX(110), FX(8));
        return 1;
    }
    sx = s->stones[st].x;
    if (body_on_stone(s, me) && fx_abs(me->x - sx) < FX(24)) {
        fx edge = sx + FX(12), wall = gx - FX(GATE_W / 2 + BODY_HALF_W + 1);
        *in = me->x < (edge < wall ? edge : wall) ? IN_RIGHT : IN_JUMP; /* to its far edge, then straight up */
        b->climb = -(g + 1);
    } else if (me->ground && fx_abs(me->x - (sx - FX(32))) < FX(5) && fx_abs(me->vx) < VEL(40)) {
        *in = IN_JUMP; /* straight up beside it */
        b->climb = g + 1;
    } else {
        *in = walk_to(me, sx - FX(32), FX(3));
    }
    return 1;
}

/*
 * A bonus level (bonus.c): pick the strawberries. On the ground it goes for the nearest one it
 * can reach with a jump, the short way round the loop; one higher up it reaches from a wreath:
 * it waits under the wreath's way and jumps as the wreath swings over it, rides along and
 * jumps when the strawberry is overhead (or on to the high wreath). A cat coming at it on the
 * ground it jumps over.
 */
#define BONUS_STUCK_JUMP TICKS(300) /* walking without moving this long: it jumps */
#define BONUS_STUCK_TURN TICKS(1500) /* and this long: it turns round */
#define BONUS_STUCK_BACK TICKS(1200) /* for this long */
#define BONUS_REACH 92 /* feet to a strawberry it can get with a jump: Lasse's 55 + BERRY_DY's 40, a little less */
static input_t bonus_decide(bot_t *b, const game_state *s, const player_t *p)
{
    const body_t *me = &p->b;
    const bonus_t *bo = &s->bonus;
    fx feet = me->y, best_d = 0, bx = 0, by = 0;
    int i, best = -1, on_wreath = -1;
    /* a jump lands about this many steps after it is decided: its reaction, and the flight */
    int32_t t = b->persona->reaction + 22;
    fx my_x;
    input_t in = 0;
    if (!me->ground) {
        /* in the air: steer for the wreath it is going to land on, the highest it can still reach */
        int land = -1;
        for (i = 0; i < bo->wreath_count; i++) {
            const platform_t *pl = &s->platforms[bo->wreath_first + i];
            fx dx = game_dx(s, FX(pl->x + pl->w / 2), me->x);
            if (FX(pl->y) < feet - (me->vy < 0 ? FX(40) : 0) || fx_abs(dx) > FX(90)) continue;
            if (land < 0 || pl->y < s->platforms[bo->wreath_first + land].y) {
                land = i;
                bx = dx;
            }
        }
        if (land < 0) return 0;
        return bx > FX(8) ? IN_RIGHT : bx < -FX(8) ? IN_LEFT : 0;
    }
    for (i = 0; i < bo->wreath_count; i++) {
        const platform_t *pl = &s->platforms[bo->wreath_first + i];
        if (me->y == FX(pl->y) && me->x > FX(pl->x - PLATFORM_EDGE) && me->x < FX(pl->x + pl->w + PLATFORM_EDGE)) on_wreath = i;
    }
    /* where it will be when the jump lands: a wreath carries it along */
    my_x = on_wreath < 0 ? me->x
                         : me->x + FX(bonus_wreath_x(s, on_wreath, t) - s->platforms[bo->wreath_first + on_wreath].x);
    /* the cat (or another creature) coming at it: over it */
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        fx dx;
        if (!e->active || e->gone || e->stun > 0 || on_wreath >= 0 || fx_abs(e->y - me->y) > FX(30)) continue;
        dx = game_dx(s, e->x, me->x);
        if ((dx > 0) != (e->dir < 0) && fx_abs(dx) > FX(30)) continue; /* not coming at it */
        if (swings(b, s) && fx_abs(dx) > SWING_AT + FX(16)) continue; /* the swing: only once it is close */
        if (fx_abs(dx) < FX(160) && p->cool <= 0) {
            /* turn to it and throw or swing the key (or shoot a cone): it falls over for a while */
            if ((dx > 0) == (me->dir > 0)) return IN_ATTACK;
            return dx > 0 ? IN_RIGHT : IN_LEFT;
        }
        if (fx_abs(dx) < FX(50)) return IN_JUMP;
    }
    /* the nearest strawberry it can reach from where it stands (a wreath carries it about) */
    for (i = 0; i < MAX_PICKUPS; i++) {
        const pickup_t *f = &s->pickups[i];
        fx dx, d;
        if (!f->active) continue;
        if (f->y < feet - FX(BONUS_REACH) || f->y > feet + FX(on_wreath >= 0 ? 200 : 40)) continue;
        dx = game_dx(s, f->x, me->x);
        d = fx_abs(dx) + (f->y < feet - FX(30) ? FX(40) : 0);
        if (best < 0 || d < best_d) {
            best = i;
            best_d = d;
            bx = dx;
            by = f->y;
        }
    }
    if (best >= 0 && s->water_count && on_wreath < 0) {
        /* a pool in the picture: always round the loop to the right, over the pads */
        if (bx < -FX(40)) bx += FX(s->level_length);
        if (bx > FX(6) && cross_water(b, s, p, 1, &in)) return in;
    }
    if (best >= 0) {
        if (on_wreath >= 0 && by < feet - FX(30)) {
            /* up on a wreath: it carries us under the strawberry */
            if (fx_abs(bx) < FX(14)) return IN_JUMP;
            return fx_abs(bx) < FX(30) ? (bx > 0 ? IN_RIGHT : IN_LEFT) : 0;
        }
        in = bx > FX(6) ? IN_RIGHT : bx < -FX(6) ? IN_LEFT : 0;
        if (by < feet - FX(25) && fx_abs(bx) < FX(18)) in |= IN_JUMP;
        return in;
    }
    /* nothing within reach: on to the next wreath up, as it swings past */
    {
        int near_w = -1;
        fx near_d = 0;
        for (i = 0; i < bo->wreath_count; i++) {
            const platform_t *pl = &s->platforms[bo->wreath_first + i];
            /* where it will be when the jump lands */
            fx top = FX(pl->y), dx = game_dx(s, FX(bonus_wreath_x(s, i, t) + pl->w / 2), my_x);
            if (top >= feet - FX(10) || top < feet - FX(60)) continue;
            if (near_w < 0 || fx_abs(dx) < near_d) {
                near_w = i;
                near_d = fx_abs(dx);
                bx = dx;
            }
        }
        if (near_w >= 0) {
            if (near_d < FX(BONUS_WREATH_W / 2 - 12)) return IN_JUMP;
            if (on_wreath < 0) return bx > 0 ? IN_RIGHT : IN_LEFT;
            return 0; /* on a wreath: wait for the next one to come round */
        }
    }
    /* at the top with nothing left up here: off, and look again from below */
    return on_wreath >= 0 ? (me->dir > 0 ? IN_RIGHT : IN_LEFT) : 0;
}

/* Bergtrollet's meeting: Lasse carries the church bell to the troll and sets it down before it;
   when it roars, whoever is ready rings the bell with the key or a cone. Both jump the boulders,
   run from under the falling rocks and keep off the troll's body. */
/* Mot soluppgången (6-3): the one nearer his pile goes and stands by it; the other waits by
   the pile he will dash to. While he runs, both stay where they are. */
/* The glide over the treetops (Skogen 2-2): take a seed, and glide on. On the forest floor it
   goes to the updraft before the next trunk and jumps into it; on a treetop it jumps off the
   end; in the air it holds jump, and stays in an updraft until it has lifted it high. */
static int glide_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const body_t *me = &p->b;
    int i, want_jump = 0;
    if (!s->scroll || s->chase.on || p->riding || p->horse) return 0;
    if (p->seed <= 0) {
        int best = -1;
        fx bd = FX(500);
        for (i = 0; i < s->seed_count; i++) {
            fx d = fx_abs(FX(s->seeds[i].x) - me->x);
            if (s->seeds[i].regrow == 0 && d < bd && gate_ahead(s, fx_min(me->x, FX(s->seeds[i].x)), me->y, d) < 0) {
                bd = d;
                best = i;
            }
        }
        if (best < 0) return 0;
        *in = walk_to(me, FX(s->seeds[best].x), FX(4));
        b->jump_hold = 0;
        return 1;
    }
    *in = IN_RIGHT;
    if (!me->ground) {
        /* in the air: glide; over an updraft, stay in it until high enough */
        for (i = 0; i < s->wind_count; i++) {
            const wind_t *w = &s->winds[i];
            if (w->lift > 0 && me->x >= FX(w->x0) && me->x <= FX(w->x1) && me->y > FX(w->y0 + 50)) {
                *in = walk_to(me, FX((w->x0 + w->x1) / 2), FX(20));
                break;
            }
        }
        *in |= IN_JUMP;
        b->jump_hold = 1;
        return 1;
    }
    if (me->y >= FX(s->ground_y)) {
        /* on the forest floor: to the updraft ahead (before the trunk), and up into it */
        fx wx = -1;
        for (i = 0; i < s->wind_count; i++) {
            const wind_t *w = &s->winds[i];
            if (w->lift > 0 && FX(w->x1) > me->x && gate_ahead(s, me->x, me->y, FX(w->x1) - me->x) < 0) {
                wx = FX((w->x0 + w->x1) / 2);
                break;
            }
        }
        if (wx >= 0) {
            *in = walk_to(me, wx, FX(16));
            want_jump = fx_abs(me->x - wx) < FX(30);
        }
    } else {
        /* on a treetop: off its end */
        for (i = 0; i < s->platform_count; i++) {
            const platform_t *t = &s->platforms[i];
            if (me->y == FX(t->y) && me->x >= FX(t->x) && me->x <= FX(t->x + t->w)) {
                want_jump = me->x > FX(t->x + t->w - 24);
                break;
            }
        }
    }
    if (want_jump) {
        if (b->jump_hold) b->jump_hold = 0; /* let go first: a jump is a new press */
        else {
            *in |= IN_JUMP;
            b->jump_hold = 1;
        }
    } else {
        b->jump_hold = 0;
    }
    return 1;
}

/* The ride over the bog (Myren 4-2): to the horse while it grazes ahead, and up on its back
   (behind the one already up); jumping off before the water is the rider's rule in decide. */
static int horse_work(bot_t *b, const game_state *s, const player_t *p, input_t *in)
{
    const horse_t *h = &s->horse;
    const body_t *me = &p->b;
    fx target, d;
    int i;
    if (!s->scroll || s->chase.on || !h->home || p->horse || p->riding) return 0;
    if (h->phase == HORSE_DIVE || h->phase == HORSE_GONE) {
        /* it is under the water: wait where it comes up, past the pool */
        target = FX(h->home);
        d = target - me->x;
        if (d < FX(-300) || d > FX(500) || !me->ground || me->y > FX(s->ground_y)) return 0;
        for (i = 0; i < s->water_count; i++)
            if (FX(s->waters[i].x0) > fx_min(me->x, target) && FX(s->waters[i].x0) < fx_max(me->x, target)) return 0;
        *in = walk_to(me, target - FX(40), FX(10));
        b->jump_hold = 0;
        return 1;
    }
    if (h->phase != HORSE_GRAZE) return 0;
    target = h->x - (h->rider >= 0 ? FX(HORSE_SEAT2_BACK) : 0);
    d = target - me->x;
    if (d < FX(-300) || d > FX(500)) return 0;
    for (i = 0; i < s->water_count; i++) /* not across a pool: the usual way over it first */
        if (FX(s->waters[i].x0) > fx_min(me->x, target) && FX(s->waters[i].x0) < fx_max(me->x, target)) return 0;
    *in = walk_to(me, target, FX(3));
    if (me->ground && fx_abs(d) < FX(56)) {
        if (b->jump_hold) b->jump_hold = 0;
        else {
            *in |= IN_JUMP;
            b->jump_hold = 1;
        }
    } else if (!me->ground) {
        *in |= IN_JUMP; /* held: a higher jump, to come down on its back */
    } else {
        b->jump_hold = 0;
    }
    return 1;
}

/* the trio: this far from his pile it waits for him (past KULLE_FLUSH_R, short of where he
   turns at KULLE_TURN_TICKS) */
#define KULLE_BOT_WAY 110
static input_t kulle_decide(bot_t *b, const game_state *s, const player_t *p)
{
    const kulle_t *k = &s->kulle;
    const body_t *me = &p->b, *ob = &s->players[other_of(b, s)].b;
    fx pile = FX(kulle_pile_x(k->pile)), dm = fx_abs(me->x - pile), dob = fx_abs(ob->x - pile);
    int flusher, g, held, want = GIFT_NOTES;
    int32_t to;
    if (k->phase == KULLE_SAD) { /* the finale: the tune to him (a child first takes the nearest gift) */
        held = kulle_gift_held(s, b->idx);
        if (held >= 0) return walk_to(me, s->moss.b.x, FX(KULLE_GIVE_R / 2));
        if (b->persona == &BOT_CHILD && k->tries == 0)
            for (g = 0; g < KULLE_GIFTS; g++)
                if (fx_abs(k->gift_x[g] - me->x) < fx_abs(k->gift_x[want] - me->x)) want = g;
        if (k->gift_holder[want] >= 0) return 0; /* the other carries it */
        if (k->gift_holder[GIFT_NOTES] >= 0) return 0;
        return walk_to(me, k->gift_x[want], FX(6));
    }
    if (k->phase != KULLE_HIDE && k->phase != KULLE_PEEK) return 0;
    flusher = s->players[other_of(b, s)].resting ? 1 : dm < dob || (dm == dob && b->idx == big_one(s));
    if (flusher) return walk_to(me, pile, FX(20));
    to = kulle_pile_x(kulle_flee_to(s, k->pile, ob->x));
    if (s->player_count > 2) {
        /* the trio: he turns round a little way into his dash, so it waits on his way there,
           near enough to his pile (but not so near that it frightens him out itself) */
        int32_t from = kulle_pile_x(k->pile), d = to - from;
        if (d > KULLE_BOT_WAY) to = from + KULLE_BOT_WAY;
        if (d < -KULLE_BOT_WAY) to = from - KULLE_BOT_WAY;
    }
    return walk_to(me, FX(to), FX(8));
}

/* A creature a meeting sets on them (the troll's vittra, Näcken's frogs): stand off it, facing
   it, and throw. */
static input_t throw_at(bot_t *b, const game_state *s, const player_t *p, fx x)
{
    const body_t *me = &p->b;
    fx dx = x - me->x;
    int face = dx > 0 ? 1 : -1;
    if (absx(dx) > (swings(b, s) ? SWING_AT : FX(BOT_THROW_FAR))) return face > 0 ? IN_RIGHT : IN_LEFT;
    if (absx(dx) < FX(swings(b, s) ? 14 : BOT_THROW_NEAR)) return face > 0 ? IN_LEFT : IN_RIGHT;
    if (me->dir != face) return face > 0 ? IN_RIGHT : IN_LEFT;
    if (p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0 && me->ground) return IN_ATTACK;
    return 0;
}

/*
 * Over a boulder rolling at it. It hurts below 2 * TROLL_BOULDER_R - 4 up, within
 * TROLL_BOULDER_R + 6 to either side. Majken's high jump clears it standing. Lasse's and
 * Stina's lower jumps keep them up there too short a while for the slow boulders (the second
 * one rolls at 65 %), so they run at it and jump on the way: the faster they meet, the shorter
 * the time over it. They jump as its edge comes within what they and it go in TROLL_BOT_RISE
 * (the time to get up out of its reach) and the reaction time.
 */
#define TROLL_BOT_RISE TICKS(130)
#define TROLL_BOT_RUN_AT 90 /* px before that: run at it */
/* who reacts quicker than this takes the run: the companion (120 ms) mistimed it at the second
   and third boulder every time, and with a child as Majken lost half the meetings */
#define TROLL_BOT_QUICK TICKS(100)
static input_t boulder_jump(const bot_t *b, const game_state *s, const body_t *me, int32_t on, fx bx, fx speed)
{
    fx rel, lead;
    int high = body_tuning(me)->jump >= VEL(MAJKEN_JUMP);
    if (!on || bx < me->x - FX(8)) return 0;
    if (!me->ground) return !high && bx - me->x < FX(60) ? IN_RIGHT : 0; /* on over it */
    if (high) return bx - me->x < FX(70) ? IN_JUMP : 0;
    /* (one who reacts slowly, or now slow now quick as a person, jumps standing: its time) */
    if (b->persona->human || b->persona->reaction > TROLL_BOT_QUICK) {
        int32_t r = b->persona->reaction_hi > b->persona->reaction ? (b->persona->reaction + b->persona->reaction_hi) / 2 : b->persona->reaction;
        return bx - me->x < FX(TROLL_BOULDER_R + 6) + speed * (TROLL_BOT_RISE + r) ? IN_JUMP : 0;
    }
    rel = fx_max(me->vx, 0) + speed;
    lead = FX(TROLL_BOULDER_R + 6) + rel * (TROLL_BOT_RISE + b->persona->reaction);
    if (bx - me->x < lead) return IN_JUMP | IN_RIGHT;
    if (bx - me->x < lead + FX(TROLL_BOT_RUN_AT) && me->x < s->troll.x - FX(TROLL_W / 2 + 80)) return IN_RIGHT;
    return 0;
}

static input_t troll_decide(bot_t *b, const game_state *s, const player_t *p)
{
    static const fx SPEED[TROLL_HITS] = TROLL_BOULDER_SPEED;
    const troll_t *t = &s->troll;
    const body_t *me = &p->b;
    int bi = troll_bell(s), j, placed, can, far;
    const stone_t *bell = bi >= 0 ? &s->stones[bi] : 0;
    fx spot, speed = SPEED[t->hits < TROLL_HITS ? t->hits : TROLL_HITS - 1];
    input_t in = 0;
    if (t->phase == TROLL_FLEE) return 0;
    /* a boulder rolling at it: over it (the nearer one first) */
    if (t->boulder2 && (!t->boulder || t->boulder2_x < t->boulder_x)) in = boulder_jump(b, s, me, t->boulder2, t->boulder2_x, speed * TROLL_BOULDER2_PCT / 100);
    if (!in) in = boulder_jump(b, s, me, t->boulder, t->boulder_x, speed);
    if (!in && t->boulder2) in = boulder_jump(b, s, me, t->boulder2, t->boulder2_x, speed * TROLL_BOULDER2_PCT / 100);
    if (in) return in;
    /* and never walk into one from behind as it rolls away */
    if ((t->boulder && t->boulder_x < me->x && me->x - t->boulder_x < FX(60)) ||
        (t->boulder2 && t->boulder2_x < me->x && me->x - t->boulder2_x < FX(60)))
        return 0;
    /* rocks coming down on it: out from under them */
    if (t->rocks)
        for (j = 0; j < TROLL_ROCKS; j++)
            if (t->rock_y[j] < FX(s->ground_y) && absx(FX(t->rock_x[j]) - me->x) < FX(CAVE_ROCK_DX + 16))
                return FX(t->rock_x[j]) >= me->x ? IN_LEFT : IN_RIGHT;
    /* the troll's body */
    if (me->x > t->x - FX(TROLL_W / 2 + 24)) return IN_LEFT;
    /* the vittra after the bell: Majken drives her off (alone, whoever is free) */
    /* (and Lasse too, once she is off with the bell: Majken may be one who never throws) */
    if (creature_there(s, t->vittra) && s->creatures[t->vittra].stun <= 0 &&
        (player_can(s, b->idx, RANGED) || s->players[slinger(s)].resting || t->vittra_drag) && !(bell && bell->holder == b->idx))
        return throw_at(b, s, p, s->creatures[t->vittra].x);
    placed = bell && bell->holder < 0 && bell->ground && absx(bell->x - t->x) < FX(TROLL_RING_NEAR - 25);
    can = bell && p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0;
    if (player_can(s, b->idx, CAN_LIFT) && bell && bell->holder == b->idx) {
        /* carry it to before the troll, and set it down there (it goes down in front of him) */
        spot = t->x - FX(TROLL_BOT_PUT + STONE_PUT);
        if (me->x < spot - FX(10)) return IN_RIGHT;
        if (me->x > spot + FX(10)) return IN_LEFT;
        if (me->dir < 0) return IN_RIGHT;
        return (s->tick & 1) ? IN_DOWN : 0;
    }
    if (player_can(s, b->idx, CAN_LIFT) && bell && !placed && bell->holder < 0 && bell->ground) {
        /* fetch it */
        fx dx = bell->x - me->x;
        if (absx(dx) > FX(STONE_REACH - 4)) return dx > 0 ? IN_RIGHT : IN_LEFT;
        return (s->tick & 1) ? IN_DOWN : 0;
    }
    /* wait before the bell, facing it, and ring it when the troll roars */
    if (!bell) return 0;
    /* the key is swung close: Lasse rings only when the other cannot from afar (alone with the
       computer, or the other resting); otherwise he keeps back as he did */
    far = player_can(s, other_of(b, s), RANGED) && !s->players[other_of(b, s)].resting;
    spot = bell->x - FX(swings(b, s) ? (far ? 120 : KEY_REACH / 2 + 6) : player_can(s, b->idx, CAN_LIFT) ? 70 : 130); /* (out of the boulder's start) */
    if (spot < FX(30)) spot = FX(30);
    if (me->x < spot - FX(12)) in |= IN_RIGHT;
    else if (me->x > spot + FX(12)) in |= IN_LEFT;
    else if (me->dir < 0) in |= IN_RIGHT;
    if (placed && t->phase == TROLL_ROAR && can && me->dir > 0 && absx(bell->x - me->x) < (swings(b, s) ? SWING_AT : FX(200))) in |= IN_ATTACK;
    return in;
}

/*
 * The companion shows the way: the nearest gate still down ahead of the other one, within
 * SHOW_SEE, and the plate that opens it (the plate if there is one, or the gate). 0: none.
 */
static int32_t show_spot(const game_state *s, fx from)
{
    int g, i, best = -1;
    int32_t at = 0;
    for (g = 0; g < s->gate_count; g++) {
        fx gx = FX(s->gates[g].x);
        if (!gate_closed(s, g) || gx <= from || gx - from > FX(SHOW_SEE)) continue;
        /* a plate one stands on (not a cliff, a crack, a fence or a sound place) */
        if (s->gates[g].plate < 0 || s->gates[g].plate >= s->plate_count || s->plates[s->gates[g].plate].chime ||
            s->gates[g].crack || s->gates[g].fence) continue;
        if (best < 0 || s->gates[g].x < s->gates[best].x) best = g;
    }
    if (best < 0) return 0;
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *pl = &s->plates[i];
        int32_t mid = (pl->x0 + pl->x1) / 2;
        if (pl->gate != best || pl->chime) continue;
        if (!at || absx(FX(mid) - from) < absx(FX(at) - from)) at = mid;
    }
    return at ? at : s->gates[best].x;
}

static input_t decide_work(bot_t *b, const game_state *s);

/* the other one stands on a plate holding a gate open ahead of `me`: the companion goes through */
static int held_open_for(const game_state *s, const player_t *o, const body_t *me)
{
    int i;
    if (o->resting || !o->b.ground) return 0;
    for (i = 0; i < s->plate_count; i++) {
        const plate_t *pl = &s->plates[i];
        int g = pl->gate;
        if (g < 0 || g >= s->gate_count || pl->chime || o->b.x < FX(pl->x0 - 6) || o->b.x > FX(pl->x1 + 6)) continue;
        if (!gate_closed(s, g) && FX(s->gates[g].x + GATE_W + 40) > me->x && FX(s->gates[g].x) > o->b.x) return 1;
    }
    return 0;
}

/* The platform game's dangers on the way, whatever the rest decided (core/hinder.c): the long
   jump over a pit, as late as its speed allows, and on across it in the air; a hop over a stone
   rolling at it. */
static input_t hinder_guard(bot_t *b, const game_state *s, input_t in)
{
    const player_t *p = &s->players[b->idx];
    const body_t *me = &p->b;
    int k, dir = in & IN_RIGHT ? 1 : in & IN_LEFT ? -1 : 0;
    if (p->resting || p->bubble || p->burrow || p->riding || p->horse || s->ride) return in;
    if (b->pit_hold > 0) { /* in the jump: the whole of it, and on across */
        b->pit_hold--;
        in |= IN_JUMP;
    }
    for (k = 0; k < s->pit_count; k++) {
        fx x0 = FX(s->pit_x0[k]), x1 = FX(s->pit_x1[k]);
        if (!me->ground) {
            if (b->pit_dir && me->x > x0 - FX(60) && me->x < x1 + FX(60)) /* over it: keep going */
                in = (input_t)((in & ~(IN_LEFT | IN_RIGHT)) | (b->pit_dir > 0 ? IN_RIGHT : IN_LEFT));
            continue;
        }
        if (dir && me->y >= FX(s->ground_y) - FX_ONE && b->pit_hold <= 0) {
            /* it sees the edge coming and presses in time for its own reaction (bot_input) */
            int32_t late = b->persona->human && b->delay ? b->delay : b->persona->reaction;
            fx d = (dir > 0 ? x0 - me->x : me->x - x1) - fx_abs(me->vx) * late, across = x1 - x0 - FX(2 * PIT_LIP - 8);
            fx carry = fx_abs(me->vx) * (2 * body_tuning(me)->jump / GRAVITY);
            if (d < FX(60) && (dir > 0 ? x0 - me->x : me->x - x1) > FX(-PIT_LIP) && (d < carry - across || d < FX(4 - PIT_LIP))) {
                b->pit_hold = 20;
                b->pit_dir = dir;
                in |= IN_JUMP;
            }
        }
    }
    if (me->ground && b->pit_hold <= 0) b->pit_dir = 0;
    if (me->ground)
        for (k = 0; k < s->roller_count; k++) {
            const roller_t *r = &s->rollers[k];
            fx d = r->rx - me->x;
            int32_t late = b->persona->human && b->delay ? b->delay : b->persona->reaction;
            d -= (fx_abs(me->vx) + ROLL_SPEED) * late;
            if (r->on && d > FX(ROLL_R + 6) - FX(ROLL_R + 70) && d < FX(ROLL_R + 70) && fx_abs(r->ry - me->y) < FX(30) && sees(b, s, r->rx) && b->pit_hold <= 0) {
                b->pit_hold = 14;
                in |= IN_JUMP;
            }
        }
    return in;
}

/* a shy one leaves the work to the other now (bot_persona.shy): until the other has come no
   further for SHY_WAIT, and not once the night is running out (no dawn for holding back) */
static int holds_back(const bot_t *b, const game_state *s)
{
    return b->persona->shy && b->shy_wait < SHY_WAIT && game_region_night_percent(s) < SHY_NIGHT;
}

static input_t decide(bot_t *b, const game_state *s)
{
    const bot_persona *ps = b->persona;
    const player_t *o = &s->players[other_of(b, s)];
    const body_t *me = &s->players[b->idx].b;
    input_t in;
    int shows;
    /* stuck: trying (keys held, knocked about) and getting no further; one who stands still
       by choice is waited for */
    if (o->b.x > b->other_best + FX(20) || o->resting || o->idle > TICKS(1000)) {
        b->other_best = o->b.x;
        b->other_stuck = 0;
    } else {
        b->other_stuck++;
    }
    if (ps->shy) {
        /* how long since the other came further, standing still or not (a child who waits at a
           gate for help gets it too) */
        if (o->b.x > b->shy_best + FX(SHY_MOVED) || o->resting || b->shy_best == 0) {
            b->shy_best = o->b.x;
            b->shy_wait = 0;
        } else if (b->shy_wait < SHY_WAIT * 2) {
            b->shy_wait++;
        }
    }
    in = hinder_guard(b, s, decide_work(b, s));
    shows = ps->lead < 0 && !ps->human && s->gate_count && !o->resting && !o->bubble && !s->ride && !s->cleared;
    b->point_x = 0;
    if (!shows) return in;
    /* it does not run ahead to work a gate the other one has not come to: it waits, and shows it */
    if ((in & IN_RIGHT) && b->other_stuck < OTHER_STUCK && me->ground && me->x - o->b.x > FX(SHOW_AHEAD) && !s->players[b->idx].riding) {
        b->point_x = show_spot(s, o->b.x);
        if (b->point_x) return (input_t)(in & ~(IN_RIGHT | IN_JUMP));
    }
    /* and waiting for the other one by a gate still down, it shows it too */
    if (!(in & (IN_LEFT | IN_RIGHT)) && me->ground) b->point_x = show_spot(s, me->x - FX(SHOW_AHEAD));
    return in;
}

static input_t decide_work(bot_t *b, const game_state *s)
{
    const bot_persona *ps = b->persona;
    const player_t *p = &s->players[b->idx];
    const player_t *o = &s->players[other_of(b, s)];
    const body_t *me = &p->b;
    input_t in = 0;
    int i, danger = -1, move = 1, no_jump = 0, guard = -1;
    fx near = FX(30000);

    /* (floating past a stone in a bubble, or carried past it out of breath, it sees it too:
       or nobody would go back for the stone the cliff ahead needs) */
    human_look(b, s);
    if (p->resting || p->bubble || s->cleared) {
        b->climb = 0; /* it wakes with a hop that is not the jump it was in */
        b->hop = 0; /* (nor is a hop over the water still on its way) */
        return 0;
    }
    if (p->burrow) return 0; /* down a burrow: it comes up by itself */
    if (s->bonus.on) {
        if (s->bonus.over) return 0;
        in = bonus_decide(b, s, p);
        /* walking but getting nowhere (against a stone, or the loop's edge): jump; and still
           stuck after that, turn round a while, the strawberry can be reached the other way */
        /* (not by a pool: there it waits on the bank for the pads' beat, cross_water) */
        if ((in & (IN_LEFT | IN_RIGHT)) && me->ground && !s->water_count && fx_abs(me->x - b->best_x) < FX(1)) b->stuck++;
        else if (b->stuck < BONUS_STUCK_TURN) b->stuck = 0;
        b->best_x = me->x;
        if (b->stuck >= BONUS_STUCK_TURN) {
            if (++b->stuck > BONUS_STUCK_TURN + BONUS_STUCK_BACK) b->stuck = 0;
            return (in & IN_LEFT) ? IN_RIGHT : IN_LEFT;
        }
        if (b->stuck >= BONUS_STUCK_JUMP) in |= IN_JUMP;
        return in;
    }
    human_think(b, s);
    if (s->encounter && s->water_count >= 2) return encounter_decide(b, s, p);
    if (s->rade.meet) return rade_decide(b, s, p);
    if (s->ring.meet) return ring_decide(b, s, p);
    if (s->troll.on) return troll_decide(b, s, p);
    if (s->kulle.on) return kulle_decide(b, s, p);
    if (rade_help(b, s, p, &in)) return in;
    if (p->horse) {
        /* on Bäckahästen: off before the water, allowing for the reaction time */
        fx edge = FX(30000), soon = me->x + fx_max(s->horse.vx, HORSE_SPEED) * ps->reaction;
        for (i = 0; i < s->water_count; i++)
            if (FX(s->waters[i].x0) > me->x && FX(s->waters[i].x0) < edge) edge = FX(s->waters[i].x0);
        b->jump_hold = 0;
        if (soon >= edge - FX(HORSE_OFF_BEFORE)) return IN_JUMP;
        /* bolting: the one in front calms it, ↓ on an even beat (held two steps) */
        if (s->horse.bolt > 0 && s->horse.rider == b->idx) return (s->tick % (HORSE_BEAT_MIN + TICKS(80))) < 2 ? IN_DOWN : 0;
        return 0;
    }

    {
        input_t m = 0;
        if (glide_work(b, s, p, &m)) return m;
        if (horse_work(b, s, p, &m)) return m;
    }
    if (s->helper.phase == HELP_SHOW && s->helper.spot_x && s->helper.tip == STR_HELP_PLATE &&
        b->idx != player_front(s)) {
        /* the tit sits on the plate the one behind has not seen: there it goes, and stays */
        fx sx = s->helper.spot_x;
        if (fx_abs(me->x - sx) > FX(8) && me->y >= s->helper.spot_y - FX(4)) return walk_to(me, sx, FX(6));
        if (fx_abs(me->x - sx) <= FX(8)) return 0;
    }
    if ((s->stone_count || s->gate_count) && !holds_back(b, s)) {
        input_t m = 0;
        if (p->riding) return (s->tick & 1) ? IN_JUMP : 0; /* off his shoulders: two climb better than one */
        if (split_work(b, s, p, &m)) return m;
        if (tower_work(b, s, p, &m)) return m;
        if (crack_work(b, s, p, &m)) return m;
        if (fence_work(b, s, p, &m)) return m;
        if (chime_work(b, s, p, &m)) return m;
        if (player_can(s, b->idx, CAN_LIFT) && stone_work(b, s, p, &m)) return m;
        if (unstick_work(b, s, p, &m)) return m;
        if (gate_work(b, s, p, &m)) return m;
    }

    /* stay with the other player, and stop now and then if the persona dawdles */
    if (ps->lead < 0) {
        /* the other one gets no further (a väsen it does not deal with): it goes ahead and helps */
        fx gap = me->x - o->b.x, stop = FX(ps->lead + (b->other_stuck >= OTHER_STUCK ? STUCK_AHEAD : 0));
        if (o->resting || held_open_for(s, o, me)) b->waiting = 0;
        else if (gap > stop) b->waiting = 1;
        else if (gap < stop - FX(FOLLOW_SLACK)) b->waiting = 0;
        if (b->waiting) move = 0;
    } else if (!o->resting && me->x - o->b.x > FX(ps->lead ? ps->lead : ps->human ? b->lead_now : PARTNER_LEAD)) {
        move = 0;
    }
    /* Skogsrået draws one who walks alone: near her, the one in front goes back to the other
       (and past her together they go) */
    if (s->rade.count && (s->rade.phase == RADE_RISE || s->rade.phase == RADE_SING) && s->rade.victim < 0 && !o->resting && !o->bubble &&
        fx_abs(s->rade.x - me->x) < FX(RADE_REACH + 250) && me->x - o->b.x > FX(70)) {
        if (me->ground && p->stuck <= 0 && !p->riding) return IN_LEFT;
        move = 0;
    }
    /* and the one behind does not walk up to her alone while she rises: it waits for the other */
    if (s->rade.count && s->rade.phase == RADE_RISE && !o->resting && !o->bubble && s->rade.x - me->x > 0 &&
        s->rade.x - me->x < FX(160) && o->b.x - me->x > FX(90))
        move = 0;
    if (b->dawdle > 0) {
        b->dawdle--;
        move = 0;
    } else if (ps->dawdle_pct && rng_chance(&b->rng, (uint32_t)ps->dawdle_pct, 100 * STEPS_PER_SECOND)) {
        b->dawdle = rng_range(&b->rng, STEPS_PER_SECOND / 2, 2 * STEPS_PER_SECOND);
    }

    if (s->water_count && holje_wait(b, s, p, &in)) return in;
    if (s->water_count && carry_over(b, s, p, &in)) return in;
    if (s->water_count && cross_water(b, s, p, move, &in)) {
        if (b->jump_hold > 0) {
            b->jump_hold--;
            if (b->jump_hold > 0) in |= IN_JUMP;
        }
        return in;
    }

    /* the nearest creature in front that can hurt */
    for (i = 0; i < MAX_CREATURES; i++) {
        const creature_t *e = &s->creatures[i];
        fx dx = e->x - me->x;
        if (!e->active || e->gone || !sees(b, s, e->x)) continue;
        if (dx < FX(-20) || dx > FX(ATTACK_RANGE)) continue;
        /* a follower leaves what is in front of the other player to them */
        if (ps->lead < 0 && !o->resting && e->x > o->b.x && b->other_stuck < OTHER_STUCK) continue;
        /* stunned is harmless only if it lasts until we are past it (about 4 px per step) */
        if (e->stun > FX_INT(dx) / 4 + 15) continue;
        /* one up on a log: safe to walk under, but do not jump into it */
        if (!CREATURE_FLIES(e) && e->y < me->y - FX(40)) {
            if (dx > FX(-70) && dx < FX(110)) no_jump = 1;
            if (guard < 0 && dx > FX(30) && e->stun <= 0 && wanted_near(s, p, e)) guard = i;
            continue;
        }
        if (!in_the_way(e, me->y) && !CREATURE_FLIES(e)) continue;
        if (CREATURE_FLIES(e) && absx(e->y - me->y) > FX(110)) continue;
        if (dx < near) {
            near = dx;
            danger = i;
        }
    }
    /* a new danger may be overlooked */
    if (danger >= 0 && danger != b->last_danger && rng_chance(&b->rng, (uint32_t)miss_now(b, s), 100))
        b->ignore_x = FX_INT(s->creatures[danger].x);
    b->last_danger = danger;
    if (danger >= 0 && FX_INT(s->creatures[danger].x) == b->ignore_x) danger = -1;

    if (danger >= 0) {
        const creature_t *e = &s->creatures[danger];
        int can_attack = ps->attack && p->cool == 0 && !p->attack && !holds_back(b, s); /* (a shy one jumps over them) */
        if (shots_out(s, b->idx) > 0) can_attack = 0; /* one at a time */
        if (CREATURE_LIGHT(e)) {
            /* a will-o'-wisp: Majken's seeds drift up to its light, Stina's wave lulls one in its way */
            int ready = ps->attack && me->ground && can_attack && !lantern_held(s, b->idx) && p->seed <= 0;
            if (ready && ((player_can(s, b->idx, KIT_SLING) && near < FX(SEED_LIGHT_REACH - 60)) ||
                          (player_can(s, b->idx, KIT_WHISTLE) && near < FX(WAVE_REACH)))) {
                in |= IN_ATTACK;
                move = 0;
            } else if (in_the_way(e, me->y) && near < FX(90)) {
                move = 0; /* wait for it to drift up */
            }
        } else if (CREATURE_FLIES(e)) {
            /* a crow low in front: Lasse throws the key up at it, Majken waits for it to rise */
            if (in_the_way(e, me->y) && near < FX(120)) {
                if (can_attack && swings(b, s) && near < SWING_AT) in |= IN_ATTACK;
                else if (can_attack && swings(b, s)) ; /* on until it is close */
                else move = 0;
            }
        } else if (can_attack && swings(b, s) && near < SWING_AT + FX(24)) {
            if (near < SWING_AT) in |= IN_ATTACK; /* the swing, close */
        } else if (can_attack && !swings(b, s) && near < shot_range(b, s, ps) && near > FX(30)) {
            in |= IN_ATTACK;
        } else if (near < FX(JUMP_AT + (ps->human ? b->aim : 0)) && me->ground) {
            b->jump_hold = 14;
        } else if (player_can(s, b->idx, KIT_KEY) && !me->ground && me->vy > 0 && near < FX(SEE_AHEAD)) {
            in |= IN_DOWN; /* belly flop onto it */
        }
    }

    /* Myren's gungfly on dry land: never wait on it; step on to firm ground first */
    if (!move && me->ground && p->stuck <= 0 && quag_at(s, me->x) >= 0) move = 1;

    /* Mosslurven's trip wires: hop over the taut one ahead */
    if (move && me->ground && p->stuck <= 0) {
        int t;
        for (t = 0; t < s->trap_count; t++) {
            fx d = (FX(s->trap_x[t]) - me->x) * move;
            if (s->trap_kind[t] == TRAP_WIRE && s->trap_state[t] == 1 && d > FX(10) && d < FX(44) && sees(b, s, FX(s->trap_x[t])))
                b->jump_hold = 12;
        }
    }

    /* the platform game's obstacles (core/hinder.c) */
    if (me->ground && p->stuck <= 0 && !p->burrow) {
        int k;
        /* never wait on a rotten log: it falls */
        for (k = 0; k < s->mover_count; k++) {
            const mover_t *m = &s->movers[k];
            const platform_t *pl = &s->platforms[m->plat];
            if (m->kind == MOVER_FALL && m->phase != FALL_GONE_ && me->y == FX(pl->y) && me->x >= FX(pl->x) && me->x <= FX(pl->x + pl->w))
                move = 1;
        }
        /* a cone about to fall in front: wait until it is down; under one: on, out from under it */
        for (k = 0; k < s->pine_count; k++) {
            const pine_t *c = &s->pines[k];
            fx d = FX(c->x) - me->x;
            if (c->phase != PINE_SHAKING && c->phase != PINE_FALLING) continue;
            if (fx_abs(d) <= FX(PINE_HIT + 10)) move = 1;
            else if (d > FX(PINE_HIT + 10) && d < FX(80)) move = 0;
        }
    }

    /* the badger's holes: jump over the one ahead; Lasse coming down over one fills it */
    if (move && me->ground && p->stuck <= 0) {
        int h;
        for (h = 0; h < MAX_HOLES; h++) {
            fx d = (FX(s->hole_x[h]) - me->x) * move;
            if (s->hole_age[h] && d > FX(HOLE_W / 2 + 6) && d < FX(HOLE_W / 2 + 40) && sees(b, s, FX(s->hole_x[h]))) b->jump_hold = 14;
        }
    } else if (player_can(s, b->idx, KIT_KEY) && !me->ground && me->vy > 0 && hole_at(s, me->x) >= 0 && player_rider(s, b->idx) < 0) {
        in |= IN_DOWN;
    }

    /* the owl: whoever has stood still a while under one steps on before it dives */
    if (!move && p->still > OWL_STILL / 2) {
        for (i = 0; i < MAX_CREATURES; i++) {
            const creature_t *e = &s->creatures[i];
            if (e->active && !e->gone && e->type == CREATURE_OWL && fx_abs(me->x - e->home_x) <= FX(OWL_RANGE + 40)) {
                move = 1; /* on along the level */
                break;
            }
        }
    }

    /* pickups: berries when hurt, and with greed every flower; only what one jump reaches */
    if (ps->greed) {
        const char_tuning *t = body_tuning(me);
        int32_t v = FX_INT(t->jump * STEPS_PER_SECOND), reach = v * v / (2 * 980) - 6, target = -1;
        for (i = 0; i < MAX_PICKUPS; i++) {
            const pickup_t *f = &s->pickups[i];
            fx dx = f->x - me->x;
            int want = f->kind == PICKUP_BERRY ? p->horses < MAX_HORSES : ps->greed >= 2 && !(s->flowers & (1 << f->flower));
            if (!f->active || !want || dx < FX(-60) || dx > FX(PICKUP_RANGE) || !sees(b, s, f->x)) continue;
            if (f->y < me->y - FX(reach) || (b->skip[i / 32] & (1u << (i % 32)))) continue;
            if (guarded(s, f)) continue; /* an awake creature next to it */
            target = i;
            if (b->target != i) {
                b->target = i;
                b->target_t = 0;
            } else if (++b->target_t > 3 * STEPS_PER_SECOND) {
                b->skip[i / 32] |= 1u << (i % 32); /* give up on it */
                continue;
            }
            if (f->y < me->y - FX(20) && dx < FX(90) && dx > FX(10) && me->ground) b->jump_hold = 18; /* up on its log */
            if (dx < FX(-6)) {
                in |= IN_LEFT;
                move = 0;
            }
            break;
        }
        if (target < 0) b->target = -1;
    }

    /* Majken: a stone lying in her way stops her (she would push it): over it */
    if (player_can(s, b->idx, CAN_PUSH) && move && me->ground)
        for (i = 0; i < s->stone_count; i++) {
            const stone_t *st = &s->stones[i];
            fx dx = st->x - me->x;
            if (st->holder < 0 && st->ground && fx_abs(st->y - me->y) <= FX_ONE && dx > FX(STONE_W / 2) && dx < FX(STONE_W / 2 + BODY_HALF_W + 26))
                b->jump_hold = 14;
        }

    /* not getting anywhere: jump */
    if (move && me->x > b->best_x + FX(2)) {
        b->best_x = me->x;
        b->stuck = 0;
    } else if (move && ++b->stuck > STEPS_PER_SECOND && me->ground) {
        b->jump_hold = 14;
        b->stuck = 0;
    }

    if (move && !(in & IN_LEFT)) in |= IN_RIGHT;
    if (no_jump && me->ground) b->jump_hold = 0;
    /* greedy: clear a creature off its log by jumping and throwing up at it */
    if (guard >= 0 && ps->greed >= 2 && ps->attack && !swings(b, s)) { /* (the swing does not reach up there) */
        fx dx = s->creatures[guard].x - me->x, h = FX(s->ground_y) - me->y;
        int ready = p->cool == 0 && !p->attack && shots_out(s, b->idx) == 0;
        /* stand still about 120 px away and jump straight up, so nothing on the ground is skipped */
        if (dx < FX(150)) in &= (input_t)~IN_RIGHT;
        if (dx < FX(80)) in |= IN_LEFT;
        if (me->ground && ready && dx >= FX(80) && dx < FX(150)) b->jump_hold = 14;
        if (!me->ground && ready && h > FX(30) && h < FX(62)) in |= IN_ATTACK;
    }
    if (b->jump_hold > 0) {
        b->jump_hold--;
        if (b->jump_hold > 0) in |= IN_JUMP;
    }
    if ((in & IN_DOWN) && (in & IN_ATTACK)) in &= (input_t)~IN_DOWN; /* one thing at a time: no slide while blowing */
    if (player_can(s, b->idx, CAN_CARRY) && player_rider(s, b->idx) >= 0) in &= (input_t)~IN_ATTACK; /* no shoulder throw by mistake */
    if (in_cave(s, me->x) >= 0) {
        /* no belly flop under the old roof, and out when it creaks */
        const cave_t *c = &s->caves[in_cave(s, me->x)];
        if (!me->ground) in &= (input_t)~IN_DOWN;
        if (c->phase == CAVE_CREAK || c->phase == CAVE_FALL) in = (input_t)((in & ~IN_LEFT) | IN_RIGHT);
    }
    return in;
}

/* ---------------------------------------------------------------- rides */

#define RIDE_LOOK 700 /* how far down the stream it plans its lane */
#define RIDE_HOP_AT 90 /* hops when a rock or log is this close (after its reaction time) */
#define RIDE_DUCK_AT 110

/* How bad lane `lane` is for what comes within RIDE_LOOK after z (whole units). */
static int32_t lane_cost(const bot_t *b, const game_state *s, int32_t z, int lane)
{
    int32_t cost = 0;
    int i;
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        int32_t d = o->z - z, near;
        if (o->gone || o->lane != lane || o->type == RIDE_LOG) continue;
        if (o->type == RIDE_WHIRL ? d + RIDE_WHIRL_LEN < 0 : d < 0) continue;
        if (d > RIDE_LOOK) break;
        if (o->z == b->ignore_x && o->type != RIDE_WHIRL) continue; /* overlooked; a whirlpool is seen */
        near = RIDE_LOOK - (d > 0 ? d : 0); /* nearer counts more */
        if (o->type == RIDE_WHIRL || o->type == RIDE_DROP) cost += 1000 + near; /* (a drop: only Majken's shot, or another lane) */
        else if (o->type == RIDE_BELL) cost -= 200 + near / 4;
        else cost += 150 + near / 4; /* a rock or a branch can be hopped or ducked, but why risk it */
    }
    return cost;
}

/* Majken on the rafts: a thing from above ahead, in any lane, close enough to shoot */
static int drop_to_shoot(const bot_t *b, const game_state *s, int32_t z)
{
    int i;
    if (!b->persona->attack) return 0;
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        int32_t d = o->z - z;
        if (o->type != RIDE_DROP || o->gone || d < 60) continue;
        if (d > CART_SHOOT * (b->persona->human ? 2 : 3) / 3) break;
        return i != b->cart_skip;
    }
    return 0;
}

/* the steps until what it decides now is pressed (bot_input): a person's reaction time varies */
static int32_t ride_delay(const bot_t *b)
{
    int32_t d = b->persona->human && b->delay ? b->delay : b->persona->reaction;
    return d < 1 ? 1 : d > BOT_MAX_DELAY ? BOT_MAX_DELAY : d;
}

static input_t ride_decide(bot_t *b, const game_state *s)
{
    const raft_t *r = &s->rafts[b->idx];
    int32_t delay = ride_delay(b);
    /* it acts `delay` steps from now: plan for where the stream will be then */
    int32_t z = FX_INT(s->ride_z + RIDE_SPEED * delay);
    int32_t best = r->lane, best_cost = 0, i, lane, planned = r->lane, hop_pending = 0;
    input_t in = 0;
    int my_lane = FX_INT(r->lx + FX(RIDE_LANE_W * 3 / 2)) / RIDE_LANE_W;
    if (delay > BOT_MAX_DELAY) delay = BOT_MAX_DELAY;
    /* the keys it already decided on that still wait out its reaction time */
    for (i = 0; i < delay; i++) {
        input_t q = b->queue[(b->head + BOT_MAX_DELAY - delay + i) % BOT_MAX_DELAY];
        if ((q & IN_LEFT) && planned > 0) planned--;
        if ((q & IN_RIGHT) && planned < RIDE_LANES - 1) planned++;
        if (q & IN_JUMP) hop_pending = 1;
    }
    if (r->crash > 0) return 0;
    if (player_can(s, b->idx, RANGED) && drop_to_shoot(b, s, z)) {
        if (!b->attack_hold) in |= IN_ATTACK;
        b->attack_hold = !b->attack_hold;
    }
    /* a newly seen danger may be overlooked */
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        if (o->z < z || o->gone || o->type == RIDE_BELL) continue;
        if (o->z > z + RIDE_LOOK) break;
        if (i != b->last_danger) {
            b->last_danger = i;
            if (rng_chance(&b->rng, (uint32_t)b->persona->miss_pct, 100)) b->ignore_x = o->z;
        }
        break;
    }
    for (lane = 0; lane < RIDE_LANES; lane++) {
        int32_t c = lane_cost(b, s, z, lane) + 40 * (lane > planned ? lane - planned : planned - lane), m;
        /* on the way it passes the lanes between */
        for (m = planned + (lane > planned ? 1 : -1); lane != planned && m != lane; m += lane > planned ? 1 : -1)
            c += lane_cost(b, s, z, m) / 2;
        if (lane == 0 || c < best_cost) { best = lane; best_cost = c; }
    }
    /* steer: one press per lane, let go in between */
    if (best != planned && !b->hop) {
        in |= best < planned ? IN_LEFT : IN_RIGHT;
        b->hop = 1;
    } else {
        b->hop = 0;
    }
    /* hop over a rock or log, duck under a branch, in the lane it is in */
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        int32_t d = o->z - z;
        if (d < -20 || o->gone || o->z == b->ignore_x) continue;
        if (d > RIDE_DUCK_AT) break;
        /* anything in the lanes it is in or passes through on the way to `planned` */
        if (o->type != RIDE_LOG && (o->lane < (my_lane < planned ? my_lane : planned) ||
                                    o->lane > (my_lane > planned ? my_lane : planned)))
            continue;
        if ((o->type == RIDE_ROCK || o->type == RIDE_LOG) && d > 15 && d < RIDE_HOP_AT && r->h == 0 && !hop_pending && !b->jump_hold) {
            in |= IN_JUMP;
            b->jump_hold = 1;
        }
        if (o->type == RIDE_BRANCH && d >= -20) in |= IN_DOWN;
    }
    if (!(in & IN_JUMP)) b->jump_hold = 0;
    return in;
}

/* The rowing boat: both pick the lane worth going to (a rock or a whirlpool is steered around,
   a sound steered to), and each rows unless its oar would turn the boat the wrong way: Lasse's
   left oar turns it right, Majken's right oar left. Both duck under a low branch. */
static input_t boat_decide(bot_t *b, const game_state *s)
{
    const raft_t *r = &s->rafts[b->idx];
    int32_t delay = ride_delay(b);
    int32_t z = FX_INT(s->ride_z + s->boat_v * delay), i, lane, best = r->lane, best_cost = 0;
    fx want, ahead;
    input_t in = 0;
    if (r->crash > 0) return 0;
    if (player_can(s, b->idx, RANGED) && drop_to_shoot(b, s, z)) {
        if (!b->attack_hold) in |= IN_ATTACK;
        b->attack_hold = !b->attack_hold;
    }
    for (i = 0; i < s->obstacle_count; i++) { /* a newly seen danger may be overlooked */
        const obstacle_t *o = &s->obstacles[i];
        if (o->z < z || o->gone || o->type == RIDE_BELL) continue;
        if (o->z > z + RIDE_LOOK) break;
        if (i != b->last_danger) {
            b->last_danger = i;
            if (rng_chance(&b->rng, (uint32_t)b->persona->miss_pct, 100)) b->ignore_x = o->z;
        }
        break;
    }
    for (lane = 0; lane < RIDE_LANES; lane++) {
        int32_t c = lane_cost(b, s, z, lane) + 30 * (lane > r->lane ? lane - r->lane : r->lane - lane);
        for (i = 0; i < s->obstacle_count; i++) { /* a boat cannot hop: a rock is as bad as a whirlpool */
            const obstacle_t *o = &s->obstacles[i];
            int32_t d = o->z - z;
            if (o->gone || o->lane != lane || o->type != RIDE_ROCK || d < -40 || o->z == b->ignore_x) continue;
            if (d > RIDE_LOOK) break;
            c += 900;
        }
        if (lane == 0 || c < best_cost) { best = lane; best_cost = c; }
    }
    /* where the boat will be once its turning has run out */
    ahead = r->lx + s->boat_vx * BOAT_TURN_DRAG;
    want = ride_lane_x(best) - ahead;
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        int32_t d = o->z - z;
        if (d < -30 || o->gone || o->z == b->ignore_x) continue;
        if (d > RIDE_DUCK_AT) break;
        if (o->type == RIDE_BRANCH && o->lane == r->lane) in |= IN_DOWN;
    }
    if (!(in & IN_DOWN) && r->stroke_cd == 0 && !b->jump_hold &&
        (b->idx == big_one(s) ? want > -FX(20) : want < FX(20))) {
        in |= IN_JUMP;
        b->jump_hold = 1;
    } else {
        b->jump_hold = 0;
    }
    return in;
}

/* The track the cart is on when it reaches z (whole units): the next switch takes Majken's pick. */
static int32_t cart_lane_at(const game_state *s, int32_t z)
{
    int32_t i, now = FX_INT(s->ride_z);
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        if (o->type == RIDE_SWITCH && o->z > now && o->z <= z) return 1 + s->cart_choice;
    }
    return s->rafts[0].lane;
}

/* The mine cart: Majken picks the track at each switch (a side track with a sound and no fallen
   stone), Lasse ducks under the beams, both hop over the gaps and throw at a vittra ahead. In
   the trio the seats change as in ride.c: Lasse is at the lever, and the two others duck. */
static input_t cart_decide(bot_t *b, const game_state *s)
{
    const raft_t *r = &s->rafts[b->idx];
    int trio = ride_seat(s, 2) >= 0;
    int switcher = trio ? ride_seat(s, 0) : ride_seat(s, 1);
    int ducks_beam = trio ? b->idx != ride_seat(s, 0) : b->idx == ride_seat(s, 0);
    int32_t delay = ride_delay(b);
    int32_t z = FX_INT(s->ride_z + (s->rafts[0].crash > 0 ? 0 : RIDE_SPEED * delay));
    int32_t i, j, queued = 0, hop_pending = 0;
    input_t in = 0;
    if (delay > BOT_MAX_DELAY) delay = BOT_MAX_DELAY;
    for (i = 0; i < delay; i++) {
        input_t q = b->queue[(b->head + BOT_MAX_DELAY - delay + i) % BOT_MAX_DELAY];
        if (q & IN_LEFT) queued--;
        if (q & IN_RIGHT) queued++;
        if (q & IN_JUMP) hop_pending = 1;
    }
    if (r->crash > 0) return 0;
    if (s->ride_barrow && b->idx == big_one(s)) {
        /* the wheelbarrow: Lasse steers round a hen he cannot shoo off in time, and towards a
           stolen sound when nothing is in the way */
        int32_t lane = s->rafts[0].lane + queued, want = lane, danger = 0;
        for (i = 0; i < s->obstacle_count; i++) {
            const obstacle_t *o = &s->obstacles[i];
            int32_t d = o->z - z;
            if (d < 0 || o->gone) continue;
            if (d > CART_SIGN) break;
            if ((o->type == RIDE_HEN || o->type == RIDE_DROP) && o->lane == lane && (!b->persona->attack || d < 200)) {
                want = lane == 1 ? (o->lane + i) % 2 * 2 : 1;
                danger = 1;
                break;
            }
            if (o->type == RIDE_FENCE || o->type == RIDE_LINE) {
                if (d < 400) danger = 1;
                continue;
            }
            if (o->type == RIDE_BELL && !danger) {
                want = o->lane;
                break;
            }
        }
        if (!b->hop && want != lane) {
            in |= want < lane ? IN_LEFT : IN_RIGHT;
            b->hop = 1;
        } else {
            b->hop = 0;
        }
    }
    if (b->idx == switcher && !s->ride_barrow) {
        /* the next switch whose sign it can see: which side track is worth it */
        for (i = 0; i < s->obstacle_count; i++) {
            const obstacle_t *o = &s->obstacles[i];
            int32_t want = 0, good[RIDE_LANES] = { 0, 0, 0 }, next = 1 << 30;
            if (o->type != RIDE_SWITCH || o->z <= FX_INT(s->ride_z)) continue;
            if (o->z > z + CART_SIGN) break;
            for (j = i + 1; j < s->obstacle_count; j++)
                if (s->obstacles[j].type == RIDE_SWITCH) { next = s->obstacles[j].z; break; }
            for (j = i + 1; j < s->obstacle_count && s->obstacles[j].z < next; j++) {
                const obstacle_t *t = &s->obstacles[j];
                if (t->type == RIDE_BELL && !t->gone) good[t->lane] += 2;
                if (t->type == RIDE_ROCK) good[t->lane] -= 9;
            }
            if (i != b->last_danger) { /* a sign it may misread: then it stays on the main track */
                b->last_danger = i;
                b->ignore_x = rng_chance(&b->rng, (uint32_t)b->persona->miss_pct, 100) ? o->z : 0;
            }
            if (b->ignore_x != o->z) {
                if (good[0] > 0 && good[0] >= good[2]) want = -1;
                else if (good[2] > 0) want = 1;
            }
            if (!b->hop && s->cart_choice + queued != want) {
                in |= s->cart_choice + queued > want ? IN_LEFT : IN_RIGHT;
                b->hop = 1;
            } else {
                b->hop = 0;
            }
            break;
        }
    }
    for (i = 0; i < s->obstacle_count; i++) {
        const obstacle_t *o = &s->obstacles[i];
        int32_t d = o->z - z;
        if (d < -20 || o->gone) continue;
        if (d > CART_SHOOT) break;
        if (o->type != RIDE_BEAM && o->type != RIDE_LINE && o->lane != cart_lane_at(s, o->z)) continue;
        if (o->type == RIDE_BELL || o->type == RIDE_SWITCH || o->type == RIDE_ROCK) continue;
        if (s->ride_barrow && o->type == RIDE_FENCE && b->idx == big_one(s) && d > 15 && d < RIDE_HOP_AT && r->h == 0 && !hop_pending && !b->jump_hold) {
            in |= IN_JUMP;
            b->jump_hold = 1;
        }
        if (s->ride_barrow && o->type == RIDE_LINE && b->idx != big_one(s) && d < RIDE_DUCK_AT) in |= IN_DOWN;
        if (i > b->cart_seen) { /* a newly seen danger may be overlooked */
            b->cart_seen = i;
            if (rng_chance(&b->rng, (uint32_t)b->persona->miss_pct, 100)) b->cart_skip = i;
        }
        if (i == b->cart_skip) continue;
        if (o->type == RIDE_GAP && d > 15 && d < RIDE_HOP_AT && r->h == 0 && !hop_pending && !b->jump_hold) {
            in |= IN_JUMP;
            b->jump_hold = 1;
        }
        if (o->type == RIDE_BEAM && ducks_beam && d < RIDE_DUCK_AT) in |= IN_DOWN;
        if ((o->type == RIDE_VITTRA || o->type == RIDE_HEN || (o->type == RIDE_DROP && player_can(s, b->idx, RANGED))) && b->persona->attack && d > 60 &&
            !(b->persona->human && d > CART_SHOOT * 2 / 3)) {
            if (!b->attack_hold) in |= IN_ATTACK;
            b->attack_hold = !b->attack_hold;
        }
    }
    if (!(in & IN_JUMP)) b->jump_hold = 0;
    return in;
}

input_t bot_input(bot_t *b, const game_state *s)
{
    int delay = b->persona->reaction;
    input_t now, out;
    /* a new level, or the same one started over: what it knew of the last one is of no use
       (where the other one got to, where it got stuck, what it gave up on) */
    if (s->tick < b->seen_tick || s->level_id != b->seen_level) bot_clear(b);
    b->seen_tick = s->tick;
    b->seen_level = s->level_id;
    if (b->hands_wait > 0) b->hands_wait--;
    now = s->ride_boat ? boat_decide(b, s) : s->ride_cart ? cart_decide(b, s) : s->ride ? ride_decide(b, s) : decide(b, s);
    if (b->persona->human) {
        /* its reaction time varies: a new one whenever nothing it decided is still on its way
           (so no press is lost or made twice), slower late in the night */
        const bot_persona *ps = b->persona;
        int i, waiting = 0;
        /* (on a ride every key is a reaction, the lane presses too) */
        input_t react = (input_t)(IN_JUMP | IN_ATTACK | IN_DOWN | (s->ride ? IN_LEFT | IN_RIGHT : 0));
        for (i = 0; i < BOT_MAX_DELAY; i++)
            if (b->queue[i] & react) waiting = 1;
        if (!b->delay || (!waiting && rng_chance(&b->rng, 1, 8))) {
            int32_t hi = ps->reaction_hi + (ps->reaction_hi - ps->reaction) * game_region_night_percent(s) / 200;
            b->delay = rng_range(&b->rng, ps->reaction, hi + 1);
        }
        delay = b->delay;
    }
    if (delay < 1) delay = 1;
    if (delay > BOT_MAX_DELAY) delay = BOT_MAX_DELAY;
    /* what it decided `delay` steps ago; holding a direction is not delayed, reacting is */
    out = b->queue[(b->head + BOT_MAX_DELAY - delay) % BOT_MAX_DELAY];
    b->queue[b->head] = now;
    b->head = (b->head + 1) % BOT_MAX_DELAY;
    if (s->ride) return out; /* on a raft every key is a reaction */
    out = (input_t)((out & (IN_JUMP | IN_ATTACK | IN_DOWN)) | (now & (IN_LEFT | IN_RIGHT)));
    /* It does not glide: a giant dandelion seed it walks into it lets go of at once (attack),
       so its hands are free for the creatures. */
    if (s->players[b->idx].seed > 0 && !(s->scroll && !s->chase.on)) out = (input_t)((out & ~IN_ATTACK) | (s->tick & 1 ? IN_ATTACK : 0));
    return out;
}
