/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the audio layer: a CATCH take kept as sound instead of notes. Audio flow only.
 * The take is copied from rec_buf into a slot of its own, a slice per block so no block runs long. It plays locked to
 * the bar: the read position follows the sequencer, so at another tempo it plays faster or slower, pitch and all –
 * varispeed, the way a tracker on the Amiga does it.
 */
#ifndef OF_AUDIO_H
#define OF_AUDIO_H
#include "of_core.h"
#include "of_catch.h"

#define AU_SLOTS 3
#define AU_CHUNK 48000                  /* samples copied per block */
static int16_t au_pool[AU_SLOTS][REC_MAX];

typedef struct {
  uint8_t used;
  uint32_t len, copied;                 /* samples in the take, samples copied so far */
  float rate, bpm;                      /* the take's sample rate and tempo */
  int32_t lat;                          /* latency at the front of the take */
} of_au;
static of_au AU[AU_SLOTS];

static void au_publish(void)
{
  int f = 0; for (int s = 0; s < AU_SLOTS; s++) if (!AU[s].used) f++;
  PUB.au_free = (uint8_t)f;
}

/* free the slots no audio layer points at any more */
static void au_gc(void)
{
  for (int s = 0; s < AU_SLOTS; s++) {
    if (!AU[s].used) continue;
    int held = 0;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_AUDIO && S.L[i].au == s) held = 1;
    if (!held) AU[s].used = 0;
  }
  au_publish();
}

/* the last take into a free slot: the slot, or -1 */
static int au_take(void)
{
  if (!CT.len) return -1;
  for (int s = 0; s < AU_SLOTS; s++) if (!AU[s].used) {
    of_au *a = &AU[s];
    a->used = 1; a->len = CT.len; a->copied = 0;
    a->rate = CT.rate > 0.0f ? CT.rate : SR; a->bpm = CT.bpm > 0.0f ? CT.bpm : 120.0f; a->lat = CT.lat;
    au_publish();
    return s;
  }
  return -1;
}

/* once per block: carry on copying */
static void au_copy(void)
{
  for (int s = 0; s < AU_SLOTS; s++) {
    of_au *a = &AU[s];
    if (!a->used || a->copied >= a->len) continue;
    uint32_t n = a->len - a->copied; if (n > AU_CHUNK) n = AU_CHUNK;
    memcpy(&au_pool[s][a->copied], &rec_buf[a->copied], n * sizeof(int16_t));
    a->copied += n;
  }
}

/* one audio layer for a sub-block: pos = the sequencer's position in steps at its first sample */
static void au_render(const of_layer *ly, float *b, int m, double pos, float sps)
{
  const of_au *a = &AU[ly->au % AU_SLOTS];
  if (!a->used || !a->copied) return;
  const int16_t *p = au_pool[ly->au % AU_SLOTS];
  float rsps = a->rate * 60.0f / a->bpm / 4.0f;           /* the take's samples per step */
  double L = (double)((ly->bars ? ly->bars : OF_BARS) * OF_STEPS);
  float fade = a->rate * 0.003f;                          /* 3 ms at the loop's edges */
  for (int k = 0; k < m; k++) {
    double q = pos + k / sps - ly->bar0 * OF_STEPS;
    q -= L * (double)(int64_t)(q / L); if (q < 0.0) q += L;
    float fi = a->lat + (float)q * rsps;
    uint32_t i = (uint32_t)fi;
    if (i + 1 >= a->copied) continue;
    float fr = fi - (float)i;
    float y = (p[i] + (p[i + 1] - p[i]) * fr) * (1.0f / 32768.0f);
    float e1 = (float)q * rsps / fade, e2 = (float)(L - q) * rsps / fade;
    float g = e1 < e2 ? e1 : e2; if (g > 1.0f) g = 1.0f;
    b[k] += y * g;
  }
}

#endif
