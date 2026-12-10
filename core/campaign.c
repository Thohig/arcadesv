/* The game around the levels. See campaign.h. */
#include <string.h>
#include "campaign.h"

#define PAGE_MIN_TICKS TICKS(600) /* a page stays at least this long, so it is not skipped by mistake */
#define DAWN_TICKS TICKS(3000)
#define PROGRESS_VERSION 2 /* 0: before Trädgården, 1: before Skogen (see progress_unpack) */

static const string_id PAGE_TEXT[PAGE_COUNT][2] = {
    { STR_STORY_INTRO_TITLE, STR_STORY_INTRO },
    { STR_STORY_TJARNEN_TITLE, STR_STORY_TJARNEN },
    { STR_STORY_DAWN_TITLE, STR_STORY_DAWN },
    { STR_STORY_END_TITLE, STR_STORY_END },
    { STR_STORY_BACKEN_TITLE, STR_STORY_BACKEN },
    { STR_STORY_NACKEN_TITLE, STR_STORY_NACKEN },
    { STR_STORY_TRADGARDEN_TITLE, STR_STORY_TRADGARDEN },
    { STR_STORY_JAKT_TITLE, STR_STORY_JAKT },
    { STR_STORY_SKOGEN_TITLE, STR_STORY_SKOGEN },
    { STR_STORY_RADET_TITLE, STR_STORY_RADET },
    { STR_STORY_MYREN_TITLE, STR_STORY_MYREN },
    { STR_STORY_RING_TITLE, STR_STORY_RING },
    { STR_STORY_BERGET_TITLE, STR_STORY_BERGET },
};

string_id campaign_page_title(int page) { return page >= 0 && page < PAGE_COUNT ? PAGE_TEXT[page][0] : STR_NONE; }
string_id campaign_page_text(int page) { return page >= 0 && page < PAGE_COUNT ? PAGE_TEXT[page][1] : STR_NONE; }

void campaign_level_name(int level, char out[8])
{
    int k, n = 1, r = level >= 0 && level < LEVEL_COUNT ? (int)LEVELS[level].region : 0;
    for (k = 0; k < level && k < LEVEL_COUNT; k++)
        if (LEVELS[k].region == r) n++;
    out[0] = (char)('0' + r % 10);
    out[1] = '-';
    if (n >= 10) {
        out[2] = (char)('0' + n / 10 % 10);
        out[3] = (char)('0' + n % 10);
        out[4] = 0;
    } else {
        out[2] = (char)('0' + n);
        out[3] = 0;
    }
}

int32_t campaign_instruments(int32_t level)
{
    int32_t i, mask = 0;
    for (i = 0; i < level && i < LEVEL_COUNT; i++) mask |= LEVELS[i].gives;
    return mask;
}

static void show_page(campaign_t *c, int page)
{
    c->mode = CAMP_PAGE;
    c->page = page;
    c->t = 0;
}

/* The page before level `progress.level` is a checkpoint: what is saved. */
static void checkpoint(campaign_t *c)
{
    progress_t *p = &c->progress;
    if (p->level == 0 || LEVELS[p->level].region != LEVELS[p->level - 1].region) {
        p->night = 0; /* a region starts at its hour of the night */
        p->region_level = p->level;
        p->region_night = p->night;
        p->region_sounds = p->sounds;
    }
    c->saves++;
}

static void start_level(campaign_t *c)
{
    const progress_t *p = &c->progress;
    carry_t carry;
    if (c->level_loaded != p->level) {
        if (level_load(&c->level, LEVELS[p->level].data, *LEVELS[p->level].size) != 0) {
            c->mode = CAMP_OVER;
            return;
        }
        c->level_loaded = p->level;
    }
    carry.night = p->night;
    carry.sounds = p->sounds;
    carry.split = c->split;
    /* a different seed for every level and every try, the same on every machine */
    game_init_carry(&c->game, &c->level, c->seed ^ ((uint32_t)p->level * 0x9e3779b9u) ^ ((uint32_t)c->saves << 16),
                    &carry);
    c->check_next = 0;
    c->has_check = 0;
    c->mode = CAMP_PLAY;
    c->t = 0;
}

static void reset(campaign_t *c, uint32_t seed)
{
    int k;
    memset(c, 0, sizeof *c);
    c->seed = seed;
    c->level_loaded = -1;
    /* a key still held from the menu must be let go before it turns a page */
    for (k = 0; k < NUM_PLAYERS; k++) c->prev[k] = IN_JUMP | IN_ATTACK;
}

/* The first page comes from the menu, not from play: no wait before it can be turned. */
static void first_page(campaign_t *c, int page)
{
    show_page(c, page);
    c->t = PAGE_MIN_TICKS;
}

void campaign_new(campaign_t *c, uint32_t seed)
{
    reset(c, seed);
    checkpoint(c);
    first_page(c, PAGE_INTRO);
}

int campaign_continue(campaign_t *c, const progress_t *saved, uint32_t seed)
{
    const progress_t *p = saved;
    if (!p || p->level < 0 || p->level >= LEVEL_COUNT || p->night < 0 || p->sounds < 0 ||
        p->region_level < 0 || p->region_level > p->level || p->region_night < 0 || p->region_night > p->night ||
        p->region_sounds < 0 || p->region_sounds > p->sounds) {
        campaign_new(c, seed);
        return -1;
    }
    reset(c, seed);
    c->progress = *p;
    /* a region starts at its hour of the night (saves from before the night in stages kept the
       whole night's steps) */
    c->progress.region_night = 0;
    if (p->region_level == p->level || p->night >= region_night_full(LEVELS[p->level].region)) c->progress.night = 0;
    first_page(c, LEVELS[p->level].page);
    return 0;
}

static int turned(const campaign_t *c, const input_t in[NUM_PLAYERS])
{
    int k;
    for (k = 0; k < NUM_PLAYERS; k++)
        if ((in[k] & (IN_JUMP | IN_ATTACK)) & ~(c->prev[k] & (IN_JUMP | IN_ATTACK))) return 1;
    return 0;
}

/* The front player passed the next lantern: the level as it is now is kept, to start again
   from. Taken before this step's text is added, so it is not shown again then. */
static void light_lanterns(campaign_t *c)
{
    game_state *g = &c->game;
    fx front = 0;
    int k, lit = 0;
    if (g->cleared || g->lost || g->dawn) return;
    for (k = 0; k < NUM_PLAYERS; k++)
        if (!g->players[k].resting && !g->players[k].bubble && g->players[k].b.x > front) front = g->players[k].b.x;
    while (c->check_next < c->level.check_count && front >= FX(c->level.check_x[c->check_next])) {
        c->check_next++;
        lit = 1;
    }
    if (!lit) return;
    memcpy(&c->check, g, sizeof c->check);
    c->check.event_count = 0;
    c->has_check = 1;
    game_emit(g, EV_TEXT, STR_CHECKPOINT, 0, FX(c->level.check_x[c->check_next - 1]), FX(g->ground_y - 150));
    game_emit(g, EV_SOUND, SFX_PIP, 0, FX(c->level.check_x[c->check_next - 1]), FX(g->ground_y));
}

/* Back at the last lantern after a game over: both with all their horses, blinking a moment,
   and the night as late as it is now. */
static void back_to_lantern(campaign_t *c)
{
    game_state *g = &c->game;
    int32_t night = g->night;
    int k;
    memcpy(g, &c->check, sizeof *g);
    if (night > g->night) g->night = night;
    for (k = 0; k < NUM_PLAYERS; k++) {
        player_t *p = &g->players[k];
        p->horses = MAX_HORSES;
        p->resting = 0;
        p->bubble = 0;
        p->hurt = HURT_TICKS;
    }
    g->lost = 0;
    g->event_count = 0;
    game_emit(g, EV_TEXT, STR_CHECKPOINT_BACK, 0, FX(c->level.check_x[c->check_next - 1]), FX(g->ground_y - 150));
    c->mode = CAMP_PLAY;
    c->t = 0;
}

void campaign_step(campaign_t *c, const input_t in[NUM_PLAYERS])
{
    progress_t *p = &c->progress;
    c->t++;
    c->game.event_count = 0; /* only the steps that play the level have events */
    switch (c->mode) {
    case CAMP_PAGE:
        if (c->t < PAGE_MIN_TICKS || !turned(c, in)) break;
        if (c->page == PAGE_INTRO || c->page == PAGE_DAWN) show_page(c, LEVELS[p->level].page);
        else if (c->page == PAGE_END) c->mode = CAMP_OVER;
        else start_level(c);
        break;
    case CAMP_PLAY:
        game_step(&c->game, in);
        light_lanterns(c);
        if (c->game.cleared) {
            p->night = c->game.night;
            p->sounds = c->game.sounds_found;
            if (p->level + 1 >= LEVEL_COUNT) {
                show_page(c, PAGE_END);
            } else {
                p->level++;
                checkpoint(c);
                show_page(c, LEVELS[p->level].page);
            }
        } else if (c->game.dawn) {
            c->mode = CAMP_DAWN;
            c->t = 0;
        } else if (c->game.lost) {
            c->mode = CAMP_LOST;
            c->t = 0;
        }
        break;
    case CAMP_LOST:
        game_step(&c->game, in);
        if (c->t >= DAWN_TICKS) {
            c->saves++;
            if (c->has_check) {
                back_to_lantern(c); /* a lantern was lit: from there */
            } else {
                /* back to the page before the level, with the night and sounds as they were then */
                show_page(c, LEVELS[p->level].page);
            }
        }
        break;
    case CAMP_DAWN:
        game_step(&c->game, in);
        if (c->t >= DAWN_TICKS) {
            p->level = p->region_level;
            p->night = p->region_night;
            p->sounds = p->region_sounds;
            c->saves++;
            show_page(c, PAGE_DAWN);
        }
        break;
    default:
        break;
    }
    memcpy(c->prev, in, sizeof c->prev);
}

void campaign_restart_level(campaign_t *c)
{
    if (c->mode != CAMP_PLAY) return;
    c->saves++; /* a new seed for the new try */
    start_level(c);
}

void campaign_reread_page(campaign_t *c)
{
    if (c->mode != CAMP_PLAY) return;
    c->saves++; /* a new seed for the new try */
    show_page(c, LEVELS[c->progress.level].page);
}

/* "MSNT" "SAVE" version, then the seven fields as big-endian 32-bit words. */
void progress_pack(const progress_t *p, uint8_t out[PROGRESS_BYTES])
{
    int32_t v[7];
    int i;
    v[0] = p->level; v[1] = p->night; v[2] = p->sounds;
    v[3] = p->region_level; v[4] = p->region_night; v[5] = p->region_sounds;
    v[6] = PROGRESS_VERSION;
    memcpy(out, "MSNS", 4);
    for (i = 0; i < 7; i++) {
        uint32_t u = (uint32_t)v[i];
        out[4 + i * 4] = (uint8_t)(u >> 24);
        out[5 + i * 4] = (uint8_t)(u >> 16);
        out[6 + i * 4] = (uint8_t)(u >> 8);
        out[7 + i * 4] = (uint8_t)u;
    }
}

int progress_unpack(progress_t *p, const uint8_t in[PROGRESS_BYTES])
{
    int32_t v[7];
    int i;
    if (memcmp(in, "MSNS", 4) != 0) return -1;
    for (i = 0; i < 7; i++)
        v[i] = (int32_t)(((uint32_t)in[4 + i * 4] << 24) | ((uint32_t)in[5 + i * 4] << 16) |
                         ((uint32_t)in[6 + i * 4] << 8) | in[7 + i * 4]);
    p->level = v[0]; p->night = v[1]; p->sounds = v[2];
    p->region_level = v[3]; p->region_night = v[4]; p->region_sounds = v[5];
    if (v[6] == 0) {
        /* saved before Trädgården came first: the levels were Tjärnen's, from 0 */
        int32_t k = 0;
        while (k < LEVEL_COUNT && LEVELS[k].region != 3) k++;
        p->level += k;
        p->region_level += k;
    } else if (v[6] == 1) {
        /* saved before Skogen came between Trädgården and Tjärnen: the levels from Tjärnen on
           moved up by Skogen's */
        int32_t first = 0, n = 0, k;
        while (first < LEVEL_COUNT && LEVELS[first].region != 2) first++;
        for (k = 0; k < LEVEL_COUNT; k++)
            if (LEVELS[k].region == 2) n++;
        if (p->level >= first) p->level += n;
        if (p->region_level >= first) p->region_level += n;
    }
    if (p->level < 0 || p->level >= LEVEL_COUNT || p->region_level < 0 || p->region_level > p->level) return -1;
    return 0;
}

void campaign_set_split(campaign_t *c, int on)
{
    c->split = on ? 1 : 0;
    c->game.split = c->split;
}
