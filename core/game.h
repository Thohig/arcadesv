/*
 * Game state and the interface between the core and the platform shells.
 *
 * Everything in game_state is int32_t (or arrays of structs made only of int32_t), so the
 * struct has no padding, can be copied with memcpy, and hashed byte by byte. Nothing in
 * here points anywhere: references are indices. That keeps network play and replays simple.
 */
#ifndef MSNT_GAME_H
#define MSNT_GAME_H

#include <stddef.h>
#include <stdint.h>
#include "fixed.h"
#include "input.h"
#include "rng.h"
#include "strings.h"
#include "tuning.h"
#include "figure.h"

#define MAX_PLATFORMS 64
#define MAX_CREATURES 64
#define MAX_HOLES 6
#define MAX_PROJECTILES 32
#define MAX_SOUND_ITEMS 32
#define MAX_PICKUPS 64
#define MAX_EVENTS 48
#define MAX_WATERS 4
#define MAX_LILIES 32
#define MAX_OBSTACLES 128
#define MAX_TOMTE_STOPS 12
#define MAX_RADE_STOPS 8
#define RING_LIGHTS 5 /* lantern men in the ring dance */
#define MAX_WRONG_PATHS 8
#define MAX_SEED_SPOTS 8
#define MAX_WINDS 8
#define MAX_STONES 8 /* Berget (stone.c) */
#define MAX_PLATES 8 /* the plates and Kullen's sound places */
#define MAX_GATES 8
#define MAX_CAVES 4
#define MAX_SHELVES 8
#define MAX_BUSHES 6 /* the chases' bushes: Lasse pushes through, Majken creeps */
#define MAX_FOGS 4 /* Tjärnen's fog banks: the platforms in them show only near a player */
#define MAX_QUAGS 4 /* Myren's gungfly on dry land: one who stands still on it sinks */
#define MAX_TRAPS 6 /* Mosslurven's traps: trip wires and the places he drops a moss ball */
#define CAVE_ROCKS 4
#define MAX_CHECKPOINTS 8
#define MAX_BONUS_SPOTS 24 /* where a bonus level's strawberries may lie */
#define MAX_WREATHS 4
/* the platform game's obstacles (core/hinder.c) */
#define MAX_MUSHROOMS 10
#define MAX_PITS 8
#define MAX_MOVERS 16
#define MAX_SEESAWS 3
#define MAX_NESTS 10
#define MAX_ROLLERS 3
#define MAX_PINES 10
#define MAX_BURROWS 3

typedef struct {
    int32_t x, y, w;
} platform_t;

/* A stretch of water where the ground is (Tjärnen): from x0 to x1, the surface WATER_BELOW
   under ground_y. */
typedef struct {
    int32_t x0, x1;
} water_t;

/* A lily pad on the water, from x to x + w. `beat` (0..2) is the beat of the bar it goes
   under on; `depth` is how far under the surface its top is now (whole units). A pad with
   beat LILY_SOFT is a quaking moss mat (Myren): it does not follow the music but sinks slowly
   under whoever stands on it, goes under, and comes up again when nobody is on it. */
#define LILY_SOFT 3
/* The dream bridge (docs/planer/PLAN_DROMBRON.md): a hölje is a pool with no bottom that nobody
   wades through. Its moss mats become LILY_MIST, mist pads that carry everyone, never sink and
   follow no beat, in Maran's dream and in the brave setting once the dream has made the bridge;
   before that they are LILY_HOLE, no pad at all (never drawn, never carrying), only the mark that
   the water is a hölje. Only the campaign makes them (campaign.c): a map has none. */
#define LILY_MIST 4
#define LILY_HOLE 5
typedef struct {
    int32_t x, w, beat;
    int32_t depth;
} lily_t;

/* Something in the stream of a ride, at distance z down it, in lane 0..2 (RIDE_LOG: all). The
   mine cart's (VEHICLE_CART): a switch (any lane: the cart takes the track Majken chose), a low
   beam over the whole tunnel (only Lasse is hit), a gap in the rails (both must hop), a vittra on
   the rails (to be scared off); a rock is a fall of stone the track ends in. */
typedef enum { RIDE_ROCK = 0, RIDE_BRANCH, RIDE_WHIRL, RIDE_LOG, RIDE_BELL, RIDE_SWITCH, RIDE_BEAM, RIDE_GAP, RIDE_VITTRA, RIDE_FENCE, RIDE_HEN, RIDE_LINE, RIDE_DROP, RIDE_KINDS } ride_thing;
/* RIDE_DROP: something from above in a lane (a branch over the barrow, a dragonfly over the
   stream, a bat in the mine): Majken shoots it away in time, or that lane is left */
typedef enum { VEHICLE_RAFT = 0, VEHICLE_CART = 1, VEHICLE_BARROW = 2, VEHICLE_BOAT = 3 } vehicle_kind;
typedef struct {
    int32_t z, lane, type;
    int32_t gone; /* a bell that was taken */
} obstacle_t;

/* A player's raft (a big lily leaf) on a ride. */
typedef struct {
    int32_t lane; /* the lane it steers for */
    fx lx; /* where it is sideways: 0 is the middle lane */
    fx h, vh; /* height of a hop, up is positive */
    int32_t duck; /* ducking (down held) */
    int32_t crash; /* steps left of a crash's gag */
    int32_t crash_type; /* what it crashed into */
    int32_t crashes, bells;
    int32_t stroke_cd; /* the boat: steps until this oar can take the next stroke */
    int32_t oar; /* the boat: steps left of the stroke the picture shows */
    int32_t last_stroke; /* the boat: the tick of this oar's last stroke, for rowing in time */
} raft_t;

/* Näcken in the meeting (encounter.c). */
typedef enum { NACK_PLAY = 0, NACK_SILENT, NACK_HURT, NACK_GIVEN, NACK_BOW } nack_phase;
typedef struct {
    int32_t phase;
    int32_t t; /* steps in this phase */
    int32_t hits;
    int32_t note_t; /* steps until the next note */
    int32_t laugh_cool; /* steps until he laughs at a key again */
    int32_t pad, pad_home; /* the pad that drifts out to him in the silence (-1: none) */
    int32_t choir[NACK_FROGS]; /* from the first hit, the frog choir: creature slots, or -1 */
    int32_t choir_away; /* steps until the frogs come up again after they dived */
    int32_t choir_tires; /* the choir kept his time once: next time it dives by itself */
} nack_t;

/* Tomten (tomte.c, Trädgården): he waits at a stop with a tip, and when the players have passed
   him he trots on to the next one. */
typedef struct {
    int32_t count; /* stops in this level; 0: no tomte */
    int32_t stop; /* the stop he stands at or walks to */
    fx x;
    int32_t dir;
    int32_t walk; /* on his way to the stop */
    int32_t t; /* steps in this state */
    int32_t stop_x[MAX_TOMTE_STOPS], tip[MAX_TOMTE_STOPS];
} tomte_t;

/* The helper (helper.c): when the players have not got on for a long while, Mosslurven's
   tit flies in,
   sits by what holds them up and says what to do; a while later it shows where, sitting on the
   spot and chirping. It is simulated in every version alike; a shell with the setting off only
   leaves it undrawn and unheard (its chirps carry HELP_PIP). */
enum { HELP_AWAY = 0, HELP_IN, HELP_TIP, HELP_SHOW, HELP_OUT };
#define HELP_PIP 0x4850 /* the arg of the helper's SFX_PIP events */
typedef struct {
    int32_t phase;
    int32_t t; /* steps in this phase */
    int32_t still; /* steps without getting on */
    fx best; /* where the lead was when they last got on: getting HELP_GOT_ON past it is getting on */
    int32_t marks; /* hits in a meeting since it began: a hit is getting on */
    int32_t tip; /* string_id shown while it sits */
    fx x, y; /* the bird */
    fx perch_x, perch_y; /* where it sits with the tip */
    fx spot_x, spot_y; /* where it shows (phase HELP_SHOW); spot_x 0: nowhere in particular */
    int32_t dir;
} helper_t;

/* The chase (chase.c, Trädgården's meeting): Mosslurven runs for the forest and throws moss
   back; a key or a cone that hits him makes him stumble and drop what he stole. */
typedef struct {
    int32_t on;
    int32_t hits;
    int32_t throw_t; /* steps until he throws again */
    int32_t stumble; /* steps left on the ground after a hit */
    int32_t in_forest; /* he reached the forest edge */
    int32_t running; /* he has set off */
    int32_t pose; /* steps of throwing pose */
} chase_t;

/* Skogsrået (rade.c, Skogen). In 2-1 she shows herself behind the players at the stops of the
   map's "rade" layer and sings: the player nearest her is drawn to her. In the meeting (2-2) she
   stands in the clearing; only steel in her hollow back counts. `face` is the way her front
   looks; her back is to the other side. */
/* Lyktgubbarnas ringdans (Myren 4-2, core/ring.c) */
typedef enum { RING_NONE = 0, RING_SHOW, RING_DANCE, RING_STOP, RING_RIGHT, RING_WRONG, RING_GIVEN } ring_phase;
typedef struct {
    int32_t meet;
    int32_t phase, t; /* ring_phase, steps in it */
    int32_t hits; /* the right one hit, so far */
    int32_t right; /* which lantern man carries the whistle */
    int32_t picked; /* the one just hit (RING_RIGHT, RING_WRONG), or -1 */
    fx base; /* the ring's turn, 256 a round */
    int32_t slot[RING_LIGHTS]; /* each lantern man's place on the ring */
    int32_t swap_a, swap_b, swap_t, next_swap; /* two changing places, or -1 */
    int32_t laugh_cool;
    int32_t dir; /* the ring's way round, 1 or -1: from the first hit it turns back now and then */
    int32_t turned; /* steps since it last turned back (for the picture and the text) */
    fx row; /* 0 in the ring, FX_ONE spread out in a row while they hover to be picked */
} ring_t;

typedef enum { RADE_AWAY = 0, RADE_RISE, RADE_SING, RADE_TURN, RADE_LISTEN, RADE_FLEE, RADE_HURT, RADE_GIVEN, RADE_GONE } rade_phase;
typedef struct {
    int32_t count; /* stops in a level; 0: none (and not the meeting) */
    int32_t meet; /* the meeting with her, one picture */
    int32_t stop; /* the stop she waits at or stands by */
    int32_t phase, t; /* rade_phase, steps in it */
    fx x;
    int32_t face; /* -1 left, 1 right */
    int32_t victim; /* the player she draws to her, or -1 */
    int32_t victim2; /* the trio's meeting, from the first hit: a second she draws at the same time, or -1 */
    int32_t free_t[NUM_PLAYERS]; /* steps a player cannot be drawn again (taken by the hand) */
    int32_t hits; /* the meeting: steel in her back */
    int32_t listen_t; /* the meeting: steps until she turns to listen to the forest */
    int32_t laugh_cool; /* steps until she laughs at steel again */
    int32_t twin; /* the meeting, after the first hit: her false twin of leaves stands across the clearing */
    fx twin_x; /* (it always looks the other way from her: one of the two backs is always free) */
    int32_t stop_x[MAX_RADE_STOPS];
} rade_t;

/* A path that looks right and leads wrong (Skogen): whoever follows it past x1 with the feet
   between y0 and y1 has walked in a ring and is back at x0 on the ground. */
typedef struct {
    int32_t x0, y0, x1, y1;
} wrong_path_t;

/* Where a giant dandelion seed stands (Skogen), and the steps until a new one has opened. */
typedef struct {
    int32_t x, y;
    int32_t regrow;
} seed_spot_t;

/* An updraft: a glider with the feet inside the box rises, towards `lift` px/s; a negative
   lift is a downdraft (Skogen 2-2), that presses a glider down towards -lift px/s. */
typedef struct {
    int32_t x0, y0, x1, y1, lift;
} wind_t;

/* Berget (core/stone.c) */
typedef struct {
    fx x, y, vx, vy; /* feet: the middle of its bottom */
    int32_t ground, thrown;
    int32_t holder; /* the player carrying it over his head, or -1 */
    int32_t goal_x; /* where the map wants it (a bot's hint), or 0 */
    int32_t bell; /* the church bell (troll.c): carried like a stone, and it rings */
    int32_t stuck; /* wedged in the rock: nobody lifts or pushes it until a belly flop beside it */
    int32_t stuck_said; /* steps until "it is stuck" may be said again */
    int32_t stuck_t; /* steps someone has been by it while wedged (STONE_HELP_TICKS) */
    fx home_x, home_y; /* where the map laid it: Berget's bonus level lays it there again each round */
} stone_t;
typedef struct {
    int32_t x0, x1, gate; /* pressed, it opens gate */
    int32_t y; /* its top: the ground, or a ledge */
    int32_t latch; /* once the gate is all the way up it stays up */
    int32_t chime; /* Kullen: a sound place, GIVES_* of its sound; ↓ there plays it (not weight) */
    int32_t rung; /* the sound place has been played: its gate rises, for good */
} plate_t;
typedef struct {
    int32_t x, top; /* a wall from top down to the ground, GATE_W wide */
    int32_t plate; /* the plate that opens it, or -1: a cliff */
    int32_t open; /* steps it has been rising: open at GATE_OPEN_TICKS */
    int32_t crack; /* a heap with a crack at its foot: half its width; Majken crawls through. 0: a plain gate */
    int32_t fence; /* a gärdesgård with its gate: only Majken's slide tackle gets under its lowest rail */
    int32_t bottom; /* a gate up on a shelf ends there (the shelf's top); 0: it reaches the ground */
} gate_t;
typedef enum { CAVE_STILL = 0, CAVE_CREAK, CAVE_FALL, CAVE_REST } cave_phase;
typedef struct {
    int32_t x0, x1, roof;
    int32_t phase, t;
    int32_t rock_x[CAVE_ROCKS];
    fx rock_y[CAVE_ROCKS], rock_vy[CAVE_ROCKS];
} cave_t;
/* A log that moves (core/hinder.c): platform `plat` slides to and fro along x (MOVER_X) or y
   (MOVER_Y), `range` px from where the map put it and back in `period` steps; or it falls under a
   foot (MOVER_FALL) and comes back. */
enum { MOVER_X = 0, MOVER_Y = 1, MOVER_FALL = 2 };
enum { FALL_STILL = 0, FALL_SHAKING, FALL_FALLING, FALL_GONE_ };
typedef struct {
    int32_t plat, kind, range, period;
    int32_t x0, y0; /* where the map put it */
    int32_t t; /* steps: the slide's place in its period, or steps in the fall's state */
    int32_t phase; /* a falling log: FALL_* */
    fx fy, vy; /* a falling log: where it is and how fast it falls */
} mover_t;
typedef struct { int32_t plat, kind, range, period; } level_mover_t;
/* A seesaw: its left half is platform `plat`, the right one `plat + 1`. tilt FX_ONE: the left half
   down, the right one up; -FX_ONE the other way. */
typedef struct {
    int32_t x, y, w, plat;
    fx tilt, want;
    int32_t thrown; /* steps since it threw somebody (only drawn) */
} seesaw_t;
typedef struct { int32_t x, y, w; } level_seesaw_t;
/* A nest box: centre x, bottom y; what it gives (NEST_*), the flower, and whether it gave it */
enum { NEST_BERRY = 0, NEST_FLOWER = 1, NEST_BERRIES = 2 };
typedef struct {
    int32_t x, y, gives, flower;
    int32_t used, bump, plat;
} nest_t;
typedef struct { int32_t x, y, gives, flower; } level_nest_t;
/* A place that sends stones rolling (Berget) */
typedef struct {
    int32_t x, every; /* steps between stones */
    int32_t t; /* steps until the next; 0: asleep */
    int32_t on; /* a stone is rolling */
    fx rx, ry, vy, turn;
    int32_t start_x; /* where it started rolling */
} roller_t;
/* A cone that falls (Skogen): it hangs at x, y */
enum { PINE_HANG = 0, PINE_SHAKING, PINE_FALLING, PINE_LYING, PINE_GROWING };
typedef struct {
    int32_t x, y, phase, t;
    fx fy, vy;
} pine_t;
typedef struct { int32_t x, y, goal_x, stuck; } level_stone_t;
typedef struct { int32_t x, top, crack, fence, bottom; } level_gate_t;
/* A shelf of rock (Berget's split ways): walked on like a platform, and nobody jumps up through it */
typedef struct { int32_t x, y, w, h; } shelf_t;
typedef struct { int32_t x0, x1, roof; } level_cave_t;

typedef enum { HORSE_GRAZE = 0, HORSE_REAR, HORSE_GALLOP, HORSE_DIVE, HORSE_GONE, HORSE_STAND } horse_state;
typedef struct {
    int32_t home; /* x where it grazes; 0: no horse in this level */
    fx x, y, vx, vy;
    int32_t phase; /* horse_state */
    int32_t t; /* steps in this state */
    int32_t rider; /* the player on its back, or -1 */
    int32_t rider2; /* the ride over the bog (Myren 4-2): the second, behind, or -1. In the trio a
                       third may sit behind them: the one with `horse` who is neither (horse_third) */
    int32_t bolt; /* over the bog: steps left of it bolting, faster than ever towards the next pool */
    int32_t bolt_next; /* steps of galloping until it may bolt (again) */
    int32_t calm; /* ↓ presses on the beat by the one in front, towards HORSE_CALM_PRESSES */
    int32_t calm_t; /* steps since the last of them */
    int32_t bolt_tip; /* the bolting was explained */
} horse_t;

/* A bonus level (bonus.c): one picture that loops, out to the right and in from the left. An
   hourglass of half a minute; midsummer strawberries come in rounds of BONUS_ROUND at spots of the
   map; a creature's touch takes no horse but knocks one's last strawberries away. Nobody can
   lose. Trädgården's: the maypole turns, and the wreaths on its arms are the platforms. */
typedef struct {
    int32_t on;
    int32_t t; /* steps left on the hourglass */
    int32_t over; /* steps since it ran out (0: still running) */
    int32_t rounds; /* whole rounds picked: a new voice in the music each */
    int32_t left; /* strawberries of this round still lying */
    int32_t next; /* steps until the next round comes (0: one is out) */
    int32_t round_t; /* steps left for this round: then the next comes anyway (no voice) */
    int32_t berries[NUM_PLAYERS]; /* picked by each, and kept */
    int32_t horses; /* spare horses won: one for every BONUS_HORSE_EVERY picked together */
    int32_t spot_count;
    int32_t spot_x[MAX_BONUS_SPOTS], spot_y[MAX_BONUS_SPOTS];
    int32_t pole_x; /* the maypole, in the middle (0: none) */
    int32_t wreath_count, wreath_first; /* the wreaths are the last platforms */
    fx turn; /* the maypole's turn, 256 a round */
    int32_t stolen_tip; /* Kullen's: the cat's thieving was explained */
} bonus_t;

/* Bergtrollet (troll.c), the meeting in Berget 5-2: one picture before Bergaporten. The troll
   stamps rocks down from the roof and rolls boulders; when it bends down and roars, the church
   bell rung close to it makes it hold its ears and back off. Three rings and it flees. */
typedef enum { TROLL_WALK = 0, TROLL_STOMP, TROLL_ROLL, TROLL_ROAR, TROLL_EARS, TROLL_FLEE } troll_phase;
typedef struct {
    int32_t on;
    int32_t phase, t; /* troll_phase, steps in it */
    int32_t hits; /* rings by its ears */
    int32_t move; /* how many moves it has made: they come in a fixed order */
    fx x; /* its feet's middle */
    int32_t face; /* -1 left, 1 right */
    int32_t laugh_cool;
    int32_t rang; /* steps since the bell last rang (for the picture), from TROLL_RING_SHOW down */
    int32_t rock_x[TROLL_ROCKS];
    fx rock_y[TROLL_ROCKS], rock_vy[TROLL_ROCKS];
    int32_t rocks; /* 1 from the stamp until they lie */
    fx boulder_x; /* the boulder rolling along the ground, while boulder is set */
    int32_t boulder;
    fx boulder_turn; /* its roll, 256 a turn (for the picture) */
    int32_t boulder2; /* from the first ring, a second boulder after the first */
    fx boulder2_x, boulder2_turn;
    int32_t vittra; /* from the first ring, a vittra after the bell: creature slot, or -1 */
    int32_t vittra_away; /* steps until she comes again after she was scared off */
    int32_t vittra_drag; /* she has the bell and drags it off */
    int32_t vittra2, vittra2_away, vittra2_drag; /* the trio, from the first ring: a second vittra, the same */
} troll_t;

/* Mot soluppgången (kulle.c), 6-3: Mosslurven hides in the piles round his nest on the top of
   Kullen. Frightened out, he dashes to the pile furthest on the other side, into the arms of the
   one waiting there. Three times almost, and he sits down, tired. */
typedef enum { KULLE_HIDE = 0, KULLE_PEEK, KULLE_RUN, KULLE_SLIP, KULLE_SIT,
               KULLE_SAD, KULLE_WRONG, KULLE_MELODY, KULLE_GIVE, KULLE_DANCE } kulle_phase; /* from SAD: the finale */
enum { GIFT_BOUQUET = 0, GIFT_HORSE, GIFT_NOTES, KULLE_GIFTS }; /* the three gifts; only the tune is right */
/* the guests at the feast: four dance in the ring, Näcken plays and Bergtrollet stamps */
enum { GUEST_TOMTE = 0, GUEST_RADE, GUEST_LYKT0, GUEST_LYKT1, GUEST_NACK, GUEST_TROLL, KULLE_GUESTS };
typedef struct {
    int32_t on;
    int32_t phase, t; /* kulle_phase, steps in it */
    int32_t pile; /* the pile he is in (or last was) */
    int32_t target; /* the pile he runs for */
    int32_t from; /* the player who frightened him out */
    int32_t catcher; /* the player who almost had him */
    int32_t hits; /* times almost caught */
    int32_t peeks;
    int32_t stand[NUM_PLAYERS]; /* steps each has stood by his pile */
    /* the finale: the gifts on the top, who carries each (-1: none), and the one given */
    int32_t gift_home[KULLE_GIFTS], gift_holder[KULLE_GIFTS];
    fx gift_x[KULLE_GIFTS];
    int32_t gift_cool[NUM_PLAYERS]; /* steps until that player may pick up another */
    int32_t given; /* the gift he got (KULLE_WRONG on), or -1 */
    int32_t tries; /* wrong gifts given */
} kulle_t;

/* Shared by players and Mosslurven: position is the feet, y grows downward. */
typedef struct {
    fx x, y, vx, vy;
    int32_t dir; /* -1 left, 1 right */
    int32_t ground;
    int32_t hold; /* steps a direction has been held */
    int32_t type; /* char_type */
    int32_t landed; /* set on the step the body lands, with the landing speed (fx) */
    int32_t wade; /* over water it wades this many px under the surface (0: it falls in) */
    int32_t coast; /* in the air the speed is kept, not steered (thrown) */
    int32_t coyote; /* players: steps left in which a jump still works after leaving the ground */
    int32_t jbuf; /* players: steps left in which a jump pressed in the air is made on landing */
    int32_t glide; /* players: gliding under a seed this step (2: Lasse carrying Majken) */
    int32_t spring; /* landed on a fly agaric this step: its index + 1 (players_step throws one up) */
} body_t;

typedef struct {
    body_t b;
    int32_t horses; /* dalahästar left */
    int32_t hurt; /* steps of knockback and blinking */
    int32_t grace; /* of hurt, the steps that are only the bubble letting go (BUBBLE_GRACE): safe from a knock,
                      but not knocked: one steers, lifts and picks up as ever (hurt > grace is a real knock) */
    int32_t cool; /* steps until the next attack */
    int32_t attack; /* steps of throw or shoot pose */
    int32_t blow; /* steps of dandelion pose */
    int32_t slide; /* steps of slide tackle */
    int32_t pound; /* falling in a belly flop */
    int32_t prev_input;
    int32_t outside; /* steps outside the picture */
    int32_t bubble; /* floating back to the other player */
    int32_t resting; /* out of horses: steps left catching one's breath, out of the game */
    int32_t riding; /* Majken: sitting on Lasse's shoulders */
    int32_t remount; /* Majken: steps until she can sit down on him again */
    int32_t wading; /* Lasse: in deep water, carrying her (or still on his way out) */
    int32_t horse; /* riding Bäckahästen */
    int32_t seed; /* steps left carrying a giant dandelion seed */
    int32_t push; /* Majken: steps she has been leaning on a stone (she pushes it after STONE_PUSH_DELAY) */
    int32_t crawl; /* Majken: crawling (↓ on the ground, and always under a heap) */
    int32_t shoved; /* steps until the dawn light at the picture's edge can cost another flower */
    int32_t still; /* steps standing still on the ground with nothing overhead: the owl watches */
    int32_t stuck; /* steps left climbing out of a badger's hole (or a quag) */
    int32_t sink; /* steps stood still on a quag (Myren's dry gungfly) */
    int32_t hole_out; /* the hole just climbed out of, + 1: it does not catch again while still over it */
    int32_t idle; /* steps stood still on the ground with no keys held: after a while one sits down */
    int32_t regen; /* the easy setting: steps unhurt towards a horse coming back (EASY_REGEN) */
    int32_t stride; /* footsteps (mood.c): distance walked since the last one, fx */
    int32_t fear_cool; /* steps before a väsen close in front frightens this one again */
    int32_t burrow; /* in a burrow: its index + 1 (hidden, under the ground, on the way to its end) */
    int32_t burrow_t; /* steps in it */
    int32_t stomps; /* väsen landed on in a row, without touching the ground (only counted) */
} player_t;

typedef struct {
    body_t b;
    int32_t slip; /* steps of leaping away */
    int32_t wait; /* steps spent waiting for the players */
    int32_t tired; /* steps left out of breath after a leap away */
    int32_t drop_cool; /* steps until "Nästan!" may drop a stolen sound again */
    int32_t scare_cool;
    int32_t scare; /* steps of scared pose */
    int32_t escaped; /* gone in the mist at the end of the level */
    int32_t ending; /* 0 chase, 1 waiting at the catch point, 2 slipping away */
    int32_t ending_t; /* steps since he slipped away */
    int32_t catcher; /* the player who almost had him */
    int32_t hide; /* steps hidden in the moss, peeking out (0: not hiding) */
    int32_t sink; /* steps sinking into the moss at the end (0: not yet) */
} moss_t;

typedef enum { CREATURE_VITTRA = 0, CREATURE_FROG = 1, CREATURE_CROW = 2, CREATURE_WISP = 3, CREATURE_CAT = 4, CREATURE_BADGER = 5, CREATURE_OWL = 6, CREATURE_VATTE = 7, CREATURE_MAGPIE = 8, CREATURE_KINDS } creature_type;

/* How the small creatures move, and what they are (actors.c, CREATURE_DEFS). A new small
   creature is a row in the table and, if it moves in a new way, one more `move`. The meetings
   and the big creatures (Näcken, skogsrået, Tomten) are files of their own. */
typedef enum {
    MOVE_PATROL = 0, /* to and fro along its log, or VITTRA_GROUND_RANGE on the ground */
    MOVE_HOP, /* hops now and then, back towards home when too far */
    MOVE_WAVE, /* flies to and fro in a wave around its height */
    MOVE_HOVER, /* hangs in the air and draws a slow figure eight around its place (the will-o'-wisp) */
    MOVE_CHASE, /* runs after the nearest player on the ground, and now and then sits (Tomtens katt) */
    MOVE_DIG, /* ambles to and fro on the ground and now and then digs a hole in it (the badger) */
    MOVE_PERCH /* sits on a branch and dives at whoever stands still below it (the owl) */
} creature_move;

typedef struct {
    int32_t move; /* creature_move */
    int32_t flies; /* in the air: a horse runs under it, a cone also knocks it away, and the
                      computer player looks out for it at head height */
    int32_t light; /* only light (the will-o'-wisp): steel, cones, stones, a belly flop and a slide
                      go straight through it; only the dandelion's seeds put it to sleep */
} creature_def;

/* the owl, in its creature's hop */
enum { OWL_PERCHED = 0, OWL_WARNING = 1, OWL_DIVING = 2, OWL_RISING = 3 };
extern const creature_def CREATURE_DEFS[CREATURE_KINDS];
#define CREATURE_FLIES(e) (CREATURE_DEFS[(e)->type].flies)
#define CREATURE_LIGHT(e) (CREATURE_DEFS[(e)->type].light)
typedef enum { STUN_NONE = 0, STUN_FALL = 1, STUN_SLEEP = 2 } stun_kind;

typedef struct {
    int32_t active;
    int32_t type;
    fx x, y, vx, vy;
    fx base_y, home_x;
    int32_t platform; /* index or -1 */
    int32_t dir;
    int32_t t; /* steps alive, drives the crow's wave */
    int32_t hop; /* frog: steps on the ground since the last hop */
    int32_t stun;
    int32_t stun_kind;
    int32_t gone; /* scared away, falling off screen */
    int32_t held; /* moved by a meeting (the troll's vittra, Näcken's frogs), not by its kind */
    int32_t wait; /* owl: steps left of what it is doing; hop says what: OWL_PERCHED .. OWL_RISING */
} creature_t;

typedef enum { PROJ_KEY = 0, PROJ_CONE = 1 /* (none any more; the numbers stay for the drawings) */, PROJ_SEED = 2, PROJ_NOTE = 3, PROJ_MOSS = 4, PROJ_WAVE = 5 } proj_type;

typedef struct {
    int32_t active;
    int32_t type;
    int32_t owner; /* player index */
    fx x, y, vx, vy;
    int32_t t;
    int32_t life; /* seeds only */
    int32_t lead; /* a dandelion puff's lead seed: it hits what a shot hits */
} projectile_t;

/* The stolen sounds. What Mosslurven drops follows the region (sound_kind_here); the church bell
   is the one he loses at the end of Berget 5-1, to be rung against the mountain troll. */
typedef enum { SOUND_BELL = 0, SOUND_WHISTLE = 1, SOUND_COWBELL = 2, SOUND_CHURCHBELL = 3, SOUND_LUR = 4, SOUND_KINDS } sound_kind;

typedef struct {
    int32_t active;
    int32_t kind;
    fx x, y, vx, vy;
    int32_t t;
} sound_item_t;

typedef enum { PICKUP_FLOWER = 0, PICKUP_BERRY = 1 } pickup_kind;
enum {
    FLOWER_PRASTKRAGE = 0, FLOWER_RODKLOVER, FLOWER_BLAKLOCKA, FLOWER_MIDSOMMARBLOMSTER,
    FLOWER_HUMLEBLOMSTER, FLOWER_KRAKVICKER, FLOWER_KARINGTAND
};

typedef struct {
    int32_t active;
    int32_t kind;
    int32_t flower;
    fx x, y;
} pickup_t;

typedef enum {
    EV_TEXT = 0, /* id: string_id shown at x, y; arg 1 adds STR_ALREADY_HAVE */
    EV_SOUND, /* id: sound_effect */
    EV_SHAKE, /* arg: strength */
    EV_SHOCKWAVE, /* at x, y */
    EV_WATCH, /* at x, y */
    EV_DAWN, /* the night ran out */
    EV_CLEAR, /* the level is done */
    EV_LOST, /* both players ran out of horses */
    EV_SPLASH /* someone fell in the water at x, y (the surface) */
} event_type;

typedef enum {
    SFX_JUMP = 0, SFX_THROW, SFX_SHOOT, SFX_POUND, SFX_WATCH, SFX_BLOW, SFX_SLIDE,
    SFX_STUN, SFX_SCARE, SFX_HURT, SFX_ALMOST, SFX_FLOWER, SFX_BERRY, SFX_SOUND_FOUND,
    SFX_ALL_FLOWERS, SFX_SPLASH, SFX_PIP, SFX_NEIGH, SFX_SING, SFX_BELL, SFX_ROAR,
    SFX_JINGLE, SFX_COWBELL, SFX_FIDDLE, SFX_WHISTLE, SFX_LUR, /* Kullen's sound places, one per instrument */
    SFX_SWITCH, SFX_RAIL, SFX_CLATTER, SFX_SUNRISE, SFX_SNEEZE, SFX_TUMBLE,
    SFX_KNOCK, SFX_GIGGLE, SFX_RUSTLE, /* the title screen: knuckles on the glass, Mosslurven's titter, the moss */
    SFX_HOOT, /* the owl, before it dives */
    SFX_OAR, /* an oar's stroke in the tjärn */
    /* footsteps (mood.c): on grass, stone, wood, moss and in water */
    SFX_STEP_GRASS, SFX_STEP_STONE, SFX_STEP_WOOD, SFX_STEP_MOSS, SFX_STEP_WATER,
    SFX_MOOD_CHEER, SFX_MOOD_FEAR, /* the music follows the mood: a new flower, a väsen close in front */
    SFX_COUNT
} sound_effect;

typedef struct {
    int32_t type, id, arg;
    fx x, y;
} game_event;

typedef struct {
    /* level, copied in at init so the state stands alone */
    int32_t level_length;
    int32_t ground_y;
    int32_t platform_count;
    platform_t platforms[MAX_PLATFORMS];
    int32_t water_count;
    water_t waters[MAX_WATERS];
    int32_t lily_count;
    lily_t lilies[MAX_LILIES];

    /* a ride (LEVEL_RIDE): the stream carries both rafts forward together */
    int32_t ride;
    fx ride_z;
    int32_t ride_end; /* steps since the end of the stream */
    raft_t rafts[NUM_PLAYERS];
    fx ride_moss_lx;
    int32_t ride_moss_lane;
    int32_t ride_chase; /* how near the one behind is (a fox, a näck, a vittra): 0..RIDE_CHASE_FULL */
    int32_t obstacle_count;
    obstacle_t obstacles[MAX_OBSTACLES];
    int32_t ride_cart; /* one vehicle for both: the mine cart (VEHICLE_CART) or the wheelbarrow */
    int32_t ride_barrow; /* the wheelbarrow down the hill (VEHICLE_BARROW): Lasse pushes, Majken sits in it */
    int32_t cart_choice; /* the track Majken chose at the next switch: -1 left, 0 straight, 1 right */
    int32_t ride_boat; /* the rowing boat over the tjärn (VEHICLE_BOAT): Lasse at the left oar, Majken at the right */
    fx boat_v, boat_vx; /* the boat's speed forward and sideways, from the strokes */
    int32_t boat_in_time; /* strokes taken in time together, for the tip */

    /* a meeting (LEVEL_ENCOUNTER): Näcken */
    int32_t encounter;
    nack_t nack;

    /* Bäckahästen (horse.c) */
    horse_t horse;

    tomte_t tomte;
    helper_t helper;
    int32_t post_count, post_x[MAX_CHECKPOINTS]; /* the level's lantern posts (a rest by a lit one) */
    chase_t chase;
    rade_t rade;
    ring_t ring;
    int32_t wrong_count;
    wrong_path_t wrongs[MAX_WRONG_PATHS];
    int32_t seed_count;
    seed_spot_t seeds[MAX_SEED_SPOTS];
    int32_t wind_count;
    wind_t winds[MAX_WINDS];
    /* a dark level (Myren, bog.c): the lantern lies at lantern_x, lantern_y or is carried by
       player lantern_holder; -2: no lantern in this level */
    int32_t dark;
    int32_t lantern_holder;
    fx lantern_x, lantern_y;
    int32_t lantern_left_by; /* who set it down, until they have walked away from it; or -1 */
    /* Berget (stone.c) */
    int32_t stone_count, stone_lifted;
    int32_t chimes; /* Kullen: GIVES_* of the sound places played, the instruments heard */
    fx scroll; /* the dawn chase: the picture moves on this much a step once he runs; 0 elsewhere */
    stone_t stones[MAX_STONES];
    int32_t plate_count;
    plate_t plates[MAX_PLATES];
    int32_t gate_count;
    gate_t gates[MAX_GATES];
    int32_t cave_count;
    cave_t caves[MAX_CAVES];
    int32_t shelf_count;
    shelf_t shelves[MAX_SHELVES];
    int32_t bush_count;
    int32_t bush_x0[MAX_BUSHES], bush_x1[MAX_BUSHES];
    int32_t bush_shake[MAX_BUSHES]; /* steps left of it swaying after Lasse pushed through */
    int32_t bush_tip; /* the bushes were explained */
    int32_t fog_count;
    int32_t fog_x0[MAX_FOGS], fog_x1[MAX_FOGS];
    int32_t fog_tip; /* the fog was explained */
    int32_t quag_count;
    int32_t quag_x0[MAX_QUAGS], quag_x1[MAX_QUAGS];
    int32_t quag_tip; /* the quags were explained */
    int32_t vatte_tip; /* a cone glanced off a curled vätte: explained */
    int32_t magpie_tip; /* a magpie took a flower: explained */
    /* Mosslurven's traps (fas 3): a trip wire across the path (kind 0), or a place where he drops
       a moss ball as he runs past (kind 1); state: wire 1 taut, 0 snapped or shot off; ball 0 not
       yet dropped, > 0 steps the moss mat has lain, -1 gone again */
    int32_t trap_count;
    int32_t trap_x[MAX_TRAPS], trap_kind[MAX_TRAPS], trap_state[MAX_TRAPS];
    int32_t trap_tip; /* bit 0 the wire, bit 1 the moss ball explained */
    bonus_t bonus;
    troll_t troll;
    kulle_t kulle;

    /* the platform game's obstacles (core/hinder.c) */
    int32_t log_count; /* the map's own logs: the platforms before the shelves, boxes and seesaws */
    int32_t mush_count;
    int32_t mush_x[MAX_MUSHROOMS], mush_y[MAX_MUSHROOMS], mush_squash[MAX_MUSHROOMS];
    int32_t pit_count;
    int32_t pit_x0[MAX_PITS], pit_x1[MAX_PITS];
    int32_t mover_count;
    mover_t movers[MAX_MOVERS];
    int32_t seesaw_count;
    seesaw_t seesaws[MAX_SEESAWS];
    int32_t nest_count;
    nest_t nests[MAX_NESTS];
    int32_t roller_count;
    roller_t rollers[MAX_ROLLERS];
    int32_t pine_count;
    pine_t pines[MAX_PINES];
    int32_t burrow_count;
    int32_t burrow_x0[MAX_BURROWS], burrow_x1[MAX_BURROWS], burrow_berries[MAX_BURROWS], burrow_looted[MAX_BURROWS];
    int32_t hinder_tips; /* HTIP_* bits: what has been explained */

    int32_t tick;
    rng_t rng;

    int32_t player_count; /* players in the level: 2, or 3 with PAIR_ALL; the place after them is empty */
    player_t players[NUM_PLAYERS];
    moss_t moss;
    creature_t creatures[MAX_CREATURES];
    /* the badger's holes in the ground: centre x in px, and steps since dug (0: no hole) */
    int32_t hole_x[MAX_HOLES], hole_age[MAX_HOLES];
    int32_t hole_tips; /* 1: the holes were explained; 2: filling one was praised */
    int32_t owl_tip; /* the owl was explained */
    int32_t learn_tips; /* Trädgården teaches the first time (docs/planer/PLAN_MENY.md): bit 1 a horse lost, bit 2 a flower */
    projectile_t projectiles[MAX_PROJECTILES];
    sound_item_t sound_items[MAX_SOUND_ITEMS];
    pickup_t pickups[MAX_PICKUPS];

    int32_t flowers; /* bitmask of FLOWER_* picked */
    int32_t bouquet; /* BONUS_FLOWERS kinds were picked in this level (it opens the region's bonus level) */
    int32_t spare; /* spare horses won in the bonus levels: one comes running to a player out of horses */
    int32_t sounds_found;
    /* what the shells keep as records of the level (records.h); only counted, never read by the rules */
    int32_t level_id; /* LEVELS[].id, set by the campaign; 0: a bonus level or none */
    int32_t flowers_seen; /* every kind picked in this level (`flowers` starts over with a full bouquet) */
    int32_t sounds_dropped, sounds_here; /* stolen sounds Mosslurven dropped in this level, and picked up */
    /* the hidden music box (secret.c): reached only together, it shows a page of Mosslurven */
    int32_t secret_x; /* px; 0: none in this level */
    int32_t secret_found; /* 1: reached in this step (the campaign shows the page), 2: done */
    int32_t easy; /* the easy setting (for small children): see EASY_* in tuning.h */
    int32_t night; /* steps gone of this region's night; night_full: the trail goes cold */
    int32_t night_full; /* this region's night in steps (REGION_NIGHT_S) */
    int32_t night_region; /* 1..6: which sixth of the clock face */
    int32_t dawn; /* the night ran out */
    int32_t catch_x; /* where Mosslurven waits at the end of the level */
    int32_t cleared; /* the level is done */
    int32_t lost; /* both players ran out of horses: the level starts over */
    int32_t split; /* network play: each player has a picture of their own (see game_view_target) */
    fx camera_x;
    /* Maran (mara.c) */
    int32_t mara_ok; /* the campaign lets her come in this level */
    int32_t mara_t; /* steps both have stood still on the ground */
    int32_t mara_glimpse; /* steps left of her shadow galloping past once, early, as a hint; 0: none */
    int32_t mara_glimpsed; /* that hint has been seen in this level */
    int32_t mara_rides; /* she came: the campaign starts the dream */
    int32_t dream; /* this is her dream: the level mirrored, Mosslurven behind */
    int32_t dream_t;
    int32_t dream_end; /* DREAM_CAUGHT or DREAM_REACHED: the campaign wakes them */

    /* events produced by the last step, read by the shell */
    int32_t event_count;
    game_event events[MAX_EVENTS];
} game_state;

/* Level data as loaded by level.c (see docs/LEVEL_FORMAT.md). */
typedef enum { LEVEL_PLATFORM = 0, LEVEL_RIDE = 1, LEVEL_ENCOUNTER = 2, LEVEL_CHASE = 3, LEVEL_RADE = 4, LEVEL_RING = 5, LEVEL_BONUS = 6, LEVEL_TROLL = 7, LEVEL_KULLE = 8 } level_kind;
typedef struct {
    int32_t type;
    int32_t x, y;
    int32_t platform;
} level_creature;

typedef struct {
    int32_t kind, flower, x, y;
} level_pickup;

typedef struct {
    int32_t length, ground_y;
    int32_t region, background;
    int32_t kind; /* level_kind */
    int32_t catch_x; /* where the near-capture happens */
    int32_t vehicle; /* a ride's: vehicle_kind */
    int32_t scroll; /* a chase whose picture moves on by itself (Kullen 6-2): its speed, px/s, or 0 */
    int32_t spawn_x[3]; /* lasse, majken, mosslurven */
    int32_t horse_x; /* where Bäckahästen grazes; 0: none */
    int32_t platform_count;
    platform_t platforms[MAX_PLATFORMS];
    int32_t creature_count;
    level_creature creatures[MAX_CREATURES];
    int32_t pickup_count;
    level_pickup pickups[MAX_PICKUPS];
    int32_t water_count;
    water_t waters[MAX_WATERS];
    int32_t lily_count;
    lily_t lilies[MAX_LILIES];
    int32_t obstacle_count;
    obstacle_t obstacles[MAX_OBSTACLES];
    int32_t tomte_count;
    int32_t tomte_x[MAX_TOMTE_STOPS], tomte_tip[MAX_TOMTE_STOPS];
    int32_t rade_count;
    int32_t rade_x[MAX_RADE_STOPS];
    int32_t wrong_count;
    wrong_path_t wrongs[MAX_WRONG_PATHS];
    int32_t seed_count;
    seed_spot_t seeds[MAX_SEED_SPOTS];
    int32_t wind_count;
    wind_t winds[MAX_WINDS];
    int32_t check_count; /* lanterns along the level: where a game over starts again (campaign.c) */
    int32_t check_x[MAX_CHECKPOINTS];
    int32_t dark; /* the night is dark here: only the lantern lights it (Myren) */
    int32_t lantern_x, lantern_y; /* where the lantern lies at the start (a dark level) */
    int32_t stone_count;
    level_stone_t stones[MAX_STONES];
    int32_t plate_count;
    plate_t plates[MAX_PLATES];
    int32_t gate_count;
    level_gate_t gates[MAX_GATES];
    int32_t cave_count;
    level_cave_t caves[MAX_CAVES];
    int32_t shelf_count;
    shelf_t shelves[MAX_SHELVES];
    int32_t bush_count;
    int32_t bush_x0[MAX_BUSHES], bush_x1[MAX_BUSHES];
    int32_t fog_count;
    int32_t fog_x0[MAX_FOGS], fog_x1[MAX_FOGS];
    int32_t quag_count;
    int32_t quag_x0[MAX_QUAGS], quag_x1[MAX_QUAGS];
    int32_t trap_count;
    int32_t trap_x[MAX_TRAPS], trap_kind[MAX_TRAPS];
    /* the platform game's obstacles (core/hinder.c) */
    int32_t mush_count;
    int32_t mush_x[MAX_MUSHROOMS], mush_y[MAX_MUSHROOMS];
    int32_t pit_count;
    int32_t pit_x0[MAX_PITS], pit_x1[MAX_PITS];
    int32_t mover_count;
    level_mover_t movers[MAX_MOVERS];
    int32_t seesaw_count;
    level_seesaw_t seesaws[MAX_SEESAWS];
    int32_t nest_count;
    level_nest_t nests[MAX_NESTS];
    int32_t roller_count;
    int32_t roller_x[MAX_ROLLERS], roller_every[MAX_ROLLERS];
    int32_t pine_count;
    int32_t pine_x[MAX_PINES], pine_y[MAX_PINES];
    int32_t burrow_count;
    int32_t burrow_x0[MAX_BURROWS], burrow_x1[MAX_BURROWS], burrow_berries[MAX_BURROWS];
    int32_t holje; /* bit k: waters[k] is a hölje, a pool with no bottom (Myren 4-1; PLAN_DROMBRON.md) */
} level_t;

/* level.c: parse a binary level. Returns 0 on success. */
int level_load(level_t *out, const uint8_t *data, size_t size);

/* What carries over from one level to the next (see campaign.h). */
typedef struct {
    int32_t night; /* steps of the night gone */
    int32_t sounds; /* stolen sounds found */
    int32_t split; /* game_state.split */
    int32_t spare; /* game_state.spare */
    int32_t easy; /* game_state.easy */
    int32_t pair; /* the figures who play (PAIR_*, figure.h); 0: Lasse and Majken */
} carry_t;

/* figure.c: player idx's figure can `what` (CAN_*, KIT_*) */
int player_can(const game_state *s, int idx, uint32_t what);
/* the player whose figure can `what`, or -1 */
int who_can(const game_state *s, uint32_t what);
/* the player with the bigger figure (the first if they are as big) */
int big_one(const game_state *s);

/* game.c: who "the other" is. A place at player_count or beyond is not in the level. */
/* the other player when there is only one other; with three, the nearest of the others */
int player_other(const game_state *s, int k);
/* the other player nearest to player k (the first in order if two are as near) */
int player_nearest(const game_state *s, int k);
/* every player in the level is resting (out of horses) */
int players_all_resting(const game_state *s);
/* the player furthest to the right (the first in order if they stand together) */
int player_front(const game_state *s);
/* the player furthest to the left (the first in order if they stand together) */
int player_back(const game_state *s);
/* Fas 2, the platform levels with three. With two each answers as player_other did. */
/* the one who carries player k on the shoulders (with three: the one who can carry) */
int player_carrier(const game_state *s, int k);
/* the one riding on player k's shoulders, or -1 */
int player_rider(const game_state *s, int k);
/* where player k floats in a bubble: the nearest of the others who is there (not resting, in a
   bubble or a burrow), one ahead before one behind; -1 if nobody is (only with three) */
int player_ahead(const game_state *s, int k);
/* whom player k, catching its breath, comes along with: the nearest who is not resting */
int player_helper(const game_state *s, int k);
/* the middle of the players in the picture: of the first and the last; with three, those in a
   bubble or resting are not counted (unless all are) */
fx players_mid_x(const game_state *s);

/* game.c */
void game_init(game_state *s, const level_t *level, uint32_t seed);
fx game_seen_left(const game_state *s); /* the Mac's picture: see game.c */
fx game_seen_left_of(fx camera_x);
/* Where player `me`'s own picture should be (network play); the shared camera otherwise. */
fx game_view_target(const game_state *s, int me);
void game_init_carry(game_state *s, const level_t *level, uint32_t seed, const carry_t *carry);
/* in: one input for each player in the level (player_count of them) */
void game_step(game_state *s, const input_t *in);
uint32_t game_hash(const game_state *s);
uint32_t game_selftest(const level_t *level, uint32_t seed, int32_t steps);
int game_night_percent(const game_state *s); /* of the whole night, for the clock face */
int game_night_permille(const game_state *s);
int game_region_night_percent(const game_state *s); /* of this region's night */
int32_t region_night_full(int region); /* a region's night in steps */
string_id game_night_label(const game_state *s);
string_id game_hud_message(const game_state *s);
/* the same, but the helper's tip first while it sits there (help: the setting "Hjälp när vi fastnar") */
string_id game_hud_message_help(const game_state *s, int help);
void game_emit(game_state *s, int32_t type, int32_t id, int32_t arg, fx x, fx y);

/* physics.c */
const char_tuning *body_tuning(const body_t *b);
void body_init(body_t *b, int32_t type, fx x, fx y);
/* returns 1 if the body jumped this step */
int body_step(game_state *s, body_t *b, int move, int want_jump);
int body_on_platform(const game_state *s, const body_t *b);
/* the water under x, or -1 */
int over_water(const game_state *s, fx x);
/* 1 if water w is a hölje: it has a mist pad or the mark of one (LILY_MIST, LILY_HOLE) */
int water_holje(const game_state *s, int w);
/* How far under the surface a pad on `beat` is at `tick`, and whether it trembles: the
   pads follow the music's beat, so this is known ahead (the computer player uses that). */
int32_t lily_depth(int32_t tick, int32_t beat);
int hole_at(const game_state *s, fx x); /* the badger's hole at x, or -1 */
void holes_fill(game_state *s, fx x, int32_t reach); /* a belly flop at x fills the holes within reach */
void holes_step(game_state *s); /* players falling into them */
void owls_watch(game_state *s);
void bushes_step(game_state *s);
void quags_step(game_state *s); /* Myren's gungfly on dry land: standing still sinks one */
int quag_at(const game_state *s, fx x); /* the quag at x, or -1 */
void traps_step(game_state *s); /* Mosslurven's trip wires and moss balls */
void traps_shot(game_state *s, fx x, fx y); /* a cone at x, y shoots off a wire it hits */
int vatte_curled(const creature_t *e); /* Berget's vätte, curled up into a stone */
void fog_step(game_state *s); /* Tjärnen's fog: its tip, the first time one walks into it */
int fog_hides(const game_state *s, fx x); /* is x in a fog bank, further than FOG_SEE from both players? */ /* Lasse pushes through a bush; Majken creeps through it */ /* who has stood still under the open sky, and for how long */
int32_t lily_tempo(const game_state *s, const lily_t *l); /* 2: the pad goes twice the beat */
int lily_trembles(const game_state *s, const lily_t *l);
void lilies_step(game_state *s);
int body_wading(const game_state *s, const body_t *b); /* Mosslurven in the water */

/* ride.c: the ride levels */
void ride_init(game_state *s, const level_t *lv);
void ride_step(game_state *s, const input_t *in);
fx ride_lane_x(int32_t lane); /* the middle of a lane, sideways */
int ride_seat(const game_state *s, int n); /* who sits in seat n: 0 the biggest, 1 the next, 2 the third (-1 for a pair) */

/* encounter.c: the meeting with Näcken */
void encounter_init(game_state *s);
void encounter_step(game_state *s);

/* tomte.c */
void tomte_init(game_state *s, const level_t *lv);
void tomte_step(game_state *s);
string_id tomte_tip(const game_state *s); /* the tip shown now, or STR_NONE */
/* helper.c */
void helper_step(game_state *s);
/* mood.c: footsteps and the mood notes */
void mood_step(game_state *s);
/* secret.c */
int32_t secret_x_for(int32_t level_id); /* 0: the level has none */
void secret_step(game_state *s);
string_id helper_tip(const game_state *s); /* the helper's tip while it sits, or STR_NONE */
/* 1 when player k sits down: resting a while by a lit lantern post, or stood still long (only drawn) */
int player_sits(const game_state *s, int k);

/* chase.c */
void chase_init(game_state *s);
void chase_step(game_state *s);
void chase_hit(game_state *s); /* a key or a cone hit Mosslurven */

/* rade.c: Skogsrået, and the paths that lead wrong */
void rade_init(game_state *s, const level_t *lv);
void rade_step(game_state *s);
/* the way a player she draws to her must walk (-1, 1), or 0 if she does not */
int rade_lure(const game_state *s, int idx);
/* steel or a cone at x, y from player `owner`; returns 1 if it hit her (the projectile is spent) */
int rade_hit(game_state *s, fx x, fx y, int owner);
void wrong_paths_step(game_state *s, const fx old_x[NUM_PLAYERS]);
int rade_meeting(const game_state *s); /* the meeting: one picture, like Näcken's */
void ring_init(game_state *s, const level_t *lv);
void ring_step(game_state *s);
int ring_hit(game_state *s, fx x, fx y, int owner); /* steel or a cone at x, y: 1 if it met a lantern man */
void ring_light(const game_state *s, int i, fx *x, fx *y); /* where lantern man i is */
int ring_whistle(const game_state *s, int i); /* lantern man i carries a whistle (the trio: two do) */
int ring_revealed(const game_state *s, int i); /* in the lantern's light: his face shows */
int ring_meeting(const game_state *s);

/* bog.c: the dark and the lantern (Myren) */
void lantern_init(game_state *s, const level_t *lv);
void lantern_step(game_state *s);
void lantern_put_down(game_state *s, int idx);
int lantern_held(const game_state *s, int idx);

/* seed.c: the giant dandelion seeds and the updrafts */
void stones_init(game_state *s, const level_t *lv);
void stones_step(game_state *s);

/* bonus.c */
void bonus_init(game_state *s, const level_t *lv);
void bonus_step(game_state *s); /* before the players move: the wreaths carry who stands on them */
void bonus_berry(game_state *s, int idx, pickup_t *f); /* player idx picked strawberry f */
void bonus_hurt(game_state *s, int idx);
int bonus_lit(const game_state *s); /* Skogen's bonus level: are the strawberries showing (on the beat)? */
void bonus_stolen(game_state *s, pickup_t *f); /* Kullen's: the cat took a strawberry of the round */ /* a creature touched player idx */
void bonus_rain(game_state *s, int32_t x0, int32_t x1); /* Kullen's: a shelf over x0..x1 came down */
int32_t bonus_wreath_x(const game_state *s, int i, int32_t ahead); /* wreath i's left edge `ahead` steps from now */
void troll_init(game_state *s);
void troll_step(game_state *s);
void troll_ring(game_state *s, fx x); /* the bell rang at x */
int troll_bell_hit(game_state *s, fx x, fx y); /* steel or a cone at x, y: rings the bell if it is there */
int troll_bell(const game_state *s); /* the bell's stone, or -1 */
fx game_wrap(const game_state *s, fx x); /* in a bonus level x is taken round the loop */
fx game_dx(const game_state *s, fx a, fx b); /* a - b, the short way round in a bonus level */
int stone_held(const game_state *s, int idx);
int on_held_stone(const game_state *s, int idx); /* standing on a stone the other holds up */
void stones_slide_into(game_state *s, fx x, fx y, int no_key); /* a slide tackle into a wedged stone (no key among them, or STONE_HELP_TICKS) */
void stone_drop(game_state *s, int idx);
input_t stone_hands(game_state *s, int idx, input_t k, int32_t prev);
fx stone_landing(const game_state *s, const stone_t *self, const body_t *who, fx x, fx old_y, fx y); /* a stone top landed on, or 0 */
void stone_push(game_state *s, int idx, int move, fx old_x);
int body_on_stone(const game_state *s, const body_t *b);
int gate_closed(const game_state *s, int g);
int gates_block(const game_state *s, fx *x, fx y, fx old_x, int32_t hw, int low);
int under_crack(const game_state *s, fx x);
int crack_between(const game_state *s, fx a, fx b);
int chime_ring(game_state *s, int idx);
void chase_dawn(game_state *s);
void kulle_init(game_state *s);
void kulle_step(game_state *s);
void kulle_flush(game_state *s, int who);
int kulle_gift_held(const game_state *s, int idx); /* the gift player idx carries, or -1 */
/* The feast (KULLE_DANCE): where guest i (GUEST_*) is, the way it faces (1 right, -1 left) and
   whether it is in front of the maypole. 0 when there is no feast. Only for drawing: the same
   on every platform, and nothing in the rules depends on it. */
int kulle_guest(const game_state *s, int i, int32_t *x, int32_t *dir, int32_t *front);
int kulle_flee_to(const game_state *s, int at, fx from_x); /* the pile he dashes for (kulle_piles) */
int kulle_pile_x(int i);
int kulle_piles(const game_state *s); /* a pair's three, the trio's five */
void cave_disturb(game_state *s, fx x, fx y);
int in_cave(const game_state *s, fx x); /* the cave over x, or -1 */
void seeds_init(game_state *s, const level_t *lv);
void seeds_step(game_state *s);
void seed_let_go(game_state *s, int idx);
int seed_carried(const game_state *s, int idx); /* glides under a seed (Lasse also under hers) */
int in_wind(const game_state *s, const body_t *b); /* the updraft the feet are in, or -1 */

/* hinder.c: the platform game's obstacles */
enum { HTIP_STOMP = 1, HTIP_MUSH = 2, HTIP_PIT = 4, HTIP_FALL = 8, HTIP_SEESAW = 16, HTIP_NEST = 32, HTIP_BURROW = 64, HTIP_ROLL = 128, HTIP_PINE = 256 };
void hinder_init(game_state *s, const level_t *lv); /* after the shelves are platforms */
void movers_step(game_state *s); /* before the players: the logs carry who stands on them */
void hinder_step(game_state *s); /* after the players */
int pit_at(const game_state *s, fx x); /* the pit under x, or -1 */
int figure_head(int32_t type); /* how far a figure's head is over its feet */
fx mush_landing(const game_state *s, fx x, fx old_y, fx y, int *which); /* a cap landed on, or 0 */
void nests_bump(game_state *s, body_t *b, fx old_y); /* a head going up into a box stops there */
int burrow_mouth(const game_state *s, fx x); /* the burrow whose mouth is at x, or -1 */
void burrow_enter(game_state *s, int idx, int burrow);
int burrow_step(game_state *s, int idx); /* 1 while player idx is in a burrow */
void creature_stomp(game_state *s, int k, creature_t *e); /* player k lands on e */
int stomps_on(const game_state *s, const player_t *p, const creature_t *e); /* coming down on it from above */
int rollers_key(game_state *s, fx x, fx y); /* the key at x, y: a stone it breaks; 1 if it hit */
void pit_fall(game_state *s, int idx); /* player idx fell into a pit */
int platform_is_log(const game_state *s, int i); /* a log of the map (not a shelf, box or seesaw) */

/* mara.c */
enum { DREAM_CAUGHT = 1, DREAM_REACHED = 2 };
void mara_watch(game_state *s, const input_t *in);
void dream_init(game_state *s);
void dream_step(game_state *s);
void level_mirror(level_t *lv); /* level.c: x becomes length - x, and only the ground and the water stay */

/* horse.c */
void horse_init(game_state *s, int32_t home);
void horse_step(game_state *s);
void horse_jump_off(game_state *s, int idx);
void horse_calm_press(game_state *s, int idx); /* ↓ on its back: calms it when it bolts */
int nack_playing(const game_state *s); /* the fiddle is heard */
int nack_pads_sink(const game_state *s);
int nack_choir_sings(const game_state *s); /* the frogs keep his time: no silence */ /* the pads go under on the beat */
int nack_on_pad(const game_state *s, int idx); /* a player stands on the drifting pad */

/* actors.c */
void players_step(game_state *s, const input_t *in);
void moss_step(game_state *s);
void creatures_step(game_state *s);
void projectiles_step(game_state *s);
void sound_items_step(game_state *s);
void pickups_step(game_state *s);
void creature_stun(game_state *s, creature_t *e, int kind);
void creature_scare(game_state *s, creature_t *e);
int creature_add(game_state *s, int type, fx x); /* a held creature on the ground; its slot, or -1 */
int creature_there(const game_state *s, int slot); /* still in the picture, not scared off */
void moss_scare(game_state *s);
void stones_pound(game_state *s, fx x, fx y);
void player_hurt(game_state *s, int idx, fx from_x);
void player_landed(game_state *s, player_t *p);
int count_projectiles(const game_state *s, int type);
void drop_sound_item(game_state *s, fx x, fx y);
void drop_flower(game_state *s, fx x);
projectile_t *new_projectile(game_state *s, int type, int owner, fx x, fx y, fx vx, fx vy); /* or 0 */

#endif
