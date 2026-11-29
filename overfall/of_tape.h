/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – an audio layer's TAPE processing, after the loop is read (of_samples.h: speed, reverse, chop): pitch,
 * apart from the speed or with it, a filter, and the layer's own pedalboard – the LIVE pedals, a board of state each
 * (of_live.h pbs). Audio flow only.
 */
#ifndef OF_TAPE_H
#define OF_TAPE_H
#include "of_live.h"

/* a free board state for a new audio layer: 1 .. PB_N-1, 0 = none left */
static int pb_alloc(void)
{
  for (int k = 1; k < PB_N; k++) {
    int used = 0;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].pb == k) used = 1;
    if (!used) { pb_reset(&pbs[k]); return k; }
  }
  return 0;
}

static void tape_defaults(of_layer *ly)
{
  ly->tp_cut = 0.5f; ly->tp_res = 0.15f;
  ly->pb = (uint8_t)pb_alloc();
  ly->board_n = 0;
}

/* src_bpm: the tempo the source was made at; bpm: the band's now */
static void tape_fx(of_layer *ly, float *buf, int m, float bpm, float src_bpm)
{
  if (!ly->pb || ly->pb >= PB_N) return;
  of_pbs *st = &pbs[ly->pb];
  P = st;
  float spd = ly->tp_speed < 0 ? 0.5f : ly->tp_speed > 0 ? 2.0f : 1.0f;
  float r = src_bpm > 0.0f ? bpm / src_bpm * spd : spd;   /* how much faster than recorded it is read */
  float ratio = vd_exp2(ly->tp_pitch / 12.0f) * (r > 0.0f ? 1.0f / r : 1.0f);   /* the pitch stays at any tempo (29 Nov) */
  if (ratio < 0.999f || ratio > 1.001f) for (int k = 0; k < m; k++) buf[k] = shift_tick(&ps[1][0], buf[k], ratio, 1200.0f);
  if (ly->st_bits) {                                    /* STRETCH's BITS: 12-bit at half the rate, 8-bit at a quarter */
    int hold = ly->st_bits == 1 ? 2 : 4;
    float q = ly->st_bits == 1 ? 2048.0f : 128.0f;
    for (int k = 0; k < m; k++) {
      if (st->st_n_ <= 0) { float x = vd_clamp(buf[k], -1.0f, 1.0f) * q; st->st_hold_ = (float)(int)(x + (x < 0.0f ? -0.5f : 0.5f)) / q; st->st_n_ = hold; }
      st->st_n_--; buf[k] = st->st_hold_;
    }
  }
  float c = ly->tp_cut;
  if (c < 0.48f || c > 0.52f) {
    vd_svf_c fc;
    int hp = c > 0.5f;
    float f = hp ? 20.0f * vd_exp2((c - 0.5f) * 2.0f * 8.0f) : 20000.0f * vd_exp2(-(0.5f - c) * 2.0f * 7.0f);
    vd_svf_set(&fc, vd_clamp(f, 20.0f, SR * 0.45f), 0.6f + ly->tp_res * 8.0f, SR);
    for (int k = 0; k < m; k++) { vd_svf_out o = vd_svf_tick(&pf_svf[1], &fc, buf[k]); buf[k] = hp ? o.hp : o.lp; }
  }
  P = &pbs[0];
  pb_mono(st, ly->board, ly->board_n, buf, m, pd_ok_lane[(ly - S.L) % OF_LAYERS]);
}

#endif
