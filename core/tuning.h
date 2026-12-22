/*
 * Every gameplay value, taken from the prototype (docs/ursprung/PROTOTYP.html).
 *
 * World units are prototype pixels (the prototype view is 900x460, y grows downward).
 * The core runs at a fixed 50 steps per second, so speeds are stored per step and
 * accelerations per step squared. The macros convert the prototype's per-second values
 * at compile time using integers only.
 */
#ifndef MSNT_TUNING_H
#define MSNT_TUNING_H

#include "fixed.h"

#define STEPS_PER_SECOND 50
#define STEP_MS (1000 / STEPS_PER_SECOND)

#define VEL(px_per_s) FX_FRAC((px_per_s), STEPS_PER_SECOND)
#define ACC(px_per_s2) FX_FRAC((px_per_s2), STEPS_PER_SECOND * STEPS_PER_SECOND)
#define TICKS(ms) (((ms) + STEP_MS / 2) / STEP_MS)

/* ---- the music's beat, counted in game steps so the rules can follow it ----
   A row is an eighth note; the tune is in 3/4, six rows to the bar, 100 beats a minute. In a
   level the music's row is the level's tick / MUSIC_STEPS_PER_ROW (platform/common/music.c). */
#define MUSIC_STEPS_PER_ROW 15
#define MUSIC_ROWS_PER_BAR 6
#define MUSIC_ROWS_PER_BEAT 2

/* ---- water and lily pads (Tjärnen) ----
   Each pad goes under once a bar, on its own beat, when Näcken's fiddle strokes it: it sinks
   quickly, stays under a moment and comes up again. Half a beat before, it trembles. */
#define WATER_BELOW 4 /* the surface lies this far below ground_y */
#define WATER_SINK 14 /* a figure this far under the surface has fallen in */
#define WATER_BANK 40 /* back on the bank this far before the water */
#define LILY_DEPTH 22 /* how deep a pad goes */
#define LILY_SOLID_DEPTH 3 /* deeper than this it no longer carries */
#define LILY_SINK_STEPS 6
#define LILY_UNDER_STEPS 8
#define LILY_RISE_STEPS 6
#define LILY_WARN_STEPS 15
/* A quaking moss mat (LILY_SOFT): one unit deeper every GUNGFLY_SINK_EVERY steps under a
   foot, until past GUNGFLY_HOLD_DEPTH it gives way and goes under; one unit up every
   GUNGFLY_RISE_EVERY steps when nobody stands on it. About 1.6 s to stand on one. */
#define GUNGFLY_SINK_EVERY 8
#define GUNGFLY_HOLD_DEPTH 10
#define GUNGFLY_RISE_EVERY 3
/* The lantern (Myren): taken by touching it with empty hands, from this close. */
#define LANTERN_TAKE_DX 26
#define LANTERN_TAKE_DY 60

/* ---- world ---- */
#define VIEW_W 900 /* prototype view width in world units: the camera centres this */
#define VIEW_SEEN_W 613 /* the narrowest picture of any version: the Mac's 640x480, filled in height */
#define VIEW_H 460
#define LEFT_LIMIT 20
#define PLAYER_RIGHT_SLACK 200 /* players may go this far past the level length */
#define MOSS_END_SLACK 60 /* Mosslurven escapes at level length + this */

/* ---- physics ---- */
#define GRAVITY ACC(980)
#define ACCEL_GROUND ACC(520)
#define ACCEL_AIR ACC(300)
#define DECEL_GROUND ACC(700)
#define DECEL_AIR ACC(200)
#define RUN_HOLD_MS 550 /* holding a direction longer than this turns walking into running */
#define PLATFORM_EDGE 4 /* logs carry a little past their drawn ends */
#define LAND_SQUASH_SPEED VEL(250)
#define LEAVE_GROUND_SPEED VEL(60)
/* Forgiving jumps, for Lasse and Majken only (not Mosslurven). A jump still works this many
   steps after walking off a log, the bank or a pad that went under: 4 steps, 80 ms. */
#define COYOTE_STEPS 4
/* A jump pressed this many steps before landing is made on landing: 4 steps, 80 ms. Only a new
   press is kept, so holding the key does not add to it. */
#define JUMP_BUFFER_STEPS 4

/* ---- the giant dandelion seed (Skogen): gliding under it, and the updrafts ---- */
#define SEED_CARRY_TICKS TICKS(10000) /* then it blows away */
#define SEED_REGROW_TICKS TICKS(3000) /* a new one opens where one was taken */
#define SEED_TAKE_DX 24 /* feet this close to its stalk, sideways */
#define SEED_TAKE_DY 70 /* and at most this far above its foot */
#define GLIDE_GRAVITY ACC(300) /* falling under it, instead of GRAVITY */
#define GLIDE_FALL VEL(60) /* the fastest it falls: 1.2 px a step */
#define GLIDE_FALL_CARRY VEL(100) /* Lasse with Majken on his shoulders falls faster */
#define GLIDE_SPEED VEL(150) /* the fastest it goes sideways */
#define WIND_ACC ACC(500) /* an updraft turns the fall into a rise this fast */
#define GLIDE_SCROLL_WAIT TICKS(3000) /* the glide (Skogen 2-2): the picture moves on after this */
#define GLIDE_SHOVE_NIGHT 1 /* one carried on by the wind from the forest floor loses this percent of the night */

/* ---- characters ---- */
typedef enum { CHAR_LASSE = 0, CHAR_MAJKEN = 1, CHAR_MOSS = 2, CHAR_STINA = 3, CHAR_COUNT } char_type;

typedef struct {
    fx walk_max, run_max, jump;
} char_tuning;

extern const char_tuning CHAR_TUNING[CHAR_COUNT];

#define LASSE_WALK 95
#define LASSE_RUN 185
#define LASSE_JUMP 330
#define MAJKEN_WALK 110
#define MAJKEN_RUN 215
#define MAJKEN_JUMP 370
/* Lillasyster Stina (docs/FIGURER.md): small and light, the lowest jump, about 49 px */
#define STINA_WALK 105
#define STINA_RUN 195
#define STINA_JUMP 320
#define MOSS_WALK 100
#define MOSS_RUN 240
#define MOSS_JUMP 330

/* ---- together: Majken on Lasse's shoulders (designdokumentet: samarbete) ---- */
#define SHOULDER_Y 76 /* her feet above his while she sits on his shoulders (drawn behind his head) */
#define SHOULDER_BACK 4 /* and this far behind his middle */
#define SHOULDER_Y_SMALL 58 /* on Majken's back (Majken and Stina): lower */
#define MOUNT_TOP 118 /* falling onto him between these heights above his feet: he lifts her up */
#define MOUNT_LOW 40
#define MOUNT_DX 22 /* this close to his middle */
#define REMOUNT_TICKS TICKS(500) /* after getting off, before she can sit down again */
#define SHOULDER_JUMP VEL(430) /* her jump from his shoulders: about 95 px above them */
#define GET_OFF_HOP VEL(150)
#define GET_OFF_VX VEL(90)
#define SHOULDER_THROW_VX VEL(250) /* the shoulder throw: high and far, about 260 px ahead */
#define SHOULDER_THROW_VY VEL(470)
#define CARRY_JUMP_MUL FX_FRAC(85, 100) /* Lasse jumps lower with her on his shoulders */
#define LASSE_WADE_DEPTH 22 /* with her on his shoulders he wades through deep water */
#define LASSE_WADE_SPEED VEL(80)

/* ---- Bäckahästen: a ride that wants down into the water ---- */
#define HORSE_BACK 50 /* the rider's feet above the horse's */
#define HORSE_SEAT_BACK 6 /* and this far behind its middle */
#define HORSE_SIT_DY 6 /* drawn this much lower, astride */
#define HORSE_MOUNT_DX 34
#define HORSE_REAR_TICKS TICKS(450) /* it rears up before it runs */
#define HORSE_SPEED VEL(280) /* faster than anyone runs; slower than Mosslurven leaps away */
#define HORSE_ACCEL ACC(700)
#define HORSE_DIVE_AT 6 /* it dives this close to the water */
#define HORSE_DIVE_VX VEL(200)
#define HORSE_DIVE_VY VEL(260)
#define HORSE_JUMP_MUL FX_FRAC(115, 100) /* jumping off its back: a little higher than from the ground */
#define HORSE_SCARE_DX 50
#define HORSE_RETURN_TICKS TICKS(7000)
#define HORSE_NO_WATER_TICKS TICKS(3000)
/* the ride over the bog (Myren 4-2): a platform level with `scroll` and the horse */
#define HORSE_WAIT_TICKS TICKS(2500) /* with one on its back, it waits this long for the other */
/* Over the bog (4-2) it bolts now and then: the one in front calms it with ↓ in an even beat. */
#define HORSE_BOLT_SPEED VEL(400)
#define HORSE_BOLT_TICKS TICKS(3000)
#define HORSE_BOLT_FIRST TICKS(600) /* galloping this long before it first may bolt */
#define HORSE_BOLT_EVERY TICKS(4000) /* and again after this much more galloping */
#define HORSE_BOLT_ROOM 500 /* only with the next pool at least this far ahead */
#define HORSE_CALM_PRESSES 3
#define HORSE_BEAT_MIN TICKS(240) /* presses closer than this are no beat: start again */
#define HORSE_BEAT_MAX TICKS(900) /* and further apart than this neither */
#define HORSE_SEAT2_BACK 34 /* the second rider sits this far behind its middle */
#define HORSE_SEAT3_BACK 60 /* the trio: the third rider sits this far behind it */
#define HORSE_UP_BEYOND 70 /* it comes up this far past the far bank of the pool */
#define HORSE_UP_TICKS TICKS(1500) /* after this long under the water */
#define HORSE_STOP_BEFORE 260 /* after the last pool it stops this far before the catch */

/* ---- lives ---- */
#define MAX_HORSES 3
#define HURT_TICKS TICKS(900)
#define HURT_PUSH VEL(220)
#define HURT_HOP VEL(220)
#define RESPAWN_HOP VEL(200)
#define RESPAWN_OFFSET 30
#define REST_TICKS TICKS(3000) /* out of horses: catching one's breath this long */

/* ---- Lasse: the steel key, swung close in front (närkamp, docs/FIGURER.md). It sweeps
   from over his head down to in front of his feet, and hits once, in the middle of the swing:
   everything in front of him up to KEY_REACH and KEY_REACH_UP is scared off, as the thrown key
   used to. ---- */
#define KEY_SWING_TICKS TICKS(260)
#define KEY_SWING_HIT TICKS(40) /* the step of the swing it hits on: at once, before one close by leaps */
#define KEY_REACH 82 /* from his middle, ahead: past where Mosslurven leaps away (MOSS_NEAR) */
#define KEY_REACH_BACK 12 /* and a little behind his middle */
#define KEY_REACH_UP 120 /* from his feet: a crow low over him too */
/* (the thrown key's, still read by the drawings and the bot) */
#define KEY_SPEED VEL(430)
#define KEY_LIFT VEL(30)
#define KEY_RETURN_TICKS TICKS(420)
#define KEY_RETURN_SPEED VEL(520)
#define KEY_GRAVITY ACC(200)
#define KEY_CATCH_RADIUS 26
#define KEY_HIT_RADIUS 26
#define KEY_MAX_TICKS TICKS(2500)
#define KEY_HAND_Y 70 /* returns to this height above the feet */
#define KEY_THROW_Y 32 /* thrown low enough to hit creatures on the ground (question 11) */
#define KEY_ATTACK_TICKS TICKS(280)
#define KEY_COOLDOWN TICKS(300)

/* ---- Lasse: belly flop ---- */
#define POUND_SPEED VEL(760)
#define POUND_VX_KEEP FX_FRAC(3, 10)
#define POUND_RADIUS 150
#define POUND_HEIGHT 60

/* ---- Majken: slide tackle ---- */
#define SLIDE_TICKS TICKS(500)
#define SLIDE_COOLDOWN TICKS(600)
#define SLIDE_SPEED_MUL FX_FRAC(115, 100)
#define SLIDE_MIN_SPEED_MUL FX_FRAC(9, 10) /* of walk speed */

/* ---- Majken: the dandelion, her one attack (docs/FIGURER.md). A puff of seeds: the lead seed
   goes straight ahead and hits what a shot hits (Mosslurven, Skogsrået, the ring's lights, the
   troll's bell, a trip wire, Näcken's notes, Näcken without the key); the rest spread and drift.
   Every seed puts a creature it touches to sleep, and drifts to a will-o'-wisp's light. One puff
   at a time: the next when the lead seed is gone. ---- */
#define SEED_COUNT 6 /* the lead seed and five more */
#define SEED_GRAVITY ACC(40)
#define SEED_DRAG FX_FRAC(98204, 100000) /* prototype 0.985 per 60 Hz frame, per 50 Hz step */
#define SEED_HIT_RADIUS 30
#define SEED_MIN_LIFE TICKS(900)
#define SEED_MAX_LIFE TICKS(1400)
#define SEED_LEAD_SPEED VEL(400) /* the lead seed slows with the drag: about 200 px ... */
#define SEED_LEAD_TICKS TICKS(700) /* ... before it is gone */
#define SEED_MOSS_RADIUS 45
#define SEED_HAND_Y 36 /* low enough for creatures on the ground and a trip wire */
#define BLOW_TICKS TICKS(260)
#define BLOW_COOLDOWN TICKS(300)

/* ---- Stina's willow whistle (distans, docs/FIGURER.md): her one attack. It also lulls a
   will-o'-wisp it meets, and a bird it hits flies off. ---- */
#define WAVE_SPEED VEL(420) /* the sound wave goes straight ahead ... */
#define WAVE_TICKS TICKS(800) /* ... about 330 px */
#define WAVE_HIT_RADIUS 26 /* as it sets out ... */
#define WAVE_HIT_GROW 20 /* ... and this much wider at its end, as it is drawn */
#define WAVE_MOSS_RADIUS 45
#define WAVE_HAND_Y 34
#define WAVE_LIGHT_UP 170 /* a light this far over the wave hears it too */
#define WAVE_STUN_TICKS TICKS(1800) /* a shorter stun than the key's */
#define WAVE_ATTACK_TICKS TICKS(240)
#define WAVE_COOLDOWN TICKS(300)
/* the seeds drift to a will-o'-wisp's light (Myren) from this far (|dx| + |dy|): a spring (its
   distance / SPRING a step, and gravity undone) with drag (1 / DAMP of the speed a step) */
#define SEED_LIGHT_REACH 260
#define SEED_LIGHT_SPRING 60
#define SEED_LIGHT_DAMP 8

/* ---- small creatures ---- */
#define STUN_FALL_TICKS TICKS(3000) /* long enough to walk up to one shot from afar and past it */
#define STUN_SLEEP_TICKS TICKS(3500)
#define SCARE_HOP VEL(260)
#define SCARE_PUSH VEL(160)
#define SCARE_FLOWER_CHANCE 60 /* percent */
#define CREATURE_REMOVE_Y 560
#define TOUCH_DX 22
#define TOUCH_DY 30 /* feet 48 px above a creature clear it; Lasse jumps 55 */
#define VITTRA_SPEED VEL(40)
#define VITTRA_GROUND_RANGE 90
#define FROG_HOP_TICKS TICKS(1400)
#define FROG_HOP_VX VEL(90)
#define FROG_HOP_VY VEL(300)
#define FROG_RANGE 120
#define CROW_SPEED VEL(70)
#define CROW_RANGE 200
#define CROW_AMPLITUDE 22
/* 2.5 rad/s in 1/256 turns per step: 2.5 * 256 / (2 * pi * 50) = 2.03718 */
#define CROW_ANGLE_STEP FX_FRAC(203718, 100000)
/* The will-o'-wisp (Myren): a figure eight, WISP_RX wide and WISP_RY high, once round in
   about 5 s (256 / 250 turns a step... 1.024 in 1/256 turns, so 250 steps a loop). */
#define WISP_RX 40
#define WISP_RY 14
/* lulled by the dandelion it sleeps this long, and burns as a lantern meanwhile (Myren's dark) */
#define WISP_SLEEP_TICKS TICKS(12000)
#define WISP_ANGLE_STEP FX_FRAC(1024, 1000)

/* ---- Mosslurven ---- */
#define MOSS_NEAR 70 /* closer than this: he leaps away ("Nästan!") */
#define MOSS_BEHIND 40 /* the near zone reaches this far behind him */
#define MOSS_FAR 300 /* further than this: he waits */
#define MOSS_RUN_DIST 160
#define MOSS_HURRY_DIST 240
#define MOSS_HURRY_MUL FX_FRAC(12, 10)
#define MOSS_SLIP_TICKS TICKS(1200)
#define MOSS_SLIP_MUL FX_FRAC(125, 100)
#define MOSS_SLIP_HOP VEL(360)
#define MOSS_TIRED_TICKS TICKS(2600) /* after a leap away he is out of breath this long with the players close (question 10) */
#define MOSS_TIRED_SPEED VEL(165) /* slower than both players running */
#define MOSS_DROP_COOLDOWN TICKS(20000) /* "Nästan!" drops a stolen sound at most this often */
#define MOSS_WAIT_LOOK_TICKS TICKS(600)
#define MOSS_LOOK_BACK_CHANCE_NUM 3 /* 0.01 per 60 Hz frame = 0.012 per step */
#define MOSS_LOOK_BACK_CHANCE_DEN 250
#define MOSS_JUMP_CHANCE_NUM 6 /* 0.004 per 60 Hz frame = 0.0048 per step */
#define MOSS_JUMP_CHANCE_DEN 1250
#define MOSS_SCARE_COOLDOWN TICKS(2000)
#define MOSS_SCARE_TICKS TICKS(600)
#define MOSS_SCARE_HOP VEL(300)
#define MOSS_HIT_Y 60 /* his body centre above the feet */
#define MOSS_KEY_RADIUS 50
#define MOSS_WADE_DEPTH 20 /* in the water he wades this far below the surface */
#define MOSS_WADE_SPEED VEL(70) /* and slowly: slower than the players walk */
#define MOSS_HIDE_AFTER TICKS(1500) /* waiting this long, he crouches down in the moss and peeks out */
#define MOSS_HIDE_IN TICKS(340) /* crouching down (4 pictures at 12 a second) */
#define MOSS_PIP_EVERY TICKS(1800) /* the great tit on his head gives the hiding place away */
#define MOSS_SINK_TICKS TICKS(500) /* at the end: sinking into the moss (6 pictures) */

/* ---- the end of a level: the near-capture ---- */
#define CATCH_BEFORE_END 150 /* default catch point: this far before the level length */
#define CATCH_REACH 60 /* a player this close to the waiting Mosslurven almost has him */
#define CATCH_RUN VEL(300) /* how fast he slips away */
#define CATCH_VANISH_TICKS TICKS(1200) /* then he is gone in the mist */
#define CLEAR_TICKS TICKS(3000) /* the level is done this long after the near-capture */

/* ---- the ride (färdbana): a raft each, carried down a stream, seen from behind ----
   Distances along the stream are world units ("z"), like x in a platform level. The lanes lie
   RIDE_LANE_W apart, the middle one at 0. */
#define RIDE_LANES 3
#define RIDE_LANE_W 100
#define RIDE_SPEED VEL(320) /* the stream carries the rafts this fast */
#define RIDE_STEER VEL(560) /* sideways, while changing lane */
#define RIDE_HOP VEL(330)
#define RIDE_GRAVITY ACC(1100) /* a hop lasts 0.6 s, about 190 units of stream */
#define RIDE_CLEAR 14 /* a raft this high goes over a rock or a log */
#define RIDE_HIT_HALF 60 /* something in a lane hits a raft this close to the lane's middle */
#define RIDE_WHIRL_LEN 260 /* a whirlpool is this long: a hop comes down in it */
#define RIDE_CRASH_TICKS TICKS(1400) /* the gag: the raft spins and cannot be steered */
#define RIDE_CRASH_NIGHT 2 /* what a crash costs: percent of the region's night */
#define RIDE_CHASE_FULL 1000 /* the one behind on a ride: at this it is upon them */
#define RIDE_CHASE_CRASH 400 /* a crash brings it this much nearer */
#define RIDE_CHASE_EASE 1 /* and it falls behind again this much a step (50 a second) */
#define RIDE_SEE 1600 /* how far down the stream the picture reaches */
#define RIDE_MOSS_AHEAD 650 /* Mosslurven on his own leaf, this far ahead */
#define RIDE_END_TICKS TICKS(2500) /* the level is done this long after the end of the stream */
/* the mine cart (VEHICLE_CART, Berget 5-3) */
/* The rowing boat (VEHICLE_BOAT, Tjärnen): each oar's stroke pushes the boat forward and turns
   it away from that oar's side; together in time they go straight and a little faster. */
#define BOAT_STROKE VEL(70) /* forward, per stroke */
#define BOAT_IN_TIME VEL(25) /* more when the other oar took its stroke this recently: */
#define BOAT_IN_TIME_TICKS TICKS(240)
#define BOAT_YAW VEL(120) /* sideways, per stroke, away from the oar's side */
#define BOAT_STROKE_GAP TICKS(300) /* an oar takes a stroke at most this often */
#define BOAT_OAR_TICKS TICKS(400) /* the picture of a stroke */
#define BOAT_DRAG 40 /* the water slows the boat by 1/BOAT_DRAG of its speed a step */
#define BOAT_TURN_DRAG 12 /* and its turning by 1/BOAT_TURN_DRAG */
#define BOAT_MAX VEL(420)
#define BOAT_DRIFT VEL(50) /* the tjärn's own slow drift: a boat nobody rows still gets there */
#define BOAT_BAIL TICKS(250) /* the trio: each scoop by the one in the stern shortens a crash this much */
#define CART_SHOOT 520 /* a vittra on the rails this far ahead is scared off by the key or a cone */
#define CART_SIGN 900 /* a switch's sign is seen this far ahead: Majken picks the track before it */

/* ---- the meeting with Näcken (Tjärnen 3-3) ----
   He sits on his stone in the tarn and plays. While he plays the pads sink on the beat and his
   notes fly at the players; then the fiddle falls silent for a moment, and steel thrown into
   the water by him (Lasse's key) binds him. Three times, and he gives back a stolen bell.
   Each step of the tables is for 0, 1 and 2 hits so far: he plays longer, then less. */
#define NACK_X 560 /* where he sits, and where the key must come down */
#define NACK_Y 330 /* the top of his stone */
#define NACK_HIT_DX 70
#define NACK_HITS 3
#define NACK_PLAY_TICKS { TICKS(8000), TICKS(6500), TICKS(5000) }
#define NACK_SILENT_TICKS { TICKS(3200), TICKS(2600), TICKS(2000) }
#define NACK_NOTE_TICKS { TICKS(2200), TICKS(1700), TICKS(1300) }
#define NACK_NOTE_SPEED { VEL(90), VEL(115), VEL(140) }
#define NACK_FIRST_NOTE TICKS(4000) /* time to get out to the islet first */
#define NACK_BOW_TICKS TICKS(1500) /* he slows and lowers the bow this long before the silence */
#define NACK_HURT_TICKS TICKS(2000) /* after a hit he dives and comes up again */
#define NACK_GIVE_TICKS TICKS(5000) /* the level is done this long after the third hit */
#define NACK_PAD_REACH 62 /* the pad by the islet drifts out to this far left of him in the silence */
#define NACK_PAD_DRIFT 1 /* units a step */
#define NACK_DANCE_HOP VEL(260) /* the players hop on every beat when he gives up the bell */
#define NACK_FROGS 3 /* the frog choir, from his first hit, on the bank behind the start */
#define NACK_FROG_X { 58, 78, 98 } /* by the water's edge: Majken's dandelion reaches the nearest from the islet */
#define NACK_FROG_AWAY TICKS(9000) /* scared, they stay under this long */
#define NOTE_AIM_Y 16
#define NOTE_HIT_DX 18
#define NOTE_HIT_DY 30
#define NOTE_SHOT_RADIUS 26 /* a lead seed or a sound wave this near takes a note away */
#define NOTE_LIFE TICKS(5000)
#define LILY_FOLLOW 4 /* in the meeting the pads move at most this far a step, so the silence lifts them */

/* ---- Tomten in Trädgården (tomte.c) ---- */
#define TOMTE_READ 260 /* his tip shows while the leading player is this close */
#define TOMTE_PASS 40 /* passed this far, he trots on to his next stop */
#define TOMTE_SPEED VEL(260)
#define HELP_AFTER TICKS(40000) /* the tit comes when they have not got on for this long */
#define HELP_SHOW_AFTER TICKS(80000) /* ... and shows where, after this long */
#define HELP_GOT_ON 150 /* px the lead gets past its furthest: getting on */
#define HELP_FLY VEL(320)
#define HELP_LOOK 520 /* px ahead (and 120 behind) it looks for what holds them up */
#define HELP_PIP_EVERY TICKS(1600)
#define HELP_EDGE 60 /* px outside the picture it comes from, and goes to, when Mosslurven is out of sight */
#define SIT_AFTER TICKS(8000) /* stood still this long, one sits down */
#define SIT_BY_POST TICKS(3000) /* ... and by a lit lantern post, this long */
#define SIT_POST_NEAR 90 /* px from the post */

/* The hidden music boxes (secret.c): where it hangs, and who touches it (feet this high up) */
#define SECRET_Y 200
#define SECRET_DX 28
#define SECRET_FEET_MIN 135 /* higher than anyone jumps from the ground (Majken: about 70 px) */

/* The easy setting, for small children: the väsen move every other step, a lost horse comes
   back after a while unhurt, and the tit comes to help sooner */
#define EASY_REGEN TICKS(20000)
#define EASY_HELP_AFTER TICKS(20000)
#define EASY_HELP_SHOW_AFTER TICKS(40000)

/* footsteps and the mood notes (mood.c) */
#define STEP_STRIDE 46 /* px between two footsteps */
#define STEP_MIN_SPEED VEL(40)
#define FEAR_NEAR 120 /* px: a väsen this close in front frightens */
#define FEAR_COOL TICKS(6000)

/* ---- the chase, Trädgården's meeting (chase.c) ----
   He runs for the forest at the end of the level. Close behind him he is faster than both
   players, far ahead he slows down: the key and the cones must do it. */
/* ---- Maran and her dream (mara.c) ---- */
#define MARA_WARN_TICKS TICKS(12000) /* both still this long: hooves, the edges darken, her shadow */
#define MARA_TICKS TICKS(20000) /* and this long: she rides them into the dream */
/* long before that, the first time in a level: her shadow gallops once over the sky, so the
   players learn she is there before she comes */
#define MARA_GLIMPSE_AT TICKS(5000)
#define MARA_GLIMPSE_TICKS TICKS(1600)
#define DREAM_WAIT_TICKS TICKS(3500) /* Mosslurven waits this long before he hunts (the veil into the dream shows for 2.2 s of it) */
#define DREAM_MOSS_START 20
#define DREAM_FAR 200 /* further behind the last one than this he races */
#define DREAM_RACE VEL(280)
#define DREAM_RUN VEL(140) /* close: a little slower than Lasse runs (LASSE_RUN 185) */
#define DREAM_WADE VEL(50) /* while the last one is on the water, or just over it */
#define DREAM_BANK_KEEP 120 /* and he stops this far before it: who falls in comes up on the bank */
#define DREAM_ACCEL VEL(12)
#define DREAM_CATCH 24
#define DREAM_GOAL 160 /* this near the level's start (its far end, mirrored) the dream is won */
#define DREAM_SPAWN_X 220 /* where Lasse starts; Majken a little behind */

#define CHASE_HITS 3
#define CHASE_START 280 /* he waits this far ahead until someone comes */
#define CHASE_NEAR 130 /* closer than this he runs from them: within a cone's reach, at the edge of the key's */
#define CHASE_FAR 520 /* further than this he walks */
#define CHASE_RUN VEL(235)
#define CHASE_TROT VEL(165) /* slower than both running: they come close again */
#define CHASE_WALK VEL(110)
#define CHASE_STUMBLE_TICKS TICKS(1400) /* down after a hit */
#define CHASE_THROW_TICKS { TICKS(3800), TICKS(3200), TICKS(2700) } /* by hits so far */
#define CHASE_FIRST_THROW TICKS(4500)
#define CHASE_THROW_VX_MIN VEL(-520)
#define CHASE_THROW_VY VEL(-300)
#define CHASE_FLIGHT TICKS(950) /* about how long a throw flies to the ground */
#define CHASE_POSE_TICKS TICKS(300)
/* the dawn chase (Kullen 6-2): the picture moves on by itself; whoever is left at its left edge
   is pushed along by the dawn light and drops a flower (never a horse: it cannot be lost) */
#define DAWN_EDGE 24 /* from the left edge of the narrowest picture */
#define DAWN_SHOVE_TICKS TICKS(2500) /* at most one flower this often */
#define DAWN_HURT_NIGHT 1 /* a knock costs this percent of the night instead of a horse */
#define DAWN_TROT VEL(125) /* on the hill he carries his heavy piles: slower than they run */
/* Mot soluppgången (6-3, kulle.c): the piles round his nest on the top, in the one picture */
#define KULLE_PILES 3
#define KULLE_PILE_X { 170, 340, 520, 70, 600 } /* a pair's three, and the trio's two more at the ends */
#define KULLE_PILES_TRIO 5
#define KULLE_TURN_TICKS TICKS(700) /* the trio: this far into a dash he turns round, once */
#define KULLE_FIRST_PILE 1 /* the nest in the middle */
#define KULLE_FLUSH_R 56 /* standing this close to his pile ... */
#define KULLE_FLUSH_TICKS TICKS(600) /* ... this long frightens him out (passing by does not) */
#define KULLE_HIDE_TICKS TICKS(2600) /* hidden, between peeks */
#define KULLE_PEEK_TICKS TICKS(1200)
#define KULLE_RUN_SPEED VEL(240) /* faster than both: the one behind does not catch him */
#define KULLE_CATCH_R 40
#define KULLE_FROM_GRACE TICKS(500) /* the first moment of a dash nobody stops him */
#define KULLE_SLIP_TICKS TICKS(900) /* a leap free after "almost" */
#define KULLE_HITS 3
#define KULLE_SIT_TICKS TICKS(5000) /* sitting, tired, as the sun comes up, before he is sad */
/* the finale: three gifts on the side away from him; one carried to him is given */
#define KULLE_GIFT_X_LEFT { 60, 130, 200 } /* when he sits on the right half */
#define KULLE_GIFT_X_RIGHT { 413, 483, 553 } /* when he sits on the left half */
#define KULLE_GIFT_PICK 18 /* this near a gift's middle, stopped ... */
#define KULLE_GIFT_STOP TICKS(300) /* ... this long, the hands take it */
#define KULLE_GIFT_COOL TICKS(500) /* after a gift was given: a new one only this much later */
#define KULLE_GIVE_R 70 /* this near him the gift is given */
#define KULLE_WRONG_TICKS TICKS(3600) /* the scene of a wrong gift, then it lies at home again */
#define KULLE_MELODY_TICKS TICKS(8000) /* the music box's tune on everything found */
#define KULLE_GIVE_TICKS TICKS(3500) /* he holds out the music box */
#define KULLE_DANCE_TICKS TICKS(14000) /* the midsummer feast, he dances; then the level is done */
/* the feast: a maypole in the middle of the top, the guests come in from the edges and four of
   them dance round it, a round every four bars; Näcken plays by it and Bergtrollet stamps */
#define KULLE_POLE_X 306
#define KULLE_RING_R 110
#define KULLE_GUESTS_IN TICKS(3000)
#define KULLE_RING_TURN (24 * MUSIC_STEPS_PER_ROW)
#define KULLE_NACK_X 70
#define KULLE_TROLL_X 596
#define MOSSBALL_GRAVITY ACC(700)
#define MOSSBALL_HIT_DX 16
#define MOSSBALL_HIT_DY 28
#define MOSSBALL_LIFE TICKS(1600) /* it lies on the ground a moment, then falls apart */

/* ---- Skogsrået, Skogen (rade.c) ----
   In 2-1 she shows herself behind the leading player at each stop and sings; the player nearest
   her walks to her, slowly, and can do nothing else. The other one frees them by the hand, or
   steel or a cone makes her turn: her back is hollow like a rotten stump, and she flees.
   Reaching her costs a dalahäst. */
#define RADE_SHOW 140 /* she shows herself when the leading player is this far past her stop */
#define RADE_REST TICKS(4000) /* at least this long between two stops */
#define RADE_RISE_TICKS TICKS(900) /* out of the trees, before she sings */
#define RADE_SING_TICKS TICKS(9000) /* in a level she gives up after this */
#define RADE_REACH 330 /* she draws a player this close */
#define RADE_LURE_SPEED VEL(55) /* the one she draws walks this fast to her */
#define RADE_RESIST_SPEED VEL(22) /* holding the other way, this fast */
#define RADE_TOUCH 26 /* this close, she has them: a dalahäst */
#define RADE_HAND_DX 34 /* the other player this close takes the hand: free */
#define RADE_HAND_DY 60
#define RADE_FREE_TICKS TICKS(3000) /* freed, a player cannot be drawn again this long */
#define RADE_HIT_Y 70 /* her body's middle above her feet */
#define RADE_HIT_RADIUS 40
#define RADE_FLEE_TICKS TICKS(1400)
#define RADE_FLEE_SPEED VEL(150)
#define RADE_TURN_TICKS TICKS(500)
#define RADE_PUSH VEL(260) /* she has them: thrown back from her */
/* the meeting (2-2): one picture as wide as the Mac's. She looks at the nearest player and draws
   them; only steel or a cone in her back counts. Now and then she turns to listen to the
   forest, back to the players. Three hits in her back, and she flees and drops what she took.
   The tables are for 0, 1 and 2 hits so far. */
#define RADE_HITS 3
#define RADE_SPOTS { 330, 220, 430 } /* where she stands, by hits so far */
#define RADE_LOOK_TICKS { TICKS(1600), TICKS(1000), TICKS(700) } /* she turns to the nearest player at most this often */
#define RADE_LISTEN_EVERY { TICKS(7000), TICKS(6500), TICKS(6000) }
#define RADE_LISTEN_TICKS { TICKS(3000), TICKS(2600), TICKS(2200) }
#define RADE_HURT_TICKS TICKS(3000) /* into the trees and out by the next spot */
#define RADE_GIVE_TICKS TICKS(4000) /* the level is done this long after the third hit */
#define RADE_LAUGH_COOL TICKS(2500)

/* Lyktgubbarnas ringdans (core/ring.c) */
#define RING_HITS 3
#define RING_CX 330 /* the ring's middle, and the height of the lanterns they hold */
#define RING_CY 338 /* a cone hits the front ones standing, the back ones with a jump */
#define RING_RX FX(165) /* its half width and half depth (front lower) */
#define RING_RY FX(22)
#define RING_SHOW_TICKS TICKS(2500) /* the right one rings and glows */
#define RING_DANCE_TICKS { TICKS(6000), TICKS(7000), TICKS(8000) } /* by hits so far */
#define RING_SPIN { FX_FRAC(400, 1000), FX_FRAC(550, 1000), FX_FRAC(700, 1000) } /* turn a step */
#define RING_SWAP_EVERY { TICKS(1600), TICKS(1200), TICKS(900) }
#define RING_SWAP_TICKS { TICKS(800), TICKS(650), TICKS(500) }
#define RING_SWAP_LIFT 34 /* one goes over the other */
#define RING_STOP_TICKS TICKS(8000) /* they hover still, to be picked */
#define RING_ROW_GAP 80 /* hovering still, they spread out in a row this far apart, so none stands in the way of another */
#define RING_ROW_TICKS TICKS(600) /* gliding from the ring to the row, and back */
#define RING_PICK_TICKS TICKS(1600) /* after a pick, before they show again */
#define RING_GIVE_TICKS TICKS(4000)
#define RING_HIT_RADIUS 28
#define RING_SEE 45 /* the lantern shows a face within this of its bearer */
#define RING_LAUGH_COOL TICKS(2500)
#define RING_TURN_PCT 50 /* from the first hit, the chance the ring turns back at a swap */
/* Berget (core/stone.c) */
#define STONE_W 36
#define STONE_H 30 /* a step: Lasse jumps 55 and Majken 70, so a stone helps over 80 */
#define HELD_STONE_JUMP VEL(360) /* one standing on a stone held up jumps at least this, about 62 px: he lifts her (Stina) */
#define STONE_REACH 34 /* he lifts a stone this close to his feet */
/* a wedged stone ("stuck" in the map): a belly flop landing this close knocks it loose; trying it
   says "it is stuck" at most once in this long */
#define STONE_LOOSEN_DX 90
/* Someone has been by a wedged stone this long, and still no belly flop has loosened it: now
   Majken's slide tackle loosens it too, also with Lasse there (a small child as Lasse, 2026-12-16) */
#define STONE_HELP_TICKS TICKS(20000)
#define STONE_HELP_NEAR 260
#define STONE_LOOSEN_DY 40
#define STONE_STUCK_SAY TICKS(4000)
#define STONE_CARRY_Y 104 /* its feet over his, carried over his head */
#define STONE_PUT 34 /* set down this far in front of him */
#define STONE_THROW_VX VEL(260)
#define STONE_THROW_VY VEL(220)
#define STONE_LOUD VEL(260) /* landing faster than this is heard: a cave may fall */
#define STONE_HIT_DX 26 /* a thrown stone knocks a creature over this close */
#define STONE_HIT_DY 30
/* Majken pushes a stone: she leans on it a moment, then it goes slowly ahead of her */
#define STONE_PUSH_DELAY TICKS(300)
#define STONE_PUSH_SPEED VEL(55)
#define GATE_W 16
#define SHELF_HEAD 110 /* a player's head (Lasse's cap) is about this far over its feet: it stops under a shelf */
#define GATE_OPEN_TICKS TICKS(500) /* a gate rises this long when its plate is pressed */
#define BODY_HALF_W 12 /* how far a player keeps off a gate */
/* Majken crawls: ↓ on the ground (slowly, no jumping or shooting), through the crack at the
   foot of a heap that nobody else gets through; sliding in she crawls on from where it stops */
#define CRAWL_SPEED VEL(70)
#define CRACK_H 44 /* the crack's height, for the pictures */
#define CAVE_CREAK_TICKS TICKS(1300) /* from the creak to the rocks */
#define CAVE_ROCK_DX 18
#define CAVE_ROCK_HEAD 90
#define CAVE_LIE_TICKS TICKS(800)
#define CAVE_REST_TICKS TICKS(3000) /* still again this long after */
/* in a bonus level the roofs fall in time: on the first beat of every fourth bar (a bar is six
   rows of the music), after creaking for a bar */
#define CAVE_BEAT_BAR (6 * MUSIC_STEPS_PER_ROW)
#define CAVE_BEAT_TICKS (4 * CAVE_BEAT_BAR)
#define CAVE_BONUS_PERIOD (2 * CAVE_BEAT_TICKS) /* Berget's bonus level: a roof comes down every other such */
#define GUNGFLY_BONUS_SINK_EVERY 13 /* Myren's bonus level: the mats sink slower */
#define BOT_THROW_FAR 170 /* a bot throws at a creature from between these */
#define BOT_THROW_NEAR 70
#define RING_BOT_LOOK TICKS(1400) /* a bot with the lantern stays this long under each */
#define RING_BOT_THROW 40 /* a bot throws from this far off: in the gap next to it, with no other in the way */

/* ---- Bergtrollet, the meeting in Berget 5-2 (troll.c) ---- */
#define TROLL_HITS 3
#define TROLL_BELL_X 110 /* where the church bell lies, dropped by Mosslurven in 5-1 */
#define TROLL_HOME_X 470 /* where the troll stands, before the gate; it backs this way */
#define TROLL_MIN_X { 280, 330, 380 } /* it walks no further out than this, by hits so far */
#define TROLL_BACK 50 /* a ring by its ears: it backs this far */
#define TROLL_W 92 /* its body: who touches it is knocked back */
#define TROLL_H 190
#define TROLL_SPEED VEL(28)
#define TROLL_PUSH VEL(280)
#define TROLL_WALK_TICKS { TICKS(3400), TICKS(3000), TICKS(2600) } /* between two moves, by hits */
#define TROLL_STOMP_UP TICKS(700) /* the foot goes up: who runs gets away */
#define TROLL_STOMP_TICKS TICKS(2400)
#define TROLL_ROCKS 3
#define TROLL_ROCK_FALL TICKS(500) /* from the stamp to the rocks */
#define TROLL_ROLL_UP TICKS(800)
#define TROLL_ROLL_TICKS TICKS(1600)
#define TROLL_BOULDER_R 17
#define TROLL_BOULDER_SPEED { VEL(130), VEL(150), VEL(170) }
#define TROLL_ROAR_TICKS { TICKS(3600), TICKS(3600), TICKS(3600) } /* bent down, ears free */
#define TROLL_EARS_TICKS TICKS(2200)
#define TROLL_RING_NEAR 140 /* the bell rings this close to it: it counts */
#define TROLL_FLEE_TICKS TICKS(3500) /* the level is done this long after the third ring */
#define TROLL_LAUGH_COOL TICKS(2500)
#define TROLL_RING_SHOW TICKS(900) /* the bell swings this long after a ring */
#define TROLL_BELL_HIT 22 /* steel or a cone this close to the bell's middle rings it */
#define TROLL_TWO_BOULDERS 2 /* from this many rings it rolls a second boulder after the first */
#define TROLL_BOULDER_GAP TICKS(3000) /* that long after */
#define TROLL_BOULDER2_PCT 65 /* and slower, this much of the first one's speed */
#define TROLL_VITTRA_FIRST TICKS(5000) /* from the first ring, the vittra comes this long after */
#define TROLL_VITTRA_AWAY TICKS(8000) /* scared off, she comes again this long after */
#define TROLL_VITTRA2_FIRST TICKS(9000) /* the trio: the second vittra comes this long after the first ring */
#define TROLL_VITTRA_SPEED VEL(30) /* to the bell */
#define TROLL_VITTRA_DRAG VEL(28) /* and off with it, to the left edge */
#define TROLL_VITTRA_GRAB 14 /* this close to the bell she takes it */
#define TROLL_BOT_PUT 95 /* a bot sets the bell down this far before the troll */

/* ---- the paths that lead wrong, Skogen ---- */
#define WRONG_HOP VEL(200) /* back where the path began, with a little hop */

/* ---- the bubble that brings back a player left outside the picture ---- */
#define BUBBLE_DELAY TICKS(2000)
#define BUBBLE_DEEP 260 /* left behind this near deep water that Lasse is over, or he when all the others are:
                           also fetched, in the picture (Stina, fallen in, is knocked back some 205 from it) */
#define BUBBLE_MARGIN 40 /* this far outside the view counts as outside */
#define BUBBLE_SPEED VEL(320)
#define BUBBLE_ABOVE 90 /* floats to this height above the other player's feet */
#define BUBBLE_ARRIVE 12
#define BUBBLE_GRACE TICKS(500) /* let go of the bubble: blinking and safe from a knock this long, about until down */

/* ---- stolen sounds (dropped by Mosslurven) ---- */
#define SOUND_DROP_VX VEL(-60)
#define SOUND_DROP_VY VEL(-160)
#define SOUND_DRAG FX_FRAC(97605, 100000) /* prototype 0.98 per 60 Hz frame */
#define SOUND_REST_ABOVE_GROUND 8
#define SOUND_PICKUP_DELAY TICKS(400)
#define SOUND_PICKUP_DX 26
#define SOUND_PICKUP_DY 50
#define SOUND_PICKUP_Y 20

/* ---- pickups ---- */
#define BERRY_DX 22
#define BERRY_DY 40
#define FLOWER_DX 24
#define FLOWER_DY 50
#define FLOWER_KINDS 7
#define BONUS_FLOWERS 5 /* kinds in one level that open the region's bonus level */

/* ---- night ---- */
/* The night in stages (decided 2026-12-11): each region owns a sixth of the clock face and has a
   time of its own, REGION_NIGHT_S seconds for all its levels. A region always starts at its hour:
   time saved is not carried on, and nobody comes to a region too late to get through it. When a
   region's time runs out the trail goes cold, and the region starts over. Stored in steps: the
   steps gone of this region's night, out of game_state.night_full. */
#define REGION_NIGHT_S { 240, 240, 420, 360, 540, 360 } /* Tjärnen 7 and Berget 9 min since the boat and the split ways (2026-12-12); */ /* Myren 6 min since the ride on Bäckahästen (beslut 15) */
#define NIGHT_REGIONS 6
#define NIGHT_FULL (240 * STEPS_PER_SECOND) /* the first region's: levels without a region use it */
#define NIGHT_OF(s, p) ((s)->night_full / 100 * (p)) /* p percent of a region's night */
#define NIGHT_PERCENT(p) ((p) * NIGHT_FULL / 100)

/* ---- bonus levels (bonus.c): one looping picture, an hourglass, strawberries in rounds ---- */
#define BONUS_TICKS TICKS(30000) /* the hourglass: half a minute */
#define BONUS_ROUND 5 /* strawberries in a round */
#define BONUS_LOSE 3 /* a creature's touch knocks this many of one's own strawberries away */
#define BONUS_RAIN 3 /* Kullen's bonus: strawberries that fall when a shelf comes down */
#define BONUS_VITTROR_MAX 4 /* and a vittra wakes in the heap, up to this many */
#define WISP_LEAD_SPEED FX(2) /* Myren's bonus: a wisp drifts to its berry, px per step */
#define WISP_LEAD_UP 70 /* and hangs this high over it */
#define BONUS_HORSE_EVERY 10 /* every tenth strawberry of the two together: a spare horse */
#define BONUS_SPARE_MAX 3 /* spare horses kept at most */
/* the brave setting (docs/planer/PLAN_MODIGT.md) */
#define BRAVE_MATCHES 3 /* in the box when the chase begins, and again after it is empty */
#define BRAVE_MATCHES_MAX 5 /* a hidden music box gives one, up to this */
#define BONUS_END_TICKS TICKS(4000) /* the result stays on screen before the next page */
#define BONUS_NEXT_ROUND TICKS(1200) /* a pause before the next round's strawberries come */
#define BONUS_ROUND_TICKS TICKS(20000) /* a round not all picked in this long gives way to the next */
/* Each bonus level's own rule (fas 5). Skogen's: the strawberries show only on the beat. */
#define BONUS_BEAT TICKS(1600)
#define BONUS_BEAT_LIT TICKS(1000) /* of each beat, showing (and pickable) this long */
#define BONUS_CAT_SPEED VEL(70) /* Kullen's: Tomtens katt goes for the strawberries, slowly */
#define BONUS_WREATH_ROUND TICKS(7000) /* the maypole turns once round in this long */
#define BONUS_WREATH_W 70
#define BONUS_WREATH_RX 150 /* how far from the pole the wreaths swing */
#define BONUS_WREATH_STEP 45 /* the wreaths hang this much above each other: Lasse jumps 55 */
#define BADGER_SPEED VEL(28) /* the badger ambles */
#define BADGER_RANGE 150 /* this far each way from where it lives */
#define BADGER_DIG_EVERY TICKS(5500) /* it digs a hole this often, */
#define BADGER_DIG_TICKS TICKS(1100) /* standing still this long to dig it */
#define HOLE_W 30 /* a hole in the ground is this wide; a player who walks into it falls in */
#define HOLE_DEPTH 16 /* and sinks this deep */
#define HOLE_STUCK TICKS(1300) /* climbing out takes this long (no horse is lost) */
#define TRAP_WIRE 0
#define TRAP_BALL 1
#define TRIP_STUCK TICKS(900) /* who walks into a trip wire lies this long (no horse is lost) */
#define TRIP_SHOT_DX 26 /* a cone this near a wire's foot shoots it off */
#define MOSSMAT_W 120 /* the moss mat a moss ball becomes */
#define MOSSMAT_LIFE TICKS(9000) /* and it lies this long */
#define MAGPIE_LIFT 50 /* a magpie with a flower flies this much higher */
#define VATTE_CURL_DX 150 /* Berget's vätte curls up into a stone when a player is this near */
#define VATTE_SPEED VEL(45) /* and ambles slower than a vittra when it is not */
#define QUAG_SINK TICKS(1200) /* standing still this long on a quag sinks one into it */
#define QUAG_STUCK TICKS(1100) /* and wading up out of it takes this long (no horse is lost) */
#define HOLE_SPACING 60 /* no hole is dug this close to another, nor to water */
#define HOLE_FILL_REACH 46 /* a belly flop fills the holes this near */

/* The owl (Skogen): it sits on a branch and watches who stands still under the open sky. */
#define OWL_RANGE 330 /* px either side of its branch that it watches */
#define OWL_STILL TICKS(1800) /* standing still this long gets its notice */
#define OWL_WARN TICKS(800) /* it hoots and spreads its wings before it dives */
#define OWL_DIVE_SPEED VEL(420)
#define OWL_RISE_SPEED VEL(150)
#define OWL_REST TICKS(3500) /* back on the branch it rests before it watches again */
#define OWL_COVER 220 /* a platform this far above the head is cover */
#define OWL_MOVING FX_FRAC(1, 4) /* slower than this, a player is standing still */

/* The chases' bushes: Lasse pushes them aside at full speed, Majken creeps through. */
#define FOG_SEE 190 /* in a fog bank a platform shows this near a player (and no further) */
#define BUSH_CREEP VEL(55)
#define BUSH_SHAKE TICKS(600)
#define CAT_SPEED VEL(120) /* Tomtens katt: after the nearest one on the ground */
#define CAT_RUN_TICKS TICKS(3500) /* it runs this long, */
#define CAT_SIT_TICKS TICKS(1600) /* then sits and washes a paw */

/* ---- camera ---- */
#define CAMERA_LEAD 120
#define TRIO_SPAWN_BEHIND 40 /* px: where the third of the trio starts, behind the second (docs/planer/PLAN_TRE.md) */
#define CAMERA_RIGHT_MARGIN 400 /* camera x stops at level length minus this */
#define CAMERA_FOLLOW FX_FRAC(8, 100) /* prototype min(1, dt * 4) at 50 Hz */

/* ---- network play: a picture each, and a soft rubber band between the players ---- */
#define SPLIT_VIEW_PULL 120 /* one's picture is drawn at most this far towards the other one */
#define SPLIT_PULL 700 /* further apart than this, running away from the other gets slower */
#define SPLIT_FAR 1200 /* and here it stops */
#define SPLIT_BUBBLE 1500 /* thrown or carried further (a horse, a shoulder throw): the bubble */

/* ---- the platform game's obstacles (core/hinder.c, docs/LEVEL_FORMAT.md) ---- */
/* Landing on a väsen from above puts it to sleep a while, and bounces one up. Holding jump bounces
   higher. Walking into it from the side still hurts. */
#define STOMP_ABOVE 8 /* the feet were over its feet by this much the step before: it came from above */
#define STOMP_TOP 36 /* feet this far over its feet, coming down, are on it */
#define STOMP_BOUNCE VEL(330) /* about 55 px */
#define STOMP_BOUNCE_HELD VEL(470) /* about 113 px */
/* A fly agaric (flugsvamp): its cap carries from above like a log, and throws a player up. */
#define MUSH_W 44 /* the cap's width */
#define MUSH_H 30 /* the cap's top over the foot */
#define MUSH_BOUNCE VEL(540) /* about 149 px */
#define MUSH_BOUNCE_HELD VEL(640) /* about 209 px */
#define MUSH_CARRY_MUL FX_FRAC(85, 100) /* with her on his shoulders */
#define MUSH_SQUASH TICKS(300) /* the cap squashes when it throws (only drawn) */
/* A pit (stup): no ground. Whoever falls this far under the ground is out: a horse poorer, and back
   to the other in a bubble (or on the edge before it). The feet stand on its edges this far in. */
#define PIT_LIP 6
#define PIT_DEEP 80
#define PIT_EDGE_BACK 34 /* back on the ground this far before the pit, when nobody is there to float to */
/* Moving logs: `period` is a whole to-and-fro. A falling log shakes under a foot and then falls. */
#define FALL_SHAKE TICKS(550)
#define FALL_GRAVITY ACC(1400) /* faster than a figure falls: it drops away from under the feet */
#define FALL_GONE 220 /* this far under the ground it is gone */
#define FALL_BACK TICKS(4000) /* and back in its place after this */
#define FALL_FADE TICKS(500) /* back in its place, it fades in (only drawn) */
/* A seesaw (gungbräda): two halves, the low one SEESAW_DROP under the middle, the high one over it.
   Who stands on the high half tips it slowly; who lands hard there (or in a belly flop) snaps it,
   and whoever stands on the other half is thrown up. */
#define SEESAW_DROP 18
#define SEESAW_SLOW FX_FRAC(1, 30)
#define SEESAW_FAST FX_FRAC(1, 4)
#define SEESAW_HIT VEL(360) /* landing this fast is hard: a fall of about 66 px */
#define SEESAW_LAUNCH VEL(700) /* about 250 px */
#define SEESAW_LAUNCH_LIGHT VEL(600) /* a smaller one landing: about 184 px */
/* A nest box (holk): a block in the air, NEST_W wide and NEST_H high; its top carries, and a head
   bumping it from below shakes out what it holds, once. */
#define NEST_W 30
#define NEST_H 26
#define NEST_BUMP TICKS(240) /* it jumps when bumped (only drawn) */
#define NEST_BERRY_COUNT 3 /* a box of berries (kind 2) gives this many */
/* Rolling stones (Berget): each place sends a stone rolling towards the players now and then, once
   the one in front is within ROLL_WAKE and still before it. */
#define ROLL_R 14 /* the stone's radius: jumping clears it */
#define ROLL_SPEED VEL(160)
#define ROLL_WAKE 640
#define ROLL_NEAR 140 /* nearer than this it waits, so no stone starts on top of a player */
#define ROLL_RANGE 1100 /* it rolls this far and crumbles */
#define ROLL_FIRST TICKS(600) /* the first comes this soon after waking */
/* Falling cones (Skogen): one hangs at its point, shakes when somebody walks under it, and falls. */
#define PINE_WAKE 34
#define PINE_SHAKE TICKS(500)
#define PINE_HIT 14 /* px either side of it */
#define PINE_LIE TICKS(1500) /* it lies on the ground */
#define PINE_GROW TICKS(4500) /* and a new one hangs there after this */
/* A burrow (gryt): the small ones go down at its mouth with ↓ and come up at its end; the first time,
   with what the badger had stored there. */
#define BURROW_MOUTH 20
#define BURROW_SPEED VEL(320)
#define BURROW_MIN TICKS(900)
#define BURROW_HOP VEL(300)
#define BURROW_DEEP 60 /* where one is in there, under the ground (nothing on the ground meets her) */

#endif
