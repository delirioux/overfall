/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the LFOs (K3), the audio flow's part: two per layer, each a wave (sine, triangle, ramps, square, a random
 * step, a random drift) in time with the band (1/16 to 8 bars, its phase locked to the bar) or free (Hz), moving one
 * thing: the level, the place in Siren Space, the pitch, or any of the SOUND page's settings. Every sub-block the
 * settings are moved before the voices play and put back after the mix, so nothing is written for good.
 */
#ifndef OF_LFO_H
#define OF_LFO_H
#include "of_core.h"

static const float LF_BARS[LF_NSYNC] = { 0.0625f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f };
static float lf_ph[OF_LAYERS][2];          /* free LFOs: their phase */
static float lf_sh[OF_LAYERS][2][2];       /* S&H / drift: the last value, the next */
static float lf_last[OF_LAYERS][2];        /* the phase a sub-block ago (a new cycle: a new random value) */
static float lf_gain[OF_LAYERS];
static float lf_out[OF_LAYERS][2];         /* the value, for the page */
static struct { float *f; float v; } lf_saved[OF_LAYERS * 4];
static int lf_nsaved;
static uint32_t lf_rng = 0x1234567u;

static float lf_rand(void) { lf_rng ^= lf_rng << 13; lf_rng ^= lf_rng >> 17; lf_rng ^= lf_rng << 5; return (float)(lf_rng & 0xFFFF) / 32767.5f - 1.0f; }

static void lf_save(float *f) { if (lf_nsaved < (int)(sizeof lf_saved / sizeof lf_saved[0])) { lf_saved[lf_nsaved].f = f; lf_saved[lf_nsaved].v = *f; lf_nsaved++; } }

/* -1..1 for LFO k of layer i; pos: the band's place in steps (the pattern's), m: the sub-block */
static float lf_value(int i, int k, const of_lfo *o, double pos, int m)
{
  float ph;
  if (o->sync) {
    float bars = LF_BARS[(int)o->rate % LF_NSYNC];
    double c = pos / (OF_STEPS * bars);
    ph = (float)(c - (double)(int64_t)c);
  } else {
    float hz = o->rate < 0.01f ? 0.01f : o->rate;
    lf_ph[i][k] += hz * m / SR; if (lf_ph[i][k] >= 1.0f) lf_ph[i][k] -= (float)(int)lf_ph[i][k];
    ph = lf_ph[i][k];
  }
  if (ph < lf_last[i][k]) { lf_sh[i][k][0] = lf_sh[i][k][1]; lf_sh[i][k][1] = lf_rand(); }   /* a new cycle */
  lf_last[i][k] = ph;
  switch (o->shape) {
  case LFS_TRI: return ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;
  case LFS_UP: return ph * 2.0f - 1.0f;
  case LFS_DOWN: return 1.0f - ph * 2.0f;
  case LFS_SQUARE: return ph < 0.5f ? 1.0f : -1.0f;
  case LFS_SH: return lf_sh[i][k][1];
  case LFS_DRIFT: { float a = lf_sh[i][k][0], b = lf_sh[i][k][1], t = ph * ph * (3.0f - 2.0f * ph); return a + (b - a) * t; }
  default: return vd_sin(ph);
  }
}

/* before the voices: every LFO moves its thing (pos: the pattern's step) */
static void lfo_apply(double pos, int m)
{
  lf_nsaved = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    lf_gain[i] = 1.0f;
    if (!ly->role) continue;
    for (int k = 0; k < 2; k++) {
      const of_lfo *o = &ly->lfo[k];
      if (!o->on || !o->dest) { lf_out[i][k] = 0.0f; continue; }
      float w = lf_value(i, k, o, pos, m);
      lf_out[i][k] = w;
      float v = w * vd_clamp(o->depth, -1.0f, 1.0f);
      switch (o->dest) {
      case LFD_LEVEL: lf_gain[i] *= vd_clamp(1.0f + v, 0.0f, 2.0f); break;
      case LFD_PITCH: lay_pmul[i] *= vd_exp2(v); break;        /* depth 100 %: an octave each way */
      case LFD_PAN:
        lf_save(&ly->pan); lf_save(&ly->sp_az);
        ly->pan = vd_clamp(ly->pan + v, -1.0f, 1.0f);
        ly->sp_az = vd_clamp(ly->sp_az + v * 90.0f, -180.0f, 180.0f);
        break;
      case LFD_SOUND: {
        if ((o->pid >> 8) != ly->engine || o->off + sizeof(float) > sizeof(of_layer)) break;   /* another engine now */
        float *f = (float *)(void *)((uint8_t *)ly + o->off);
        lf_save(f);
        if (o->log && o->lo > 0.0f) *f = vd_clamp(*f * vd_exp2(v * 0.5f * vd_log2(o->hi / o->lo)), o->lo, o->hi);
        else *f = vd_clamp(*f + v * 0.5f * (o->hi - o->lo), o->lo, o->hi);
        break; }
      default: break;
      }
    }
  }
}

/* after the mix: everything back as it was */
static void lfo_restore(void)
{
  while (lf_nsaved > 0) { lf_nsaved--; *lf_saved[lf_nsaved].f = lf_saved[lf_nsaved].v; }
}

#endif
