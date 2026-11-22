/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – sampling, the audio flow's part: RESAMPLE records whole bars of the mix (or one layer) from the next bar
 * line; GRAB keeps the input's last seconds in a ring, always, so a sound already played can still be taken. One
 * writer each (this flow); lengths are published after the samples. The control flow turns them into samples.
 */
#ifndef OF_SAMPLING_H
#define OF_SAMPLING_H
#include "of_core.h"

#define RS_MAX (48000 * 24)
static int16_t rs_buf[RS_MAX];
enum { RS_IDLE, RS_WAIT, RS_REC, RS_DONE };
typedef struct {
  volatile uint8_t state, bars, layer;  /* layer 255 = the whole mix */
  volatile uint32_t len, take;
  volatile float rate, bpm;
} of_rspub;
static of_rspub RS;
static uint8_t rs_done_bars, rs_div = 1, rs_ph;

static void rs_arm(int bars, int layer) { RS.bars = (uint8_t)bars; RS.layer = (uint8_t)layer; RS.len = 0; RS.state = RS_WAIT; }

static void rs_bar_line(float bpm)
{
  if (RS.state == RS_WAIT) {
    rs_div = SR > 50000.0f ? 2 : 1; rs_ph = 0;
    RS.rate = SR / rs_div; RS.bpm = bpm; RS.len = 0; rs_done_bars = 0; RS.state = RS_REC;
  } else if (RS.state == RS_REC) {
    if (++rs_done_bars >= RS.bars) { RS.state = RS_DONE; RS.take = RS.take + 1; }
  }
}

static inline void rs_tick(float x)
{
  if (RS.state != RS_REC) return;
  if (++rs_ph < rs_div) return;
  rs_ph = 0;
  uint32_t n = RS.len;
  if (n >= RS_MAX) { RS.state = RS_DONE; RS.take = RS.take + 1; return; }
  rs_buf[n] = (int16_t)(vd_clamp(x, -1.0f, 1.0f) * 32767.0f);
  VIBE_RELEASE();
  RS.len = n + 1;
}

/* GRAB: the input's last 8 seconds (at 48 kHz) */
#define GR_N (48000 * 8)
static int16_t gr_ring[GR_N];
static volatile uint32_t gr_pos;        /* the next sample to write */
static volatile uint32_t gr_filled;     /* how much of the ring holds input */
static inline void gr_tick(float x)
{
  uint32_t p = gr_pos;
  gr_ring[p] = (int16_t)(vd_clamp(x, -1.0f, 1.0f) * 32767.0f);
  if (gr_filled < GR_N) gr_filled = gr_filled + 1;
  gr_pos = p + 1 >= GR_N ? 0 : p + 1;
}

#endif
