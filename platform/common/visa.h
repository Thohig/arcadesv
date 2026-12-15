/*
 * The family's midsummer tune, as the music box plays it: shared by music.c (the Mac's 8-bit
 * music) and music_hq.c (the web's). Only #defines: the bytes music.c makes do not change.
 */
#ifndef MSNT_VISA_H
#define MSNT_VISA_H

/*
 * One string per channel, one token per row (an eighth note; a bar of 3/4 is six rows):
 *   c5, f#4 ...  a note (sharps only)    .  the note goes on    -  the note stops
 *   x            the instrument's own pitch
 * `|` only marks the bars. The song is A1 A2 B A2, 32 bars.
 */
#define A_START "a4 . d5 . f#5 . | a5 . . . f#5 g5 | a5 . g5 . f#5 . | e5 . . . . . | g5 . f#5 . e5 . | f#5 . d5 . b4 . | "
#define A1_END "b4 . c#5 . d5 . | e5 . . . . . | "
#define A2_END "a4 . e5 . c#5 . | d5 . . . . . | "
#define B_PART "b5 . a5 . g5 . | f#5 . . . e5 d5 | e5 . f#5 . g5 . | a5 . . . . . | b5 . a5 . g5 . | f#5 . e5 . d5 . | e5 . g5 . c#5 . | d5 . . . . . | "

/* the low tines, one chord a bar: D D D A G D, then A A or A D */
#define LD "d3 . f#4 . a4 . | "
#define LA "a2 . c#4 . e4 . | "
#define LG "g2 . b3 . d4 . | "
#define LOW_A1 LD LD LD LA LG LD LA LA
#define LOW_A2 LD LD LD LA LG LD LA LD
#define LOW_B LG LD LA LD LG LD LA LD

/* the bell rings the chord's root every other bar */
#define BELL_A "d6 . . . . . | . . . . . . | d6 . . . . . | . . . . . . | g5 . . . . . | . . . . . . | a5 . . . . . | . . . . . . | "
#define BELL_B "g5 . . . . . | . . . . . . | a5 . . . . . | . . . . . . | g5 . . . . . | . . . . . . | a5 . . . . . | d6 . . . . . | "

/* the whistle: a run into the next phrase in the A parts, the tune an octave up in B */
#define REST ". . . . . . | "
#define W_A1 REST REST REST ". . c#6 d6 e6 - | " REST REST REST ". . a5 b5 c#6 - | "
#define W_A2 REST REST REST ". . c#6 d6 e6 - | " REST REST REST ". . d6 e6 f#6 - | "
#define W_B "b6 . a6 . g6 . | f#6 . . . e6 d6 | e6 . f#6 . g6 . | a6 . . . . - | b6 . a6 . g6 . | f#6 . e6 . d6 - | " REST REST

/* Näcken's fiddle by the tarn: a stroke on every beat, the chord's root and then two of its
   tones (the lily pads go under on the beats) */
#define FD "d4 - a4 - f#4 - | "
#define FA "a3 - e4 - c#4 - | "
#define FG "g3 - d4 - b3 - | "
#define FIDDLE_A1 FD FD FD FA FG FD FA FA
#define FIDDLE_A2 FD FD FD FA FG FD FA FD
#define FIDDLE_B FG FD FA FD FG FD FA FD

/* the cowbell on the first and third beat */
#define COW "x . . . x . | "
#define COW_END "x . . . . . | "
#define COW_8 COW COW COW COW COW COW COW COW_END

/* the birch-bark horn from Bergtrollet: a long call at the start of each phrase */
#define LUR_A "a3 . . . d4 . | . . . . . - | " REST REST "a3 . . . e4 . | . . . . . - | " REST REST
#define LUR_B "g3 . . . d4 . | . . . . . - | " REST "a3 . . . e4 . | . . . . . - | " REST "d4 . . . a3 . | . . . . . - | "

/* the voices won in the bonus levels and in Maran's dream: a hummed part under the tune, two
   notes a bar from the chord. Each voice won is one more of its 64 notes (VOICE_ORDER). */
#define VD "a4 . . . f#4 . | "
#define VA "e4 . . . c#4 . | "
#define VG "d4 . . . b3 . | "
#define VOICE_A1 VD VD VD VA VG VD VA VA
#define VOICE_A2 VD VD VD VA VG VD VA VD
#define VOICE_B VG VD VA VD VG VD VA VD

#endif
