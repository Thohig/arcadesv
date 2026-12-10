/*
 * The meeting with Näcken (Tjärnen 3-3): one picture of the tarn. Näcken sits on his stone and
 * plays; the pads sink on the beat while he does, and his notes float at the players. Majken's
 * cones shoot the notes down. When he lowers the bow the fiddle falls silent for a moment, the
 * pads come up and stay, and steel in the water by him binds him: Lasse's key. After three
 * hits he gives back a stolen bell. Losing all horses starts the meeting over, as in a level.
 */
#include "game.h"

static const int32_t PLAY[NACK_HITS] = NACK_PLAY_TICKS;
static const int32_t SILENT[NACK_HITS] = NACK_SILENT_TICKS;
static const int32_t NOTE_EVERY[NACK_HITS] = NACK_NOTE_TICKS;
static const fx NOTE_SPEED[NACK_HITS] = NACK_NOTE_SPEED;

#define BAR (MUSIC_STEPS_PER_ROW * MUSIC_ROWS_PER_BAR)

void encounter_init(game_state *s)
{
    s->encounter = 1;
    s->nack.phase = NACK_PLAY;
    s->nack.note_t = NACK_FIRST_NOTE;
    /* Mosslurven has slipped past already */
    s->moss.escaped = 1;
    s->moss.b.x = FX(30000 / 2);
}

int nack_playing(const game_state *s) { return s->encounter && s->nack.phase == NACK_PLAY; }

static void phase(game_state *s, int p)
{
    s->nack.phase = p;
    s->nack.t = 0;
}

/* a note from his fiddle at one of the players */
static void send_note(game_state *s)
{
    nack_t *n = &s->nack;
    fx x = FX(NACK_X - 30), y = FX(NACK_Y - 60), dx, dy, d;
    int k = rng_range(&s->rng, 0, NUM_PLAYERS);
    const player_t *p = &s->players[k];
    if (p->resting || p->bubble) p = &s->players[1 - k];
    if (p->resting || p->bubble) return;
    dx = p->b.x - x;
    dy = (p->b.y - FX(40)) - y;
    d = fx_hypot(dx, dy);
    if (d < FX_ONE) return;
    new_projectile(s, PROJ_NOTE, NUM_PLAYERS, x, y, (fx)((int64_t)dx * NOTE_SPEED[n->hits] / d),
                   (fx)((int64_t)dy * NOTE_SPEED[n->hits] / d));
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
        if (!p->active || p->type != PROJ_KEY || p->life) continue;
        if (fx_abs(p->x - FX(NACK_X)) < FX(NACK_HIT_DX) && p->y > FX(NACK_Y - 90)) {
            p->life = 1;
            game_emit(s, EV_SPLASH, 0, 0, p->x, FX(s->ground_y + WATER_BELOW));
            return 1;
        }
    }
    return 0;
}

void encounter_step(game_state *s)
{
    nack_t *n = &s->nack;
    int h = n->hits < NACK_HITS ? n->hits : NACK_HITS - 1;
    if (s->freeze > 0) {
        /* the pocket watch holds him too, but not the silence */
        s->freeze--;
        if (n->phase == NACK_PLAY) return;
    }
    n->t++;
    if (n->laugh_cool > 0) n->laugh_cool--;
    switch (n->phase) {
    case NACK_PLAY:
        if (key_by_nack(s) && n->laugh_cool == 0) {
            game_emit(s, EV_TEXT, STR_NACK_LAUGH, 0, FX(NACK_X - 80), FX(NACK_Y - 130));
            n->laugh_cool = TICKS(3000);
        }
        if (n->t < PLAY[h] - NACK_BOW_TICKS && --n->note_t <= 0) {
            send_note(s);
            n->note_t = NOTE_EVERY[h];
        }
        /* the silence comes at the start of a bar, so the music stops on the beat */
        if (n->t >= PLAY[h] && s->tick % BAR == 0) {
            phase(s, NACK_SILENT);
            game_emit(s, EV_TEXT, STR_NACK_SILENT, 0, FX(NACK_X - 120), FX(NACK_Y - 130));
        }
        break;
    case NACK_SILENT:
        if (key_by_nack(s)) {
            n->hits++;
            clear_notes(s);
            game_emit(s, EV_SOUND, SFX_SCARE, 0, FX(NACK_X), FX(NACK_Y));
            game_emit(s, EV_SHAKE, 6, 0, 0, 0);
            if (n->hits >= NACK_HITS) {
                int i;
                phase(s, NACK_GIVEN);
                game_emit(s, EV_TEXT, STR_NACK_GIVES, 0, FX(NACK_X - 140), FX(NACK_Y - 130));
                /* the bell he had: it lands on the islet in front of him */
                drop_sound_item(s, FX(NACK_X - 120), FX(NACK_Y - 80));
                for (i = 0; i < MAX_SOUND_ITEMS; i++)
                    if (s->sound_items[i].active && s->sound_items[i].t == 0) {
                        s->sound_items[i].kind = SOUND_BELL;
                        s->sound_items[i].vx = VEL(-140);
                    }
            } else {
                phase(s, NACK_HURT);
                game_emit(s, EV_TEXT, STR_NACK_HIT, 0, FX(NACK_X - 120), FX(NACK_Y - 130));
            }
        } else if (n->t >= SILENT[h]) {
            phase(s, NACK_PLAY); /* too late: he plays again */
            n->note_t = NOTE_EVERY[h];
        }
        break;
    case NACK_HURT:
        if (n->t >= NACK_HURT_TICKS && s->tick % BAR == 0) {
            phase(s, NACK_PLAY);
            n->note_t = NOTE_EVERY[n->hits];
        }
        break;
    case NACK_GIVEN:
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
