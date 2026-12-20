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
#define EN_N 4096                       /* (2048 of it up to 96 kHz: en_n) */
static float en_buf[OF_LAYERS][EN_N];
static int en_pos, en_n = 2048;
static float en_ph;

/* x in, returns the wet left and right (without the dry) */
static inline void ensemble_tick(int li, float x, float *wl, float *wr, float d1, float d2)
{
  float *b = en_buf[li];
  b[en_pos] = x;
  float p1 = en_pos - d1; if (p1 < 0.0f) p1 += en_n;
  float p2 = en_pos - d2; if (p2 < 0.0f) p2 += en_n;
  int i1 = (int)p1, i2 = (int)p2;
  float f1 = p1 - i1, f2 = p2 - i2;
  if (i1 >= en_n) i1 = 0; if (i2 >= en_n) i2 = 0;         /* (a hair below 0 rounds up to the end: place 0) */
  int j1 = i1 + 1 >= en_n ? 0 : i1 + 1, j2 = i2 + 1 >= en_n ? 0 : i2 + 1;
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
  int i = (int)p; float f = p - i; if (i >= DL_N) i = 0; int j = (i + 1) % DL_N;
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
/* COMP (7 Dec, MIXER: SHIFT + knob 1): how hard the glue works, 0..1 – 0.5 is the bus as it always was (3:1 above -16 dBFS,
   +6.4 dB make-up). Down: gentler, lower threshold out of the way, less make-up; up: a higher ratio and a lower threshold,
   the make-up raised by what that takes off a full band – as loud as the default, and the -1 dBFS limiter after it stays.
   The control flow's; every power-on 0.5, not kept in a groove. */
static volatile float MC_AMT = 0.5f;
static float mc_last = -1.0f, mc_th = 0.158f, mc_ex = 1.0f / 3.0f - 1.0f, mc_mk = 2.1f;
#define MC_REF 0.33f                                 /* a full band's level on the bus */
static inline void mc_amount(void)
{
  float a = vd_clamp(MC_AMT, 0.0f, 1.0f); mc_last = MC_AMT;
  if (a == 0.5f) { mc_th = 0.158f; mc_ex = 1.0f / 3.0f - 1.0f; mc_mk = 2.1f; return; }   /* (the default: exactly the bus as it was) */
  mc_th = 0.158f * vd_exp2(-12.0f * (a - 0.5f) / 6.0206f);   /* -10 .. -16 .. -22 dBFS */
  mc_ex = 1.0f / (1.0f + 4.0f * a) - 1.0f;                   /* 1:1 .. 3:1 .. 5:1 */
  mc_mk = a < 0.5f ? 2.1f * vd_exp2(6.4f * (a - 0.5f) * 2.0f / 6.0206f) : 2.1f;   /* 0 .. +6.4 dB */
  if (a > 0.5f) mc_mk = 2.1f * vd_pow(MC_REF / 0.158f, 1.0f / 3.0f - 1.0f) / vd_pow(MC_REF / mc_th, mc_ex);   /* (what the harder squeeze takes from a full band, given back: as loud as the default, denser – 19 Dec: it got 5 dB softer) */
}
static float mc_att, mc_rel, mc_lrel;

static void fx_init(void)
{
  memset(en_buf, 0, sizeof en_buf); memset(dl_l, 0, sizeof dl_l); memset(dl_r, 0, sizeof dl_r);
  en_n = SR > 100000.0f ? EN_N : 2048;   /* (15.5 ms, up to 192 kHz) */
  en_pos = 0; dl_pos = 0; en_ph = 0.0f;
  mc_att = vd_coef(0.008f, SR); mc_rel = vd_coef(0.18f, SR); mc_lrel = vd_coef(0.12f, SR);
}

/* a stereo-linked glue compressor (ratio 3:1 above -16 dBFS), make-up, a look-ahead limiter at -1 dBFS (it turns the
 * mix down 1.3 ms before a peak arrives, so even extreme settings do not crunch), then a soft ceiling for what slips
 * through. Anything not a number (a filter driven past its limits) is silenced here and the bus starts again. */
#define LIM_LA 64                                    /* look-ahead, samples */
static float lim_buf[2][LIM_LA], lim_env;
static int lim_w;
static inline void master_tick(float *L, float *R)
{
  if (!(*L - *L == 0.0f) || !(*R - *R == 0.0f)) {   /* NaN or infinite: silence, and the bus's memory cleared */
    *L = *R = 0.0f; mc_env = 0.0f; lim_env = 0.0f;
    for (int i = 0; i < LIM_LA; i++) lim_buf[0][i] = lim_buf[1][i] = 0.0f;
  }
  float a = vd_maxf(vd_absf(*L), vd_absf(*R));
  float c = a > mc_env ? mc_att : mc_rel;
  mc_env = a + (mc_env - a) * c;
  if (MC_AMT != mc_last) mc_amount();                /* (COMP turned: the three worked out once) */
  float th = mc_th;                                  /* -16 dBFS at the default */
  float g = 1.0f;
  if (mc_env > th) g = vd_pow(mc_env / th, mc_ex);
  mc_gain = g;
  float makeup = mc_mk;                              /* +6.4 dB at the default */
  float l = *L * g * makeup, r = *R * g * makeup;
  /* the limiter: the peak seen now sets the gain for the sample LIM_LA later; up in 0.4 ms, down over 120 ms */
  {
    float pk = vd_maxf(vd_absf(l), vd_absf(r));
    if (pk > lim_env) lim_env += (pk - lim_env) * 0.06f;   /* (about 16 samples: there before the peak is out) */
    else lim_env = pk + (lim_env - pk) * mc_lrel;
    float dl = lim_buf[0][lim_w], dr = lim_buf[1][lim_w];
    lim_buf[0][lim_w] = l; lim_buf[1][lim_w] = r;
    if (++lim_w >= LIM_LA) lim_w = 0;
    const float T = 0.89f;                           /* -1 dBFS */
    float lg = lim_env > T ? T / lim_env : 1.0f;
    l = dl * lg; r = dr * lg;
  }
  /* the ceiling: linear up to 0.7, then softly to 0.98 */
  if (vd_absf(l) > 0.7f) l = (l > 0 ? 1.0f : -1.0f) * (0.7f + 0.28f * vd_tanh((vd_absf(l) - 0.7f) / 0.28f));
  if (vd_absf(r) > 0.7f) r = (r > 0 ? 1.0f : -1.0f) * (0.7f + 0.28f * vd_tanh((vd_absf(r) - 0.7f) / 0.28f));
  *L = l; *R = r;
}

#endif
