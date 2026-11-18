/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the START page, at power-on (MENU > SESSIONS > AT POWER-ON: ASK): how you play today.
 *   GIG       CONTINUE (the last session, loaded behind this page already, when there is one), LOAD A GIG (a saved
 *             session or a song file, with its MIDI setup: MENU > SESSIONS, LOAD picked)
 *   LIVE SET  A RANDOM GROOVE (Overfall rolls one), NEW SONG, STEP BY STEP, START CLEAN (an empty band, ADD's parts
 *             written by the composer), PLAY THE DEMO
 *   BY HAND   an empty band, and what you ADD starts empty too, its composer ON REQUEST
 * DATA picks, ENTER or a push goes; PLAY, HOME or RETURN leave it as it is.
 */
#ifndef OF_STARTUI_H
#define OF_STARTUI_H

enum { SP_CONT, SP_GIG, SP_RANDOM, SP_SETUP, SP_CLEAN, SP_DEMO, SP_HAND, SP_N };
static const char *const SP_NAME[SP_N] = { "CONTINUE", "LOAD A GIG", "A RANDOM GROOVE", "NEW SONG, STEP BY STEP", "START CLEAN", "PLAY THE DEMO", "BY HAND" };
static const char *const SP_WHAT[SP_N] = { "THE LAST SESSION, AS YOU LEFT IT – ITS MIDI SETUP TOO",
                                           "A SAVED SESSION OR A SONG FILE: ITS LAYERS, CHANNELS, LEARNED KNOBS",
                                           "OVERFALL ROLLS A BAND FOR YOU", "STYLE, TEMPO, KEY, FORM, PARTS, BEAT - OR A TEMPLATE",
                                           "AN EMPTY BAND: ADD PARTS (F1), THE COMPOSER WRITES THEM",
                                           "FIFTEEN STYLES, A PATTERN EACH",
                                           "AN EMPTY BAND, AND ALL YOU ADD STARTS EMPTY: YOUR SYNTHS, YOUR NOTES" };
enum { SG_GIG, SG_LIVE, SG_HAND };                       /* how you play today: the page's three groups */
static const uint8_t SP_GROUP[SP_N] = { SG_GIG, SG_GIG, SG_LIVE, SG_LIVE, SG_LIVE, SG_LIVE, SG_HAND };
static const char *const SG_NAME[3] = { "GIG", "LIVE SET", "BY HAND" };
static int sp_sel;
static int sp_items(int *it) { int n = 0; if (ss_resumed) it[n++] = SP_CONT; for (int i = SP_GIG; i < SP_N; i++) it[n++] = i; return n; }

static void sp_go(int what)
{
  switch (what) {
  case SP_CONT: go_home(); break;
  case SP_GIG: gig_open(); break;
  case SP_CLEAN: empty_groove(); break;
  case SP_RANDOM: new_groove(); go_home(); break;            /* rolled now: when you press is the dice */
  case SP_SETUP: wz_open(); break;
  case SP_DEMO: go_home(); demo_start(); break;
  case SP_HAND: by_hand(); break;
  }
}

static int start_event(const vibe_event *e)
{
  int it[SP_N], n = sp_items(it);
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1)) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (e->id == VE_DATA) d = wl(d);
    sp_sel += d; if (sp_sel < 0) sp_sel = 0; if (sp_sel >= n) sp_sel = n - 1;
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) { sp_go(it[sp_sel % n]); return 1; }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_RETURN || e->id == VB_HOME)) { go_home(); return 1; }
  return 0;
}

static void draw_start(void)
{
  const uint32_t GC[3] = { WARN, TEAL, 0xB07CFF };   /* (the groups' colours: gig amber, live teal, by hand violet) */
  int it[SP_N], n = sp_items(it);
  if (sp_sel >= n) sp_sel = n - 1;
  vg_text("HOW DO YOU PLAY TODAY?", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text("AT POWER-ON", 468, 31, VG_SMALL, FAINT, VG_RIGHT);
  vg_rect(4, 48, 472, 232, PANEL);
  xmas_snow();
  int y = 51, last = -1;
  for (int r = 0; r < n; r++) {
    int g = SP_GROUP[it[r]], sel = r == sp_sel, rh = sel ? 44 : 28;
    if (g != last && last >= 0) { vg_rect(12, y + 1, 456, 1, LINE); y += 4; }
    if (g != last) vg_text(SG_NAME[g], 14, y + (sel ? 9 : 6), VG_SMALL, GC[g], VG_LEFT);
    last = g;
    if (sel) { vg_rect(100, y, 374, rh - 2, PANEL2); vg_rect(100, y, 3, rh - 2, GC[g]); }
    vg_text(SP_NAME[it[r]], 110, y + (sel ? 2 : 3), OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    if (sel) of_text_fit(SP_WHAT[it[r]], 110, y + 26, VG_SMALL, TEXT2, VG_LEFT, 356);
    vg_text(">", 466, y + (sel ? 10 : 3), VG_MED, sel ? GC[g] : LINE, VG_RIGHT);
    y += rh;
  }
  xmas_start(y);
  of_text_fit("DATA: CHOOSE   ENTER: GO   PLAY: AS IT IS   (MENU > SESSIONS > AT POWER-ON)", 240, 292, VG_SMALL, FAINT, VG_CENTER, 470);
}

#endif
