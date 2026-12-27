/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the CLK IN page (MENU > CLK IN): the clock input set to the sync standard of the gear sending it.
 * The control flow is MC's one writer (the audio flow reads it, of_midi.h); every change is saved on the device
 * ("clkin"). The page also shows what comes in: a light on every pulse, the tempo they make, how many.
 */
#ifndef OF_CLKUI_H
#define OF_CLKUI_H
#include "of_midi.h"

enum { CK_R_SRC, CK_R_PPQ, CK_R_MUL, CK_R_START, CK_R_STOP, CK_R_FIRST, CK_R_SMOOTH, CK_R_COUNT };
static int ck_sel = CK_R_PPQ;
static uint64_t ck_seen;                 /* vibe_frames() of the last pulse (0: none yet) */
static float ck_iv;                      /* seconds between the last two pulses */
static uint32_t ck_n;                    /* pulses seen since power-on */

static void mc_save(void)
{
  of_clkset c;
  c.ppq = MC.ppq; c.mul = MC.mul; c.start = MC.start; c.stop = MC.stop; c.first = MC.first; c.smooth = MC.smooth;
  vibe_store_write("clkin", &c, sizeof c);
}

static void mc_load(void)
{
  of_clkset c;
  if (vibe_store_read("clkin", &c, sizeof c) != (int)sizeof c) { MC.ppq = MS.clk_ppq; return; }   /* (before this page: the MIDI page's) */
  MC.ppq = c.ppq; MC.mul = c.mul % 3; MC.start = c.start & 1; MC.stop = c.stop % 5; MC.first = c.first & 1; MC.smooth = c.smooth % 3;
  MC.ppq = (uint8_t)clk_ppq();
}

/* a pulse at the jack (the control flow sees it on its way to the audio flow) */
static void ck_pulse_seen(float interval) { ck_seen = vibe_frames() | 1u; ck_iv = interval; ck_n++; }

static int ck_ppq_index(void) { int p = clk_ppq(); for (int i = 0; i < CLK_NPPQ; i++) if (CLK_PPQS[i] == p) return i; return 2; }

static void ck_change(int r, int d)
{
  if (!d) return;
  switch (r) {
  case CK_R_SRC: MS.clock_src = (uint8_t)((MS.clock_src + CK_N + d) % CK_N); ms_save(); return;
  case CK_R_PPQ: { int i = ck_ppq_index() + d; if (i < 0) i = 0; if (i >= CLK_NPPQ) i = CLK_NPPQ - 1; MC.ppq = CLK_PPQS[i]; break; }
  case CK_R_MUL: { int v = MC.mul + d; MC.mul = (uint8_t)(v < 0 ? 0 : v > 2 ? 2 : v); break; }
  case CK_R_START: MC.start = (uint8_t)(d > 0 ? CS_PLAY : CS_PULSES); break;
  case CK_R_STOP: { int v = MC.stop + d; MC.stop = (uint8_t)(v < 0 ? 0 : v > 4 ? 4 : v); break; }
  case CK_R_FIRST: MC.first = (uint8_t)(d > 0 ? CF_KEEP : CF_BAR1); break;
  case CK_R_SMOOTH: { int v = MC.smooth + d; MC.smooth = (uint8_t)(v < 0 ? 0 : v > 2 ? 2 : v); break; }
  default: break;
  }
  mc_save();
}

static int clkin_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (e->id == VE_DATA) { ck_sel += wl(d); if (ck_sel < 0) ck_sel = 0; if (ck_sel >= CK_R_COUNT) ck_sel = CK_R_COUNT - 1; return 1; }
    if (e->id == VE_1) { ck_change(ck_sel, d); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH)) {   /* a push: the next choice, round */
    int before = ck_sel == CK_R_SRC ? MS.clock_src : ck_sel == CK_R_PPQ ? ck_ppq_index() : ck_sel == CK_R_MUL ? MC.mul : ck_sel == CK_R_START ? MC.start
               : ck_sel == CK_R_STOP ? MC.stop : ck_sel == CK_R_FIRST ? MC.first : MC.smooth;
    ck_change(ck_sel, 1);
    int after = ck_sel == CK_R_SRC ? MS.clock_src : ck_sel == CK_R_PPQ ? ck_ppq_index() : ck_sel == CK_R_MUL ? MC.mul : ck_sel == CK_R_START ? MC.start
              : ck_sel == CK_R_STOP ? MC.stop : ck_sel == CK_R_FIRST ? MC.first : MC.smooth;
    if (after == before && ck_sel != CK_R_SRC) {           /* at the end: round to the first */
      if (ck_sel == CK_R_PPQ) MC.ppq = CLK_PPQS[0]; else if (ck_sel == CK_R_MUL) MC.mul = 0; else if (ck_sel == CK_R_START) MC.start = CS_PULSES;
      else if (ck_sel == CK_R_STOP) MC.stop = 0; else if (ck_sel == CK_R_FIRST) MC.first = CF_BAR1; else MC.smooth = 0;
      mc_save();
    }
    return 1;
  }
  return 0;
}

static const char *const CK_LABEL[CK_R_COUNT] = { "CLOCK SOURCE", "PULSES A QUARTER (PPQ)", "TEMPO", "STARTS THE BAND", "STOPPED AFTER", "A NEW RUN OF PULSES", "TEMPO FOLLOWS" };

/* the gear each setting is for: the line under the list */
static const char *ck_hint(int r)
{
  if (r == CK_R_PPQ) {
    switch (clk_ppq()) {
    case 1: return "ONE PULSE A BEAT: METRONOMES, SIMPLE CLOCKS";
    case 2: return "KORG VOLCA, SQ-1, MONOLOGUE / MINILOGUE - POCKET OPERATORS";
    case 4: return "ONE PULSE A 16TH STEP: EURORACK CLOCKS, ARTURIA '1 STEP'";
    case 8: return "ONE PULSE A 32ND: SOME EURORACK CLOCKS";
    case 12: return "ROLAND CR-78, CSQ-600";
    case 24: return "DIN SYNC24: ROLAND TR-606 / 808 / 909, TB-303 - ELEKTRON";
    case 48: return "SYNC48: OLDER KORG DIN SYNC (KPR-77, DDM), LINN LM-2";
    default: return "FINE CLOCKS: SYNC BOXES AND DAW SYNC PLUG-INS";
    }
  }
  switch (r) {
  case CK_R_SRC: return "AUTO: A DAW OR MIDI CLOCK FIRST, THEN CLK IN, ELSE OVERFALL";
  case CK_R_MUL: return "HALF OR DOUBLE WHEN THE SENDER COUNTS DIFFERENTLY (KORG 'SYNC X2')";
  case CK_R_START: return MC.start == CS_PLAY ? "KORG PULSES NEVER STOP: PLAY STARTS ON THE NEXT PULSE" : "PULSES IN: THE BAND PLAYS; NONE: IT STOPS";
  case CK_R_STOP: return "SO MANY SECONDS WITHOUT A PULSE AND THE CLOCK IS GONE";
  case CK_R_FIRST: return MC.first == CF_KEEP ? "THE BAND GOES ON FROM WHERE IT IS" : "THE FIRST PULSE AFTER A PAUSE IS BAR 1";
  default: return "TIGHT FOLLOWS EVERY CHANGE, SMOOTH IRONS OUT A JITTERY CLOCK";
  }
}

static void ck_value(int r, char *o)
{
  int n = 0;
  o[0] = 0;
  switch (r) {
  case CK_R_SRC: { static const char *const S4[CK_N] = { "AUTO", "INTERNAL", "MIDI / DAW", "CLK IN", "LINK" }; md_cpy(o, S4[MS.clock_src % CK_N]); break; }
  case CK_R_PPQ: {
    vg_itoa(clk_ppq(), o); n = (int)strlen(o);
    const char *t = clk_ppq() == 2 ? "  KORG" : clk_ppq() == 4 ? "  16THS" : clk_ppq() == 24 ? "  DIN SYNC24" : clk_ppq() == 48 ? "  SYNC48" : clk_ppq() == 12 ? "  ROLAND 12" : "";
    md_cpy(o + n, t);
    break; }
  case CK_R_MUL: { static const char *const M[3] = { "HALF", "AS THE PULSES SAY", "DOUBLE" }; md_cpy(o, M[MC.mul % 3]); break; }
  case CK_R_START: md_cpy(o, MC.start == CS_PLAY ? "PLAY, ON THE NEXT PULSE" : "THE PULSES"); break;
  case CK_R_STOP: { static const char *const T[5] = { "AUTO (4 PULSES MISSED)", "0.5 S", "1 S", "2 S", "4 S" }; md_cpy(o, T[MC.stop % 5]); break; }
  case CK_R_FIRST: md_cpy(o, MC.first == CF_KEEP ? "KEEPS THE PLACE" : "STARTS AT BAR 1"); break;
  default: { static const char *const S[3] = { "TIGHT", "NORMAL", "SMOOTH" }; md_cpy(o, S[MC.smooth % 3]); break; }
  }
}

static void draw_clkin(void)
{
  vg_text("CLK IN", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit("DATA: WALK  KNOB 1 OR DATA PUSH: CHANGE", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 448 - vg_text_width("CLK IN", VG_BOLD));
  const int rh = 22, y0 = 50;
  vg_rect(4, y0 - 2, 472, CK_R_COUNT * rh + 4, PANEL);
  char v[48];
  for (int r = 0; r < CK_R_COUNT; r++) {
    int y = y0 + r * rh, sel = r == ck_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    vg_text(CK_LABEL[r], 24, y + 4, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    ck_value(r, v);
    vg_text(v, 466, y + 4, OF_SEL(VG_BOLD, sel), sel ? TEAL : FOAM, VG_RIGHT);
  }
  vg_text(ck_hint(ck_sel), 240, y0 + CK_R_COUNT * rh + 8, VG_SMALL, DIM, VG_CENTER);
  /* what comes in: a light on every pulse, their tempo, the count, who leads */
  vg_rect(0, 238, 480, 42, PANEL);
  uint64_t now = vibe_frames();
  int lit = ck_seen && now - ck_seen < (uint64_t)(SR * 0.06f);
  int alive = ck_seen && now - ck_seen < (uint64_t)(SR * 2.0f);
  vg_text("PULSE", 10, 242, VG_SMALL, DIM, VG_LEFT);
  vg_circle(26, 264, 7, lit ? TEAL : alive ? TEAL_D : LINE);
  vg_rect(120, 242, 1, 34, LINE);
  vg_text("TEMPO IN", 130, 242, VG_SMALL, DIM, VG_LEFT);
  char t[16];
  if (alive && ck_iv > 0.0f) { vg_ftoa(60.0f / (ck_iv * clk_ppq()) * clk_mul(), 1, t); } else md_cpy(t, "-");
  kv_text(t, 130, FOAM);
  vg_rect(240, 242, 1, 34, LINE);
  vg_text("PULSES", 250, 242, VG_SMALL, DIM, VG_LEFT);
  vg_itoa((int)ck_n, t); kv_text(t, 250, FOAM);
  vg_rect(360, 242, 1, 34, LINE);
  vg_text("LEADS", 370, 242, VG_SMALL, DIM, VG_LEFT);
  static const char *const LD[3] = { "OVERFALL", "MIDI / DAW", "CLK IN" };
  kv_text(LD[PUB.lead % 3], 370, PUB.lead == 2 ? TEAL : FOAM);
  of_text_fit("RISING EDGE, ABOUT +5 V (A KORG ON 'FALL': SET 'RISE') - DIN SYNC'S START / STOP IS NOT READ", 240, 222, VG_SMALL, FAINT, VG_CENTER, 470);
  { static const char *const F[6] = { "CHANGE", 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F1 as a push, F6 as RETURN) */
}

#endif
