/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the GROOVE lane (in the code: the song lane): a lane at the top of the layers for the song itself (not a layer: no slot, no pad, nothing
 * saved as one). Picked, its lane shows the song at a glance – tempo, key, the section and the form, the chord now;
 * its knobs on the main page are TEMPO, SWING, MOOD (every layer), FORM. Pushed, it has tabs as a layer has: TEMPO,
 * CHORDS, FORM, PATTERNS (the SONG page), NEW. SHIFT + F5 (CHORDS) and F6 (SONG) open its tabs as well.
 */
#ifndef OF_SONGLANE_H
#define OF_SONGLANE_H

#define SONG_COL 0xF2C14E                 /* the song's own colour: gold, never an instrument's */
enum { SS_TEMPO, SS_FORM, SS_NEW, SS_N };
static int ss_tab;

static float sl_mood(void)
{
  float a = 0.0f; int k = 0;
  for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE) { a += PUB.feel_to[l][F_MOOD]; k++; }
  return k ? a / (float)k : 0.5f;
}

/* the lane itself: small (a row) or picked (two rows) */
static void draw_song_lane(int y, int tall, int step)
{
  char t[48];
  if (tall) { vg_rect(4, y, 342, 58, PANEL2); vg_rect(4, y, 3, 58, SONG_COL); }
  else vg_rect(4, y + 6, 3, 16, (SONG_COL & 0xFEFEFE) >> 1);
  vg_text("GROOVE", 12, y + (tall ? 1 : 3), tall ? (VG_BIG | OF_UP) : VG_BIG, tall ? SONG_COL : (SONG_COL & 0xFEFEFE) >> 1 | 0x404040, VG_LEFT);
  /* the key, the tempo */
  { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) t[n++] = *q; t[n++] = ' ';
    for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) t[n++] = *q; t[n++] = ' '; t[n++] = ' ';
    vg_ftoa(PUB.bpm, 0, t + n); n = (int)strlen(t); for (const char *q = " BPM"; *q; q++) t[n++] = *q; t[n] = 0; }
  if (!tall) { of_text_fit(t, 342, y + 8, VG_BOLD, DIM, VG_RIGHT, 220); return; }
  of_text_fit(t, 342, y + 6, VG_BOLD, FOAM, VG_RIGHT, 190);
  /* the form: a strip of its sections, the one playing lit, with how far it is */
  int x0 = 12, w = 170, sy = y + 38;
  if (PUB.form && S.nsec) {
    int tot = 0; for (int i = 0; i < S.nsec; i++) tot += S.sec_len[i] ? S.sec_len[i] : 1;
    int x = x0;
    for (int i = 0; i < S.nsec; i++) {
      int sw = w * (S.sec_len[i] ? S.sec_len[i] : 1) / (tot ? tot : 1); if (sw < 3) sw = 3;
      int cur = i == S.sec % S.nsec;
      vg_rect(x, sy, sw - 1, 14, cur ? SONG_COL : LINE);
      if (cur && PUB.sec_len) vg_rect(x, sy + 14, (sw - 1) * (PUB.sec_bar + 1) / PUB.sec_len, 2, FOAM);
      x += sw;
    }
    int n = 0; for (const char *q = SECT_NAME[PUB.sec_type % SC_COUNT]; *q; q++) t[n++] = *q; t[n++] = ' ';
    vg_itoa(PUB.sec_bar + 1, t + n); n = (int)strlen(t); t[n++] = '/'; vg_itoa(PUB.sec_len, t + n);
    vg_text(t, x0 + w + 8, sy - 1, VG_SMALL, TEXT2, VG_LEFT);
  } else vg_text("A LOOP: NO FORM", x0, sy, VG_SMALL, DIM, VG_LEFT);
  /* the chord now */
  chord_name(PUB.chord_deg, PUB.seventh, t);
  vg_text(t, 342, y + 30, VG_BIG, FOAM, VG_RIGHT);
  (void)step;
}

/* the main page's knobs with the SONG lane picked */
static const int SL_KNOB[4] = { M_TEMPO, M_SWING, M_BMOOD, M_FORM };
static void draw_song_knobs(void)
{
  static const char *const K[4] = { "TEMPO", "SWING", "MOOD (ALL)", "FORM" };
  char v[4][48]; const char *Vv[4];
  for (int i = 0; i < 4; i++) { menu_value(SL_KNOB[i], v[i]); if (v[i][0] == 'N' && v[i][1] == 'O' && v[i][2] == ' ') { v[i][0] = '-'; v[i][1] = 0; } Vv[i] = v[i]; }   /* (no layers: just a dash) */
  knobs4(K, Vv, 0);
}

/* the SONG lane's own page: TEMPO, FORM and NEW (CHORDS and PATTERNS are their own pages, as tabs) */
static int songset_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_4) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (ss_tab == SS_TEMPO && e->id <= VE_3) menu_change(SL_KNOB[e->id - VE_1], (float)d);
    if (ss_tab == SS_FORM && e->id == VE_1) menu_change(M_FORM, (float)d);
    if (ss_tab == SS_FORM && e->id == VE_2) menu_change(M_KEYCHG, (float)d);
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (ss_tab == SS_FORM && e->id == VB_F1) {
    if (PUB.form) { cmd_send(C_NEXTSEC, 0, 0, 0, 0.0f); toast("ON TO THE NEXT SECTION AT THE 4-BAR LINE"); } else toast("THE FORM IS LOOP: PICK A FORM FIRST");
    return 1;
  }
  if (ss_tab == SS_NEW) {
    static uint64_t armed;
    switch (e->id) {
    case VB_F1: wz_open(); return 1;
    case VB_F2: new_groove(); go_home(); return 1;
    case VB_F3:
      if (armed && vibe_frames() < armed) { armed = 0; empty_groove(); }
      else { armed = vibe_frames() + (uint64_t)(SR * 3.0f); toast("F3 AGAIN: EMPTY (THE GROOVE NOW GOES)"); }
      return 1;
    case VB_F4: go_home(); demo_start(); return 1;
    default: break;
    }
  }
  return 0;
}

static void draw_songset(void)
{
  vg_round(4, 50, 472, 186, 6, PANEL);
  char v[4][48];
  if (ss_tab == SS_TEMPO) {
    menu_value(M_TEMPO, v[0]); menu_value(M_SWING, v[1]); menu_value(M_BMOOD, v[2]);
    { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) v[3][n++] = *q; v[3][n++] = ' '; for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) v[3][n++] = *q; v[3][n] = 0; }
    float m = sl_mood();
    wz_knob(0, "TEMPO", v[0], (PUB.bpm - 40.0f) / 200.0f, 0);
    wz_knob(1, "SWING", v[1], PUB.swing, 0);
    { int n = 0; while (v[2][n] && v[2][n] != ' ') n++; v[2][n] = 0; }   /* (DARK / BETWEEN / BRIGHT) */
    wz_knob(2, "MOOD", v[2], m, 0);
    vg_text("KEY", 420, 82, VG_MED, TEXT2, VG_CENTER);
    of_text_fit(v[3], 420, 140, VG_BIG, FOAM, VG_CENTER, 112);
    vg_text("(NEW SONG SETS IT)", 420, 200, VG_SMALL, FAINT, VG_CENTER);
    const char *K[4] = { "TEMPO", "SWING", "MOOD (ALL)", "" }, *Vv[4] = { v[0], v[1], v[2], "" };
    knobs4(K, Vv, 0);
    static const char *const F[6] = { 0, 0, 0, 0, 0, 0 };
    fkeys(F, 0);
  } else if (ss_tab == SS_FORM) {
    menu_value(M_FORM, v[0]); menu_value(M_KEYCHG, v[1]);
    wz_knob(0, "FORM", v[0], (float)PUB.form / (float)(FORM_CUSTOM - 1), 0);
    wz_knob(1, "KEY CHANGE", SET.keychg ? "ON" : "OFF", SET.keychg ? 1.0f : 0.0f, 0);
    if (PUB.form && S.nsec) {                              /* the sections, the one playing lit */
      int x = 250, y = 90;
      for (int i = 0; i < S.nsec && i < 10; i++) {
        int cur = i == S.sec % S.nsec;
        vg_round(x + (i % 2) * 110, y + (i / 2) * 26, 106, 22, 4, cur ? SONG_COL : PANEL2);
        char b[24]; int n = 0; for (const char *q = SECT_NAME[S.sec_type[i] % SC_COUNT]; *q; q++) b[n++] = *q; b[n++] = ' '; vg_itoa(S.sec_len[i], b + n);
        vg_text(b, x + (i % 2) * 110 + 53, y + (i / 2) * 26 + 3, VG_BOLD, cur ? 0x070D12 : TEXT2, VG_CENTER);
      }
    } else vg_text("A LOOP: TURN KNOB 1 FOR A FORM", 360, 140, VG_BOLD, DIM, VG_CENTER);
    const char *K[4] = { "FORM", "KEY CHANGE", "", "" }, *Vv[4] = { v[0], SET.keychg ? "LAST CHORUS UP" : "OFF", "", "" };
    knobs4(K, Vv, 0);
    static const char *const F[6] = { "NEXT", 0, 0, 0, 0, 0 };   /* F1: on to the next section */
    fkeys(F, 0);
  } else {
    static const char *const NM[4] = { "NEW SONG", "A NEW GROOVE", "START CLEAN", "THE DEMO" };
    static const char *const WH[4] = { "STYLE, TEMPO, FORM, PARTS", "OVERFALL ROLLS A BAND", "AN EMPTY BAND (F3 TWICE)", "FIFTEEN STYLES, A PATTERN EACH" };
    for (int i = 0; i < 4; i++) {
      int y = 58 + i * 44;
      vg_round(12, y, 456, 40, 4, PANEL2);
      char k[4] = { 'F', (char)('1' + i), 0, 0 };
      vg_round(20, y + 8, 34, 24, 4, SONG_COL);
      vg_text(k, 37, y + 12, VG_BOLD, 0x070D12, VG_CENTER);
      vg_text(NM[i], 66, y + 4, VG_BIG, FOAM, VG_LEFT);
      of_text_fit(WH[i], 460, y + 13, VG_SMALL, DIM, VG_RIGHT, 200);
    }
    static const char *const F[6] = { "NEW SONG", "GROOVE", "CLEAN", "DEMO", 0, 0 };
    fkeys(F, 0);
  }
}

#endif
