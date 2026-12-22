/* The game around the levels. See campaign.h. */
#include <string.h>
#include "campaign.h"
#include "strings.h"

#define PAGE_MIN_TICKS TICKS(600) /* a page stays at least this long, so it is not skipped by mistake */
#define DAWN_TICKS TICKS(3000)
#define PROGRESS_VERSION 3 /* 0: before Trädgården, 1: before Skogen, 2: before the bonus levels (see progress_unpack) */
#define VOICES_MAX 99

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
    { STR_STORY_BONUS_TRADGARDEN_TITLE, STR_STORY_BONUS_TRADGARDEN },
    { STR_STORY_TROLLET_TITLE, STR_STORY_TROLLET },
    { STR_STORY_GRUVAN_TITLE, STR_STORY_GRUVAN },
    { STR_STORY_KULLEN_TITLE, STR_STORY_KULLEN },
    { STR_STORY_GRYNING_TITLE, STR_STORY_GRYNING },
    { STR_STORY_SOLUPPGANG_TITLE, STR_STORY_SOLUPPGANG },
    { STR_STORY_KARRAN_TITLE, STR_STORY_KARRAN },
    { STR_STORY_FROET_TITLE, STR_STORY_FROET },
    { STR_STORY_HASTEN_TITLE, STR_STORY_HASTEN },
    { STR_STORY_BONUS_SKOGEN_TITLE, STR_STORY_BONUS_SKOGEN },
    { STR_STORY_BONUS_TJARNEN_TITLE, STR_STORY_BONUS_TJARNEN },
    { STR_STORY_BONUS_MYREN_TITLE, STR_STORY_BONUS_MYREN },
    { STR_STORY_BONUS_BERGET_TITLE, STR_STORY_BONUS_BERGET },
    { STR_STORY_BONUS_KULLEN_TITLE, STR_STORY_BONUS_KULLEN },
    { STR_STORY_BATEN_TITLE, STR_STORY_BATEN },
    { STR_STORY_GANGARNA_TITLE, STR_STORY_GANGARNA },
    { STR_STORY_NET_TITLE, STR_STORY_NET },
    { STR_STORY_SECRET1_TITLE, STR_STORY_SECRET1 },
    { STR_STORY_SECRET2_TITLE, STR_STORY_SECRET2 },
    { STR_STORY_SECRET3_TITLE, STR_STORY_SECRET3 },
    { STR_STORY_SECRET4_TITLE, STR_STORY_SECRET4 },
    { STR_STORY_SECRET5_TITLE, STR_STORY_SECRET5 },
    { STR_STORY_SECRET6_TITLE, STR_STORY_SECRET6 },
    { STR_STORY_MATCHES_TITLE, STR_STORY_MATCHES },
};

string_id campaign_page_title(int page) { return page >= 0 && page < PAGE_COUNT ? PAGE_TEXT[page][0] : STR_NONE; }
string_id campaign_page_text(int page) { return page >= 0 && page < PAGE_COUNT ? PAGE_TEXT[page][1] : STR_NONE; }

/* ------------------------------------------------------------------ the dream bridge
   (docs/planer/PLAN_DROMBRON.md) In the brave setting a hölje has no moss mats: one only gets
   over in Maran's dream, where mist pads lie in their place, and once the dream has reached the
   level's start the mist stays there for the rest of the chase. In the other settings the level
   is as its map has it. */

/* the pads in a hölje of the level become `beat` (LILY_MIST or LILY_HOLE) */
static void holje_pads(level_t *lv, int32_t beat)
{
    int w, i;
    for (w = 0; w < lv->water_count; w++) {
        if (!(lv->holje & (1 << w))) continue;
        for (i = 0; i < lv->lily_count; i++)
            if (lv->lilies[i].x >= lv->waters[w].x0 && lv->lilies[i].x < lv->waters[w].x1) lv->lilies[i].beat = beat;
    }
}

/* the same in a level being played (a hölje's marks become mist pads, or moss mats again) */
static void holje_pads_now(game_state *g, int32_t from, int32_t to)
{
    int i;
    for (i = 0; i < g->lily_count; i++)
        if (g->lilies[i].beat == from) {
            g->lilies[i].beat = to;
            g->lilies[i].depth = lily_depth(0, to);
        }
}

/* the brave setting, a level with a hölje and no bridge yet: Maran is the only way over */
static int holje_waits(const campaign_t *c) { return c->progress.brave && !c->progress.bridge && c->level.holje; }

string_id campaign_page_more(const campaign_t *c)
{
    return c->mode == CAMP_PAGE && c->page == PAGE_MYREN && c->progress.brave ? STR_STORY_MYREN_BRAVE : STR_NONE;
}

/* The level `progress.level` into `level`: the dream's mirror image with its mist bridge, or the
   level as the setting has it. 0, or -1 if it cannot be read. */
static int load_level(campaign_t *c, int mirrored)
{
    const progress_t *p = &c->progress;
    if (level_load(&c->level, LEVELS[p->level].data, *LEVELS[p->level].size) != 0) return -1;
    if (mirrored) {
        level_mirror(&c->level);
        holje_pads(&c->level, LILY_MIST); /* in the dream the mist always lies there */
    } else if (p->brave) {
        holje_pads(&c->level, p->bridge ? LILY_MIST : LILY_HOLE);
    }
    return 0;
}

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

static string_id match_text(const campaign_t *c);

static void start_level(campaign_t *c)
{
    const progress_t *p = &c->progress;
    carry_t carry;
    if (c->level_loaded != p->level) {
        if (load_level(c, 0) != 0) {
            c->mode = CAMP_OVER;
            return;
        }
        c->level_loaded = p->level;
    }
    carry.night = p->night;
    carry.sounds = p->sounds;
    carry.split = c->split;
    carry.pair = c->pair;
    carry.spare = p->spare;
    carry.easy = c->easy;
    /* a different seed for every level and every try, the same on every machine */
    game_init_carry(&c->game, &c->level, c->seed ^ ((uint32_t)p->level * 0x9e3779b9u) ^ ((uint32_t)c->saves << 16),
                    &carry);
    /* Maran comes once a region, and only in a level one walks through; by a hölje with no
       bridge she comes until the dream has made it */
    c->game.mara_ok = c->level.kind == LEVEL_PLATFORM && !c->level.scroll &&
                      (!(p->mara & (1 << (LEVELS[p->level].region - 1))) || holje_waits(c));
    c->game.level_id = LEVELS[p->level].id;
    c->game.secret_x = c->secrets_shown & (1 << (LEVELS[p->level].region - 1)) ? 0 : secret_x_for(LEVELS[p->level].id);
    c->check_next = 0;
    c->has_check = 0;
    c->mode = CAMP_PLAY;
    c->t = 0;
    if (c->match_told) { /* a match was lit for this try */
        c->match_told = 0;
        game_emit(&c->game, EV_TEXT, match_text(c), 0, c->game.players[0].b.x, c->game.players[0].b.y - FX(150));
    }
}

/* The dream from its start: the mirrored level (in `level`), with the night, the sounds and the
   spare horse they fell asleep with (`awake`). */
static void dream_start(campaign_t *c)
{
    carry_t carry;
    carry.night = c->awake.night;
    carry.sounds = c->awake.sounds_found;
    carry.split = c->split;
    carry.pair = c->pair;
    carry.spare = c->awake.spare;
    carry.easy = c->easy;
    game_init_carry(&c->game, &c->level, c->seed ^ 0x6d617261u ^ ((uint32_t)c->saves << 16), &carry);
    dream_init(&c->game);
    c->dreaming = 1;
}

/* Maran came: the level as it is now is kept, and its mirror image is the dream. */
static void dream(campaign_t *c)
{
    progress_t *p = &c->progress;
    int again = holje_waits(c); /* she comes again until the dream has reached the start */
    c->awake = c->game;
    c->awake.mara_rides = c->awake.mara_t = 0;
    c->awake.mara_ok = again;
    if (!again) {
        c->check.mara_ok = 0; /* nor again after a game over */
        p->mara |= 1 << (LEVELS[p->level].region - 1);
        c->saves++;
    }
    if (load_level(c, 1) != 0) {
        c->mode = CAMP_OVER;
        return;
    }
    dream_start(c);
}

/* The dream is over: the level as it was, and a dream voice for who reached its start. */
static void wake(campaign_t *c)
{
    progress_t *p = &c->progress;
    int reached = c->game.dream_end == DREAM_REACHED, bridge = 0;
    game_state *g = &c->game;
    c->dreaming = 0;
    if (reached && p->brave && !p->bridge && c->level.holje) {
        /* the mist from the dream stays over the hölje, and Maran has been in the region */
        p->bridge = 1;
        p->mara |= 1 << (LEVELS[p->level].region - 1);
        c->saves++;
        bridge = 1;
    }
    if (load_level(c, 0) != 0) {
        c->mode = CAMP_OVER;
        return;
    }
    c->level_loaded = p->level;
    *g = c->awake;
    g->split = c->split; /* the settings as they are now, not as they were then */
    g->easy = c->easy;
    g->event_count = 0;
    if (bridge) {
        holje_pads_now(g, LILY_HOLE, LILY_MIST);
        holje_pads_now(&c->check, LILY_HOLE, LILY_MIST); /* and at the last lantern */
        g->mara_ok = c->check.mara_ok = 0;
    }
    if (reached && p->voices < VOICES_MAX) {
        p->voices++;
        c->saves++;
    }
    game_emit(g, EV_TEXT, bridge ? STR_DREAM_BRIDGE : reached ? STR_DREAM_VOICE : STR_DREAM_WOKE, 0, g->players[0].b.x,
              g->players[0].b.y - FX(150));
}

/* The bonus level of region c->bonus, from its start. */
static void start_bonus(campaign_t *c)
{
    const level_info *b = &BONUS_LEVELS[c->bonus - 1];
    carry_t carry;
    memset(&carry, 0, sizeof carry);
    if (level_load(&c->level, b->data, *b->size) != 0) {
        c->mode = c->bonus_only ? CAMP_TITLE : CAMP_OVER;
        return;
    }
    c->level_loaded = -1; /* the level list's level must be loaded again after it */
    carry.sounds = c->progress.sounds;
    carry.spare = c->progress.spare;
    carry.split = c->split;
    carry.pair = c->pair;
    carry.easy = c->easy;
    game_init_carry(&c->game, &c->level, c->seed ^ ((uint32_t)c->bonus * 0x85ebca6bu) ^ ((uint32_t)c->saves << 16), &carry);
    c->has_check = 0;
    c->mode = CAMP_BONUS;
    c->t = 0;
}

/* The bonus level is over: what was won is kept, and on to the next level's page (or the title). */
static void end_bonus(campaign_t *c)
{
    progress_t *p = &c->progress;
    const bonus_t *b = &c->game.bonus;
    p->voices += b->rounds;
    if (p->voices > VOICES_MAX) p->voices = VOICES_MAX;
    p->spare += b->horses;
    if (p->spare > BONUS_SPARE_MAX) p->spare = BONUS_SPARE_MAX;
    c->bonus = 0;
    c->saves++;
    if (c->bonus_only) {
        c->mode = CAMP_TITLE;
        c->t = 0;
    } else {
        show_page(c, c->bonus_last ? PAGE_END : LEVELS[p->level].page);
    }
}

/* BONUS_FLOWERS kinds of flowers in a level open the region's bonus level, the first time. */
static int opens_bonus(const campaign_t *c, int region)
{
    return c->game.bouquet && region >= 1 && region <= NIGHT_REGIONS && BONUS_LEVELS[region - 1].data &&
           !(c->progress.bonus_open & (1 << (region - 1)));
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

void campaign_set_pair(campaign_t *c, int32_t pair)
{
    /* the trio plays too, with its own texts (strings_sv_trio.c) */
    c->pair = (pair >= 0 && pair < PAIR_COUNT) || pair == PAIR_ALL ? pair : PAIR_LASSE_MAJKEN;
    str_set_pair(c->pair); /* the tips and the story pages follow it */
    (void)sizeof(char[STR_PAIRS == PAIR_ALL + 1 ? 1 : -1]);
}

/* More sounds than a chase has: no save of the game's own holds that many, and the count goes on
   from it (a broken file, or the other machine's start, must not make it run over). */
#define PROGRESS_SOUNDS_MAX 9999

int campaign_continue(campaign_t *c, const progress_t *saved, uint32_t seed)
{
    const progress_t *p = saved;
    if (!p || p->level < 0 || p->level >= LEVEL_COUNT || p->night < 0 || p->sounds < 0 ||
        p->region_level < 0 || p->region_level > p->level || p->region_night < 0 || p->region_night > p->night ||
        p->region_sounds < 0 || p->region_sounds > p->sounds || p->sounds > PROGRESS_SOUNDS_MAX) {
        campaign_new(c, seed);
        return -1;
    }
    reset(c, seed);
    c->progress = *p;
    c->secrets_shown = p->secrets & ((1 << NIGHT_REGIONS) - 1); /* found before the save: not again */
    /* a region starts at its hour of the night (saves from before the night in stages kept the
       whole night's steps) */
    c->progress.region_night = 0;
    if (p->region_level == p->level || p->night >= region_night_full(LEVELS[p->level].region)) c->progress.night = 0;
    first_page(c, LEVELS[p->level].page);
    return 0;
}

static int turned(const campaign_t *c, const input_t *in)
{
    int k;
    for (k = 0; k < pair_players(c->pair); k++)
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
    for (k = 0; k < g->player_count; k++)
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

/* The brave setting: what is said when a match is lit, by how many are left. */
static string_id match_text(const campaign_t *c)
{
    int left = c->progress.matches;
    return left <= 0 ? STR_MATCH_LAST : left == 1 ? STR_MATCH_LEFT1 : left == 2 ? STR_MATCH_LEFT2 : STR_MATCH_LEFT3;
}

/* Back at the last lantern after a game over: both with all their horses, blinking a moment,
   and the night as late as it is now. */
static void back_to_lantern(campaign_t *c)
{
    game_state *g = &c->game;
    int32_t night = g->night;
    int k;
    memcpy(g, &c->check, sizeof *g);
    g->split = c->split; /* the settings as they are now, not as when it was lit */
    g->easy = c->easy;
    if (night > g->night) g->night = night;
    /* the music box found after the lantern was lit is found still: once a chase */
    if (c->secrets_shown & (1 << (LEVELS[c->progress.level].region - 1))) g->secret_x = 0;
    for (k = 0; k < g->player_count; k++) {
        player_t *p = &g->players[k];
        p->horses = MAX_HORSES;
        p->resting = 0;
        p->bubble = 0;
        p->hurt = HURT_TICKS;
        p->grace = 0;
    }
    g->lost = 0;
    g->event_count = 0;
    game_emit(g, EV_TEXT, c->progress.brave ? match_text(c) : STR_CHECKPOINT_BACK, 0, FX(c->level.check_x[c->check_next - 1]), FX(g->ground_y - 150));
    c->mode = CAMP_PLAY;
    c->t = 0;
}

void campaign_step(campaign_t *c, const input_t *in)
{
    progress_t *p = &c->progress;
    c->t++;
    c->game.event_count = 0; /* only the steps that play the level have events */
    switch (c->mode) {
    case CAMP_PAGE:
        if (c->t < PAGE_MIN_TICKS || !turned(c, in)) break;
        if (c->page_back) { /* back into the level, where it was */
            /* (the level's own page from inside Maran's dream, campaign_reread_page: the dream from its start) */
            if (c->dreaming && c->page == LEVELS[p->level].page) dream_start(c);
            c->mode = c->page_back;
            c->page_back = 0;
            c->t = 0;
            if (c->match_gift) { /* the hidden music box had a match in it */
                c->match_gift = 0;
                game_emit(&c->game, EV_TEXT, STR_MATCH_FOUND, 0, c->game.players[0].b.x, c->game.players[0].b.y - FX(150));
            }
            break;
        }
        if (c->bonus) start_bonus(c);
        else if (c->page == PAGE_INTRO || c->page == PAGE_DAWN || c->page == PAGE_MATCHES_OUT) show_page(c, LEVELS[p->level].page);
        else if (c->page == PAGE_END) c->mode = CAMP_OVER;
        else start_level(c);
        break;
    case CAMP_PLAY:
        game_step(&c->game, in);
        if (c->dreaming) {
            if (c->game.dream_end) wake(c);
            break;
        }
        if (c->game.mara_rides) {
            dream(c);
            break;
        }
        light_lanterns(c);
        if (c->game.secret_found == 1) { /* the hidden music box: its page, then on where they were */
            int bit = 1 << (LEVELS[p->level].region - 1);
            c->game.secret_found = 2;
            if (!(c->secrets_shown & bit)) {
                c->secrets_shown |= bit;
                p->secrets |= bit; /* saved: a continued chase is the same chase */
                if (p->brave && p->matches < BRAVE_MATCHES_MAX) {
                    p->matches++;
                    c->match_gift = 1;
                    c->saves++;
                }
                c->page_back = CAMP_PLAY;
                show_page(c, PAGE_SECRET1 + LEVELS[p->level].region - 1);
                break;
            }
        }
        if (c->game.cleared) {
            int region = LEVELS[p->level].region, bonus = opens_bonus(c, region);
            p->night = c->game.night;
            p->sounds = c->game.sounds_found;
            p->spare = c->game.spare;
            if (bonus) p->bonus_open |= 1 << (region - 1); /* saved with the checkpoint, below */
            if (p->level + 1 >= LEVEL_COUNT) {
                c->bonus_last = 1;
                show_page(c, PAGE_END);
            } else {
                p->level++;
                checkpoint(c);
                show_page(c, LEVELS[p->level].page);
            }
            if (bonus) {
                if (c->bonus_last) c->saves++; /* no checkpoint after the last level: save the open bonus level */
                c->bonus = region;
                show_page(c, BONUS_LEVELS[region - 1].page);
            }
        } else if (c->game.dawn) {
            c->mode = CAMP_DAWN;
            c->t = 0;
        } else if (c->game.lost) {
            /* in the brave setting with the box empty, the lantern cannot be lit again */
            c->mode = p->brave && p->matches <= 0 ? CAMP_OUT : CAMP_LOST;
            c->t = 0;
        }
        break;
    case CAMP_LOST:
        game_step(&c->game, in);
        if (c->t >= DAWN_TICKS) {
            c->saves++;
            if (p->brave) p->matches--; /* one match lights the lantern again */
            if (c->has_check) {
                back_to_lantern(c); /* a lantern was lit: from there */
            } else {
                /* back to the page before the level, with the night and sounds as they were then */
                show_page(c, LEVELS[p->level].page);
                if (p->brave) c->match_told = 1; /* said when the level starts */
            }
        }
        break;
    case CAMP_BONUS:
        game_step(&c->game, in);
        if (c->game.cleared) end_bonus(c);
        break;
    case CAMP_OUT:
        game_step(&c->game, in);
        if (c->t >= DAWN_TICKS) {
            /* back to the region's start, as at dawn, with a full box */
            p->level = p->region_level;
            p->night = p->region_night;
            p->sounds = p->region_sounds;
            p->matches = BRAVE_MATCHES;
            c->saves++;
            show_page(c, PAGE_MATCHES_OUT);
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
    memcpy(c->prev, in, (size_t)pair_players(c->pair) * sizeof c->prev[0]); /* (a pair gives two) */
}

int campaign_bonus_count(void)
{
    int r, n = 0;
    for (r = 0; r < NIGHT_REGIONS; r++)
        if (BONUS_LEVELS[r].data) n++;
    return n;
}

int campaign_bonus_region(int k)
{
    int r;
    for (r = 0; r < NIGHT_REGIONS; r++)
        if (BONUS_LEVELS[r].data && k-- == 0) return r + 1;
    return 0;
}

int campaign_scene_level(const campaign_t *c)
{
    if (c->bonus) {
        int k = 0, r;
        for (r = 1; r < c->bonus; r++)
            if (BONUS_LEVELS[r - 1].data) k++;
        return LEVEL_COUNT + k;
    }
    if (c->mode == CAMP_PLAY || c->mode == CAMP_DAWN || c->mode == CAMP_LOST || c->mode == CAMP_OUT) return c->level_loaded;
    return c->progress.level < LEVEL_COUNT ? c->progress.level : LEVEL_COUNT - 1;
}

int campaign_play_bonus(campaign_t *c, const progress_t *saved, int region, uint32_t seed)
{
    if (!saved || region < 1 || region > NIGHT_REGIONS || !BONUS_LEVELS[region - 1].data ||
        !(saved->bonus_open & (1 << (region - 1))))
        return -1;
    reset(c, seed);
    c->progress = *saved;
    c->bonus = region;
    c->bonus_only = 1;
    first_page(c, BONUS_LEVELS[region - 1].page);
    return 0;
}

/* Where nobody can lose a new try is free, as nothing takes a match there: Maran's dream (it
   starts over itself) and the top of Kullen (a bonus level is not CAMP_PLAY). */
int campaign_restart_costs(const campaign_t *c)
{
    return c->mode == CAMP_PLAY && c->progress.brave && !c->dreaming && !c->game.kulle.on;
}

void campaign_restart_level(campaign_t *c)
{
    progress_t *p = &c->progress;
    if (c->mode != CAMP_PLAY) return;
    if (c->dreaming) {
        /* in Maran's dream it is the dream that starts over, and they sleep on: nothing is won
           or lost by it (waking into the level's start, R would give the horses and the night
           back for nothing in the brave setting) */
        c->saves++; /* a new seed for the new try */
        dream_start(c);
        c->t = 0;
        return;
    }
    if (campaign_restart_costs(c)) {
        /* the brave setting: a new try costs a match as a game over does; with the box empty
           it is out */
        if (p->matches <= 0) {
            c->game.lost = 1; /* the picture stands still, as when the last horse went */
            c->mode = CAMP_OUT;
            c->t = 0;
            return;
        }
        p->matches--;
        c->match_told = 1; /* said when the level starts */
    }
    c->saves++; /* a new seed for the new try */
    start_level(c);
}

void campaign_set_easy(campaign_t *c, int on)
{
    c->easy = on ? 1 : 0;
    c->game.easy = c->easy;
    if (on) campaign_set_brave(c, 0);
}

void campaign_set_brave(campaign_t *c, int on)
{
    progress_t *p = &c->progress;
    if (!on) {
        if (p->brave) c->saves++;
        p->brave = p->matches = 0;
        c->match_told = c->match_gift = 0; /* no match is told of without the setting */
        if (c->mode == CAMP_OUT) c->mode = CAMP_LOST; /* the box was empty: now the usual game over */
        /* a hölje is as its map has it again: moss mats where the marks and the mist were */
        if (!c->dreaming) holje_pads(&c->level, LILY_SOFT); /* (the dream's own level is put back when they wake) */
        holje_pads_now(c->dreaming ? &c->awake : &c->game, LILY_HOLE, LILY_SOFT);
        holje_pads_now(c->dreaming ? &c->awake : &c->game, LILY_MIST, LILY_SOFT);
        holje_pads_now(&c->check, LILY_HOLE, LILY_SOFT);
        holje_pads_now(&c->check, LILY_MIST, LILY_SOFT);
        return;
    }
    /* only before the chase has begun: not on again later to fill the box */
    if (p->brave || c->mode != CAMP_PAGE || c->page != PAGE_INTRO || p->level != 0) return;
    p->brave = 1;
    p->matches = BRAVE_MATCHES;
    c->saves++;
    if (c->easy) campaign_set_easy(c, 0);
}

int campaign_matches(const campaign_t *c) { return c->progress.brave ? c->progress.matches : -1; }

void campaign_net_page(campaign_t *c)
{
    if (c->mode != CAMP_PLAY && c->mode != CAMP_BONUS && c->mode != CAMP_DAWN && c->mode != CAMP_LOST && c->mode != CAMP_OUT) return;
    c->page_back = c->mode;
    show_page(c, PAGE_NET);
}

/* The page, and then a new try on the terms of campaign_restart_level: in the brave setting it
   takes a match where that does (or the row would be R for nothing), and with the box empty it
   is out, with no page. In Maran's dream the page is turned back into the dream from its start. */
void campaign_reread_page(campaign_t *c)
{
    progress_t *p = &c->progress;
    if (c->mode != CAMP_PLAY) return;
    if (c->dreaming) {
        /* they sleep on: not the waking level from its start, which would give the horses and
           the night back (campaign_step starts the dream over as the page is turned) */
        c->saves++; /* a new seed for the new try */
        c->page_back = CAMP_PLAY;
        show_page(c, LEVELS[p->level].page);
        return;
    }
    if (campaign_restart_costs(c)) {
        if (p->matches <= 0) {
            c->game.lost = 1; /* the picture stands still, as when the last horse went */
            c->mode = CAMP_OUT;
            c->t = 0;
            return;
        }
        p->matches--;
        c->match_told = 1; /* said when the level starts */
    }
    c->saves++; /* a new seed for the new try */
    show_page(c, LEVELS[p->level].page);
}

/* The levels in the order saves before version 3 counted them by place: every level but the
   ride levels of fas D, which came after (and go in between). */
static const int32_t OLD_ORDER[] = { 0x11, 0x12, 0x21, 0x22, 0x31, 0x32, 0x33, 0x41, 0x42, 0x51, 0x52, 0x53, 0x61, 0x62, 0x63 };
#define OLD_COUNT ((int32_t)(sizeof OLD_ORDER / sizeof OLD_ORDER[0]))

static int32_t level_id(int32_t level) { return level >= 0 && level < LEVEL_COUNT ? LEVELS[level].id : -1; }
static int32_t level_of_id(int32_t id)
{
    int32_t k;
    for (k = 0; k < LEVEL_COUNT; k++)
        if (LEVELS[k].id == id) return k;
    return -1;
}

/* "MSNS", then nine fields as big-endian 32-bit words: the level, night and sounds, where dawn
   sends you back to, the version, and (from version 3) the open bonus levels | the regions Maran came in << 8 | the brave
   setting << 16 | its matches << 17 | the dream bridge << 20 | the music boxes found << 21, and voices | spare
   horses << 16. From version 3 the levels are their ids (level_info.id), not their places in
   LEVELS. Version 2 and older were the first seven words alone (32 bytes), with places. */
void progress_pack(const progress_t *p, uint8_t out[PROGRESS_BYTES])
{
    int32_t v[9];
    int i;
    v[0] = level_id(p->level); v[1] = p->night; v[2] = p->sounds;
    v[3] = level_id(p->region_level); v[4] = p->region_night; v[5] = p->region_sounds;
    v[6] = PROGRESS_VERSION;
    v[7] = p->bonus_open | (p->mara << 8) | (p->brave ? 1 << 16 : 0) | ((p->matches & 7) << 17) | (p->bridge ? 1 << 20 : 0) |
           ((p->secrets & ((1 << NIGHT_REGIONS) - 1)) << 21);
    v[8] = (p->voices & 0xffff) | (p->spare << 16);
    memcpy(out, "MSNS", 4);
    for (i = 0; i < 9; i++) {
        uint32_t u = (uint32_t)v[i];
        out[4 + i * 4] = (uint8_t)(u >> 24);
        out[5 + i * 4] = (uint8_t)(u >> 16);
        out[6 + i * 4] = (uint8_t)(u >> 8);
        out[7 + i * 4] = (uint8_t)u;
    }
}

int progress_unpack(progress_t *p, const uint8_t *in, int32_t len)
{
    int32_t v[9];
    int i, n;
    if (len < PROGRESS_BYTES_OLD || memcmp(in, "MSNS", 4) != 0) return -1;
    n = len >= PROGRESS_BYTES ? 9 : 7;
    v[7] = v[8] = 0;
    for (i = 0; i < n; i++)
        v[i] = (int32_t)(((uint32_t)in[4 + i * 4] << 24) | ((uint32_t)in[5 + i * 4] << 16) |
                         ((uint32_t)in[6 + i * 4] << 8) | in[7 + i * 4]);
    p->level = v[0]; p->night = v[1]; p->sounds = v[2];
    p->region_level = v[3]; p->region_night = v[4]; p->region_sounds = v[5];
    if (v[6] < 3) v[7] = v[8] = 0; /* from before the bonus levels */
    if (v[6] >= 3) { /* the levels by their ids */
        p->level = level_of_id(v[0]);
        p->region_level = level_of_id(v[3]);
    }
    p->bonus_open = v[7] & ((1 << NIGHT_REGIONS) - 1);
    p->mara = (v[7] >> 8) & ((1 << NIGHT_REGIONS) - 1);
    p->brave = (v[7] >> 16) & 1;
    p->matches = p->brave ? (v[7] >> 17) & 7 : 0;
    p->bridge = (v[7] >> 20) & 1;
    p->secrets = (v[7] >> 21) & ((1 << NIGHT_REGIONS) - 1);
    if (p->matches > BRAVE_MATCHES_MAX) p->matches = BRAVE_MATCHES_MAX;
    p->voices = v[8] & 0xffff;
    p->spare = (v[8] >> 16) & 0xffff;
    if (p->voices > VOICES_MAX) p->voices = VOICES_MAX;
    if (p->spare > BONUS_SPARE_MAX) p->spare = BONUS_SPARE_MAX;
    /* an old save's places are looked at before they are moved: the words are whatever the file
       (or the other machine) held */
    if (v[6] < 3 && (p->level < 0 || p->level >= OLD_COUNT || p->region_level < 0 || p->region_level >= OLD_COUNT)) return -1;
    if (p->sounds > PROGRESS_SOUNDS_MAX || p->region_sounds > PROGRESS_SOUNDS_MAX) return -1;
    if (v[6] == 0) {
        /* saved before Trädgården came first: the levels were Tjärnen's, from 0 */
        p->level += 4;
        p->region_level += 4;
    } else if (v[6] == 1) {
        /* saved before Skogen came between Trädgården and Tjärnen: the levels from Tjärnen on
           moved up by Skogen's two */
        if (p->level >= 2) p->level += 2;
        if (p->region_level >= 2) p->region_level += 2;
    }
    if (v[6] < 3) { /* places in the old order, to the levels they are now */
        if (p->level < 0 || p->level >= OLD_COUNT || p->region_level < 0 || p->region_level >= OLD_COUNT) return -1;
        p->level = level_of_id(OLD_ORDER[p->level]);
        p->region_level = level_of_id(OLD_ORDER[p->region_level]);
    }
    if (p->level < 0 || p->level >= LEVEL_COUNT || p->region_level < 0 || p->region_level > p->level) return -1;
    return 0;
}

void campaign_set_split(campaign_t *c, int on)
{
    c->split = on ? 1 : 0;
    c->game.split = c->split;
}
