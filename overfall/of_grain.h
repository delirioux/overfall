/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the GRAIN engine's sound (of_engines.h makes its sources and starts its voices): up to eight overlapping
 * grains a voice, each a windowed piece of the source at its own place and pitch, spread around a position that scans.
 */
#ifndef OF_GRAIN_H
#define OF_GRAIN_H
#include "of_samples.h"

static void gr_render(of_voice *v, const gr_patch *p, float *out, int n)
{
  const float *fsrc = 0; const int16_t *isrc = 0; uint32_t len; float rate;
  if (p->src == 3) {
    if (p->smp >= sm_n) { v->active = 0; return; }
    VIBE_ACQUIRE();
    isrc = &sm_pool[SMP[p->smp].off]; len = SMP[p->smp].len; rate = SMP[p->smp].rate;
  } else { fsrc = gr_src[p->src % 3]; len = GS_N; rate = SR; }
  if (len < 64) { v->active = 0; return; }
  /* the source's own pitch: 110 Hz for the made ones, the sample's root for a sample (60 when unknown) */
  float root = p->src == 3 ? (p->root > 0.0f ? p->root : 60.0f) : 45.0f;
  float ratio = vd_exp2(((float)v->note - root) / 12.0f) * lay_pmul[v->layer] * rate / SR;
  int32_t glen = (int32_t)(p->size * SR); if (glen < 64) glen = 64;
  float every = SR / (p->density > 1.0f ? p->density : 1.0f);
  for (int i = 0; i < n; i++) {
    if ((v->gnext -= 1.0f) <= 0.0f) {                 /* a new grain, in the first free place */
      v->gnext += every * (0.7f + 0.6f * (vd_noise_next(&v->nz) * 0.5f + 0.5f));
      for (int g = 0; g < 8; g++) if (v->ga[g] >= v->gl[g]) {
        float at = v->gscan + p->spray * 0.5f * vd_noise_next(&v->nz);
        at -= (float)(int)at; if (at < 0.0f) at += 1.0f;
        v->gp[g] = at * (len - 2); v->ga[g] = 0; v->gl[g] = glen;
        v->gs[g] = ratio * vd_exp2(p->detune * vd_noise_next(&v->nz) / 1200.0f);
        break;
      }
    }
    float y = 0.0f;
    for (int g = 0; g < 8; g++) {
      if (v->ga[g] >= v->gl[g]) continue;
      float w = gr_win[(int)((float)v->ga[g] / v->gl[g] * 511.0f)];
      uint32_t k = (uint32_t)v->gp[g]; float fr = v->gp[g] - k;
      if (k + 1 >= len) {                                   /* round to its start (a short source read fast: more than once round) */
        v->gp[g] -= len - 2; k = (uint32_t)v->gp[g];
        if (k + 1 >= len) { k %= len - 2; v->gp[g] = k + fr; }
      }
      float s = isrc ? (isrc[k] + (isrc[k + 1] - isrc[k]) * fr) * (1.0f / 32768.0f) : fsrc[k] + (fsrc[k + 1] - fsrc[k]) * fr;
      y += s * w;
      v->gp[g] += v->gs[g]; v->ga[g]++;
    }
    v->gscan += p->scan / SR; if (v->gscan >= 1.0f) v->gscan -= 1.0f;
    float a = vd_env_next(&v->amp);
    out[i] += y * a * v->vel * 0.35f;
  }
  if (!v->amp.stage) v->active = 0;
}

#endif
