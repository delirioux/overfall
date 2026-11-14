/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – samples, the part both flows share. Overfall carries no samples: they come from the player's media.
 * The control flow reads a WAV (of_sampleui.h), turns it into 16-bit mono in the pool and only then publishes it
 * (SMP[i] written, VIBE_RELEASE, sm_n bumped). The audio flow plays only what is published: as voices (HIT, PLAY),
 * as a bar-locked loop (an R_AUDIO layer, varispeed like a take) and as the browser's preview.
 */
#ifndef OF_SAMPLES_H
#define OF_SAMPLES_H
#include "of_core.h"

#define SM_POOL (8u * 1024u * 1024u)    /* 16 MB of 16-bit samples */
#define SM_MAX 64
static int16_t sm_pool[SM_POOL];

typedef struct { uint32_t off, len; float rate; } of_smp;
static of_smp SMP[SM_MAX];
static volatile uint32_t sm_n;          /* published samples (one writer: the control flow) */
static uint32_t sm_top;                 /* the control flow's: the pool's next free sample */

/* ---- a bar-locked loop: a CATCH take or a sample, read at the sequencer's position (varispeed) ------------------ */
static void loop_render(const int16_t *p, uint32_t avail, float rate, float bpm, int32_t lat, double L, int bar0,
                        float *b, int m, double pos, float sps)
{
  if (!avail || bpm <= 0.0f) return;
  float rsps = rate * 60.0f / bpm / 4.0f;                 /* the source's samples per step */
  float fade = rate * 0.003f;                             /* 3 ms at the loop's edges */
  for (int k = 0; k < m; k++) {
    double q = pos + k / sps - bar0 * OF_STEPS;
    q -= L * (double)(int64_t)(q / L); if (q < 0.0) q += L;
    float fi = lat + (float)q * rsps;
    uint32_t i = (uint32_t)fi;
    if (i + 1 >= avail) continue;
    float fr = fi - (float)i;
    float y = (p[i] + (p[i + 1] - p[i]) * fr) * (1.0f / 32768.0f);
    float e1 = (float)q * rsps / fade, e2 = (float)(L - q) * rsps / fade;
    float g = e1 < e2 ? e1 : e2; if (g > 1.0f) g = 1.0f;
    b[k] += y * g;
  }
}

static void smp_loop_render(const of_layer *ly, float *b, int m, double pos, float sps)
{
  if (ly->smp >= sm_n) return;
  VIBE_ACQUIRE();
  const of_smp *s = &SMP[ly->smp];
  loop_render(&sm_pool[s->off], s->len, s->rate, ly->loop_bpm, 0, (double)(ly->loop_steps ? ly->loop_steps : 64), 0, b, m, pos, sps);
}

/* ---- a sample voice ------------------------------------------------------------------------------------------- */
static void sm_render(of_voice *v, const sm_patch *p, float *b, int m)
{
  if (p->smp >= sm_n) { v->active = 0; return; }
  VIBE_ACQUIRE();
  const of_smp *s = &SMP[p->smp];
  const int16_t *d = &sm_pool[s->off];
  double step = s->rate / SR * (p->mode == SM_PLAY ? vd_exp2(((float)v->note - p->root) / 12.0f) * lay_pmul[v->layer] : 1.0f);
  float g = v->vel * (1.0f / 32768.0f);
  for (int k = 0; k < m; k++) {
    uint32_t i = (uint32_t)v->spos;
    if (i + 1 >= s->len) { v->active = 0; return; }
    float fr = (float)(v->spos - i);
    float e = vd_env_next(&v->amp);
    if (v->amp.stage == 0) { v->active = 0; return; }
    b[k] += (d[i] + (d[i + 1] - d[i]) * fr) * g * e;
    v->spos += step;
  }
}

/* ---- the browser's preview: straight to the mix ---------------------------------------------------------------- */
static struct { uint8_t on, smp; double pos, step; float gain; } PV;

static void pv_start(int smp, float ratio, float gain)
{
  if (smp >= (int)sm_n || smp < 0) { PV.on = 0; return; }
  VIBE_ACQUIRE();
  PV.smp = (uint8_t)smp; PV.pos = 0.0; PV.step = SMP[smp].rate / SR * ratio; PV.gain = gain; PV.on = 1;
}

static inline float pv_tick(void)
{
  if (!PV.on) return 0.0f;
  const of_smp *s = &SMP[PV.smp];
  uint32_t i = (uint32_t)PV.pos;
  if (i + 1 >= s->len) { PV.on = 0; return 0.0f; }
  const int16_t *d = &sm_pool[s->off];
  float fr = (float)(PV.pos - i);
  PV.pos += PV.step;
  return (d[i] + (d[i + 1] - d[i]) * fr) * (1.0f / 32768.0f) * PV.gain;
}

#endif
