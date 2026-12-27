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
       MD_H_LAYERS, MD_L0, MD_H_LEARN = MD_L0 + OF_LAYERS, MD_ML0 };
#define MD_MLCLR (MD_ML0 + ml_count())                /* the learned CCs, packed; then CLEAR ALL */
#define MDP_ROWS (MD_MLCLR + 1)

#define MD_LAYER(i) ((i) >= MD_L0 && (i) < MD_H_LEARN)
static void mc_load(void);
static void ck_value(int r, char *o);
static int md_sel = MD_SRC, md_top;

/* OMNI is how it starts since 19 Dec (one keyboard plays the track picked); it was BY CHANNEL. A file from before has not got this
 * mark: with every track still on its own number nobody chose anything there, so it becomes OMNI; with channels set it stays.
 * (48: a multiple of 3, so an Overfall from before reads the mode right) */
#define MI_KNOWS 48
static void ms_save(void)
{
  of_midiset c;
  c.clock_src = MS.clock_src; c.clk_ppq = MS.clk_ppq; c.clock_out = MS.clock_out;
  c.notes_out = MS.notes_out; c.thru = MS.thru; c.cc_out = MS.cc_out; c.in_mode = (uint8_t)(MS.in_mode | MI_KNOWS);
  c.cv_layer = MS.cv_layer; c.gate_mode = MS.gate_mode;
  for (int i = 0; i < OF_LAYERS; i++) { c.lay_out[i] = MS.lay_out[i]; c.lay_ch[i] = MS.lay_ch[i]; }
  for (int k = 0; k < 16; k++) c.act[k] = MS.act[k];
  vibe_store_write("midi", &c, sizeof c);
}

static void ms_load(void)
{
  ms_default(&MS);
  of_midiset c;
  int got = vibe_store_read("midi", &c, sizeof c);
  if (got != (int)sizeof c) { mc_load(); return; }
  MS.clock_src = c.clock_src % CK_N; MS.clk_ppq = c.clk_ppq; MS.clock_out = c.clock_out & 1;
  MS.notes_out = c.notes_out & 1; MS.thru = c.thru & 1; MS.cc_out = c.cc_out & 1; MS.in_mode = c.in_mode % 3;
  MS.cv_layer = c.cv_layer < OF_LAYERS ? c.cv_layer : 255; MS.gate_mode = c.gate_mode % 4;
  for (int i = 0; i < OF_LAYERS; i++) { MS.lay_out[i] = c.lay_out[i] & 1; MS.lay_ch[i] = c.lay_ch[i] & 15; }
  for (int k = 0; k < 16; k++) MS.act[k] = c.act[k] < OF_LAYERS ? c.act[k] : 255;
  if (!(c.in_mode & MI_KNOWS) && MS.in_mode == MI_CH_LAYER) { int own = 1; for (int i = 0; i < OF_LAYERS; i++) if (MS.lay_ch[i] != i) own = 0; if (own) MS.in_mode = MI_OMNI; }
  if (MS.clk_ppq != 1 && MS.clk_ppq != 2 && MS.clk_ppq != 4 && MS.clk_ppq != 24) MS.clk_ppq = 4;
  mc_load();                                               /* CLK IN's own page */
}

/* ---- what comes in -------------------------------------------------------------------------------------------- */
static uint16_t mi_held[16][128];       /* the layers a held MIDI note went to (bits), per channel */

/* ONE LAYER A CHANNEL: a channel's layers in order; the one it plays now (picked by Program Change, or by selecting it) */
static int mi_lane_n(int ch, int k)
{
  for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && (MS.lay_ch[i] & 15) == ch && k-- == 0) return i;
  return -1;
}
static int mi_active(int ch)
{
  int a = MS.act[ch & 15];
  if (a < OF_LAYERS && PUB.role[a] && (MS.lay_ch[a] & 15) == (ch & 15)) return a;
  return mi_lane_n(ch & 15, 0);
}
static void mi_set_active(int ch, int l, int say)
{
  if (l < 0 || MS.act[ch & 15] == l) return;
  MS.act[ch & 15] = (uint8_t)l; ms_save();
  if (say) {
    static char b[40]; int n = 0;
    for (const char *q = "CH "; *q; q++) b[n++] = *q;
    vg_itoa((ch & 15) + 1, b + n); n = (int)strlen(b);
    for (const char *q = " PLAYS "; *q; q++) b[n++] = *q;
    b[n++] = (char)('0' + (l + 1) / 10); b[n++] = (char)('0' + (l + 1) % 10); b[n++] = ' ';
    for (const char *q = lane_rname(l); *q && n < 38; q++) b[n++] = *q;
    b[n] = 0; toast(b);
  }
}
static void mi_follow_sel(void)                        /* selecting a layer makes it its channel's (ONE LAYER A CHANNEL) */
{
  static int last = -1;
  if (MS.in_mode != MI_CH_ONE || u_song || u_sel == last) { last = u_sel; return; }
  last = u_sel;
  if (u_sel >= 0 && u_sel < OF_LAYERS && PUB.role[u_sel] && PUB.role[u_sel] < R_INPUT) mi_set_active(MS.lay_ch[u_sel] & 15, u_sel, 0);
}

/* a note from outside (MIDI, the host); 1 = taken */
static int midi_in_note(const vibe_event *e)
{
  int src = e->midi[1], ch = e->midi[0] & 15, note = e->id & 127;
  if (src != VIBE_NOTE_MIDI && src != VIBE_NOTE_HOST) return 0;
  if (MS.thru) cmd_send(C_MIDI_RAW, 0, (uint8_t)((e->down ? 0x90 : 0x80) | ch), (uint8_t)note, e->down ? vd_clamp(e->value * 127.0f, 1.0f, 127.0f) : 0.0f);
  if (MS.in_mode == MI_OMNI) return 0;                       /* the selected layer, as the keys */
  if (!e->down) {                                          /* off to where it went on: a sound switched meanwhile rings on (seamless) */
    for (int i = 0; i < OF_LAYERS; i++) if ((mi_held[ch][note] >> i) & 1) { cmd_send(C_NOTE_OFF, (uint8_t)i, (uint8_t)note, 0, 0.0f); sv_note(i, 0); }
    mi_held[ch][note] = 0;
    return 1;
  }
  uint8_t v = (uint8_t)vd_clamp(e->value * 127.0f, 1.0f, 127.0f);
  if (MS.in_mode == MI_CH_ONE) {                           /* one layer a channel: the one it plays now */
    int i = mi_active(ch);
    if (i >= 0) { cmd_send(C_NOTE_ON, (uint8_t)i, (uint8_t)note, v, 1.0f); mi_held[ch][note] |= (uint16_t)(1u << i); sv_note(i, 1); }
    return 1;
  }
  for (int i = 0; i < OF_LAYERS; i++) {                    /* every layer on the channel: layered, as a multitimbral synth does */
    if (!PUB.role[i] || (MS.lay_ch[i] & 15) != ch) continue;
    cmd_send(C_NOTE_ON, (uint8_t)i, (uint8_t)note, v, 1.0f);   /* (from MIDI) */
    sv_note(i, 1);
    mi_held[ch][note] |= (uint16_t)(1u << i);
  }
  return 1;
}

/* per channel, as the FM-1 firmwares keep it: the bend range (RPN 0, +-2 semitones until a controller says otherwise)
   and the RPN being addressed */
static struct { uint8_t semis, cents, rpn_msb, rpn_lsb, ready; } mi_ch[16];

/* the sustain pedal (19 Dec): a track picked while it is down rings on too, and up lets every one of them go. by: 1 the PEDAL jack, 2 CC 64 in OMNI */
static uint8_t sus_by; static uint16_t sus_on;
static void sus_join(int l) { if (sus_by && l >= 0 && l < OF_LAYERS && !((sus_on >> l) & 1)) { sus_on |= (uint16_t)(1u << l); cmd_send(C_SUSTAIN, (uint8_t)l, 1, 0, 0.0f); } }
static void sus_pedal(int by, int down, int l)
{
  if (down) { sus_by |= (uint8_t)by; sus_join(l); return; }
  if (!(sus_by & by)) return;
  sus_by &= (uint8_t)~by; if (sus_by) return;
  for (int i = 0; i < OF_LAYERS; i++) if ((sus_on >> i) & 1) cmd_send(C_SUSTAIN, (uint8_t)i, 0, 0, 0.0f);
  sus_on = 0;
}
/* a channel's message to the layers it plays: by channel, or (OMNI) the selected one */
static void mi_one(int i, int kind, int a, float v)
{
  if (kind == C_LEVEL) u_level[i] = v;                   /* the knobs on the screen follow */
  else if (kind == C_PAN) u_pan[i] = v;
  cmd_send((uint8_t)kind, (uint8_t)i, (uint8_t)a, 0, v);
}
/* the wheels and the pressure: a track left while bent follows until they are back at rest (else it stayed bent) */
static void mi_wheel(int l, int ch, int kind, int a, float v)
{
  static uint16_t off[3]; int k = kind == C_BEND ? 0 : kind == C_MOD ? 1 : 2; int rest = v > -0.0001f && v < 0.0001f;
  for (int i = 0; i < OF_LAYERS; i++) {
    if (i != l && !((off[k] >> i) & 1)) continue;
    if (i != l && MS.in_mode != MI_OMNI && (MS.lay_ch[i] & 15) != ch) continue;
    if (PUB.role[i]) mi_one(i, kind, a, v);
    if (rest) off[k] &= (uint16_t)~(1u << i); else off[k] |= (uint16_t)(1u << i);
  }
}
static void mi_to_layers(int ch, int kind, int a, float v)
{
  int wheel = kind == C_BEND || kind == C_MOD || kind == C_AT;
  if (MS.in_mode == MI_OMNI) {
    if (kind == C_SUSTAIN) { sus_pedal(2, a, u_sel); return; }
    if (wheel) { mi_wheel(u_sel, ch, kind, a, v); return; }
    if (kind == C_SOUND_OFF || kind == C_CTL_RESET || kind == C_NOTES_OFF) {   /* (the panic: every track, nothing hangs) */
      if (kind != C_SOUND_OFF) sus_pedal(2, 0, -1);
      for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) mi_one(i, kind, a, v);
      return;
    }
    if (PUB.role[u_sel]) mi_one(u_sel, kind, a, v);
    return;
  }
  if (wheel && MS.in_mode == MI_CH_ONE) { mi_wheel(mi_active(ch), ch, kind, a, v); return; }
  if (MS.in_mode == MI_CH_ONE && kind != C_SUSTAIN && kind != C_SOUND_OFF && kind != C_CTL_RESET && kind != C_NOTES_OFF) {
    int i = mi_active(ch); if (i >= 0) mi_one(i, kind, a, v); return;   /* (the pedal and the panic reach them all: nothing hangs) */
  }
  for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && (MS.lay_ch[i] & 15) == ch) mi_one(i, kind, a, v);
}

/* Program Change: the n-th sound that suits the layer's role (wrapping round) */
static void mi_program(int ch, int prog)
{
  if (MS.in_mode == MI_CH_ONE) { mi_set_active(ch, mi_lane_n(ch, prog), 1); return; }   /* program n: the channel's n-th layer (none: ignored) */
  for (int i = 0; i < OF_LAYERS; i++) {
    int on = MS.in_mode == MI_OMNI ? i == u_sel : (PUB.role[i] && (MS.lay_ch[i] & 15) == ch);
    int role = PUB.role[i];
    if (!on || !role || role >= R_TAKE || PUB.engine[i] == E_SAMPLE) continue;
    int fit[N_SOUND], n = 0;
    for (int p = 0; p < N_SOUND; p++) if (snd_ok(p) && (snd_roles(p) & RB(role))) fit[n++] = p;
    if (n) { cmd_send(C_PRESET, (uint8_t)i, 0, 0, (float)fit[prog % n]); ml_drop_sound(i, snd_patch(fit[prog % n])->engine); }
  }
}

static void midi_in_raw(const vibe_event *e)
{
  uint8_t st = e->midi[0];
  int hi = st & 0xF0, ch = st & 15, d1 = e->midi[1] & 127, d2 = e->midi[2] & 127;
  if (!mi_ch[ch].ready) { mi_ch[ch].semis = 2; mi_ch[ch].cents = 0; mi_ch[ch].rpn_msb = mi_ch[ch].rpn_lsb = 127; mi_ch[ch].ready = 1; }
  if (hi == 0xE0) {                                       /* pitch bend, over the channel's range */
    float v = (float)((d2 << 7 | d1) - 8192) / ((d2 << 7 | d1) >= 8192 ? 8191.0f : 8192.0f);
    mi_to_layers(ch, C_BEND, 0, v * (mi_ch[ch].semis + mi_ch[ch].cents / 100.0f));
  } else if (hi == 0xD0) mi_to_layers(ch, C_AT, 0, d1 / 127.0f);
  else if (hi == 0xA0) mi_to_layers(ch, C_AT, 0, d2 / 127.0f);
  else if (hi == 0xC0) mi_program(ch, d1);
  else if (hi == 0xB0 && ml_cc(d1, d2)) ;                 /* MIDI LEARN: a learned CC is the user's, not the map's */
  else if (hi == 0xB0) {
    switch (d1) {
    case 1: mi_to_layers(ch, C_MOD, 0, d2 / 127.0f); break;
    case 11: mi_to_layers(ch, C_EXPR, 0, d2 / 127.0f); break;
    case 64: mi_to_layers(ch, C_SUSTAIN, d2 >= 64, 0.0f); break;
    case 101: mi_ch[ch].rpn_msb = (uint8_t)d2; break;
    case 100: mi_ch[ch].rpn_lsb = (uint8_t)d2; break;
    case 99: case 98: mi_ch[ch].rpn_msb = mi_ch[ch].rpn_lsb = 127; break;   /* an NRPN: no RPN data entry */
    case 6: if (!mi_ch[ch].rpn_msb && !mi_ch[ch].rpn_lsb) mi_ch[ch].semis = (uint8_t)(d2 > 24 ? 24 : d2); break;
    case 38: if (!mi_ch[ch].rpn_msb && !mi_ch[ch].rpn_lsb) mi_ch[ch].cents = (uint8_t)(d2 > 99 ? 99 : d2); break;
    /* the standard CC map, as on the FM-1 firmwares: what a knob would do (the engine's own ones come with the layer
       pages: 5 glide, 71 resonance, 72 release, 73 attack, 75 decay) */
    case 7: mi_to_layers(ch, C_LEVEL, 0, d2 / 127.0f); break;
    case 10: mi_to_layers(ch, C_PAN, 0, (d2 - 64) / (d2 >= 64 ? 63.0f : 64.0f)); break;
    case 74: mi_to_layers(ch, C_FEEL, F_BRIGHT, d2 / 127.0f); break;
    case 91: mi_to_layers(ch, C_SEND, 0, d2 / 127.0f); break;
    case 93: mi_to_layers(ch, C_SPACE, 6, d2 / 127.0f); break;
    case 94: mi_to_layers(ch, C_SEND, 1, d2 / 127.0f); break;
    case 120: mi_to_layers(ch, C_SOUND_OFF, 0, 0.0f); break;
    case 121: mi_to_layers(ch, C_CTL_RESET, 0, 0.0f); mi_ch[ch].rpn_msb = mi_ch[ch].rpn_lsb = 127; break;
    case 123: case 124: case 125: case 126: case 127:   /* all notes off (and the mode messages, which imply it) */
      mi_to_layers(ch, C_NOTES_OFF, 0, 0.0f);
      for (int n = 0; n < 128; n++) mi_held[ch][n] = 0;
      break;
    default: break;
    }
  }
  if (!MS.thru || st < 0x80 || st >= 0xF0) return;           /* channel messages only: one clock master */
  if ((st & 0xF0) == 0x80 || (st & 0xF0) == 0x90) return;    /* notes pass as VIBE_EV_NOTE */
  cmd_send(C_MIDI_RAW, 0, st, e->midi[1] & 127, (float)(e->midi[2] & 127));
}

/* ---- the page ------------------------------------------------------------------------------------------------- */
static int md_selectable(int i)
{
  if (i >= MD_ML0 && i < MD_MLCLR) return 1;                  /* a learned CC */
  if (i == MD_MLCLR) return ml_count() > 0;
  return i != MD_H_CLOCK && i != MD_H_OUT && i != MD_H_IN && i != MD_H_CV && i != MD_H_LAYERS && i != MD_H_LEARN;
}
static int md_clr_armed;                                       /* CLEAR ALL: a push, twice */

static void md_change(int i, int knob, float t)
{
  int d = t > 0 ? 1 : (t < 0 ? -1 : 0);
  if (!d) return;
  switch (i) {
  case MD_SRC: MS.clock_src = (uint8_t)((MS.clock_src + CK_N + d) % CK_N); break;
  case MD_PPQ: return;                                     /* CLK IN has a page of its own (a push) */
  case MD_CLKOUT: MS.clock_out = d > 0; break;
  case MD_NOTES: MS.notes_out = d > 0; break;
  case MD_CC: MS.cc_out = d > 0; break;
  case MD_THRU: MS.thru = d > 0; break;
  case MD_IN: { static const uint8_t ORD[3] = { MI_CH_LAYER, MI_CH_ONE, MI_OMNI }; int k = MS.in_mode == MI_CH_ONE ? 1 : MS.in_mode == MI_OMNI ? 2 : 0; k += d > 0 ? 1 : -1; if (k < 0) k = 0; if (k > 2) k = 2; MS.in_mode = ORD[k]; break; }
  case MD_CVL: { int v = MS.cv_layer == 255 ? -1 : MS.cv_layer; v += d; if (v < -1) v = -1; if (v >= OF_LAYERS) v = OF_LAYERS - 1; MS.cv_layer = (uint8_t)(v < 0 ? 255 : v); break; }
  case MD_GATE: { int v = MS.gate_mode + d; if (v < 0) v = 0; if (v > 3) v = 3; MS.gate_mode = (uint8_t)v; break; }
  default:
    if (MD_LAYER(i)) {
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
      int a = wl(u_accel(e->value)), d = a > 0 ? 1 : -1;
      for (int r = a > 0 ? a : -a; r > 0; r--) {
        int i = md_sel;
        do { i += d; } while (i >= 0 && i < MDP_ROWS && !md_selectable(i));
        if (i >= 0 && i < MDP_ROWS) md_sel = i; else break;
      }
      md_clr_armed = 0;
      return 1;
    }
    if (e->id == VE_1) { md_change(md_sel, 0, e->value); return 1; }
    if (e->id == VE_2 && MD_LAYER(md_sel)) { md_change(md_sel, 1, e->value); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH)) {
    if (md_sel >= MD_ML0 && md_sel < MD_MLCLR) {               /* a binding: a push clears it */
      ml_clear(md_sel - MD_ML0); toast("MIDI LEARN: CLEARED");
      int i = md_sel; while (i > 0 && !md_selectable(i)) i--;
      md_sel = i; return 1;
    }
    if (md_sel == MD_MLCLR) {
      if (!md_clr_armed) { md_clr_armed = 1; toast("PUSH AGAIN: CLEAR ALL LEARNED CCS"); return 1; }
      md_clr_armed = 0; ml_clear_all(); toast("MIDI LEARN: ALL CLEARED");
      while (md_sel > 0 && !md_selectable(md_sel)) md_sel--;
      return 1;
    }
    if (md_sel == MD_PPQ) { u_page = PG_CLKIN; u_ret_from_midi = 1; return 1; }
    /* a push flips an ON / OFF */
    if (md_sel == MD_CLKOUT || md_sel == MD_NOTES || md_sel == MD_CC || md_sel == MD_THRU) {
      volatile uint8_t *v = md_sel == MD_CLKOUT ? &MS.clock_out : md_sel == MD_NOTES ? &MS.notes_out : md_sel == MD_CC ? &MS.cc_out : &MS.thru;
      *v = !*v; ms_save();
    } else if (MD_LAYER(md_sel)) { MS.lay_out[md_sel - MD_L0] = !MS.lay_out[md_sel - MD_L0]; ms_save(); }
    return 1;
  }
  return 0;
}

static int md_cpy(char *o, const char *s) { int n = 0; while (s[n]) { o[n] = s[n]; n++; } o[n] = 0; return n; }

static const char *md_label(int i, char *b)
{
  static const char *const L[MD_L0] = { "CLOCK", "CLOCK SOURCE", "CLK IN", "CLOCK OUT (MIDI)",
    "MIDI OUT", "NOTES OUT", "KNOBS AS CC", "MIDI THRU", "MIDI IN", "NOTES IN", "CV / GATE", "CV + GATE: TRACK", "GATE OUT",
    "TRACKS: NOTES OUT  -  CHANNEL" };
  if (i < MD_L0) return L[i];
  if (i == MD_H_LEARN) return "MIDI LEARN  -  ON THE MENU";
  if (i == MD_MLCLR) return ml_count() ? "CLEAR ALL" : "NOTHING LEARNED YET";
  if (i >= MD_ML0) {
    const of_learn *m = &ML[i - MD_ML0];
    if (m->param == MLP_NONE) return "-";
    int n = md_cpy(b, "CC "); vg_itoa(m->cc, b + n);
    return b;
  }
  int l = i - MD_L0, n = 0;
  b[n++] = (char)('0' + (l + 1) / 10); b[n++] = (char)('0' + (l + 1) % 10); b[n++] = ' ';
  n += md_cpy(b + n, PUB.role[l] ? lane_rname(l) : "-");
  return b;
}

static void md_value(int i, char *o)
{
  char b[12];
  o[0] = 0;
  if (i == MD_MLCLR) {
    if (ml_count()) { vg_itoa(ml_count(), o); int k = (int)strlen(o); md_cpy(o + k, md_clr_armed ? " LEARNED  -  PUSH AGAIN" : " LEARNED  -  PUSH TWICE"); }
    return;
  }
  switch (i) {
  case MD_SRC: {
    static const char *const S4[CK_N] = { "AUTO", "INTERNAL", "MIDI / DAW", "CLK IN", "LINK" };
    int n = md_cpy(o, S4[MS.clock_src % CK_N]);
    static const char *const LD[3] = { "  (OVERFALL)", "  (MIDI / DAW)", "  (CLK IN)" };
    if (MS.clock_src == CK_AUTO) md_cpy(o + n, LD[PUB.lead % 3]);
    break; }
  case MD_PPQ: { ck_value(1, o); int n = (int)strlen(o); md_cpy(o + n, " PPQ  -  PUSH: CLK IN"); break; }
  case MD_CLKOUT: md_cpy(o, MS.clock_out ? "ON  24 PPQ + START / STOP" : "OFF"); break;
  case MD_NOTES: md_cpy(o, MS.notes_out ? "ON" : "OFF"); break;
  case MD_CC: md_cpy(o, MS.cc_out ? "ON  7 LEVEL 10 PAN 16 ENERGY 17 PUMP" : "OFF"); break;
  case MD_THRU: md_cpy(o, MS.thru ? "ON" : "OFF"); break;
  case MD_IN: md_cpy(o, MS.in_mode == MI_OMNI ? "OMNI: THE SELECTED TRACK" : MS.in_mode == MI_CH_ONE ? "BY CHANNEL, ONE TRACK (PROGRAM CHANGE)" : "BY CHANNEL, ALL ITS TRACKS"); break;
  case MD_CVL: if (MS.cv_layer == 255) md_cpy(o, "OFF"); else { md_label(MD_L0 + MS.cv_layer, o); int n = (int)strlen(o); md_cpy(o + n, "  1 V/OCT, C2 = 0 V"); } break;
  case MD_GATE: { static const char *const G[4] = { "THE TRACK'S NOTES", "CLOCK 1/16", "CLOCK 1/8", "CLOCK 1/4" }; md_cpy(o, G[MS.gate_mode % 4]); break; }
  default:
    if (i >= MD_ML0 && i < MD_MLCLR) {
      const of_learn *m = &ML[i - MD_ML0];
      if (m->param == MLP_NONE) break;
      char d[48]; ml_describe(m, d);
      int k = 0; while (d[k] && d[k] != ' ') k++; k++; while (d[k] && d[k] != ' ') k++; while (d[k] == ' ') k++;   /* past "CC nn" */
      md_cpy(o, d + k);
      break;
    }
    if (MD_LAYER(i)) {
      int l = i - MD_L0, n = md_cpy(o, MS.lay_out[l] ? "ON   CH " : "OFF  CH ");
      vg_itoa(MS.lay_ch[l] + 1, b); md_cpy(o + n, b);
    }
    break;
  }
}

static void draw_midi(void)
{
  vg_text("MIDI, CLOCK & CV", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit("DATA: WALK  KNOB 1: CHANGE  DATA PUSH: ON / OFF", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 448 - vg_text_width("MIDI, CLOCK & CV", VG_BOLD));
  const int ROWS = 9, rh = 20, y0 = 50;
  if (md_sel < md_top + 1) md_top = md_sel - 1 < 0 ? 0 : md_sel - 1;
  if (md_sel >= md_top + ROWS) md_top = md_sel - ROWS + 1;
  if (md_top > MDP_ROWS - ROWS) md_top = MDP_ROWS - ROWS;
  if (md_top < 0) md_top = 0;
  vg_rect(4, y0 - 2, 472, ROWS * rh + 4, PANEL);
  char v[64], lb[24];
  for (int r = 0; r < ROWS && md_top + r < MDP_ROWS; r++) {
    int i = md_top + r, y = y0 + r * rh;
    if (!md_selectable(i)) { vg_text(md_label(i, lb), 12, y + 4, VG_BOLD, TEAL, VG_LEFT); vg_rect(12, y + rh - 2, 456, 1, LINE); continue; }
    int sel = i == md_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    int off = (i >= MD_L0 && i < MD_H_LEARN && !PUB.role[i - MD_L0]) || ((i >= MD_ML0 && i <= MD_MLCLR) && !md_selectable(i));
    vg_text(md_label(i, lb), 24, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : off ? FAINT : TEXT2, VG_LEFT);
    md_value(i, v);
    vg_text(v, 466, y + 3, OF_SEL(VG_BOLD, sel), sel ? TEAL : off ? FAINT : FOAM, VG_RIGHT);
  }
  vg_rect(476, y0, 2, ROWS * rh, LINE);
  vg_rect(476, y0 + ROWS * rh * md_top / MDP_ROWS, 2, ROWS * rh * ROWS / MDP_ROWS, FAINT);

  char a[64], c[8], t[16];
  md_value(md_sel, a);
  if (MD_LAYER(md_sel)) { int n = 0; while (a[n] && a[n] != ' ') n++; a[n] = 0; }
  const char *K[4] = { MD_LAYER(md_sel) ? "NOTES OUT" : md_label(md_sel, lb), MD_LAYER(md_sel) ? "CHANNEL" : "", "TEMPO", "LEADS" };
  if (MD_LAYER(md_sel)) vg_itoa(MS.lay_ch[md_sel - MD_L0] + 1, c); else c[0] = 0;
  vg_itoa((int)(PUB.bpm + 0.5f), t);
  static const char *const LD[3] = { "OVERFALL", "MIDI / DAW", "CLK IN" };
  const char *Vv[4] = { a, c, t, LD[PUB.lead % 3] };
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 4; i++) {
    int x = i * 120;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    char kk[20]; int n = 0; for (const char *p = K[i]; *p && n < 15; p++) kk[n++] = *p; kk[n] = 0;
    char vv[20]; n = 0; for (const char *p = Vv[i]; *p && n < 12; p++) vv[n++] = *p; vv[n] = 0;
    vg_text(kk, x + 10, 242, VG_SMALL, DIM, VG_LEFT);
    kv_text(vv, x + 10, FOAM);
  }
  { static const char *const F[6] = { "CHANGE", 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F1 as a push, F6 as RETURN) */
}

#endif
