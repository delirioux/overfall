/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the control check (never in a release; of_mkdemo_on.h with #define OF_CTLCHK 1): every page opened, every
 * button, SHIFT + F key and knob tried once, from the same start each time; what changes neither the screen (leaving out
 * what moves by itself there) nor the groove nor the page is logged "CK <page> <control> DEAD".
 */
#ifndef OF_CTLCHK_H
#define OF_CTLCHK_H

static uint16_t ck_b2[480 * 320]; static uint8_t ck_m[480 * 320]; static int ck_snap;
static void ck_btn(int id) { vibe_event e; memset(&e, 0, sizeof e); e.type = VIBE_EV_BUTTON; e.id = (uint8_t)id; e.down = 1; vibe_on_event(&e); e.down = 0; vibe_on_event(&e); }
static void ck_enc(int id, float d) { vibe_event e; memset(&e, 0, sizeof e); e.type = VIBE_EV_ENCODER; e.id = (uint8_t)id; e.value = d; vibe_on_event(&e); }
static void ck_shift(int id) { vibe_event e; memset(&e, 0, sizeof e); e.type = VIBE_EV_BUTTON; e.id = VB_SHIFT; e.down = 1; vibe_on_event(&e); ck_btn(id); e.down = 0; vibe_on_event(&e); }

/* the pages: their name, how they open (from HOME, a melodic lane picked) */
static const char *const CK_PG[] = { "HOME", "HOME GROOVE", "ADD", "CATCH", "LIVE", "PATTERNS", "LAYER", "SOUND", "SOUND p2",
  "SOUND p3", "ENV", "LFO", "ARP", "FX", "SEQ", "SEQ GENERATE", "SEQ PLAYS", "SPACE", "FEEL", "SOUNDS", "MENU",
  "MENU START", "MENU NOW", "MENU SESSIONS", "MENU CONNECT", "MENU SYSTEM", "START", "LOAD A GROOVE", "NAME", "STEP BY STEP",
  "TEMPO", "HARMONY", "NEW", "XFADE", "CHORDS", "MIDI", "CLK IN", "PEDAL", "HAND", "REC", "EXPORT", "SOUND PRESETS" };
#define CK_NPG (int)(sizeof CK_PG / sizeof CK_PG[0])
static int ck_lane;
static void ck_reset(void)
{
  cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f);
  if (u_playing || PUB.playing) { u_playing = 0; cmd_send(C_PLAY, 0, 0, 0, 0.0f); }   /* (a running band changes the groove by itself) */
  sv_open = 0; ps_on = 0; u_help = 0; ml_state = 0; m_sec = -1; m_edit = 0; m_confirm = -1; u_shift = 0;
  go_home(); u_song = 0; u_sel = ck_lane; u_padmode = PM_PLAY; pg_row = 0; sq_tab = 0; u_toast = 0;
}
static void ck_open(int p)
{
  switch (p) {
  case 0: break;
  case 1: u_song = 1; break;
  case 2: ck_btn(VB_F1); break;
  case 3: ck_btn(VB_F2); break;
  case 4: ck_btn(VB_F3); break;
  case 5: ck_btn(VB_F6); break;
  case 6: ck_btn(VB_DATA_PUSH); break;
  case 7: ck_btn(VB_K1); break;
  case 8: ck_btn(VB_K1); pg_row = 1; break;
  case 9: ck_btn(VB_K1); pg_row = 2; break;
  case 10: ck_btn(VB_K2); break;
  case 11: ck_btn(VB_K3); break;
  case 12: ck_btn(VB_K4); break;
  case 13: ck_btn(VB_K5); break;
  case 14: ck_btn(VB_K6); break;
  case 15: ck_btn(VB_K6); sq_tab = 1; break;
  case 16: ck_btn(VB_K6); sq_tab = 2; break;
  case 17: ck_btn(VB_DATA_PUSH); ck_btn(VB_F4); break;
  case 18: ck_btn(VB_DATA_PUSH); ck_btn(VB_F5); break;
  case 19: ck_btn(VB_DATA_PUSH); ck_btn(VB_F6); break;
  case 20: u_page = PG_MENU; break;
  case 21: u_page = PG_MENU; m_sec = M_H_START; break;
  case 22: u_page = PG_MENU; m_sec = M_H_NOW; break;
  case 23: u_page = PG_MENU; m_sec = M_H_SES; break;
  case 24: u_page = PG_MENU; m_sec = M_H_CONN; break;
  case 25: u_page = PG_MENU; m_sec = M_H_SYS; break;
  case 26: u_page = PG_START; break;
  case 27: gig_open(); break;
  case 28: nm_open(-1); break;
  case 29: wz_open(); break;
  case 30: u_song = 1; ss_tab = SS_TEMPO; u_page = PG_SONGSET; break;
  case 31: u_song = 1; ss_tab = SS_FORM; u_page = PG_SONGSET; break;
  case 32: u_song = 1; ss_tab = SS_NEW; u_page = PG_SONGSET; break;
  case 33: u_song = 1; ss_tab = SS_SEGUE; u_page = PG_SONGSET; break;
  case 34: u_song = 1; u_page = PG_CHORDS; break;
  case 35: u_page = PG_MIDI; break;
  case 36: u_page = PG_CLKIN; break;
  case 37: u_page = PG_PEDAL; break;
  case 38: u_page = PG_HAND; break;
  case 39: u_page = PG_REC; break;
  case 40: u_page = PG_EXPORT; break;
  case 41: ck_btn(VB_K1); ck_btn(VB_F3); break;
  }
}
/* the controls tried */
enum { CK_BTN, CK_SHIFT, CK_ENC };
typedef struct { uint8_t kind, id; int8_t d; const char *name; } ck_ctl;
static const ck_ctl CK_C[] = {
  { CK_BTN, VB_F1, 0, "F1" }, { CK_BTN, VB_F2, 0, "F2" }, { CK_BTN, VB_F3, 0, "F3" }, { CK_BTN, VB_F4, 0, "F4" }, { CK_BTN, VB_F5, 0, "F5" }, { CK_BTN, VB_F6, 0, "F6" },
  { CK_SHIFT, VB_F1, 0, "SHIFT+F1" }, { CK_SHIFT, VB_F2, 0, "SHIFT+F2" }, { CK_SHIFT, VB_F3, 0, "SHIFT+F3" }, { CK_SHIFT, VB_F4, 0, "SHIFT+F4" }, { CK_SHIFT, VB_F5, 0, "SHIFT+F5" }, { CK_SHIFT, VB_F6, 0, "SHIFT+F6" },
  { CK_BTN, VB_K1, 0, "K1" }, { CK_BTN, VB_K2, 0, "K2" }, { CK_BTN, VB_K3, 0, "K3" }, { CK_BTN, VB_K4, 0, "K4" }, { CK_BTN, VB_K5, 0, "K5" }, { CK_BTN, VB_K6, 0, "K6" },
  { CK_BTN, VB_ENTER, 0, "ENTER" }, { CK_BTN, VB_DATA_PUSH, 0, "PUSH" }, { CK_BTN, VB_LEFT, 0, "LEFT" }, { CK_BTN, VB_RIGHT, 0, "RIGHT" },
  { CK_ENC, VE_1, 1, "KNOB1+" }, { CK_ENC, VE_1, -1, "KNOB1-" }, { CK_ENC, VE_2, 1, "KNOB2+" }, { CK_ENC, VE_2, -1, "KNOB2-" },
  { CK_ENC, VE_3, 1, "KNOB3+" }, { CK_ENC, VE_3, -1, "KNOB3-" }, { CK_ENC, VE_4, 1, "KNOB4+" }, { CK_ENC, VE_4, -1, "KNOB4-" },
  { CK_ENC, VE_A, 1, "A+" }, { CK_ENC, VE_B, 1, "B+" }, { CK_ENC, VE_DATA, 1, "DATA+" }, { CK_ENC, VE_DATA, -1, "DATA-" },
};
#define CK_NC (int)(sizeof CK_C / sizeof CK_C[0])
static void ck_log(const char *a, const char *b, const char *c) { char t[96]; int n = 0; for (const char *q = "CK "; *q; q++) t[n++] = *q; for (; *a && n < 40; a++) t[n++] = *a; t[n++] = ' '; t[n++] = '|'; t[n++] = ' '; for (; *b && n < 70; b++) t[n++] = *b; t[n++] = ' '; for (; *c && n < 94; c++) t[n++] = *c; t[n] = 0; vibe_log(t); }

/* is there text in a box of the screen (the F key's, the knob's)? – pixels off its main colour */
static int ck_text(const uint16_t *f, int x0, int y0, int w, int h)
{
  uint16_t bg = f[(y0 + 1) * 480 + x0 + 2]; int n = 0;
  for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (f[y * 480 + x] != bg) n++;
  return n > 25;
}
static void mk_tick(void) {}
static void mk_after(uint16_t *fb)
{
  static int st = -1, pg, ci, wait, pg0, dead_n, tried;
  static uint32_t h0;
  if (wait > 0) { wait--; return; }
  if (st == -1) { uint64_t f = 77; cmd_send(C_NEW, 0, (uint8_t)f, 9, 0.0f); st = 0; wait = 60; return; }
  if (st == 0) {                                         /* a melodic lane to stand on */
    ck_lane = 1; for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] == R_CHORDS || PUB.role[l] == R_LEAD) { ck_lane = l; break; }
    pg = 0; ci = 0; st = 1; return;
  }
  if (st == 1) { if (pg >= CK_NPG) { char b[16]; vg_itoa(dead_n, b); ck_log("DONE", b, "dead"); st = 9; return; }
    ck_reset(); ck_open(pg); wait = 6; st = 2; return; }
  if (st == 2) { if (ci == 0 && u_page == PG_MAIN && pg != 0 && pg != 1) ck_log(CK_PG[pg], "-", "DID NOT OPEN");
    memcpy(ck_b2, fb, sizeof ck_b2); memset(ck_m, 0, sizeof ck_m); ck_snap = 0; wait = 2; st = 5; return; }
  if (st == 5) {                                         /* what moves by itself: watched a beat long (8 looks) */
    for (int i = 0; i < 480 * 320; i++) if (fb[i] != ck_b2[i]) ck_m[i] = 1;
    if (++ck_snap < 8) { wait = 2; return; }
    st = 3; return; }
  if (st == 3) {
    memcpy(ck_b2, fb, sizeof ck_b2); h0 = ss_state_hash(); pg0 = u_page;
    const ck_ctl *c = &CK_C[ci];
    if (c->kind == CK_BTN) ck_btn(c->id); else if (c->kind == CK_SHIFT) ck_shift(c->id); else ck_enc(c->id, (float)c->d);
    wait = 6; st = 4; return;
  }
  if (st == 4) {
    int diff = 0;
    for (int i = 0; i < 480 * 320; i++) { int x = i % 480, y = i / 480; if (y < 28 && x >= 320 && x < 366) continue;   /* (the top bar's bells: they ring by themselves) */
      if (!ck_m[i] && fb[i] != ck_b2[i]) diff++; }
    uint32_t h1 = ss_state_hash();
    tried++;
    if (diff <= 8 && h1 == h0 && u_page == pg0) {
      const ck_ctl *c = &CK_C[ci]; int lab = 0;
      if (c->kind == CK_BTN && c->id <= VB_F6) lab = ck_text(ck_b2, c->id * 80 + 10, 291, 60, 18);   /* a caption on the key */
      if (c->kind == CK_ENC && c->id <= VE_4) lab = ck_text(ck_b2, c->id * 120 + 8, 228, 104, 52);   /* something over the knob */
      if (lab) { ck_log(CK_PG[pg], c->name, "LABELLED BUT DEAD"); dead_n++; } }
    ci++; if (ci >= CK_NC) { ci = 0; pg++; }
    st = 1; return;
  }
}
#endif
