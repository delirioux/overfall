/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the START page, at power-on (MENU > SESSIONS > AT POWER-ON: ASK): where to begin. CONTINUE (the last
 * session, loaded behind this page already, when there is one), START CLEAN (an empty band), A RANDOM GROOVE (Overfall
 * rolls one), NEW SONG, STEP BY STEP (the settings, or a template of yours), PLAY THE DEMO. DATA picks, ENTER or a push
 * goes; PLAY, HOME or RETURN leave it as it is.
 */
#ifndef OF_STARTUI_H
#define OF_STARTUI_H

enum { SP_CONT, SP_CLEAN, SP_RANDOM, SP_SETUP, SP_DEMO, SP_N };
static const char *const SP_NAME[SP_N] = { "CONTINUE", "START CLEAN", "A RANDOM GROOVE", "NEW SONG, STEP BY STEP", "PLAY THE DEMO" };
static const char *const SP_WHAT[SP_N] = { "THE LAST SESSION, AS YOU LEFT IT", "AN EMPTY BAND: ADD THE PARTS YOURSELF (F1)",
                                           "OVERFALL ROLLS A BAND FOR YOU", "STYLE, TEMPO, KEY, FORM, PARTS, BEAT - OR A TEMPLATE",
                                           "FIFTEEN STYLES, A PATTERN EACH" };
static int sp_sel;
static int sp_items(int *it) { int n = 0; if (ss_resumed) it[n++] = SP_CONT; for (int i = SP_CLEAN; i < SP_N; i++) it[n++] = i; return n; }

static void sp_go(int what)
{
  switch (what) {
  case SP_CONT: go_home(); break;
  case SP_CLEAN: empty_groove(); break;
  case SP_RANDOM: if (ss_resumed) new_groove(); else toast("A RANDOM GROOVE: PLAY STARTS IT"); go_home(); break;
  case SP_SETUP: wz_open(); break;
  case SP_DEMO: go_home(); demo_start(); break;
  }
}

static int start_event(const vibe_event *e)
{
  int it[SP_N], n = sp_items(it);
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1)) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    sp_sel += d; if (sp_sel < 0) sp_sel = 0; if (sp_sel >= n) sp_sel = n - 1;
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) { sp_go(it[sp_sel % n]); return 1; }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_RETURN || e->id == VB_HOME)) { go_home(); return 1; }
  return 0;
}

static void draw_start(void)
{
  int it[SP_N], n = sp_items(it);
  if (sp_sel >= n) sp_sel = n - 1;
  vg_text("WHERE DO WE START?", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text("AT POWER-ON", 468, 31, VG_SMALL, FAINT, VG_RIGHT);
  vg_rect(4, 48, 472, 232, PANEL);
  int y = 52;
  for (int r = 0; r < n; r++) {
    int sel = r == sp_sel, rh = sel ? 50 : 36;
    if (sel) { vg_rect(6, y, 468, rh - 2, PANEL2); vg_rect(6, y, 3, rh - 2, TEAL); }
    vg_text(SP_NAME[it[r]], 20, y + 4, OF_SEL(VG_BIG, sel), sel ? FOAM : TEXT2, VG_LEFT);
    if (sel) of_text_fit(SP_WHAT[it[r]], 20, y + 31, VG_SMALL, TEXT2, VG_LEFT, 440);
    vg_text(">", 462, y + (sel ? 12 : 4), VG_BIG, sel ? TEAL : LINE, VG_RIGHT);
    y += rh;
  }
  of_text_fit("DATA: CHOOSE   ENTER: GO   PLAY: AS IT IS   (MENU > SESSIONS > AT POWER-ON)", 240, 292, VG_SMALL, FAINT, VG_CENTER, 470);
}

#endif
