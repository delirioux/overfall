/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – CATCH, the audio flow's part: arm, a one-bar count-in on the bar line, then the take is recorded for
 * 4, 8 or 16 bars into a buffer of its own. The band plays along or stays silent with a click. The control flow reads
 * the buffer (one writer: this flow; ct_len published after the samples) and analyses the take (of_catchui.h).
 */
#ifndef OF_CATCH_H
#define OF_CATCH_H
#include "of_core.h"

enum { CT_IDLE, CT_WAIT, CT_COUNT, CT_REC, CT_DONE };

#define REC_MAX (48000 * 64)            /* 16 bars at 60 BPM, at up to 48 kHz (above that every 2nd sample is kept) */
static int16_t rec_buf[REC_MAX];

typedef struct {
  volatile uint8_t state;               /* CT_* */
  volatile uint8_t bars;                /* the take's length asked for */
  volatile uint8_t bars_done;           /* bars recorded so far */
  volatile uint8_t band;                /* 1 = the band plays along */
  volatile uint8_t input;               /* 0 = IN 1, 1 = IN 2 */
  volatile uint32_t len;                /* samples in rec_buf (published after the samples) */
  volatile float rate;                  /* rec_buf's sample rate */
  volatile float peak;                  /* input level, for the meter */
  volatile float bpm;                   /* the tempo the take was recorded at */
  volatile int32_t lat;                 /* input + output latency in rec_buf samples, to take off the front */
  volatile uint32_t take_no;            /* bumps with every finished take */
  volatile uint8_t bar0;                /* the bar of the cycle the take started on */
} of_ctpub;
static of_ctpub CT;

/* the notes played during the take (the keys, a MIDI keyboard, the DAW): one writer, this flow; ctm_n published after
   the note. Times in rec_buf samples from the take's start (no latency to take off: they are heard as they come) */
#define CTM_N 512
typedef struct { uint32_t t0, t1; uint8_t note, vel; } ct_mev;   /* t1 = 0: still held when the take ended */
static ct_mev ctm[CTM_N];
static volatile uint16_t ctm_n;
static int8_t ct_lane = -1;             /* the lane played into during the take: it sounds even with the band off */

/* the audio flow's own */
static uint8_t ct_stop_req; static uint32_t ct_stop_at;   /* REC pressed again: when (the take's length then) */
static uint8_t ct_click;                /* click during the take even with the band playing */
static uint8_t ct_div = 1, ct_phase;
static float ct_gain = 1.0f;
static float clk_env, clk_ph, clk_f;
static uint8_t ct_nocount;              /* the band already runs: the take starts on the next bar line, no count-in */
static uint32_t ct_bar_at, ct_bar_prev; /* rec_buf samples at the last two bar lines (a stop near one ends there) */

static void ct_arm(int bars, int band, int input, float gain, int nocount)
{
  ct_nocount = (uint8_t)nocount;
  CT.bars = (uint8_t)bars; CT.band = (uint8_t)band; CT.input = (uint8_t)input;
  ct_gain = gain;
  CT.bars_done = 0; ct_stop_req = 0;
  CT.len = 0; ctm_n = 0; ct_lane = -1;
  CT.state = CT_WAIT;
}

/* REC pressed again: ends on the nearest bar line – the one just passed when under half a bar ago, else the next */
static void ct_stop(void)
{
  if (CT.state == CT_REC && CT.bars_done >= 1 && ct_bar_at > ct_bar_prev && CT.len - ct_bar_at < (ct_bar_at - ct_bar_prev) / 2) {
    CT.len = ct_bar_at; CT.state = CT_DONE; CT.take_no = CT.take_no + 1; return;
  }
  if (CT.state == CT_WAIT || CT.state == CT_COUNT) { CT.state = CT_IDLE; CT.len = 0; return; }   /* (nothing yet: off) */
  ct_stop_req = 1; ct_stop_at = CT.len;
}
/* REC pressed again with nothing playing (the band stopped, a DAW that doesn't play): no bar line will come – it ends now */
static void ct_stop_now(void) { if (CT.state == CT_REC) { CT.state = CT_DONE; CT.take_no = CT.take_no + 1; } }
static void ct_cancel(void) { CT.state = CT_IDLE; CT.len = 0; }

/* a bar line in the sequencer */
static void ct_bar_line(float bpm, int bar)
{
  switch (CT.state) {
  case CT_WAIT: if (!ct_nocount) { CT.state = CT_COUNT; break; }   /* (fall through: no count-in) */
  /* fall through */
  case CT_COUNT:
    ct_div = SR > 50000.0f ? 2 : 1; ct_phase = 0;
    CT.rate = SR / ct_div; CT.bpm = bpm;
    CT.lat = (int32_t)((vibe_latency_in() + vibe_latency_out()) / ct_div);
    CT.len = 0; CT.bars_done = 0; CT.bar0 = (uint8_t)bar; ctm_n = 0; ct_bar_at = ct_bar_prev = 0;
    CT.state = CT_REC;
    break;
  case CT_REC:
    CT.bars_done = (uint8_t)(CT.bars_done + 1); ct_bar_prev = ct_bar_at; ct_bar_at = CT.len;
    if (CT.bars_done >= CT.bars || ct_stop_req) { CT.state = CT_DONE; CT.take_no = CT.take_no + 1; }
    break;
  default: break;
  }
}

/* a beat in the sequencer: the click during the count-in, and during the take when the band is silent */
static void ct_beat(int downbeat)
{
  if (CT.state == CT_COUNT || (CT.state == CT_REC && (!CT.band || ct_click))) { clk_env = 1.0f; clk_f = downbeat ? 1568.0f : 1047.0f; clk_ph = 0.0f; }
}

/* a key played (audio flow, C_NOTE_ON / C_NOTE_OFF): written down while the take runs */
static void ct_note_on(int lane, int note, int vel)
{
  if (CT.state == CT_COUNT || CT.state == CT_REC) ct_lane = (int8_t)lane;
  if (CT.state != CT_REC || note < 0 || note > 127) return;
  uint16_t n = ctm_n;
  if (n >= CTM_N) return;
  ctm[n].t0 = CT.len; ctm[n].t1 = 0; ctm[n].note = (uint8_t)note; ctm[n].vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
  VIBE_RELEASE();
  ctm_n = (uint16_t)(n + 1);
}
static void ct_note_off(int note)
{
  if (CT.state != CT_REC) return;
  for (int i = ctm_n - 1; i >= 0; i--) if (ctm[i].note == note && !ctm[i].t1) { ctm[i].t1 = CT.len > ctm[i].t0 ? CT.len : ctm[i].t0 + 1; break; }
}

/* 1 = the band is silenced now */
static int ct_band_muted(void) { return (CT.state == CT_COUNT || CT.state == CT_REC) && !CT.band; }

/* per sample, in the mix: records the input, returns the click */
static inline float ct_tick(const float *in1, const float *in2, int k)
{
  float click = 0.0f;
  if (clk_env > 0.0005f) {
    clk_ph += clk_f / SR; if (clk_ph >= 1.0f) clk_ph -= 1.0f;
    click = vd_sin(clk_ph) * clk_env * 0.25f;
    clk_env *= 0.9985f;
  }
  const float *src = CT.input ? in2 : in1;
  float x = src ? src[k] * ct_gain : 0.0f;
  float ax = vd_absf(x);
  if (ax > CT.peak) CT.peak = ax;
  if (CT.state == CT_REC) {
    if (++ct_phase >= ct_div) {
      ct_phase = 0;
      uint32_t n = CT.len;
      if (n < REC_MAX) {
        rec_buf[n] = (int16_t)(vd_clamp(x, -1.0f, 1.0f) * 32767.0f);
        VIBE_RELEASE();
        CT.len = n + 1;
      } else { CT.state = CT_DONE; CT.take_no = CT.take_no + 1; }
      if (ct_stop_req && CT.state == CT_REC) {          /* (26 Nov) asked to stop, and a bar's time went by without a bar line: it ends */
        uint32_t bar = CT.bars_done >= 1 && ct_bar_at > ct_bar_prev ? ct_bar_at - ct_bar_prev : (uint32_t)(CT.rate * 240.0f / (CT.bpm > 20.0f ? CT.bpm : 120.0f));
        if (CT.len - ct_stop_at > bar + (uint32_t)(CT.rate * 0.1f)) { CT.state = CT_DONE; CT.take_no = CT.take_no + 1; }
      }
    }
  }
  return click;
}

#endif
