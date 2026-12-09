/*
 * Placeholder sound effects, synthesized with integer arithmetic so every platform gets the
 * same bytes. Output is 8-bit offset binary mono (128 = silence), the native format of the
 * classic Mac Sound Manager, at SFX_RATE samples per second.
 */
#ifndef MSNT_SFX_H
#define MSNT_SFX_H

#include <stdint.h>

#define SFX_RATE 11127 /* the Mac's "11 kHz" rate (rate11khz) */

/* Number of samples sound `id` (SFX_*) needs. */
int sfx_length(int id);
/* Writes sfx_length(id) samples. */
void sfx_render(int id, uint8_t *out);

#endif
