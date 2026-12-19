/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the START page, at power-on (MENU > SYSTEM > AT POWER-ON: ASK; MENU > THE START PAGE any time): one list.
 *   PLAY FREELY                      an empty band, what you ADD starts empty too, the composer OFF (once MANUAL)
 *   LOAD A GROOVE >                  a saved session or a song file (MENU > SESSIONS, LOAD picked)
 *   COMPOSE START CLEAN              an empty band, the composer ON: ADD parts, it writes them
 *   COMPOSE A GROOVE                 Overfall rolls one (once A RANDOM GROOVE)
 *   COMPOSE A GROOVE STEP BY STEP >  style, tempo, form, parts (once NEW SONG, STEP BY STEP)
 *   PLAY THE DEMO
 * DATA picks, ENTER or a push goes; PLAY, HOME or RETURN leave it as it is (the last session, when there is one).
 */
#ifndef OF_STARTUI_H
#define OF_STARTUI_H

enum { SP_FREE, SP_GIG, SP_CLEAN, SP_RANDOM, SP_SETUP, SP_SONG, SP_DEMO, SP_OSONG, SP_TUNE, SP_N };   /* (19 Dec: THE DEMO, THE OVERFALL SONG and the holiday's tune here too, to listen to) */
static const char *const SP_NAME[SP_N] = { "NEW EMPTY GROOVE", "LOAD A GROOVE", "", "GENERATE A GROOVE",
                                           "GENERATE A GROOVE STEP BY STEP", "COMPOSE A GROOVE", "PLAY THE DEMO", "PLAY THE OVERFALL SONG", "PLAY THE HOLIDAY TUNE" };
static const uint8_t SP_MORE[SP_N] = { 0, 1, 0, 1, 1, 0, 0, 0, 0 };   /* (GENERATE: its settings first – 25 Nov) */   /* '>': a page of its own comes next */
/* (START CLEAN: the empty groove now; COMPOSE A SONG – intro to outro on an ARC, 23 Nov – after GENERATE) */
static int sp_items(int *it) { static const uint8_t O[] = { SP_FREE, SP_GIG, SP_RANDOM, SP_SONG, SP_SETUP, SP_DEMO, SP_OSONG, SP_TUNE }; for (int i = 0; i < (int)sizeof O; i++) it[i] = O[i]; return (int)sizeof O; }

static void nm_open(int then);   /* (of_nameui.h) */
/* the choice made: a new groove gets its NAME first (the NAME page), then is made (sp_do) */
static void sp_do(int what)
{
  switch (what) {
  case SP_GIG: gig_open(); u_from_start = 1; break;
  case SP_CLEAN: empty_groove(); cmd_send(C_COMPOSER, 0, CM_EVOLVES, 0, 0.0f); PUB.composer = CM_EVOLVES; break;   /* (the composer ON, even after PLAY FREELY) */
  case SP_RANDOM: new_groove(); cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f); PUB.composer = CM_HOLDS; go_home(); break;   /* rolled now; EVOLVE off: it stays as you hear it */
  case SP_SETUP: wz_open(); u_from_start = 1; break;
  case SP_SONG: new_groove(); cmd_send(C_ARC, 0, 0, 0, (float)FORM_AUTO); PUB.composer = CM_EVOLVES; go_home(); toast("A GROOVE FROM INTRO TO OUTRO: ITS ARC ON THE GROOVE TRACK"); break;
  case SP_DEMO: go_home(); demo_start(); break;
  case SP_OSONG: go_home(); song_start(); break;
  case SP_FREE: by_hand(); break;
  }
}
static void sp_go(int what)
{
  if (what == SP_TUNE) { if (!xmas_band()) XM_REQ = 1; else toast("STOP THE BAND FIRST: THE TUNE PLAYS ON ITS OWN"); return; }   /* (stays here) */
  if (gs_hold(sp_go, what)) return;                      /* (the groove now saved first) */
  if (what == SP_FREE || what == SP_CLEAN) nm_open(what);   /* (an empty groove: named first) */
  else if (what == SP_RANDOM || what == SP_SONG) { sp_do(what); nm_open_after(-1); }   /* generated: named once made (24 Nov) */
  else sp_do(what);                                      /* (STEP BY STEP: named once built) */
}

/* GENERATE's settings (25 Nov, from MENU > NEW GROOVES): set them, then F1 / ENTER rolls the groove */
static int sp_gen, sp_gsel;
static const int SPG_ITEM[6] = { M_TMIN, M_TMAX, M_KEY, M_MOOD, M_SCALES, M_AUTOSTART };
static const char *const SPG_NAME[6] = { "TEMPO FROM", "TEMPO UP TO", "KEY", "MOOD", "SCALES", "AT START" };
static int gen_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (e->id == VE_DATA) { sp_gsel += wl(d); if (sp_gsel < 0) sp_gsel = 0; if (sp_gsel > 5) sp_gsel = 5; }
    else if (e->id == VE_1 && d) menu_change(SPG_ITEM[sp_gsel], (float)d);
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (e->id == VB_F1 || e->id == VB_ENTER || e->id == VB_DATA_PUSH) { sp_gen = 0; sp_go(SP_RANDOM); return 1; }
  if (e->id == VB_F5 || e->id == VB_RETURN) { sp_gen = 0; return 1; }
  return e->id >= VB_F1 && e->id <= VB_F6;
}
static void draw_gen(void)
{
  vg_text("GENERATE A GROOVE", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit("DATA: WALK  KNOB 1: CHANGE", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 250);
  vg_rect(4, 50, 472, 184, PANEL);
  char v[48];
  for (int r = 0; r < 6; r++) {
    int y = 56 + r * 29, sel = r == sp_gsel;
    if (sel) { vg_rect(10, y, 460, 27, PANEL2); vg_rect(10, y, 3, 27, TEAL); }
    vg_text(SPG_NAME[r], 24, y + 4, VG_MED, sel ? FOAM : TEXT2, VG_LEFT);
    menu_value(SPG_ITEM[r], v); vg_text(v, 462, y + 4, VG_MED, sel ? TEAL : DIM, VG_RIGHT);
  }
  menu_value(SPG_ITEM[sp_gsel], v);
  const char *K[4] = { SPG_NAME[sp_gsel], 0, 0, 0 }, *Vv[4] = { v, 0, 0, 0 };
  knobs4(K, Vv, 0x1);
  static const char *const F[6] = { "GENERATE", 0, 0, 0, "BACK", 0 };
  fkeys(F, 0);
}

static int start_event(const vibe_event *e)
{
  if (sp_gen) return gen_event(e);
  int it[SP_N], n = sp_items(it);
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1)) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (e->id == VE_DATA) d = wl(d);
    sp_sel += d; if (sp_sel < 0) sp_sel = 0; if (sp_sel >= n) sp_sel = n - 1;
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) {
    if (it[sp_sel % n] == SP_RANDOM) { sp_gen = 1; sp_gsel = 0; return 1; }   /* GENERATE: its settings first */
    sp_go(it[sp_sel % n]); return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_RETURN && sp_from_menu) { sp_from_menu = 0; u_page = PG_MENU; return 1; }   /* (opened from the MENU: back there) */
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_RETURN || e->id == VB_HOME)) { sp_from_menu = 0; go_home(); return 1; }
  return 0;
}

static void draw_start(void)
{
  if (sp_gen) { draw_gen(); return; }
  int it[SP_N], n = sp_items(it);
  if (sp_sel >= n) sp_sel = n - 1;
  vg_text("HOW DO YOU PLAY TODAY?", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_rect(4, 50, 472, 232, PANEL);
  xmas_snow();
  int y = 58;
  for (int r = 0; r < n; r++) {
    int sel = r == sp_sel, rh = 27;
    if (it[r] == SP_DEMO) { vg_rect(16, y + 1, 448, 1, LINE); y += 5; }   /* (to play above, to listen below) */
    if (sel) { vg_rect(10, y, 460, rh - 3, PANEL2); vg_rect(10, y, 3, rh - 3, TEAL); }
    vg_text(SP_NAME[it[r]], 24, y + (sel ? 0 : 2), sel ? VG_BIG : VG_MED, sel ? FOAM : TEXT2, VG_LEFT);   /* the one picked big, as on HOME */
    if (SP_MORE[it[r]]) vg_text(">", 462, y + 2, VG_MED, sel ? TEAL : DIM, VG_RIGHT);
    y += rh;
  }
  xmas_start(y);
}

#endif
