/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – LIVE, the audio flow's part: the audio input as a channel in the mixer (a layer slot with the role INPUT),
 * through a pedalboard. IN 1, IN 2, or IN 1 + 2 as one stereo channel. Each pedal type is on the board at most once;
 * its state is kept per side (left, right).
 */
#ifndef OF_LIVE_H
#define OF_LIVE_H
#include "of_core.h"

enum { PD_FILTER, PD_DRIVE, PD_FUZZ, PD_CHORUS, PD_FLANGER, PD_TAPE, PD_COUNT };
static const char *const PEDAL_NAME[PD_COUNT] = { "FILTER", "DRIVE", "FUZZ", "CHORUS", "FLANGER", "TAPE" };
static const char *const PEDAL_KNOB[PD_COUNT][4] = {
  { "FREQ", "RES", "MODE", "MIX" }, { "GAIN", "TONE", "LEVEL", "MIX" }, { "GAIN", "TONE", "LEVEL", "MIX" },
  { "RATE", "DEPTH", "SPREAD", "MIX" }, { "RATE", "FDBK", "DEPTH", "MIX" }, { "WOW", "SAT", "FLUTTER", "MIX" },
};
static const float PEDAL_DEF[PD_COUNT][4] = {
  { 0.62f, 0.30f, 0.0f, 1.0f }, { 0.48f, 0.55f, 0.6f, 1.0f }, { 0.55f, 0.45f, 0.5f, 1.0f },
  { 0.25f, 0.60f, 0.7f, 0.5f }, { 0.18f, 0.70f, 0.6f, 0.5f }, { 0.20f, 0.45f, 0.3f, 1.0f },
};
/* the pedals' body colours (the board on the LIVE page) */
static const uint32_t PEDAL_COLOUR[PD_COUNT] = { 0x1C3B44, 0x5A2E1E, 0x4A1E2E, 0x23405A, 0x3E2D5A, 0x4A4230 };

#define BOARD_N PD_COUNT
typedef struct { uint8_t type, on; float p[4]; } of_pedal;

typedef struct {
  volatile uint8_t on;                  /* the input channel exists */
  volatile uint8_t slot;                /* its layer slot */
  volatile uint8_t mode;                /* 0 IN 1, 1 IN 2, 2 IN 1 + 2 stereo */
  volatile uint8_t dry;                 /* 1 = the pedals skipped */
  volatile float in_l, in_r, out_l, out_r;   /* meters */
} of_livepub;
static of_livepub LV;

/* the audio flow's own */
static of_pedal board[BOARD_N];
static int board_n;
static float lv_r[OF_SUB];              /* the right side of a stereo input, beside lbuf[slot] */

/* pedal state, per side */
static vd_svf pf_svf[2]; static float pd_lp[2][3];
#define CH_N 2048
static float ch_buf[2][CH_N]; static int ch_pos; static float ch_ph;
#define FL_N 1024
static float fl_buf[2][FL_N]; static int fl_pos; static float fl_ph, fl_fb[2];
#define TP_N 4096
static float tp_buf[2][TP_N]; static int tp_pos; static float tp_ph, tp_ph2; static vd_noise tp_nz;

static inline float rd_frac(const float *b, int n, int pos, float d)
{
  float p = pos - d; while (p < 0.0f) p += n;
  int i = (int)p; float f = p - i; int j = i + 1; if (j >= n) j = 0;
  return b[i] + (b[j] - b[i]) * f;
}

static void live_reset_state(void)
{
  memset(pf_svf, 0, sizeof pf_svf); memset(pd_lp, 0, sizeof pd_lp);
  memset(ch_buf, 0, sizeof ch_buf); memset(fl_buf, 0, sizeof fl_buf); memset(tp_buf, 0, sizeof tp_buf);
  fl_fb[0] = fl_fb[1] = 0.0f;
}

/* the board a new input channel starts with (both flows fill their own copy with it) */
static void board_default(of_pedal *b, int *n)
{
  static const uint8_t T[] = { PD_FILTER, PD_DRIVE, PD_CHORUS, PD_TAPE };
  *n = 0;
  for (int i = 0; i < 4; i++) {
    of_pedal *p = &b[(*n)++];
    p->type = T[i]; p->on = T[i] == PD_FILTER || T[i] == PD_TAPE;
    for (int k = 0; k < 4; k++) p->p[k] = PEDAL_DEF[T[i]][k];
  }
}

/* one pedal, one sample, one side; the time-based pedals advance their shared positions once per sample (live_tick) */
static inline float pedal_tick(const of_pedal *pd, float x, int s)
{
  const float *p = pd->p;
  float y = x;
  switch (pd->type) {
  case PD_FILTER: {
    vd_svf_c c; vd_svf_set(&c, 40.0f * vd_exp2(p[0] * 9.0f), 0.5f + p[1] * 8.0f, SR);
    vd_svf_out o = vd_svf_tick(&pf_svf[s], &c, x);
    y = p[2] < 0.33f ? o.lp : p[2] < 0.66f ? o.bp : o.hp;
    break; }
  case PD_DRIVE: {
    float g = 1.0f + p[0] * 20.0f;
    float d = vd_tanh(x * g) / vd_tanh(g) ;
    float a = 0.05f + p[1] * 0.9f;                       /* tone: a one-pole low-pass */
    pd_lp[s][0] += (d - pd_lp[s][0]) * a;
    y = pd_lp[s][0] * (0.2f + p[2] * 1.6f);
    break; }
  case PD_FUZZ: {
    float g = 2.0f + p[0] * 60.0f;
    float d = vd_clamp(x * g, -1.0f, 1.0f);
    d = d * 0.7f + vd_absf(d) * 0.3f;                      /* a little rectified octave */
    float a = 0.04f + p[1] * 0.7f;
    pd_lp[s][1] += (d - pd_lp[s][1]) * a;
    y = pd_lp[s][1] * (0.1f + p[2] * 0.9f);
    break; }
  case PD_CHORUS: {
    ch_buf[s][ch_pos] = x;
    float ph = ch_ph + (s ? p[2] * 0.25f : 0.0f);
    float d = (0.007f + 0.008f * p[1] * (0.5f + 0.5f * vd_sin(ph))) * SR;
    y = rd_frac(ch_buf[s], CH_N, ch_pos, d);
    break; }
  case PD_FLANGER: {
    float ph = fl_ph + (s ? 0.25f : 0.0f);
    float d = (0.0005f + 0.004f * p[2] * (0.5f + 0.5f * vd_sin(ph))) * SR;
    float w = rd_frac(fl_buf[s], FL_N, fl_pos, d);
    fl_buf[s][fl_pos] = x + w * p[1] * 0.92f + 1e-20f;
    y = w;
    break; }
  case PD_TAPE: {
    float sat = 1.0f + p[1] * 4.0f;
    float xs = vd_tanh(x * sat) / vd_tanh(sat);
    tp_buf[s][tp_pos] = xs;
    float d = (0.012f + 0.0035f * p[0] * vd_sin(tp_ph) + 0.0006f * p[2] * vd_sin(tp_ph2)) * SR;
    y = rd_frac(tp_buf[s], TP_N, tp_pos, d);
    pd_lp[s][2] += (y - pd_lp[s][2]) * 0.55f;            /* tape's soft top end */
    y = pd_lp[s][2];
    break; }
  }
  return x + (y - x) * p[3];                               /* the mix knob */
}

/* fills lbuf[slot] (left or mono) and lv_r for one sub-block */
static void live_tick(const float *in1, const float *in2, int s0, int m, float *outl)
{
  int st = LV.mode == 2;
  float pkl = LV.in_l, pkr = LV.in_r, pol = LV.out_l, por = LV.out_r;
  for (int k = 0; k < m; k++) {
    float a = 0.0f, b = 0.0f;
    if (LV.mode == 0) a = in1 ? in1[s0 + k] : 0.0f;
    else if (LV.mode == 1) a = in2 ? in2[s0 + k] : 0.0f;
    else { a = in1 ? in1[s0 + k] : 0.0f; b = in2 ? in2[s0 + k] : 0.0f; }
    if (vd_absf(a) > pkl) pkl = vd_absf(a);
    if (st && vd_absf(b) > pkr) pkr = vd_absf(b);
    if (!LV.dry) {
      for (int i = 0; i < board_n; i++) {
        if (!board[i].on) continue;
        a = pedal_tick(&board[i], a, 0);
        if (st) b = pedal_tick(&board[i], b, 1);
      }
    }
    /* the shared positions and phases of the time-based pedals */
    if (++ch_pos >= CH_N) ch_pos = 0;
    if (++fl_pos >= FL_N) fl_pos = 0;
    if (++tp_pos >= TP_N) tp_pos = 0;
    float rate_ch = 0.1f, rate_fl = 0.05f, wow = 0.6f;
    for (int i = 0; i < board_n; i++) {
      if (board[i].type == PD_CHORUS) rate_ch = 0.1f + board[i].p[0] * 3.0f;
      if (board[i].type == PD_FLANGER) rate_fl = 0.03f + board[i].p[0] * 1.5f;
    }
    ch_ph += rate_ch / SR; if (ch_ph >= 1.0f) ch_ph -= 1.0f;
    fl_ph += rate_fl / SR; if (fl_ph >= 1.0f) fl_ph -= 1.0f;
    tp_ph += wow / SR; if (tp_ph >= 1.0f) tp_ph -= 1.0f;
    tp_ph2 += 7.5f / SR; if (tp_ph2 >= 1.0f) tp_ph2 -= 1.0f;
    if (!st) b = a;
    a = vd_clamp(a, -2.0f, 2.0f); b = vd_clamp(b, -2.0f, 2.0f);
    outl[k] = a; lv_r[k] = b;
    if (vd_absf(a) > pol) pol = vd_absf(a);
    if (vd_absf(b) > por) por = vd_absf(b);
  }
  if (!st) pkr = pkl;
  LV.in_l = pkl; LV.in_r = pkr; LV.out_l = pol; LV.out_r = por;
}

#endif
