/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – MIDI, clock and CV/Gate, the audio flow's part. The settings (MS) are the control flow's: it is their one
 * writer (the MIDI page, of_midiui.h); the audio flow only reads them. Everything that leaves the device leaves from
 * here, from the audio flow, sample-exact: notes per layer on their channel, CC for the knobs, MIDI thru, the clock
 * (the SDK makes the F8s, we keep its tempo and START / STOP), and one layer on CV OUT + GATE OUT or the clock on GATE.
 * CLK IN arrives as pulses (VIBE_EV_CLOCK, forwarded by the control flow): their tempo and their phase lead the band.
 */
#ifndef OF_MIDI_H
#define OF_MIDI_H
#include "of_core.h"

enum { CK_AUTO, CK_INTERNAL, CK_MIDI, CK_CLKIN };          /* clock source */
enum { GT_NOTES, GT_16, GT_8, GT_4 };                       /* what GATE OUT does */
enum { MI_CH_LAYER, MI_OMNI, MI_CH_ONE };                   /* what notes coming in play: every layer on the channel, the
                                                               selected one, or one layer a channel (Program Change picks it) */

typedef struct {
  uint8_t clock_src, clk_ppq, clock_out;
  uint8_t notes_out, thru, cc_out;
  uint8_t in_mode;
  uint8_t cv_layer;                     /* 255 = none */
  uint8_t gate_mode;
  uint8_t lay_out[OF_LAYERS];           /* notes out per layer */
  uint8_t lay_ch[OF_LAYERS];            /* 0..15 */
  uint8_t act[16];                      /* MI_CH_ONE: the layer each channel plays now (255: its first) */
} of_midiset;
#define MS_OLD_SIZE 41                  /* (the device's file before act[]: read as it was) */
static volatile of_midiset MS;

static void ms_default(volatile of_midiset *m)
{
  m->clock_src = CK_AUTO; m->clk_ppq = 4; m->clock_out = 0;
  m->notes_out = 0; m->thru = 0; m->cc_out = 0;
  m->in_mode = MI_CH_LAYER; m->cv_layer = 255; m->gate_mode = GT_NOTES;
  for (int i = 0; i < OF_LAYERS; i++) { m->lay_out[i] = 1; m->lay_ch[i] = (uint8_t)i; }
  for (int c = 0; c < 16; c++) m->act[c] = 255;
}

/* ---- notes out ---------------------------------------------------------------------------------------------------- */
#define MO_N 192
typedef struct { uint8_t ch, note, layer, cv; uint64_t due; } of_moff;
static of_moff mo[MO_N];
static int mo_n;
static uint64_t a_clock;                /* samples since the start, at the start of this block */
static uint8_t cv_gate;                 /* GATE OUT held by a CV note */
static uint8_t cv_note = 255;

static int midi_out_on(int layer) { return MS.notes_out && MS.lay_out[layer % OF_LAYERS]; }

static void cv_on(int note)
{
  vibe_cv_out(vd_clamp((note - 36) / 12.0f, 0.0f, 5.0f));   /* C2 = 0 V, 1 V / octave */
  if (MS.gate_mode == GT_NOTES) { vibe_gate_out(1); cv_gate = 1; }
  cv_note = (uint8_t)note;
}

/* a note that sounds now: frame within this block; gate in samples (< 0: held, a note off ends it) */
static void midi_note_on(int layer, int note, float vel, int32_t gate, int frame)
{
  int cv = MS.cv_layer == layer;
  if (cv) cv_on(note);
  int out = midi_out_on(layer);
  if (!out && !cv) return;
  int ch = MS.lay_ch[layer] & 15;
  if (out) vibe_midi_send_at((uint8_t)(0x90 | ch), (uint8_t)note, (uint8_t)vd_clamp(vel * 127.0f, 1.0f, 127.0f), frame);
  if (gate < 0) return;
  if (mo_n >= MO_N) return;
  of_moff *o = &mo[mo_n++];
  o->ch = (uint8_t)(out ? ch : 255); o->note = (uint8_t)note; o->layer = (uint8_t)layer; o->cv = (uint8_t)cv;
  o->due = a_clock + (uint64_t)frame + (uint64_t)(gate > 1 ? gate : 1);
}

static void midi_off_now(int i, int frame)
{
  of_moff *o = &mo[i];
  if (o->ch < 16) vibe_midi_send_at((uint8_t)(0x80 | o->ch), o->note, 0, frame);
  if (o->cv && cv_note == o->note && MS.gate_mode == GT_NOTES) { vibe_gate_out(0); cv_gate = 0; }
  mo[i] = mo[--mo_n];
}

/* a held note let go (keys, pads, MIDI in) */
static void midi_note_off(int layer, int note)
{
  if (MS.cv_layer == layer && cv_note == note && MS.gate_mode == GT_NOTES) { vibe_gate_out(0); cv_gate = 0; }
  if (midi_out_on(layer)) vibe_midi_send((uint8_t)(0x80 | (MS.lay_ch[layer] & 15)), (uint8_t)note, 0);
}

/* the offs due inside this sub-block */
static void midi_offs(int s0, int m)
{
  uint64_t end = a_clock + (uint64_t)(s0 + m);
  for (int i = 0; i < mo_n; ) {
    if (mo[i].due < end) {
      int f = (int)(mo[i].due > a_clock ? mo[i].due - a_clock : 0);
      if (f < s0) f = s0;
      midi_off_now(i, f);
    } else i++;
  }
}

/* stop, a new groove: every note out ends */
static void midi_all_off(void)
{
  while (mo_n) midi_off_now(0, 0);
  if (cv_gate) { vibe_gate_out(0); cv_gate = 0; }
}

/* the knobs as CC on the layer's channel: level 7, pan 10, energy 16, pump 17 (with KNOBS AS CC) */
static void midi_cc(int layer, int cc, float v)
{
  if (!MS.cc_out || !MS.lay_out[layer % OF_LAYERS]) return;
  vibe_midi_send((uint8_t)(0xB0 | (MS.lay_ch[layer] & 15)), (uint8_t)cc, (uint8_t)vd_clamp(v * 127.0f + 0.5f, 0.0f, 127.0f));
}

/* playing, not mixing: the pedal's sustain (64) and expression (11) go out with the layer's notes */
static void midi_play_cc(int layer, int cc, float v)
{
  if (!midi_out_on(layer)) return;
  vibe_midi_send((uint8_t)(0xB0 | (MS.lay_ch[layer] & 15)), (uint8_t)cc, (uint8_t)vd_clamp(v * 127.0f + 0.5f, 0.0f, 127.0f));
}

/* ---- GATE OUT as a clock -------------------------------------------------------------------------------------- */
static int32_t gc_left;                 /* samples the clock gate stays high */
static void gate_step(int gstep, float sps, int frame)
{
  if (MS.gate_mode == GT_NOTES) return;
  int div = MS.gate_mode == GT_16 ? 1 : MS.gate_mode == GT_8 ? 2 : 4;
  if (gstep % div) return;
  (void)frame;
  vibe_gate_out(1); cv_gate = 1;
  gc_left = (int32_t)(sps * div * 0.5f);
}
static void gate_tick(int m)
{
  if (MS.gate_mode == GT_NOTES || !gc_left) return;
  gc_left -= m;
  if (gc_left <= 0) { gc_left = 0; vibe_gate_out(0); cv_gate = 0; }
}

/* ---- CLK IN ------------------------------------------------------------------------------------------------------ */
/* The settings (MENU > CLK IN, of_clkui.h; the control flow writes them, "clkin"): the common sync standards –
 *   1 PPQ a pulse a beat · 2 PPQ Korg volca / SQ-1, Teenage Engineering Pocket Operators · 4 PPQ a pulse a 16th step
 *   (Eurorack, Arturia "1 step") · 8 · 12 PPQ Roland CR-78 · 24 PPQ DIN Sync24 (Roland, Elektron) · 48 PPQ Sync48
 *   (Korg DIN, Linn) · 96 PPQ
 * the tempo as the pulses say, half or double; what starts the band (the pulses, or PLAY on the next pulse); how long
 * without pulses means stopped; whether a new run of pulses starts at bar 1; how smoothly the tempo follows.
 * The VIBE reports rising edges only. */
enum { CS_PULSES, CS_PLAY };            /* what starts the band */
enum { CF_BAR1, CF_KEEP };              /* the first pulse of a run */
typedef struct { uint8_t ppq, mul, start, stop, first, smooth; } of_clkset;   /* mul 0 half, 1 as is, 2 double; stop 0 AUTO, 1-4: 0.5, 1, 2, 4 s; smooth 0 tight, 1 normal, 2 smooth */
static volatile of_clkset MC = { 4, 1, CS_PULSES, 0, CF_BAR1, 1 };
#define CLK_NPPQ 8
static const uint8_t CLK_PPQS[CLK_NPPQ] = { 1, 2, 4, 8, 12, 24, 48, 96 };
static int clk_ppq(void) { int p = MC.ppq; for (int i = 0; i < CLK_NPPQ; i++) if (CLK_PPQS[i] == p) return p; return 4; }
static float clk_mul(void) { return MC.mul == 0 ? 0.5f : MC.mul == 2 ? 2.0f : 1.0f; }

static float clk_bpm;
static uint64_t clk_last;               /* a_clock of the last pulse */
static uint32_t clk_count;              /* pulses since the clock started */
static uint8_t clk_run;
static float clk_iv;                    /* seconds between the last two pulses (0: not known yet) */
static double clk_base;                 /* the band's step when the count began */
static uint8_t clk_arm;                 /* START = PLAY: PLAY was pressed, the next pulse starts the band */

/* how long without a pulse means the clock stopped: AUTO = four pulses missed (0.25 .. 4 s) */
static float clk_timeout(void)
{
  static const float T[5] = { 0.0f, 0.5f, 1.0f, 2.0f, 4.0f };
  if (MC.stop >= 1 && MC.stop <= 4) return T[MC.stop];
  float t = clk_iv > 0.0f ? clk_iv * 4.0f : 2.0f;
  return t < 0.25f ? 0.25f : t > 4.0f ? 4.0f : t;
}

static int clk_alive(void) { return clk_run && a_clock - clk_last < (uint64_t)(SR * clk_timeout()); }

/* a pulse: interval = seconds since the one before (0 = the first). Returns 1 when the clock (re)started. */
static int clk_pulse(float interval)
{
  int ppq = clk_ppq();
  int fresh = !clk_alive() || interval <= 0.0f || interval > clk_timeout();
  clk_last = a_clock;
  if (fresh) { clk_run = 1; clk_count = 0; clk_iv = 0.0f; return 1; }
  clk_iv = interval;
  float bpm = 60.0f / (interval * ppq) * clk_mul();
  static const float K_FINE[3] = { 0.25f, 0.08f, 0.03f }, K_COARSE[3] = { 0.6f, 0.35f, 0.15f };
  float k = (ppq >= 24 ? K_FINE : K_COARSE)[MC.smooth % 3];
  if (bpm >= 20.0f && bpm <= 400.0f) clk_bpm = clk_bpm > 0.0f ? clk_bpm + (bpm - clk_bpm) * k : bpm;
  clk_count++;
  return 0;
}

#endif
