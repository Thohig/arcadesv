/*
 * The meeting with Näcken (Tjärnen 3-3): one picture of the tarn. Näcken sits on his stone and
 * plays; the pads sink on the beat while he does, and his notes float at the players. Majken's
 * cones shoot the notes down. He slows and lowers the bow before the fiddle falls silent; then
 * the pads come up and stay, and steel in the water by him binds him: Lasse's key, swung close.
 * The pad by the islet drifts out to him in the silence with the one who steps on it, and the
 * key swung from it binds him twice; it goes back and under when he plays again. After three hits he gives back a stolen bell and
 * plays for a dance. Losing all horses starts the meeting over, as in a level.
 * From the first hit he plays faster: the pad in his water sinks and rises twice the beat
 * (lily_tempo), and a
 * frog choir comes up on the bank behind the start and croaks his time: while it sings, the
 * silence does not come, and he plays a round more before the choir tires and dives by itself.
 * One player turns and scares the frogs under (a cone, steel or running into one, and all of
 * them dive) to have the silence a round sooner; the other waits on the islet with the key.
 * Three players (docs/planer/PLAN_TRE.md): his notes come a step faster and quicker, as after
 * one more hit, so the third has the notes to shoot down.
 */
#include "game.h"

static const int32_t PLAY[NACK_HITS] = NACK_PLAY_TICKS;
static const int32_t SILENT[NACK_HITS] = NACK_SILENT_TICKS;
static const int32_t NOTE_EVERY[NACK_HITS] = NACK_NOTE_TICKS;
static const fx NOTE_SPEED[NACK_HITS] = NACK_NOTE_SPEED;
static const int32_t FROG_X[NACK_FROGS] = NACK_FROG_X;

#define BEAT (MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BEAT)
#define BAR (MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR)

void encounter_init(game_state *s)
{
    int i;
    s->encounter = 1;
    s->nack.phase = NACK_PLAY;
    s->nack.note_t = NACK_FIRST_NOTE;
    s->nack.pad = -1;
    for (i = 0; i < NACK_FROGS; i++) s->nack.choir[i] = -1;
    /* the pad in the water before his stone */
    for (i = 0; i < s->lily_count; i++)
        if (s->water_count >= 2 && s->lilies[i].x >= s->waters[1].x0) s->nack.pad = i;
    if (s->nack.pad >= 0) { /* it lies close against the islet: one steps on without a jump */
        s->lilies[s->nack.pad].x = s->waters[1].x0;
        s->nack.pad_home = s->lilies[s->nack.pad].x;
    }
    /* Mosslurven has slipped past already */
    s->moss.escaped = 1;
    s->moss.b.x = FX(30000 / 2);
}

int nack_playing(const game_state *s)
{
    return s->encounter && (s->nack.phase == NACK_PLAY || s->nack.phase == NACK_BOW || s->nack.phase == NACK_GIVEN);
}

int nack_pads_sink(const game_state *s)
{
    return s->encounter && (s->nack.phase == NACK_PLAY || s->nack.phase == NACK_BOW);
}

int nack_on_pad(const game_state *s, int idx)
{
    const body_t *b = &s->players[idx].b;
    const lily_t *l;
    if (s->nack.pad < 0) return 0;
    l = &s->lilies[s->nack.pad];
    return b->ground && b->x > FX(l->x - PLATFORM_EDGE) && b->x < FX(l->x + l->w + PLATFORM_EDGE) &&
           b->y > FX(s->ground_y);
}

static void phase(game_state *s, int p)
{
    s->nack.phase = p;
    s->nack.t = 0;
}

int nack_choir_sings(const game_state *s)
{
    int i;
    for (i = 0; i < NACK_FROGS; i++)
        if (creature_there(s, s->nack.choir[i]) && s->creatures[s->nack.choir[i]].stun <= 0) return 1;
    return 0;
}

/* The frog choir: up on the bank from the first hit; one of them knocked down or scared, and
   they all dive and stay under a while. */
static void choir_step(game_state *s, int tired)
{
    nack_t *n = &s->nack;
    int i, out = tired, here = 0;
    if (n->hits < 1 || n->phase == NACK_GIVEN) return;
    for (i = 0; i < NACK_FROGS; i++) {
        int c = n->choir[i];
        if (creature_there(s, c)) {
            here++;
            if (s->creatures[c].stun > 0) out = 1;
        } else if (c >= 0) {
            out = 1;
        }
    }
    if (out) {
        for (i = 0; i < NACK_FROGS; i++) {
            if (creature_there(s, n->choir[i])) creature_scare(s, &s->creatures[n->choir[i]]);
            n->choir[i] = -1;
        }
        n->choir_away = NACK_FROG_AWAY;
        n->choir_tires = 0;
        game_emit(s, EV_SPLASH, 0, 0, FX(FROG_X[1]), FX(s->ground_y));
        game_emit(s, EV_TEXT, STR_NACK_FROGS_DIVE, 0, FX(FROG_X[1] + 40), FX(s->ground_y - 120));
        return;
    }
    if (here || (n->choir_away > 0 && --n->choir_away > 0)) return;
    for (i = 0; i < NACK_FROGS; i++) {
        n->choir[i] = creature_add(s, CREATURE_FROG, FX(FROG_X[i]));
        if (n->choir[i] >= 0) s->creatures[n->choir[i]].t = i * 7; /* not all croak at once */
    }
    game_emit(s, EV_TEXT, STR_NACK_CHOIR, 0, FX(FROG_X[1] + 40), FX(s->ground_y - 120));
}

/* a note from his fiddle at one of the players */
static void send_note(game_state *s)
{
    nack_t *n = &s->nack;
    int h = n->hits + (s->player_count > 2) < NACK_HITS ? n->hits + (s->player_count > 2) : NACK_HITS - 1;
    fx x = FX(NACK_X - 30), y = FX(NACK_Y - 60), dx, dy, d;
    int k = rng_range(&s->rng, 0, s->player_count);
    const player_t *p = &s->players[k];
    if (p->resting || p->bubble) p = &s->players[player_other(s, k)];
    if (p->resting || p->bubble) return;
    dx = p->b.x - x;
    dy = (p->b.y - FX(NOTE_AIM_Y)) - y; /* low, at the legs: a jump takes you over it */
    d = fx_hypot(dx, dy);
    if (d < FX_ONE) return;
    new_projectile(s, PROJ_NOTE, NUM_PLAYERS, x, y, (fx)((int64_t)dx * NOTE_SPEED[h] / d), (fx)((int64_t)dy * NOTE_SPEED[h] / d));
}

static void clear_notes(game_state *s)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++)
        if (s->projectiles[i].type == PROJ_NOTE) s->projectiles[i].active = 0;
}

/* Lasse's key on its way out, come down by Näcken: steel in his water. Each throw counts once
   (its `life` marks it). */
static int key_by_nack(game_state *s)
{
    int i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        projectile_t *p = &s->projectiles[i];
        /* without the key (Majken and Stina), a cone or the whistle's wave does it too */
        if (!p->active || p->life || !(p->type == PROJ_KEY || (who_can(s, KIT_KEY) < 0 && (p->type == PROJ_CONE || p->type == PROJ_WAVE)))) continue;
        if (fx_abs(p->x - FX(NACK_X)) < FX(NACK_HIT_DX) && p->y > FX(NACK_Y - 90)) {
            p->life = 1;
            game_emit(s, EV_SPLASH, 0, 0, p->x, FX(s->ground_y + WATER_BELOW));
            return 1;
        }
    }
    return 0;
}

/* In the silence the pad drifts out to him with whoever stands on it (it waits by the islet for
   someone to step on: the key is swung close), and home again after. */
static void drift_pad(game_state *s)
{
    nack_t *n = &s->nack;
    lily_t *l;
    int32_t want, dx, k, carried = 0;
    if (n->pad < 0) return;
    l = &s->lilies[n->pad];
    for (k = 0; k < s->player_count; k++) carried |= nack_on_pad(s, k);
    want = n->phase == NACK_SILENT && (carried || l->x != n->pad_home) ? NACK_X - NACK_PAD_REACH - l->w : n->pad_home;
    dx = want > l->x ? NACK_PAD_DRIFT : want < l->x ? -NACK_PAD_DRIFT : 0;
    if (!dx) return;
    for (k = 0; k < s->player_count; k++)
        if (nack_on_pad(s, k)) s->players[k].b.x += FX(dx);
    l->x += dx;
}

static void hit(game_state *s)
{
    nack_t *n = &s->nack;
    int keyed = who_can(s, KIT_KEY), near = keyed >= 0 && nack_on_pad(s, keyed), first = n->hits == 0;
    n->hits += near ? 2 : 1;
    clear_notes(s);
    game_emit(s, EV_SOUND, SFX_SCARE, 0, FX(NACK_X), FX(NACK_Y));
    game_emit(s, EV_SHAKE, 6, 0, 0, 0);
    /* he dives: a big splash by the stone */
    game_emit(s, EV_SPLASH, 1, 0, FX(NACK_X - 40), FX(s->ground_y + WATER_BELOW));
    if (n->hits >= NACK_HITS) {
        int i;
        n->hits = NACK_HITS;
        phase(s, NACK_GIVEN);
        game_emit(s, EV_TEXT, STR_NACK_GIVES, 0, FX(NACK_X - 160), FX(NACK_Y - 140));
        /* the bell he had: it lands on the islet in front of him */
        drop_sound_item(s, FX(NACK_X - 140), FX(NACK_Y - 80));
        for (i = 0; i < MAX_SOUND_ITEMS; i++)
            if (s->sound_items[i].active && s->sound_items[i].t == 0) {
                s->sound_items[i].kind = SOUND_BELL;
                s->sound_items[i].vx = VEL(-140);
            }
    } else {
        phase(s, NACK_HURT);
        game_emit(s, EV_TEXT, first ? STR_NACK_FASTER : near ? STR_NACK_NEAR : STR_NACK_HIT, 0, FX(NACK_X - 160), FX(NACK_Y - 140));
    }
}

void encounter_step(game_state *s)
{
    nack_t *n = &s->nack;
    int h = n->hits < NACK_HITS ? n->hits : NACK_HITS - 1, k;
    /* the trio: his notes a step faster, as after one more hit (docs/planer/PLAN_TRE.md) */
    int fast = h + (s->player_count > 2) < NACK_HITS ? h + (s->player_count > 2) : NACK_HITS - 1;
    if (s->freeze > 0) {
        /* the pocket watch holds him too, but not the silence */
        s->freeze--;
        if (n->phase == NACK_PLAY || n->phase == NACK_BOW) return;
    }
    n->t++;
    if (n->laugh_cool > 0) n->laugh_cool--;
    drift_pad(s);
    choir_step(s, 0);
    switch (n->phase) {
    case NACK_PLAY:
    case NACK_BOW:
        if (key_by_nack(s) && n->laugh_cool == 0) {
            game_emit(s, EV_TEXT, STR_NACK_LAUGH, 0, FX(NACK_X - 160), FX(NACK_Y - 140));
            n->laugh_cool = TICKS(3000);
        }
        if (n->phase == NACK_PLAY) {
            if (--n->note_t <= 0) {
                send_note(s);
                n->note_t = NOTE_EVERY[fast];
            }
            /* he slows and lowers the bow: the silence is coming */
            if (n->t >= PLAY[h] - NACK_BOW_TICKS) phase(s, NACK_BOW);
        } else if (n->t >= NACK_BOW_TICKS && s->tick % BAR == 0 && nack_choir_sings(s) && !n->choir_tires) {
            phase(s, NACK_PLAY); /* the choir keeps his time: he plays a round more */
            n->note_t = NOTE_EVERY[fast];
            n->choir_tires = 1;
        } else if (n->t >= NACK_BOW_TICKS && s->tick % BAR == 0) {
            /* the silence comes at the start of a bar, so the music stops on the beat; a choir
               that kept his time once is tired now, and dives by itself */
            if (nack_choir_sings(s)) choir_step(s, 1);
            n->choir_tires = 0;
            phase(s, NACK_SILENT);
            game_emit(s, EV_TEXT, STR_NACK_SILENT, 0, FX(NACK_X - 160), FX(NACK_Y - 140));
        }
        break;
    case NACK_SILENT:
        if (key_by_nack(s)) {
            hit(s);
        } else if (n->t >= SILENT[h]) {
            phase(s, NACK_PLAY); /* too late: he plays again */
            n->note_t = NOTE_EVERY[fast];
        }
        break;
    case NACK_HURT:
        if (n->t >= NACK_HURT_TICKS && s->tick % BAR == 0) {
            phase(s, NACK_PLAY);
            n->note_t = NOTE_EVERY[fast];
        }
        break;
    case NACK_GIVEN:
        /* he plays for a dance: everyone on the ground hops on the beat */
        if (s->tick % BEAT == 0)
            for (k = 0; k < s->player_count; k++) {
                body_t *b = &s->players[k].b;
                if (b->ground && !s->players[k].resting) {
                    b->vy = -NACK_DANCE_HOP;
                    b->ground = 0;
                }
            }
        if (n->t >= NACK_GIVE_TICKS && !s->cleared) {
            int i;
            for (i = 0; i < MAX_SOUND_ITEMS; i++)
                if (s->sound_items[i].active) {
                    s->sound_items[i].active = 0;
                    s->sounds_found++;
                }
            s->cleared = 1;
            game_emit(s, EV_CLEAR, 0, 0, 0, 0);
        }
        break;
    default:
        break;
    }
}
