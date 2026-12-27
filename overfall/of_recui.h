/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the REC page (MENU > REC, F5 on SEQ): how notes are recorded into a layer's part. The control flow is
 * RCS's one writer (the audio flow reads it, overfall.c); saved as "rec".
 */
#ifndef OF_RECUI_H
#define OF_RECUI_H

enum { RP_MODE, RP_QUANT, RP_LEN, RP_COUNT, RP_LOOP, RP_N };
static int rp_sel;
static const uint8_t RP_LENS[6] = { 0, 1, 2, 4, 8, 16 };

static void rcs_save(void)
{
  of_recset c;
  c.mode = RCS.mode; c.quant = RCS.quant; c.len = RCS.len; c.count = RCS.count; c.loop = RCS.loop;
  vibe_store_write("rec", &c, sizeof c);
}

static void rcs_load(void)
{
  of_recset c;
  if (vibe_store_read("rec", &c, sizeof c) != (int)sizeof c) return;
  int ok = 0; for (int i = 0; i < 6; i++) if (RP_LENS[i] == c.len) ok = 1;
  RCS.mode = c.mode % 3; RCS.quant = c.quant % 3; RCS.len = ok ? c.len : 0; RCS.count = c.count % 3; RCS.loop = c.loop & 1;
}

static void rp_change(int r, int d, int wrap)
{
  int v, n;
  switch (r) {
  case RP_MODE: v = RCS.mode; n = 3; break;
  case RP_QUANT: v = RCS.quant; n = 3; break;
  case RP_LEN: v = 0; for (int i = 0; i < 6; i++) if (RP_LENS[i] == RCS.len) v = i; n = 6; break;
  case RP_COUNT: v = RCS.count; n = 3; break;
  default: v = RCS.loop; n = 2; break;
  }
  v += d;
  if (wrap) v = (v + n) % n; else { if (v < 0) v = 0; if (v >= n) v = n - 1; }
  switch (r) {
  case RP_MODE: RCS.mode = (uint8_t)v; break;
  case RP_QUANT: RCS.quant = (uint8_t)v; break;
  case RP_LEN: RCS.len = RP_LENS[v]; break;
  case RP_COUNT: RCS.count = (uint8_t)v; break;
  default: RCS.loop = (uint8_t)v; break;
  }
  rcs_save();
}

static int rec_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_DATA) { rp_sel += wl(d); if (rp_sel < 0) rp_sel = 0; if (rp_sel >= RP_N) rp_sel = RP_N - 1; return 1; }
    if (e->id == VE_1) { rp_change(rp_sel, d, 0); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH)) { rp_change(rp_sel, 1, 1); return 1; }
  return 0;
}

static const char *const RP_LABEL[RP_N] = { "MODE", "QUANTISE", "LENGTH", "COUNT-IN", "LOOP" };
static const char *const RM_NAME[3] = { "OVERDUB", "REPLACE", "CLEAN" };

static const char *rp_hint(int r)
{
  switch (r) {
  case RP_MODE: return RCS.mode == RM_OVERDUB ? "YOUR NOTES ARE ADDED TO THE PART" : RCS.mode == RM_REPLACE ? "THE STEPS YOU PLAY ON ARE REPLACED, THE REST STAYS" : "THE PART IS EMPTIED WHEN RECORDING STARTS";
  case RP_QUANT: return "NOTES LAND ON THE GRID - ON ANOTHER GRID: ITS OWN STEPS";
  case RP_LEN: return "THE PART'S LENGTH WHILE RECORDING - LONGER: WHAT THERE IS, AGAIN";
  case RP_COUNT: return "A CLICK BEFORE RECORDING STARTS (ALSO: MENU, METRONOME)";
  default: return RCS.loop ? "ROUND AND ROUND, EACH PASS ADDING - UNDO TAKES THE LAST PASS BACK" : "ONE PASS, THEN IT STOPS";
  }
}

static void rp_value(int r, char *o)
{
  o[0] = 0;
  switch (r) {
  case RP_MODE: md_cpy(o, RM_NAME[RCS.mode % 3]); break;
  case RP_QUANT: { static const char *const Q[3] = { "1/16", "1/8", "1/4" }; md_cpy(o, Q[RCS.quant % 3]); break; }
  case RP_LEN: if (!RCS.len) md_cpy(o, "THE PART'S OWN"); else { vg_itoa(RCS.len, o); int n = (int)strlen(o); md_cpy(o + n, RCS.len == 1 ? " BAR" : " BARS"); } break;
  case RP_COUNT: { static const char *const C[3] = { "NONE", "1 BAR", "2 BARS" }; md_cpy(o, C[RCS.count % 3]); break; }
  default: md_cpy(o, RCS.loop ? "ON" : "OFF"); break;
  }
}

static void draw_rec(void)
{
  vg_text("REC", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit("DATA: WALK  KNOB 1 OR DATA PUSH: CHANGE", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 448 - vg_text_width("REC", VG_BOLD));
  const int rh = 26, y0 = 54;
  vg_rect(4, y0 - 2, 472, RP_N * rh + 4, PANEL);
  char v[40];
  for (int r = 0; r < RP_N; r++) {
    int y = y0 + r * rh, sel = r == rp_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    vg_text(RP_LABEL[r], 24, y + 5, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    rp_value(r, v);
    vg_text(v, 466, y + 5, OF_SEL(VG_BOLD, sel), sel ? TEAL : FOAM, VG_RIGHT);
  }
  vg_text(rp_hint(rp_sel), 240, y0 + RP_N * rh + 12, VG_SMALL, DIM, VG_CENTER);
  vg_rect(0, 238, 480, 42, PANEL);
  vg_text("ON THE SEQ PAGE (K6): REC OR F1 RECORDS THE SELECTED TRACK", 240, 252, VG_SMALL, DIM, VG_CENTER);
  { static const char *const F[6] = { "CHANGE", 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F1 as a push, F6 as RETURN) */
}

#endif
