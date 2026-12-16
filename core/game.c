/* Level setup, the fixed step, the night, the camera and the event queue. */
#include <string.h>
#include "game.h"

/* The state must be whole 32-bit words for game_hash and memcpy to work across machines. */
typedef char game_state_is_32bit_words[(sizeof(game_state) % sizeof(uint32_t) == 0) ? 1 : -1];

void game_emit(game_state *s, int32_t type, int32_t id, int32_t arg, fx x, fx y)
{
    game_event *e;
    if (s->event_count >= MAX_EVENTS) return;
    e = &s->events[s->event_count++];
    e->type = type;
    e->id = id;
    e->arg = arg;
    e->x = x;
    e->y = y;
}

void game_init(game_state *s, const level_t *lv, uint32_t seed) { game_init_carry(s, lv, seed, 0); }

/*
 * "The other one". With two there is only one other; with three (PAIR_ALL) each place asks the
 * question it means. A place at player_count or beyond is not in the level, and is never an answer.
 */
int player_nearest(const game_state *s, int k)
{
    int j, best = -1;
    fx d = 0;
    for (j = 0; j < s->player_count; j++) {
        fx dj;
        if (j == k) continue;
        dj = fx_abs(s->players[j].b.x - s->players[k].b.x);
        if (best < 0 || dj < d) { best = j; d = dj; }
    }
    return best < 0 ? k : best;
}

int player_other(const game_state *s, int k)
{
    if (s->player_count <= 2) return k == 0 ? 1 : 0;
    return player_nearest(s, k);
}

int players_all_resting(const game_state *s)
{
    int k;
    for (k = 0; k < s->player_count; k++)
        if (!s->players[k].resting) return 0;
    return 1;
}

int player_front(const game_state *s)
{
    int k, front = 0;
    for (k = 1; k < s->player_count; k++)
        if (s->players[k].b.x > s->players[front].b.x) front = k;
    return front;
}

int player_carrier(const game_state *s, int k)
{
    int c;
    if (s->player_count <= 2) return player_other(s, k);
    c = who_can(s, CAN_CARRY);
    return c >= 0 && c != k ? c : player_other(s, k);
}

int player_rider(const game_state *s, int k)
{
    int j;
    if (s->player_count <= 2) {
        j = player_other(s, k);
        return s->players[j].riding ? j : -1;
    }
    for (j = 0; j < s->player_count; j++)
        if (j != k && s->players[j].riding && player_carrier(s, j) == k) return j;
    return -1;
}

int player_ahead(const game_state *s, int k)
{
    int j, best = -1, best_ahead = 0;
    fx best_d = 0;
    if (s->player_count <= 2) return player_other(s, k);
    for (j = 0; j < s->player_count; j++) {
        const player_t *q = &s->players[j];
        fx d;
        int ahead;
        if (j == k || q->resting || q->bubble || q->burrow) continue;
        ahead = q->b.x >= s->players[k].b.x;
        d = fx_abs(q->b.x - s->players[k].b.x);
        if (best < 0 || (ahead && !best_ahead) || (ahead == best_ahead && d < best_d)) {
            best = j;
            best_ahead = ahead;
            best_d = d;
        }
    }
    return best;
}

int player_helper(const game_state *s, int k)
{
    int j, best = -1;
    fx best_d = 0;
    if (s->player_count <= 2) return player_other(s, k);
    for (j = 0; j < s->player_count; j++) {
        fx d;
        if (j == k || s->players[j].resting) continue;
        d = fx_abs(s->players[j].b.x - s->players[k].b.x);
        if (best < 0 || d < best_d) {
            best = j;
            best_d = d;
        }
    }
    return best >= 0 ? best : player_other(s, k);
}

fx players_mid_x(const game_state *s)
{
    int k, n = 0;
    fx lo = 0, hi = 0;
    if (s->player_count <= 2) return (s->players[0].b.x + s->players[1].b.x) / 2;
    for (k = 0; k < s->player_count; k++) {
        const player_t *p = &s->players[k];
        if (p->bubble || p->resting) continue;
        if (!n || p->b.x < lo) lo = p->b.x;
        if (!n || p->b.x > hi) hi = p->b.x;
        n++;
    }
    if (!n) return s->players[player_back(s)].b.x / 2 + s->players[player_front(s)].b.x / 2;
    return lo / 2 + hi / 2;
}

int player_back(const game_state *s)
{
    int k, back = 0;
    for (k = 1; k < s->player_count; k++)
        if (s->players[k].b.x < s->players[back].b.x) back = k;
    return back;
}

/* The easy setting: a player who has lost a horse gets it back after EASY_REGEN unhurt. */
static void easy_step(game_state *s)
{
    int k;
    if (!s->easy || s->bonus.on || s->dream) return;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (p->resting || p->hurt > 0 || p->horses >= MAX_HORSES || p->horses <= 0) { p->regen = 0; continue; }
        if (++p->regen >= EASY_REGEN) {
            p->regen = 0;
            p->horses++;
            game_emit(s, EV_SOUND, SFX_BERRY, k, p->b.x, p->b.y);
        }
    }
}

void game_init_carry(game_state *s, const level_t *lv, uint32_t seed, const carry_t *carry)
{
    int i, n;
    memset(s, 0, sizeof *s);
    rng_seed(&s->rng, seed);
    s->level_length = lv->length;
    s->ground_y = lv->ground_y;
    s->player_count = pair_players(carry ? carry->pair : PAIR_LASSE_MAJKEN);
    s->catch_x = lv->catch_x > 0 ? lv->catch_x : lv->length - CATCH_BEFORE_END;
    s->night_region = lv->region >= 1 && lv->region <= NIGHT_REGIONS ? lv->region : 1;
    s->night_full = region_night_full(s->night_region);
    if (carry) {
        s->night = carry->night;
        s->sounds_found = carry->sounds;
        s->split = carry->split;
        s->spare = carry->spare;
        s->easy = carry->easy;
    }
    s->platform_count = lv->platform_count > MAX_PLATFORMS ? MAX_PLATFORMS : lv->platform_count;
    for (i = 0; i < s->platform_count; i++) s->platforms[i] = lv->platforms[i];
    /* a shelf is walked on like a platform, and is a roof for whoever is under it */
    s->shelf_count = lv->shelf_count > MAX_SHELVES ? MAX_SHELVES : lv->shelf_count;
    for (i = 0; i < s->shelf_count; i++) {
        s->shelves[i] = lv->shelves[i];
        if (s->platform_count < MAX_PLATFORMS) {
            platform_t *p = &s->platforms[s->platform_count++];
            p->x = lv->shelves[i].x;
            p->y = lv->shelves[i].y;
            p->w = lv->shelves[i].w;
        }
    }
    s->water_count = lv->water_count > MAX_WATERS ? MAX_WATERS : lv->water_count;
    for (i = 0; i < s->water_count; i++) s->waters[i] = lv->waters[i];
    s->lily_count = lv->lily_count > MAX_LILIES ? MAX_LILIES : lv->lily_count;
    for (i = 0; i < s->lily_count; i++) {
        s->lilies[i] = lv->lilies[i];
        s->lilies[i].depth = lily_depth(0, s->lilies[i].beat);
    }
    hinder_init(s, lv); /* the boxes and seesaws become platforms after the shelves (core/hinder.c) */

    for (i = 0; i < s->player_count; i++) {
        player_t *p = &s->players[i];
        /* the third of the trio starts a little behind the second (the levels have places for two) */
        int32_t x = i < 2 ? lv->spawn_x[i] : lv->spawn_x[1] - TRIO_SPAWN_BEHIND;
        body_init(&p->b, pair_figure(carry ? carry->pair : PAIR_LASSE_MAJKEN, i), FX(x), FX(lv->ground_y));
        p->horses = MAX_HORSES;
    }
    body_init(&s->moss.b, CHAR_MOSS, FX(lv->spawn_x[2]), FX(lv->ground_y));
    s->moss.b.wade = MOSS_WADE_DEPTH;
    horse_init(s, lv->horse_x);

    n = lv->creature_count > MAX_CREATURES ? MAX_CREATURES : lv->creature_count;
    for (i = 0; i < n; i++) {
        const level_creature *c = &lv->creatures[i];
        creature_t *e = &s->creatures[i];
        e->active = 1;
        e->type = c->type;
        e->x = e->home_x = FX(c->x);
        e->y = e->base_y = FX(c->y);
        e->platform = (c->platform >= 0 && c->platform < s->platform_count) ? c->platform : -1;
        e->dir = -1;
        e->t = rng_range(&s->rng, 0, 6 * STEPS_PER_SECOND);
    }

    tomte_init(s, lv);
    s->post_count = lv->check_count > MAX_CHECKPOINTS ? MAX_CHECKPOINTS : lv->check_count;
    for (i = 0; i < s->post_count; i++) s->post_x[i] = lv->check_x[i];
    rade_init(s, lv);
    ring_init(s, lv);
    seeds_init(s, lv);
    stones_init(s, lv);
    lantern_init(s, lv);
    if (lv->kind == LEVEL_ENCOUNTER) encounter_init(s);
    if (lv->kind == LEVEL_TROLL) troll_init(s);
    if (lv->kind == LEVEL_CHASE) chase_init(s);
    if (lv->kind == LEVEL_KULLE) kulle_init(s);
    /* a picture that moves by itself: the dawn chase (6-2), and the glide over the treetops (2-2) */
    s->scroll = (lv->kind == LEVEL_CHASE || lv->kind == LEVEL_PLATFORM) && lv->scroll > 0 ? VEL(lv->scroll) : 0;
    if (lv->kind == LEVEL_RIDE) {
        ride_init(s, lv);
        return; /* no creatures or pickups on the stream */
    }
    if (lv->kind == LEVEL_BONUS) {
        bonus_init(s, lv); /* the strawberries come in rounds */
        return;
    }

    n = lv->pickup_count > MAX_PICKUPS ? MAX_PICKUPS : lv->pickup_count;
    for (i = 0; i < n; i++) {
        pickup_t *p = &s->pickups[i];
        p->active = 1;
        p->kind = lv->pickups[i].kind;
        p->flower = lv->pickups[i].flower;
        p->x = FX(lv->pickups[i].x);
        p->y = FX(lv->pickups[i].y);
    }
}

static void camera_step(game_state *s)
{
    fx mid = players_mid_x(s) + FX(CAMERA_LEAD); /* with three: those not in a bubble */
    fx most = FX(s->level_length - CAMERA_RIGHT_MARGIN);
    fx target = fx_clamp(mid - FX(VIEW_W / 2), 0, most);
    fx before = s->camera_x;
    s->camera_x += fx_mul(target - s->camera_x, CAMERA_FOLLOW);
    /* the dawn chase: once he runs, the picture moves on by itself (faster if they are ahead);
       the glide, a little after the start */
    if (s->scroll && !s->moss.ending && (s->chase.on ? s->chase.running : s->tick >= GLIDE_SCROLL_WAIT) && s->camera_x < before + s->scroll)
        s->camera_x = fx_min(before + s->scroll, most);
}

/*
 * The left edge of the narrowest picture (VIEW_SEEN_W wide). It is centred in the camera's
 * view, except near the start of the level, where it stays at the level's left edge like the
 * camera does.
 */
fx game_seen_left_of(fx camera_x)
{
    const fx inset = FX((VIEW_W - VIEW_SEEN_W) / 2);
    return camera_x + (camera_x < inset ? camera_x : inset);
}
fx game_seen_left(const game_state *s) { return game_seen_left_of(s->camera_x); }

/*
 * Network play: each machine follows its own figure, drawn a little towards the other one (the
 * soft rubber band between them is in actors.c). The shell eases its picture there by
 * CAMERA_FOLLOW a step; it is only a picture, so the machines need not agree on it. Meetings
 * and rides keep the one shared picture.
 */
fx game_view_target(const game_state *s, int me)
{
    fx own, pull, target;
    if (!s->split || s->encounter || s->rade.meet || s->ring.meet || s->ride || me < 0 || me >= NUM_PLAYERS) return s->camera_x;
    own = s->players[me].b.x;
    if (me >= s->player_count) return s->camera_x;
    pull = fx_clamp((s->players[player_other(s, me)].b.x - own) / 5, -FX(SPLIT_VIEW_PULL), FX(SPLIT_VIEW_PULL));
    target = own + pull + FX(CAMERA_LEAD) - FX(VIEW_W / 2);
    return fx_clamp(target, 0, FX(s->level_length - CAMERA_RIGHT_MARGIN));
}

static int carrying(const game_state *s, int k)
{
    int i;
    for (i = 0; i < s->stone_count; i++)
        if (s->stones[i].holder == k) return 1;
    return s->lantern_holder == k;
}

/* Stood still on the ground with no keys held: after a while one sits down (player_sits) */
static void idle_step(game_state *s, const input_t *in)
{
    int k;
    for (k = 0; k < s->player_count; k++) {
        player_t *p = &s->players[k];
        if (in[k] || !p->b.ground || p->b.vx || p->resting || p->bubble || p->riding || p->horse || p->crawl ||
            p->stuck > 0 || p->hurt > 0 || p->seed > 0 || p->wading)
            p->idle = 0;
        else if (carrying(s, k))
            p->idle = 0;
        else if (p->idle < SIT_AFTER * 4)
            p->idle++;
    }
}

int player_sits(const game_state *s, int k)
{
    const player_t *p = &s->players[k];
    int i;
    if (p->idle >= SIT_AFTER) return 1;
    if (p->idle < SIT_BY_POST) return 0;
    for (i = 0; i < s->post_count; i++) /* a post the lead has passed is lit */
        if (fx_abs(p->b.x - FX(s->post_x[i])) < FX(SIT_POST_NEAR) &&
            s->players[player_front(s)].b.x >= FX(s->post_x[i]))
            return 1;
    return 0;
}

void game_step(game_state *s, const input_t *in)
{
    s->event_count = 0;
    s->tick++;

    if (s->ride) {
        ride_step(s, in);
    } else {
        fx old_x[NUM_PLAYERS];
        int k;
        for (k = 0; k < s->player_count; k++) old_x[k] = s->players[k].b.x;
        mara_watch(s, in);
        bonus_step(s);
        lilies_step(s);
        movers_step(s); /* the moving logs carry who stands on them */
        players_step(s, in);
        hinder_step(s);
        idle_step(s, in);
        holes_step(s);
        owls_watch(s);
        bushes_step(s);
        fog_step(s);
        quags_step(s);
        traps_step(s);
        wrong_paths_step(s, old_x);
        seeds_step(s);
        stones_step(s);
        lantern_step(s);
        if (s->encounter) {
            encounter_step(s);
        } else if (s->freeze <= 0) {
            horse_step(s);
            if (s->chase.on) chase_step(s);
            else if (s->kulle.on) kulle_step(s);
            else if (s->dream) dream_step(s);
            else if (!s->rade.meet && !s->ring.meet && !s->bonus.on && !s->troll.on) moss_step(s);
            rade_step(s);
            ring_step(s);
            troll_step(s);
        } else {
            s->freeze--;
            s->moss.b.vx = 0;
            /* the watch's hands race: the night goes on faster while things stand still */
            s->night += NIGHT_OF(s, WATCH_NIGHT_COST) / WATCH_FREEZE_TICKS;
            if (s->night > s->night_full) s->night = s->night_full;
            if (!s->chase.on && !s->kulle.on && !s->dream && !s->rade.meet && !s->ring.meet && !s->bonus.on && !s->troll.on)
                moss_watch_grab(s);
        }
        tomte_step(s);
    }
    helper_step(s);
    secret_step(s);
    mood_step(s);
    easy_step(s);

    /* in a bonus level, in a dream and once he has sat down on the top (the sun is up) the night stands still */
    if (!s->dawn && !s->bonus.on && !s->dream && !(s->kulle.on && s->kulle.phase >= KULLE_SIT)) {
        if (s->night < s->night_full) s->night++;
        /* Trädgården: a fifth of its night gone, Tomten points at the watch (once a chase: the
           night of a region goes on from level to level) */
        if (s->night_region == 1 && s->night == s->night_full / 5)
            game_emit(s, EV_TEXT, STR_TIP_NIGHT, 0, s->camera_x + FX(VIEW_W / 2), FX(130));
        if (s->night >= s->night_full) {
            s->dawn = 1;
            game_emit(s, EV_TEXT, STR_DAWN_CAME, 0, s->camera_x + FX(VIEW_W / 2), FX(160));
            game_emit(s, EV_DAWN, 0, 0, 0, 0);
        }
    }
    if (s->moss.scare_cool > 0) s->moss.scare_cool--;
    if (s->moss.scare > 0) s->moss.scare--;

    if (s->ride) return;
    creatures_step(s);
    projectiles_step(s);
    pickups_step(s);
    sound_items_step(s);
    if (!s->encounter && !s->rade.meet && !s->ring.meet && !s->bonus.on && !s->kulle.on) camera_step(s); /* a meeting is one picture */
    if (s->scroll) chase_dawn(s);
}

uint32_t game_hash(const game_state *s)
{
    /*
     * FNV-1a over the state, one 32-bit word at a time, fed low byte first. Every field is
     * 32 bits wide, so the hash is the same on little-endian (x86, ARM, WebAssembly) and
     * big-endian (PowerPC) machines. Cross-play compares these hashes.
     */
    const uint32_t *w = (const uint32_t *)(const void *)s;
    size_t i, n = sizeof *s / sizeof(uint32_t);
    uint32_t h = 2166136261u;
    for (i = 0; i < n; i++) {
        uint32_t v = w[i];
        int k;
        for (k = 0; k < 4; k++) {
            h ^= (v >> (8 * k)) & 0xFFu;
            h *= 16777619u;
        }
    }
    return h;
}

uint32_t game_selftest(const level_t *level, uint32_t seed, int32_t steps)
{
    /* Plays the level with pseudo-random input. Used to check that two builds of the core
       (for example native and WebAssembly, or PowerPC) compute exactly the same game. */
    static game_state st;
    rng_t r;
    input_t in[NUM_PLAYERS] = { 0 };
    int32_t i;
    int k;
    carry_t c;
    memset(&c, 0, sizeof c);
    c.pair = (int32_t)((seed >> 1) % PAIR_COUNT); /* the seeds play each pair (docs/FIGURER.md) */
    game_init_carry(&st, level, seed, &c);
    rng_seed(&r, seed ^ 0x9e3779b9u);
    for (i = 0; i < steps; i++) {
        for (k = 0; k < st.player_count; k++)
            if (rng_chance(&r, 1, 12)) {
                input_t v = (input_t)(rng_next(&r) & 31u);
                if ((v & IN_LEFT) && (v & IN_RIGHT) && rng_chance(&r, 3, 4)) v = (input_t)(v & ~IN_LEFT);
                in[k] = v;
            }
        game_step(&st, in);
    }
    return game_hash(&st);
}

int32_t region_night_full(int region)
{
    static const int16_t seconds[NIGHT_REGIONS] = REGION_NIGHT_S;
    if (region < 1 || region > NIGHT_REGIONS) region = 1;
    return seconds[region - 1] * STEPS_PER_SECOND;
}

int game_region_night_percent(const game_state *s)
{
    int32_t n;
    if (s->night_full <= 0) return 0; /* no level yet */
    n = s->night < s->night_full ? s->night : s->night_full;
    return (int)((int64_t)n * 100 / s->night_full);
}

/* The clock face: region r runs from (r - 1) / 6 to r / 6 of the night. */
int game_night_permille(const game_state *s)
{
    int32_t n;
    if (s->night_full <= 0) return 0; /* no level yet */
    n = s->night < s->night_full ? s->night : s->night_full;
    return (int)(((int64_t)(s->night_region - 1) * s->night_full + n) * 1000 / ((int64_t)NIGHT_REGIONS * s->night_full));
}

int game_night_percent(const game_state *s) { return game_night_permille(s) / 10; }

string_id game_night_label(const game_state *s)
{
    int n = game_night_percent(s);
    if (game_region_night_percent(s) >= 75) return STR_NIGHT_HURRY; /* this region's time is nearly out */
    if (n < 25) return STR_NIGHT_DUSK;
    if (n < 50) return STR_NIGHT_MIDNIGHT;
    if (n < 75) return STR_NIGHT_LATE;
    return STR_NIGHT_DAWN;
}

/* "Han är alldeles nära …" / "Klockorna hörs", from how close the leading player is. */
string_id game_hud_message_help(const game_state *s, int help)
{
    string_id tip = help ? helper_tip(s) : STR_NONE;
    return tip != STR_NONE ? tip : game_hud_message(s);
}

string_id game_hud_message(const game_state *s)
{
    fx lead = s->players[player_front(s)].b.x;
    fx near;
    string_id tip = tomte_tip(s);
    if (tip != STR_NONE) return tip;
    if (s->ride || s->bonus.on) return STR_NONE; /* a bonus level shows its hourglass, not the region's tips */
    if (s->chase.on) return s->chase.hits == 0 && !s->moss.ending && s->chase.running ? (s->scroll ? STR_DAWN_CHASE_TIP : STR_CHASE_TIP) : STR_NONE;
    if (s->encounter) return s->nack.hits == 0 && s->nack.phase != NACK_HURT ? STR_NACK_TIP : STR_NONE;
    if (s->rade.meet) return s->rade.hits == 0 && s->rade.phase != RADE_HURT ? STR_RADE_MEET_TIP : STR_NONE;
    if (s->kulle.on) {
        if (s->kulle.phase == KULLE_SAD) return STR_FINALE_TIP;
        return s->kulle.hits == 0 && s->kulle.phase <= KULLE_PEEK ? STR_KULLE_TIP : STR_NONE;
    }
    if (s->troll.on) return s->troll.hits == 0 && s->troll.phase != TROLL_EARS ? STR_TROLL_TIP : STR_NONE;
    if (s->ring.meet) return s->ring.hits == 0 && (s->ring.phase == RING_STOP || s->ring.phase == RING_WRONG) ? STR_RING_TIP : STR_NONE;
    if (s->rade.count && s->rade.victim >= 0) return STR_RADE_TIP; /* (a state not set up has victim 0) */
    {
        int k;
        for (k = 0; k < s->player_count; k++)
            if (s->players[k].seed > 0) return STR_SEED_TIP;
    }
    if (s->lantern_holder >= 0) return STR_LANTERN_TIP;
    {
        /* a heap Lasse cannot get through, just ahead; then a sound place not played */
        int i;
        for (i = 0; i < s->gate_count; i++) {
            const gate_t *gt = &s->gates[i];
            if ((gt->crack || gt->fence) && gate_closed(s, i) && FX(gt->x) - lead < FX(360) && FX(gt->x) - lead > FX(-200))
                return gt->fence ? STR_FENCE_TIP : STR_CRACK_TIP;
        }
        for (i = 0; i < s->plate_count; i++) {
            const plate_t *pl = &s->plates[i];
            if (pl->chime && !pl->rung && FX(pl->x0) - lead < FX(360) && FX(pl->x1) - lead > FX(-200)) return STR_CHIME_TIP;
        }
    }
    if (s->shelf_count && lead > FX(s->shelves[0].x - 300) && lead < FX(s->shelves[0].x + s->shelves[0].w))
        return STR_SPLIT_TIP; /* the split ways, until they are together again past the shelf */
    {
        /* a latched plate up on a ledge whose gate is still down, just ahead */
        int i;
        for (i = 0; i < s->plate_count; i++) {
            const plate_t *pl = &s->plates[i];
            if (pl->latch && !pl->chime && pl->y < s->ground_y && gate_closed(s, pl->gate) && FX(pl->x0) - lead < FX(420) && FX(pl->x1) - lead > FX(-200))
                return STR_TOWER_TIP;
        }
    }
    if (s->stone_count && !s->stone_lifted) {
        int i;
        for (i = 0; i < s->stone_count; i++)
            if (fx_abs(s->stones[i].x - lead) < FX(260)) return STR_STONE_TIP;
    }
    near = FX_ONE - fx_div(s->moss.b.x - lead, FX(MOSS_FAR));
    if (near > FX_FRAC(6, 10)) return STR_HUD_VERY_NEAR;
    if (near > FX_FRAC(2, 10)) return STR_HUD_BELLS;
    return STR_NONE;
}
