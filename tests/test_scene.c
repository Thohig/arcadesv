/* The scene (platform/common/scene.c): what it resets by itself when the game it is shown starts
   a level, told by the game's own clock and dream, and the keys card's headings. */
#include <string.h>
#include "test.h"
#include "scene.h"
#include "art_data.h"
#include "campaign.h"
#include "figure.h"

/* No region's own pictures here (art_regions.c is 50 MB of them): those are then not drawn,
   as art_data.h says. The tests look at the scene's state and at text. */
int art_region_open(int slot, int part, art_region_pixels *out)
{
    (void)slot; (void)part; (void)out;
    return -1;
}

static scene_t sc;
static game_state g;

/* the name shown, tips given and one on the screen: what a level's start takes away */
static void mark(void)
{
    sc.name_level = 3;
    sc.tips_level = 3;
    sc.tips_n = 2;
    sc.tip_id = 7;
}

static int fresh(void) { return sc.name_level == -1 && sc.tips_n == 0 && sc.tip_id == -1 && sc.tips_level == -1; }

/* the scene sees the game after a step, at this clock and awake or in the dream */
static void see(int tick, int dream)
{
    g.tick = tick;
    g.dream = dream;
    scene_take_events(&sc, &g);
}

/* a scene some way into a level, with its start's things on the screen */
static void in_level(int tick)
{
    memset(&g, 0, sizeof g);
    scene_init(&sc);
    see(0, 0);
    see(1, 0);
    see(tick, 0);
    mark();
}

/* asleep since `ticks` steps, the veil drawn */
static void asleep(int ticks)
{
    see(0, 1);
    see(ticks, 1);
    sc.dream_was = 1;
    sc.dream_ms = 1234;
}

/* A page in the middle of a level (the shell calls scene_init_level) only goes on: the clock
   does too, and the name and the tips are not shown again. */
static void test_scene_page_mid_level(void)
{
    in_level(500);
    scene_init_level(&sc);
    see(501, 0);
    CHECK(!fresh());
}

/* R and the pause menu's "Börja om banan": the clock is new, whether the scene first sees it
   before the first step or after it, and only the first of them is the start. */
static void test_scene_restart(void)
{
    in_level(500);
    see(0, 0);
    CHECK(fresh());
    mark();
    see(1, 0);
    CHECK(!fresh());
    see(2, 0);
    CHECK(!fresh());

    in_level(300);
    see(1, 0);
    CHECK(fresh());
}

/* Back at the lantern after a game over: the clock goes back, to a late value. */
static void test_scene_back_to_lantern(void)
{
    in_level(900);
    see(400, 0);
    CHECK(fresh());
    mark();
    see(401, 0);
    CHECK(!fresh());
}

/* Maran's dream has a clock of its own and is no start; nor is a page in the middle of it,
   and the veil's state is left to draw. */
static void test_scene_dream_is_no_start(void)
{
    in_level(600);
    see(0, 1);
    CHECK(!fresh());
    see(1, 1);
    CHECK(!fresh());
    sc.dream_was = 1;
    sc.dream_ms = 1234;
    scene_init_level(&sc);
    see(2, 1);
    CHECK(!fresh() && sc.dream_was == 1 && sc.dream_ms == 1234);
}

/* Waking puts the old clock back, earlier than the dream's or later: no start either, and the
   waking veil is still to come. */
static void test_scene_waking_is_no_start(void)
{
    in_level(600);
    asleep(700);
    see(600, 0);
    CHECK(!fresh() && sc.dream_was == 1 && sc.dream_ms == 1234);

    in_level(600);
    asleep(50);
    see(600, 0);
    CHECK(!fresh() && sc.dream_was == 1 && sc.dream_ms == 1234);
}

/* A new try from inside the dream: the level starts, the dream is forgotten and nobody wakes
   from it in the new try. */
static void test_scene_restart_in_dream(void)
{
    in_level(600);
    asleep(80);
    sc.wake_ms = 99;
    sc.veil_on = 1;
    see(0, 0);
    CHECK(fresh());
    CHECK(sc.dream_was == 0 && sc.dream_ms == 0 && sc.wake_ms == 0 && sc.veil_on == 0);

    in_level(600); /* seen first after the new try's first step */
    asleep(80);
    see(1, 0);
    CHECK(fresh() && sc.dream_was == 0);
}

/* Left to the title in the middle of a dream, and a new hunt: its first level starts. */
static void test_scene_new_hunt_after_dream(void)
{
    in_level(600);
    asleep(90);
    scene_init_level(&sc);
    see(1, 0);
    CHECK(fresh() && sc.dream_was == 0 && sc.dream_ms == 0);
}

/* The keys card over the picture behind the title, as the shells draw it under a pause. */
static void draw_keys(const menu_t *m, uint8_t *pixels)
{
    static scene_t page;
    surface8 d;
    scene_init(&page);
    page.menu = m;
    s8_init(&d, pixels, SCREEN_W, SCREEN_W, SCREEN_H);
    scene_draw_page(&page, &d, -1, OVERLAY_PAUSE);
}

static void keys_menu(menu_t *m, int pair, int net_on)
{
    memset(m, 0, sizeof *m);
    m->sound = -1;
    m->low_detail = -1;
    m->pair = pair;
    m->net_on = net_on;
    menu_open(m, MENU_TITLE);
}

/* The keys card's two headings name the figures of the hunt going on, as the texts under them
   do. Over the network that is the host's pair (the shells give it to campaign_set_pair), not
   the one in this machine's own book. */
static void test_scene_keys_card_pair(void)
{
    static uint8_t joined[SCREEN_W * SCREEN_H], host[SCREEN_W * SCREEN_H], own[SCREEN_W * SCREEN_H];
    static campaign_t camp;
    menu_t m;

    /* this machine's book says Lasse + Majken; it joins a host who chose Majken + Stina */
    keys_menu(&m, PAIR_LASSE_MAJKEN, 1);
    campaign_new(&camp, 1);
    campaign_set_pair(&camp, PAIR_MAJKEN_STINA);
    menu_open(&m, MENU_PAUSE);
    menu_open(&m, MENU_KEYS);
    CHECK(m.screen == MENU_KEYS && m.pair == PAIR_LASSE_MAJKEN);
    draw_keys(&m, joined);

    /* the host's own card */
    keys_menu(&m, PAIR_MAJKEN_STINA, 1);
    campaign_set_pair(&camp, PAIR_MAJKEN_STINA);
    menu_open(&m, MENU_PAUSE);
    menu_open(&m, MENU_KEYS);
    draw_keys(&m, host);
    CHECK(memcmp(joined, host, sizeof host) == 0);

    /* and the card of the pair in the book, at home, is another */
    keys_menu(&m, PAIR_LASSE_MAJKEN, 0);
    campaign_set_pair(&camp, PAIR_LASSE_MAJKEN);
    menu_open(&m, MENU_PAUSE);
    menu_open(&m, MENU_KEYS);
    draw_keys(&m, own);
    CHECK(memcmp(joined, own, sizeof own) != 0);

    /* back at the title the book's pair is the one again */
    keys_menu(&m, PAIR_LASSE_MAJKEN, 1);
    campaign_set_pair(&camp, PAIR_MAJKEN_STINA);
    menu_open(&m, MENU_TITLE);
    menu_open(&m, MENU_KEYS);
    draw_keys(&m, joined);
    CHECK(memcmp(joined, own, sizeof own) == 0);

    str_set_pair(PAIR_LASSE_MAJKEN);
}

const test_case SCENE_TESTS[] = {
    { "scene: a page in the middle of a level is no start", test_scene_page_mid_level },
    { "scene: a level started over shows its name and tips again", test_scene_restart },
    { "scene: back at the lantern is a start", test_scene_back_to_lantern },
    { "scene: falling asleep is no start", test_scene_dream_is_no_start },
    { "scene: waking is no start", test_scene_waking_is_no_start },
    { "scene: a new try from inside the dream forgets the dream", test_scene_restart_in_dream },
    { "scene: a new hunt after a dream left behind", test_scene_new_hunt_after_dream },
    { "scene: the keys card names the pair of the hunt", test_scene_keys_card_pair },
    { 0, 0 }
};
