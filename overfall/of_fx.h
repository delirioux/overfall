/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the mix effects, all in the audio flow: a stereo ensemble per layer (width), a tempo-synced ping-pong
 * delay as a send, and the master bus (a glue compressor, make-up gain and a soft ceiling).
 */
#ifndef OF_FX_H
#define OF_FX_H
#include "of_core.h"

/* ---- width: a two-tap ensemble per layer ---------------------------------------------------------------------- */
#define EN_N 2048
static float en_buf[OF_LAYERS][EN_N];
static int en_pos;
static float en_ph;

/* x in, returns the wet left and right (without the dry) */
static inline void ensemble_tick(int li, float x, float *wl, float *wr, float d1, float d2)
{
  float *b = en_buf[li];
  b[en_pos] = x;
  float p1 = en_pos - d1; if (p1 < 0.0f) p1 += EN_N;
  float p2 = en_pos - d2; if (p2 < 0.0f) p2 += EN_N;
  int i1 = (int)p1, i2 = (int)p2;
  float f1 = p1 - i1, f2 = p2 - i2;
  int j1 = (i1 + 1) % EN_N, j2 = (i2 + 1) % EN_N;
  *wl = b[i1] + (b[j1] - b[i1]) * f1;
  *wr = b[i2] + (b[j2] - b[i2]) * f2;
}

/* ---- the delay: ping-pong, a dotted eighth by default, darkened on every repeat ------------------------------ */
#define DL_N 131072
static float dl_l[DL_N], dl_r[DL_N];
static int dl_pos;
static float dl_lp_l, dl_lp_r;

static inline void delay_tick(float in, float len, float fb, float *ol, float *or_)
{
  float p = dl_pos - len; if (p < 0.0f) p += DL_N;
  int i = (int)p; float f = p - i; int j = (i + 1) % DL_N;
  float yl = dl_l[i] + (dl_l[j] - dl_l[i]) * f;
  float yr = dl_r[i] + (dl_r[j] - dl_r[i]) * f;
  dl_lp_l += (yl - dl_lp_l) * 0.45f;
  dl_lp_r += (yr - dl_lp_r) * 0.45f;
  /* ping-pong: the input enters left, each side feeds the other */
  dl_l[dl_pos] = in + dl_lp_r * fb + 1e-20f;
  dl_r[dl_pos] = dl_lp_l * fb + 1e-20f;
  if (++dl_pos >= DL_N) dl_pos = 0;
  *ol = yl; *or_ = yr;
}

/* ---- the master bus ------------------------------------------------------------------------------------------- */
static float mc_env, mc_gain = 1.0f;
static float mc_att, mc_rel;

static void fx_init(void)
{
  memset(en_buf, 0, sizeof en_buf); memset(dl_l, 0, sizeof dl_l); memset(dl_r, 0, sizeof dl_r);
  en_pos = 0; dl_pos = 0; en_ph = 0.0f;
  mc_att = vd_coef(0.008f, SR); mc_rel = vd_coef(0.18f, SR);
}

/* a stereo-linked glue compressor (ratio 3:1 above -16 dBFS), make-up, then a soft ceiling just under full scale */
static inline void master_tick(float *L, float *R)
{
  float a = vd_maxf(vd_absf(*L), vd_absf(*R));
  float c = a > mc_env ? mc_att : mc_rel;
  mc_env = a + (mc_env - a) * c;
  float th = 0.158f;                                 /* -16 dBFS */
  float g = 1.0f;
  if (mc_env > th) g = vd_pow(mc_env / th, 1.0f / 3.0f - 1.0f);
  mc_gain = g;
  float makeup = 2.1f;                               /* +6.4 dB */
  float l = *L * g * makeup, r = *R * g * makeup;
  /* the ceiling: linear up to 0.7, then softly to 0.98 */
  if (vd_absf(l) > 0.7f) l = (l > 0 ? 1.0f : -1.0f) * (0.7f + 0.28f * vd_tanh((vd_absf(l) - 0.7f) / 0.28f));
  if (vd_absf(r) > 0.7f) r = (r > 0 ? 1.0f : -1.0f) * (0.7f + 0.28f * vd_tanh((vd_absf(r) - 0.7f) / 0.28f));
  *L = l; *R = r;
}

#endif
