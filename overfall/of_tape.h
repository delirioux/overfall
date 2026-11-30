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

/* the audio lanes' own pitch shifters (29 Nov): taken when a ratio isn't 1, given back when it is again. Key: lane * 2
   + 0 the LOOP (its tempo kept: the pitch stays at any tempo, TUNE PITCH ONLY), + 1 the pads and keys (TUNE PITCH ONLY).
   (They were one, shared with LIVE 2's voice.) */
#define TPS_N 4
static of_shift tps[TPS_N];
static int8_t tps_who[TPS_N] = { -1, -1, -1, -1 };
static void tape_shift(int key, float *b, int m, float ratio)
{
  int k = -1; for (int i = 0; i < TPS_N; i++) if (tps_who[i] == key) k = i;
  if (ratio > 0.999f && ratio < 1.001f) { if (k >= 0) tps_who[k] = -1; return; }
  if (k < 0) { for (int i = 0; i < TPS_N && k < 0; i++) if (tps_who[i] < 0 || S.L[tps_who[i] / 2].role != R_AUDIO) k = i;
    if (k < 0) return;                                   /* (all four in use: as it is) */
    memset(&tps[k], 0, sizeof tps[k]); tps_who[k] = (int8_t)key; }
  for (int j = 0; j < m; j++) b[j] = shift_tick(&tps[k], b[j], ratio, 1200.0f);
}
static float tape_ratio(const of_layer *ly, float bpm, float src_bpm)   /* how much faster than recorded the loop is read */
{
  float spd = ly->tp_speed < 0 ? 0.5f : ly->tp_speed > 0 ? 2.0f : 1.0f;
  return src_bpm > 0.0f ? bpm / src_bpm * spd : spd;
}

/* src_bpm: the tempo the source was made at; bpm: the band's now */
static void tape_fx(of_layer *ly, float *buf, int m, float bpm, float src_bpm)
{
  if (!ly->pb || ly->pb >= PB_N) return;
  of_pbs *st = &pbs[ly->pb];
  P = st;
  (void)bpm; (void)src_bpm;                             /* (the pitch: tape_shift, on the loop and the pads apart – 29 Nov) */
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
