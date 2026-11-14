/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the MIDI page (MENU > MIDI, CLOCK & CV): clock in and out, notes and CC out per layer, thru, notes in,
 * CV/Gate. The control flow is MS's one writer; every change is saved on the device ("midi").
 * What comes in is routed here: notes by channel to their layer, raw MIDI to the thru, CLK IN pulses to the audio flow.
 */
#ifndef OF_MIDIUI_H
#define OF_MIDIUI_H
#include "of_midi.h"

enum { MD_H_CLOCK, MD_SRC, MD_PPQ, MD_CLKOUT,
       MD_H_OUT, MD_NOTES, MD_CC, MD_THRU,
       MD_H_IN, MD_IN,
       MD_H_CV, MD_CVL, MD_GATE,
       MD_H_LAYERS, MD_L0, MD_COUNT = MD_L0 + OF_LAYERS };

static int md_sel = MD_SRC, md_top;

static void ms_save(void)
{
  of_midiset c;
  c.clock_src = MS.clock_src; c.clk_ppq = MS.clk_ppq; c.clock_out = MS.clock_out;
  c.notes_out = MS.notes_out; c.thru = MS.thru; c.cc_out = MS.cc_out; c.in_mode = MS.in_mode;
  c.cv_layer = MS.cv_layer; c.gate_mode = MS.gate_mode;
  for (int i = 0; i < OF_LAYERS; i++) { c.lay_out[i] = MS.lay_out[i]; c.lay_ch[i] = MS.lay_ch[i]; }
  vibe_store_write("midi", &c, sizeof c);
}

static void ms_load(void)
{
  ms_default(&MS);
  of_midiset c;
  if (vibe_store_read("midi", &c, sizeof c) != (int)sizeof c) return;
  MS.clock_src = c.clock_src % 4; MS.clk_ppq = c.clk_ppq; MS.clock_out = c.clock_out & 1;
  MS.notes_out = c.notes_out & 1; MS.thru = c.thru & 1; MS.cc_out = c.cc_out & 1; MS.in_mode = c.in_mode & 1;
  MS.cv_layer = c.cv_layer < OF_LAYERS ? c.cv_layer : 255; MS.gate_mode = c.gate_mode % 4;
  for (int i = 0; i < OF_LAYERS; i++) { MS.lay_out[i] = c.lay_out[i] & 1; MS.lay_ch[i] = c.lay_ch[i] & 15; }
  if (MS.clk_ppq != 1 && MS.clk_ppq != 2 && MS.clk_ppq != 4 && MS.clk_ppq != 24) MS.clk_ppq = 4;
}

/* ---- what comes in -------------------------------------------------------------------------------------------- */
static uint8_t mi_held[128];            /* the layer a held MIDI note went to, +1 */

/* a note from outside (MIDI, the host); 1 = taken */
static int midi_in_note(const vibe_event *e)
{
  int src = e->midi[1], ch = e->midi[0] & 15, note = e->id & 127;
  if (src != VIBE_NOTE_MIDI && src != VIBE_NOTE_HOST) return 0;
  if (MS.thru) cmd_send(C_MIDI_RAW, 0, (uint8_t)((e->down ? 0x90 : 0x80) | ch), (uint8_t)note, e->down ? vd_clamp(e->value * 127.0f, 1.0f, 127.0f) : 0.0f);
  if (MS.in_mode == MI_OMNI) return 0;                       /* the selected layer, as the keys */
  if (!e->down) {
    if (mi_held[note]) { cmd_send(C_NOTE_OFF, (uint8_t)(mi_held[note] - 1), (uint8_t)note, 0, 0.0f); mi_held[note] = 0; }
    return 1;
  }
  for (int i = 0; i < OF_LAYERS; i++) {
    if (!PUB.role[i] || (MS.lay_ch[i] & 15) != ch) continue;
    cmd_send(C_NOTE_ON, (uint8_t)i, (uint8_t)note, (uint8_t)vd_clamp(e->value * 127.0f, 1.0f, 127.0f), 0.0f);
    mi_held[note] = (uint8_t)(i + 1);
    break;
  }
  return 1;
}

static void midi_in_raw(const vibe_event *e)
{
  uint8_t st = e->midi[0];
  /* playing gestures to their layer: pitch bend, mod wheel, aftertouch */
  int hi = st & 0xF0, ch = st & 15, kind = -1; float v = 0.0f;
  if (hi == 0xE0) { kind = C_BEND; v = (float)(((e->midi[2] & 127) << 7 | (e->midi[1] & 127)) - 8192) / 8192.0f; }
  else if (hi == 0xB0 && e->midi[1] == 1) { kind = C_MOD; v = (e->midi[2] & 127) / 127.0f; }
  else if (hi == 0xD0) { kind = C_AT; v = (e->midi[1] & 127) / 127.0f; }
  else if (hi == 0xA0) { kind = C_AT; v = (e->midi[2] & 127) / 127.0f; }
  if (kind >= 0) {
    if (MS.in_mode == MI_OMNI) cmd_send((uint8_t)kind, (uint8_t)u_sel, 0, 0, v);
    else for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && (MS.lay_ch[i] & 15) == ch) cmd_send((uint8_t)kind, (uint8_t)i, 0, 0, v);
  }
  if (!MS.thru || st < 0x80 || st >= 0xF0) return;           /* channel messages only: one clock master */
  if ((st & 0xF0) == 0x80 || (st & 0xF0) == 0x90) return;    /* notes pass as VIBE_EV_NOTE */
  cmd_send(C_MIDI_RAW, 0, st, e->midi[1] & 127, (float)(e->midi[2] & 127));
}

/* ---- the page ------------------------------------------------------------------------------------------------- */
static int md_selectable(int i) { return i != MD_H_CLOCK && i != MD_H_OUT && i != MD_H_IN && i != MD_H_CV && i != MD_H_LAYERS; }

static void md_change(int i, int knob, float t)
{
  int d = t > 0 ? 1 : (t < 0 ? -1 : 0);
  if (!d) return;
  switch (i) {
  case MD_SRC: MS.clock_src = (uint8_t)((MS.clock_src + 4 + d) % 4); break;
  case MD_PPQ: { static const uint8_t P[4] = { 1, 2, 4, 24 }; int k = 0; for (int j = 0; j < 4; j++) if (P[j] == MS.clk_ppq) k = j; k += d; if (k < 0) k = 0; if (k > 3) k = 3; MS.clk_ppq = P[k]; break; }
  case MD_CLKOUT: MS.clock_out = d > 0; break;
  case MD_NOTES: MS.notes_out = d > 0; break;
  case MD_CC: MS.cc_out = d > 0; break;
  case MD_THRU: MS.thru = d > 0; break;
  case MD_IN: MS.in_mode = (uint8_t)(d > 0 ? MI_OMNI : MI_CH_LAYER); break;
  case MD_CVL: { int v = MS.cv_layer == 255 ? -1 : MS.cv_layer; v += d; if (v < -1) v = -1; if (v >= OF_LAYERS) v = OF_LAYERS - 1; MS.cv_layer = (uint8_t)(v < 0 ? 255 : v); break; }
  case MD_GATE: { int v = MS.gate_mode + d; if (v < 0) v = 0; if (v > 3) v = 3; MS.gate_mode = (uint8_t)v; break; }
  default:
    if (i >= MD_L0) {
      int l = i - MD_L0;
      if (knob == 0) MS.lay_out[l] = d > 0;
      else { int c = MS.lay_ch[l] + d; if (c < 0) c = 0; if (c > 15) c = 15; MS.lay_ch[l] = (uint8_t)c; }
    }
    break;
  }
  ms_save();
}

static int midi_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) {
      int d = e->value > 0 ? 1 : -1, i = md_sel;
      do { i += d; } while (i >= 0 && i < MD_COUNT && !md_selectable(i));
      if (i >= 0 && i < MD_COUNT) md_sel = i;
      return 1;
    }
    if (e->id == VE_1) { md_change(md_sel, 0, e->value); return 1; }
    if (e->id == VE_2 && md_sel >= MD_L0) { md_change(md_sel, 1, e->value); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) {
    /* ENTER flips an ON / OFF */
    if (md_sel == MD_CLKOUT || md_sel == MD_NOTES || md_sel == MD_CC || md_sel == MD_THRU) {
      volatile uint8_t *v = md_sel == MD_CLKOUT ? &MS.clock_out : md_sel == MD_NOTES ? &MS.notes_out : md_sel == MD_CC ? &MS.cc_out : &MS.thru;
      *v = !*v; ms_save();
    } else if (md_sel >= MD_L0) { MS.lay_out[md_sel - MD_L0] = !MS.lay_out[md_sel - MD_L0]; ms_save(); }
    return 1;
  }
  return 0;
}

static int md_cpy(char *o, const char *s) { int n = 0; while (s[n]) { o[n] = s[n]; n++; } o[n] = 0; return n; }

static const char *md_label(int i, char *b)
{
  static const char *const L[MD_L0] = { "CLOCK", "CLOCK SOURCE", "CLK IN PULSES", "CLOCK OUT (MIDI)",
    "MIDI OUT", "NOTES OUT", "KNOBS AS CC", "MIDI THRU", "MIDI IN", "NOTES IN", "CV / GATE", "CV + GATE: LAYER", "GATE OUT",
    "LAYERS: NOTES OUT  -  CHANNEL" };
  if (i < MD_L0) return L[i];
  int l = i - MD_L0, n = 0;
  b[n++] = (char)('0' + (l + 1) / 10); b[n++] = (char)('0' + (l + 1) % 10); b[n++] = ' ';
  n += md_cpy(b + n, PUB.role[l] ? ROLE_NAME[PUB.role[l] % R_COUNT] : "-");
  return b;
}

static void md_value(int i, char *o)
{
  char b[12];
  o[0] = 0;
  switch (i) {
  case MD_SRC: {
    static const char *const S4[4] = { "AUTO", "INTERNAL", "MIDI / DAW", "CLK IN" };
    int n = md_cpy(o, S4[MS.clock_src % 4]);
    static const char *const LD[3] = { "  (OVERFALL)", "  (MIDI / DAW)", "  (CLK IN)" };
    if (MS.clock_src == CK_AUTO) md_cpy(o + n, LD[PUB.lead % 3]);
    break; }
  case MD_PPQ: { vg_itoa(MS.clk_ppq, o); int n = (int)strlen(o); md_cpy(o + n, MS.clk_ppq == 1 ? " A QUARTER" : MS.clk_ppq == 24 ? " A QUARTER (DIN SYNC)" : " A QUARTER"); break; }
  case MD_CLKOUT: md_cpy(o, MS.clock_out ? "ON  24 PPQ + START / STOP" : "OFF"); break;
  case MD_NOTES: md_cpy(o, MS.notes_out ? "ON" : "OFF"); break;
  case MD_CC: md_cpy(o, MS.cc_out ? "ON  7 LEVEL 10 PAN 16 ENERGY 17 PUMP" : "OFF"); break;
  case MD_THRU: md_cpy(o, MS.thru ? "ON" : "OFF"); break;
  case MD_IN: md_cpy(o, MS.in_mode == MI_OMNI ? "OMNI: THE SELECTED LAYER" : "CHANNEL = LAYER"); break;
  case MD_CVL: if (MS.cv_layer == 255) md_cpy(o, "OFF"); else { md_label(MD_L0 + MS.cv_layer, o); int n = (int)strlen(o); md_cpy(o + n, "  1 V/OCT, C2 = 0 V"); } break;
  case MD_GATE: { static const char *const G[4] = { "THE LAYER'S NOTES", "CLOCK 1/16", "CLOCK 1/8", "CLOCK 1/4" }; md_cpy(o, G[MS.gate_mode % 4]); break; }
  default:
    if (i >= MD_L0) {
      int l = i - MD_L0, n = md_cpy(o, MS.lay_out[l] ? "ON   CH " : "OFF  CH ");
      vg_itoa(MS.lay_ch[l] + 1, b); md_cpy(o + n, b);
    }
    break;
  }
}

static void draw_midi(void)
{
  vg_text("MIDI, CLOCK & CV", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text("DATA: walk  KNOB 1: change  ENTER: on / off", 472, 31, VG_SMALL, FAINT, VG_RIGHT);
  const int ROWS = 9, rh = 20, y0 = 50;
  if (md_sel < md_top + 1) md_top = md_sel - 1 < 0 ? 0 : md_sel - 1;
  if (md_sel >= md_top + ROWS) md_top = md_sel - ROWS + 1;
  if (md_top > MD_COUNT - ROWS) md_top = MD_COUNT - ROWS;
  if (md_top < 0) md_top = 0;
  vg_rect(4, y0 - 2, 472, ROWS * rh + 4, PANEL);
  char v[64], lb[24];
  for (int r = 0; r < ROWS && md_top + r < MD_COUNT; r++) {
    int i = md_top + r, y = y0 + r * rh;
    if (!md_selectable(i)) { vg_text(md_label(i, lb), 12, y + 4, VG_BOLD, TEAL, VG_LEFT); vg_rect(12, y + rh - 2, 456, 1, LINE); continue; }
    int sel = i == md_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    int off = i >= MD_L0 && !PUB.role[i - MD_L0];
    vg_text(md_label(i, lb), 24, y + 3, VG_MED, sel ? FOAM : off ? FAINT : TEXT2, VG_LEFT);
    md_value(i, v);
    vg_text(v, 466, y + 3, VG_BOLD, sel ? TEAL : off ? FAINT : FOAM, VG_RIGHT);
  }
  vg_rect(476, y0, 2, ROWS * rh, LINE);
  vg_rect(476, y0 + ROWS * rh * md_top / MD_COUNT, 2, ROWS * rh * ROWS / MD_COUNT, FAINT);

  char a[64], c[8], t[16];
  md_value(md_sel, a);
  if (md_sel >= MD_L0) { int n = 0; while (a[n] && a[n] != ' ') n++; a[n] = 0; }
  const char *K[4] = { md_sel >= MD_L0 ? "NOTES OUT" : md_label(md_sel, lb), md_sel >= MD_L0 ? "CHANNEL" : "", "TEMPO", "LEADS" };
  if (md_sel >= MD_L0) vg_itoa(MS.lay_ch[md_sel - MD_L0] + 1, c); else c[0] = 0;
  vg_ftoa(PUB.bpm, 1, t);
  static const char *const LD[3] = { "OVERFALL", "MIDI / DAW", "CLK IN" };
  const char *Vv[4] = { a, c, t, LD[PUB.lead % 3] };
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 4; i++) {
    int x = i * 120;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    char kk[20]; int n = 0; for (const char *p = K[i]; *p && n < 15; p++) kk[n++] = *p; kk[n] = 0;
    char vv[20]; n = 0; for (const char *p = Vv[i]; *p && n < 12; p++) vv[n++] = *p; vv[n] = 0;
    vg_text(kk, x + 10, 242, VG_SMALL, DIM, VG_LEFT);
    vg_text(vv, x + 10, 256, VG_MED, FOAM, VG_LEFT);
  }
  for (int i = 0; i < 6; i++) vg_round(i * 80 + 3, 287, 74, 28, 4, PANEL2);
}

#endif
