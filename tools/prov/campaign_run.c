/* Two computer players play the whole campaign from the first page to the last, as the game
   does: pages, levels, game over back to the lantern, dawn back to the region, the bonus levels,
   Maran's dream (they stand still once a region), the finale and the end page. It checks that
   the save reads back the same at every page and that nobody leaves the level.
   Usage: msnt_campaign [seed] [pair: 0 two experienced, 1 child + companion,
   2 companion + child, 3 random keys (not meant to reach the end)] [brave: 1 the brave setting,
   with the matches lit and the boxes run empty counted by region, and whether the dream laid
   the bridge over the hölje in Myren 4-1 (docs/planer/PLAN_DROMBRON.md)]. Exit 1 if the campaign
   does not reach the end (pairs 0-2) or a check fails.
   CAMPAIGN_PAIR=1 plays Lasse and Stina, 2 Majken and Stina, 3 all three (PAIR_*, figure.h); 0,
   the default, Lasse and Majken. With all three, CAMPAIGN_TRIO=abc gives each place its player
   (PLAN_TRE.md, phase 9): v van, n nybörjare, b barn, m medspelare (it follows the first who is not),
   h lugn människa, s litet barn, i ivrig människa, k bakom (the computer holding back, BOT_SHY). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "campaign.h"
#include "bot.h"
static campaign_t C; static bot_t B[NUM_PLAYERS];
static int problems;
static const bot_persona *persona_of(char c)
{
    return c == 'n' ? &BOT_BEGINNER : c == 'b' ? &BOT_CHILD : c == 'm' ? &BOT_COMPANION : c == 'h' ? &BOT_HUMAN_CALM
         : c == 's' ? &BOT_SMALL_CHILD : c == 'i' ? &BOT_HUMAN_EAGER : c == 'k' ? &BOT_SHY : &BOT_EXPERIENCED;
}
#define P(...) do { if (problems++ < 30) { printf("  "); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main(int argc, char **argv)
{
    uint32_t seed = argc > 1 ? (uint32_t)atoi(argv[1]) : 1;
    int who = argc > 2 ? atoi(argv[2]) : 0; /* 0 two experienced, 1 child + companion, 2 companion + child */
    const bot_persona *pl = who == 0 ? &BOT_EXPERIENCED : who == 1 ? &BOT_CHILD : &BOT_COMPANION;
    const bot_persona *pm = who == 0 ? &BOT_EXPERIENCED : who == 1 ? &BOT_COMPANION : &BOT_CHILD;
    long step; int last_mode = -1, last_level = -2, dawns = 0, losts = 0, bonuses = 0, dreams = 0, pages = 0;
    int32_t last_tick = -1, was_dreaming = 0, still = 0, still_done_region = 0, page_t = 0;
    uint8_t buf[PROGRESS_BYTES]; progress_t back;
    int brave = argc > 3 && atoi(argv[3]) == 1, lit[NIGHT_REGIONS + 1] = { 0 }, outs[NIGHT_REGIONS + 1] = { 0 }, r;
    int holje_dreams = 0; /* dreams in a level with a hölje (Myren 4-1; the dream bridge, PLAN_DROMBRON.md) */
    campaign_new(&C, seed);
    if (getenv("CAMPAIGN_PAIR")) campaign_set_pair(&C, atoi(getenv("CAMPAIGN_PAIR")));
    if (brave) campaign_set_brave(&C, 1);
    for (step = 0; step < (who == 3 ? 1500000L : 6000000L); step++) {
        input_t in[NUM_PLAYERS] = { 0 };
        int playing = C.mode == CAMP_PLAY || C.mode == CAMP_BONUS;
        if (C.mode != last_mode || campaign_scene_level(&C) != last_level || (playing && C.game.tick < last_tick) || C.dreaming != was_dreaming) {
            bot_init(&B[0], pl, 0, seed + (uint32_t)step);
            bot_init(&B[1], pm, 1, seed + (uint32_t)step + 1);
            if (C.game.player_count > 2) {
                /* the trio: the third plays as the first (as the second with a companion first),
                   and the companion stays with the one who is not */
                int j, k;
                const char *trio = getenv("CAMPAIGN_TRIO");
                bot_init(&B[2], pl == &BOT_COMPANION ? pm : pl, 2, seed + (uint32_t)step + 2);
                if (trio && strlen(trio) >= 3)
                    for (k = 0; k < 3; k++) bot_init(&B[k], persona_of(trio[k]), k, seed + (uint32_t)step + (uint32_t)k);
                for (k = 0; k < 3; k++)
                    for (j = 0; j < 3 && (B[k].persona == &BOT_COMPANION || B[k].persona == &BOT_SHY); j++)
                        if (B[j].persona != &BOT_COMPANION && B[j].persona != &BOT_SHY) { bot_follow(&B[k], j); break; }
            }
            if (C.mode == CAMP_PAGE) {
                pages++;
                progress_pack(&C.progress, buf);
                if (progress_unpack(&back, buf, PROGRESS_BYTES) != 0 || memcmp(&back, &C.progress, sizeof back) != 0) P("save does not read back at page %d", (int)C.page);
            }
            if (C.mode == CAMP_DAWN) {
                dawns++;
                if (getenv("CAMPAIGN_VERBOSE")) printf("  dawn in level %d at step %ld\n", campaign_scene_level(&C), step);
            }
            if (C.mode == CAMP_LOST && getenv("CAMPAIGN_VERBOSE")) printf("  game over in level %d at step %ld\n", campaign_scene_level(&C), step);
            if (C.mode == CAMP_LOST) { losts++; if (brave) lit[LEVELS[C.progress.level].region]++; }
            if (C.mode == CAMP_OUT) { losts++; outs[LEVELS[C.progress.level].region]++; }
            if (C.mode == CAMP_BONUS && last_mode != CAMP_BONUS) bonuses++;
            if (C.dreaming && !was_dreaming) dreams++;
            if (C.dreaming && !was_dreaming && C.level.holje) holje_dreams++;
            if (C.mode == CAMP_PLAY && C.game.night_region != still_done_region) still = 0;
            page_t = 0;
        }
        if (getenv("CAMPAIGN_VERBOSE") && C.mode == CAMP_PLAY && (last_mode != CAMP_PLAY || campaign_scene_level(&C) != last_level))
            printf("  play level %d%s at step %ld\n", campaign_scene_level(&C), C.dreaming ? " (dream)" : "", step);
        last_mode = C.mode; last_level = campaign_scene_level(&C); was_dreaming = C.dreaming;
        last_tick = playing ? C.game.tick : -1;
        if (C.mode == CAMP_OVER) break;
        if (C.mode == CAMP_PAGE) { in[0] = (++page_t % 40) == 20 ? IN_JUMP : 0; }
        else if (playing) {
            /* once a region, in a platform level where Maran may come, they stand still a while */
            if (C.mode == CAMP_PLAY && C.game.mara_ok && !C.dreaming && still_done_region != C.game.night_region &&
                C.level.kind == LEVEL_PLATFORM && C.game.tick > 500 && C.game.players[0].b.ground && C.game.players[1].b.ground &&
                (C.game.player_count < 3 || C.game.players[2].b.ground)) {
                if (++still > 25 * STEPS_PER_SECOND) { still_done_region = C.game.night_region; still = 0; }
                in[0] = in[1] = in[2] = 0;
            } else if (who == 3) { /* random keys, held a while */
                static input_t cur[NUM_PLAYERS]; static int held[NUM_PLAYERS]; static uint32_t r = 7; int k;
                for (k = 0; k < C.game.player_count; k++) if (held[k]-- <= 0) {
                    r ^= r << 13; r ^= r >> 17; r ^= r << 5; r += seed;
                    cur[k] = (input_t)(((r & 7) < 5 ? IN_RIGHT : (r & 7) == 5 ? IN_LEFT : 0) | ((r & 16) ? IN_JUMP : 0) | ((r & 0x60) == 0x60 ? IN_ATTACK : 0) | ((r & 0x380) == 0x380 ? IN_DOWN : 0));
                    held[k] = 1 + (int)((r >> 12) % 25);
                }
                for (k = 0; k < C.game.player_count; k++) in[k] = cur[k];
            } else {
                in[0] = bot_input(&B[0], &C.game);
                in[1] = bot_input(&B[1], &C.game);
                if (C.game.player_count > 2) in[2] = bot_input(&B[2], &C.game);
            }
        }
        campaign_step(&C, in);
        if (playing) {
            int k;
            for (k = 0; k < C.game.player_count; k++) {
                const player_t *p = &C.game.players[k];
                if (p->horses < 0 || p->horses > MAX_HORSES + 9) P("horses %d", p->horses);
                if (!C.game.ride && !C.game.bonus.on && (p->b.x < FX(-400) || p->b.x > FX(C.game.level_length + 400))) P("outside the level, level %d x %d", last_level, FX_INT(p->b.x));
            }
        }
    }
    printf("seed %u who %d: %s after %ld steps (%.0f min), level %d, pages %d, dawns %d, game overs %d, bonus %d, dreams %d, voices %d, problems %d\n",
           (unsigned)seed, who, C.mode == CAMP_OVER ? "THE END" : "not finished", step, step / 50.0 / 60, (int)C.progress.level, pages, dawns, losts, bonuses, dreams, (int)C.progress.voices, problems);
    if (brave) {
        printf("  brave: matches lit by region");
        for (r = 1; r <= NIGHT_REGIONS; r++) printf(" %d", lit[r]);
        printf(", boxes empty by region");
        for (r = 1; r <= NIGHT_REGIONS; r++) printf(" %d", outs[r]);
        printf(", matches left %d, dream bridge %d (dreams by the hölje %d)\n", (int)C.progress.matches, (int)C.progress.bridge, holje_dreams);
    }
    return problems != 0 || (who != 3 && C.mode != CAMP_OVER);
}
