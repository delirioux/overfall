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

#define SONG_COL 0xFF8F1F                 /* the groove's own colour: orange */
#define SONG_DK  0x4A2A0E                 /* (its dark shade: what is not playing now) */
enum { SS_TEMPO, SS_FORM, SS_NEW, SS_SEGUE, SS_N };
static int sg_from = -1, sg_bars_each = 4;   /* SEGUE: the slot it goes from (to the next), bars each */
static int ss_tab;

static float sl_mood(void)
{
  float a = 0.0f; int k = 0;
  for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE) { a += PUB.feel_to[l][F_MOOD]; k++; }
  return k ? a / (float)k : 0.5f;
}

/* CHORD COLOUR as it shows: "OFF" or the percent */
static const char *hc_text(void)
{
  static char b[8]; int p = hc_pct(PUB.hcolour);
  if (!p) return "OFF";
  vg_itoa(p, b); int n = (int)strlen(b); b[n++] = ' '; b[n++] = '%'; b[n] = 0;
  return b;
}

static void master_db(char *a);   /* (of_ui.h) */
/* the lane itself: small (a row) or picked (two rows) */
static void draw_song_lane(int y, int sel, int step)
{
  char t[48];
  uint32_t fg = sel ? FOAM : DIM;                         /* always two rows, the text always large: dimmed when not picked */
  vg_rect(4, y, 472, 58, sel ? PANEL2 : PANEL); vg_rect(4, y, 4, 58, sel ? SONG_COL : (SONG_COL & 0xFEFEFE) >> 1);
  /* the key, the tempo (no name: it is the groove) */
  { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) t[n++] = *q; t[n++] = ' ';
    for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) t[n++] = *q; t[n++] = ' '; t[n++] = ' ';
    vg_itoa((int)(PUB.bpm + 0.5f), t + n); n = (int)strlen(t); for (const char *q = " BPM"; *q; q++) t[n++] = *q; t[n] = 0; }
  of_text_fit(t, 14, y + 1, VG_BIG, sel ? SONG_COL : (SONG_COL & 0xFEFEFE) >> 1 | 0x404040, VG_LEFT, 370);
  { char mv[16]; master_db(mv);                         /* its knob 1 on HOME: the mix's volume, at the lane's end, as a lane's */
    vg_text(mv, 470, y + 18, VG_BOLD, fg, VG_RIGHT); }
  { int s1 = PUB.style1;                                  /* the style it was made in, small under GROOVE */
    const char *st = s1 == 255 ? "A COMPOSED GROOVE" : s1 == 254 ? "PLAY FREELY" : s1 >= 1 && s1 <= ST_COUNT ? STYLE_NAME[s1 - 1] : 0;
    if (st) of_text_fit(st, 14, y + 26, VG_SMALL, sel ? TEXT2 : FAINT, VG_LEFT, 176); }
  /* where the groove is: the sequence's slots (or the form's sections), each as long as it plays, the one now lit */
  int x0 = 12, w = 220, sy = y + 40;
  int n = 0, cur = -1, lens[64], pass = 0, reps = 1; const char *what = 0; uint8_t typ[64];
  if (PUB.pt_mode == PT_SONG && sg_n()) {
    VIBE_ACQUIRE();
    n = SG.n > 64 ? 64 : SG.n; cur = PUB.sg_slot;
    for (int i = 0; i < n; i++) { const of_pat *p = &PT[SG.s[i].pat % PT_N]; lens[i] = (p->bars ? p->bars : OF_BARS) * (SG.s[i].reps ? SG.s[i].reps : 1); typ[i] = p->sect; }
    if (cur >= 0 && cur < n) { reps = SG.s[cur].reps ? SG.s[cur].reps : 1; pass = PUB.sg_rep; }
  } else if (PUB.form && S.nsec && PUB.pt_mode == PT_FREE) {
    n = S.nsec > 64 ? 64 : S.nsec; cur = S.sec % S.nsec;
    for (int i = 0; i < n; i++) { lens[i] = S.sec_len[i] ? S.sec_len[i] : 1; typ[i] = S.sec_type[i]; }
  }
  if (n) {
    int tot = 0; for (int i = 0; i < n; i++) tot += lens[i];
    int x = x0;
    for (int i = 0; i < n; i++) {
      int sw = w * lens[i] / (tot ? tot : 1); if (sw < 3) sw = 3;
      int on = i == cur, big = typ[i] == SC_CHORUS || typ[i] == SC_DROP;
      int h = big ? 10 : 6, yy = sy + 10 - h;            /* the big sections stand taller */
      vg_rect(x, yy, sw - 1, h, on ? SONG_COL : big ? 0x7A4512 : SONG_DK);
      if (on) {                                          /* how far into it */
        int done = PUB.sec_len ? (sw - 1) * ((pass * (lens[i] / reps)) + PUB.sec_bar + 1) / lens[i] : 0;
        vg_rect(x, sy + 12, done, 2, FOAM);
      }
      x += sw;
    }
    what = PUB.pt_mode == PT_SONG && cur >= 0 && typ[cur] < SC_COUNT ? SECT_NAME[typ[cur]] : PUB.pt_mode == PT_SONG ? "LOOP" : SECT_NAME[PUB.sec_type % SC_COUNT];
  }
  char chd[24]; int chw = 0;                              /* the chord now (drawn last, big): the line before it stops short */
  if (PUB.composer != CM_OFF) { bar_name(PUB.chord_bar, chd); chw = of_text_width(chd, VG_BIG | OF_UP) + 12; }
  {
    int k = 0;
    if (PUB.pt_mode == PT_HOLD && PUB.pt_cur >= 0) {     /* one pattern, looping */
      for (const char *q = "PATTERN "; *q; q++) t[k++] = *q; vg_itoa(PUB.pt_cur + 1, t + k); k = (int)strlen(t);
      for (const char *q = " LOOPS  "; *q; q++) t[k++] = *q;
      vg_itoa(PUB.pt_bar + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(PUB.pt_len, t + k); k = (int)strlen(t);
      t[k] = 0;
      of_text_fit(t, x0, sy - 1, VG_SMALL, SONG_COL, VG_LEFT, 400 - chw - x0);
    } else if (what) {
      for (const char *q = what; *q; q++) t[k++] = *q; t[k++] = ' ';
      vg_itoa(PUB.sec_bar + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(PUB.sec_len, t + k); k = (int)strlen(t);
      if (PUB.sec_loop) { for (const char *q = " LOOP"; *q; q++) t[k++] = *q; }
      if (reps > 1) { t[k++] = ' '; t[k++] = '('; vg_itoa(pass + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(reps, t + k); k = (int)strlen(t); t[k++] = ')'; }
      t[k] = 0;
      of_text_fit(t, x0 + w + 8, sy - 1, VG_SMALL, TEXT2, VG_LEFT, 400 - chw - (x0 + w + 8));
    }                                                    /* (a loop, no form: nothing to say) */
  }
  /* the chord now */
  if (PUB.composer != CM_OFF) vg_text(chd, 400, y + 27, VG_BIG | OF_UP, fg, VG_RIGHT);   /* the chord now, big (the composer off: none) */
  (void)step;
}

/* the GROOVE's TEMPO tab: the knobs */
static const int SL_KNOB[4] = { M_TEMPO, M_SWING, M_TEMPO, M_COMPOSER };   /* (knob 3: METER, its own) */

/* the SONG lane's own page: TEMPO, FORM and NEW (CHORDS and PATTERNS are their own pages, as tabs) */
static int songset_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_4) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (ss_tab == SS_FORM && PUB.composer == CM_OFF) { toast("THE COMPOSER IS OFF: TEMPO PAGE, KNOB 4"); return 1; }   /* (its settings rest, kept) */
    if (ss_tab == SS_TEMPO && e->id == VE_3) {            /* METER: the groove's bar (its parts laid out on it, the composer's written again) */
      int v = PUB.mt + d; if (v < 0) v = 0; if (v >= MT_COUNT) v = MT_COUNT - 1;
      if (v != PUB.mt) { cmd_send(C_METER, 0, (uint8_t)v, 0, 0.0f); PUB.mt = (uint8_t)v; PUB.bl = MT_BL[v]; toast(MT_WHAT[v]); }
    } else if (ss_tab == SS_TEMPO) menu_change(SL_KNOB[e->id - VE_1], (float)d);
    if (ss_tab == SS_FORM && e->id == VE_1) menu_change(M_FORM, (float)d);
    if (ss_tab == SS_FORM && e->id == VE_2) menu_change(M_KEYCHG, (float)d);
    if (ss_tab == SS_FORM && e->id == VE_3) {             /* CHORD COLOUR: 0-100 %, in fives */
      int v = hc_pct(PUB.hcolour) + d * 5; if (v < 0) v = 0; if (v > 100) v = 100;
      cmd_send(C_PROG, 0, PO2_COLOUR, 0, (float)v); PUB.hcolour = hc_set(v);
      toast(v == 0 ? "THE KEY'S OWN CHORDS ONLY" : v < 40 ? "NOW AND THEN A CHORD FROM OUTSIDE THE KEY" : v < 70 ? "MORE CHORDS FROM OUTSIDE, MORE NINTHS" : "RICH: BORROWED CHORDS, NINTHS, ELEVENTHS, THIRTEENTHS"); }
    if (ss_tab == SS_FORM && e->id == VE_4) {
      int v = PUB.seventh + (d > 0 ? 1 : -1); if (v < 0) v = 0; if (v >= CH_LV_N) v = CH_LV_N - 1;
      cmd_send(C_PROG, 0, PO2_SEV, 0, (float)v); PUB.seventh = (uint8_t)v;
    }
    if (ss_tab == SS_SEGUE && e->id == VE_1) { int n = sg_n(); sg_from += d; if (sg_from > n - 2) sg_from = n - 2; if (sg_from < 0) sg_from = 0; }
    if (ss_tab == SS_SEGUE && e->id == VE_2) { sg_bars_each = d > 0 ? (sg_bars_each == 2 ? 4 : 8) : (sg_bars_each == 8 ? 4 : 2); }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (ss_tab == SS_SEGUE && e->id == VB_F1) {
    int n = sg_n();
    if (n < 2 || sg_from < 0 || sg_from + 1 >= n) { toast("SEGUE: A SEQUENCE OF TWO COMPOSITIONS FIRST (PATTERNS)"); return 1; }
    cmd_send(C_PAT, 0, PO_SEGUE, (uint8_t)sg_from, (float)sg_bars_each);
    return 1;
  }
  if (ss_tab == SS_FORM && e->id == VB_F1) {
    if (PUB.composer == CM_OFF) toast("THE COMPOSER IS OFF: NO SECTIONS");
    else if (PUB.form) { cmd_send(C_NEXTSEC, 0, 0, 0, 0.0f); toast("ON TO THE NEXT SECTION AT THE 4-BAR LINE"); } else toast("THE FORM IS LOOP: PICK A FORM FIRST");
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

/* SEGUE: a composition's slot and the next one's, as two cards; between them what the two patterns in between do */
/* a composition in the SEGUE, as a big card filling half the page: where it is, its style, key and tempo, and how it
   goes – OUT: its drums and bass on (the bar), the rest fading (the wedge); IN: the same, the other way */
static void sq_card(int x, int slot, const char *what, int in)
{
  char b[40]; int n = 0;
  uint32_t col = in ? TEAL : SONG_COL;
  vg_round(x, 54, 216, 180, 6, PANEL2);
  vg_text(what, x + 10, 58, VG_SMALL, DIM, VG_LEFT);
  VIBE_ACQUIRE();
  int k = SG.s[slot].pat % PT_N; const of_pat *p = &PT[k];
  for (const char *q = "SLOT "; *q; q++) b[n++] = *q; vg_itoa(slot + 1, b + n); n = (int)strlen(b);
  for (const char *q = "  P"; *q; q++) b[n++] = *q; two(b + n, k + 1); n += 2; b[n] = 0;
  vg_text(b, x + 206, 58, VG_SMALL, DIM, VG_RIGHT);
  int s1 = p->h.style1;
  const char *st = s1 == 255 ? "COMPOSED" : s1 == 254 ? "FREELY" : s1 >= 1 && s1 <= ST_COUNT ? STYLE_NAME[s1 - 1] : "-";
  of_text_fit(st, x + 108, 80, VG_BIG, col, VG_CENTER, 200);
  n = 0; for (const char *q = NOTE_NAME[p->h.root % 12]; *q; q++) b[n++] = *q; b[n++] = ' ';
  for (const char *q = SCALE_NAME[p->h.scale % S_COUNT]; *q; q++) b[n++] = *q; b[n] = 0;
  of_text_fit(b, x + 108, 120, VG_MED, FOAM, VG_CENTER, 200);
  vg_itoa((int)(p->h.bpm + 0.5f), b); n = (int)strlen(b); for (const char *q = " BPM"; *q; q++) b[n++] = *q; b[n] = 0;
  of_text_fit(b, x + 108, 144, VG_MED, FOAM, VG_CENTER, 200);
  n = 0; for (const char *q = in ? "IN  " : "OUT  "; *q; q++) b[n++] = *q; vg_itoa(sg_bars_each, b + n); n = (int)strlen(b);
  for (const char *q = " BARS"; *q; q++) b[n++] = *q; b[n] = 0;
  vg_text(b, x + 108, 172, VG_BOLD, col, VG_CENTER);
  vg_round(x + 12, 196, 192, 12, 3, col);                              /* drums and bass: on */
  if (in) vg_tri((float)(x + 12), 228.0f, (float)(x + 204), 212.0f, (float)(x + 204), 228.0f, col);   /* the rest: in */
  else vg_tri((float)(x + 12), 212.0f, (float)(x + 12), 228.0f, (float)(x + 204), 228.0f, col);       /* the rest: out */
}
static void sq_draw(void)
{
  int n = sg_n();
  if (PUB.segue_ok) {
    toast(PUB.segue_ok == 1 ? "SEGUE MADE: TWO PATTERNS IN BETWEEN (PATTERNS, TIMELINE)" : "NO ROOM: A SEGUE NEEDS TWO FREE PATTERNS AND SLOTS");
    if (PUB.segue_ok == 1) sg_from = -1;
    PUB.segue_ok = 0;
  }
  if (n < 2) { vg_text("A SEQUENCE OF TWO COMPOSITIONS FIRST:", 240, 100, VG_BOLD, TEXT2, VG_CENTER);
               vg_text("PATTERNS: KEEP ONE, NEW SONG, KEEP THE NEXT", 240, 128, VG_SMALL, DIM, VG_CENTER); }
  else {
    if (sg_from < 0 || sg_from > n - 2) {                /* the first place two compositions meet */
      VIBE_ACQUIRE(); sg_from = 0;
      for (int s = 0; s + 1 < n; s++) { const of_pat *a = &PT[SG.s[s].pat % PT_N], *c = &PT[SG.s[s + 1].pat % PT_N];
        if ((a->_r | c->_r) & PT_GLIDE) continue;   /* (a SEGUE is there already) */
        if (a->h.comp != c->h.comp || a->h.style1 != c->h.style1 || vd_absf(a->h.bpm - c->h.bpm) > 0.05f) { sg_from = s; break; } }
    }
    sq_card(8, sg_from, "FROM", 0);
    sq_card(256, sg_from + 1, "TO", 1);
    vg_text(">", 240, 128, VG_BIG, SONG_COL, VG_CENTER);
    { float b0, b1; VIBE_ACQUIRE(); b0 = PT[SG.s[sg_from].pat % PT_N].h.bpm; b1 = PT[SG.s[sg_from + 1].pat % PT_N].h.bpm;
      if (vd_absf(b0 - b1) > 0.05f) vg_text("~", 240, 152, VG_BOLD, DIM, VG_CENTER); }   /* (the tempo glides) */
  }
  char v1[12], v2[12]; if (n >= 2) vg_itoa(sg_from + 1, v1); else { v1[0] = '-'; v1[1] = 0; }
  vg_itoa(sg_bars_each, v2); { int k = (int)strlen(v2); const char *q = " BARS"; while (*q) v2[k++] = *q++; v2[k] = 0; }
  const char *K[4] = { "FROM SLOT", "LENGTH", 0, 0 }, *Vv[4] = { v1, v2, 0, 0 };
  knobs4(K, Vv, 0);
  static const char *const F[6] = { "MAKE", 0, 0, 0, 0, 0 };
  fkeys(F, 0);
}

static void draw_meters_at(int x0, int y0);   /* (of_ui.h) */
static void draw_songset(void)
{
  vg_round(4, 50, ss_tab == SS_TEMPO ? 346 : 472, 186, 6, PANEL);
  char v[4][48];
  if (ss_tab == SS_TEMPO) {
    wz_kw = 88; draw_meters_at(354, 50);                /* the band as it sounds: the stereo picture and the meters */
    menu_value(M_TEMPO, v[0]); menu_value(M_SWING, v[1]);
    { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) v[3][n++] = *q; v[3][n++] = ' '; for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) v[3][n++] = *q; v[3][n] = 0; }
    float m = sl_mood();
    wz_knob(0, "TEMPO", v[0], (PUB.bpm - 40.0f) / 200.0f, 0);
    wz_knob(1, "SWING", v[1], PUB.swing, 0);
    (void)m;
    wz_knob(2, "METER", MT_NAME[PUB.mt % MT_COUNT], (float)(PUB.mt % MT_COUNT) / (MT_COUNT - 1), 0);   /* (MOOD: on HOME's GROOVE lane) */
    char cm[24]; menu_value(M_COMPOSER, cm);
    wz_knob(3, "COMPOSER", cm, (float)PUB.composer / (CM_COUNT - 1), PUB.composer >= CM_HOLDS);
    const char *K[4] = { "TEMPO", "SWING", "METER", "COMPOSER" }, *Vv[4] = { v[0], v[1], MT_NAME[PUB.mt % MT_COUNT], cm };
    (void)K; (void)Vv;                                  /* (the big knobs say it: no strip under them) */
    wz_kw = 120;
    static const char *const F[6] = { 0, 0, 0, 0, 0, 0 };
    fkeys(F, 0);
  } else if (ss_tab == SS_FORM) {
    menu_value(M_FORM, v[0]); menu_value(M_KEYCHG, v[1]);
    if (PUB.composer == CM_OFF) {                         /* the composer OFF (PLAY FREELY): its settings rest, dimmed */
      static const char *const KN[4] = { "FORM", "KEY CHANGE", "CHORD COLOUR", "CHORDS" };
      for (int k = 0; k < 4; k++) { int cx = k * 120 + 60; if (k) vg_rect(k * 120, 84, 1, 186, LINE);
        vg_text(KN[k], cx, 82, VG_MED, FAINT, VG_CENTER); big_knob(cx, 150, 36, 0.0f, LINE); vg_text("OFF", cx, 200, VG_BIG, FAINT, VG_CENTER); }
      vg_text("THE COMPOSER IS OFF", 240, 56, VG_BOLD, DIM, VG_CENTER);
      static const char *const F0[6] = { "", "", "", "", "", "" };
      fkeys(F0, 0);
      return;
    }
    wz_knob(0, "FORM", v[0], (float)PUB.form / (float)(PUB.own_n ? FORM_CUSTOM : FORM_CUSTOM - 1), 0);
    wz_knob(1, "KEY CHANGE", SET.keychg ? "ON" : "OFF", SET.keychg ? 1.0f : 0.0f, 0);
    wz_knob(2, "CHORD COLOUR", hc_text(), hc_pct(PUB.hcolour) / 100.0f, 0);
    wz_knob(3, "CHORDS", CH_LV_NAME[PUB.seventh % CH_LV_N], PUB.seventh / (float)(CH_LV_N - 1), 0);
    if (PUB.pt_mode == PT_SONG && sg_n()) {                /* the groove's sequence: its patterns, the one playing lit */
      VIBE_ACQUIRE();
      int n = SG.n < 16 ? SG.n : 16, w = 464 / n; if (w > 92) w = 92;
      int x0 = 240 - n * w / 2;
      for (int i = 0; i < n; i++) {
        int cur = i == PUB.sg_slot, k = SG.s[i].pat % PT_N;
        const of_pat *p = &PT[k];
        vg_round(x0 + i * w + 1, 54, w - 2, 20, 4, cur ? SONG_COL : (p->_r & 0x80) ? PANEL2 : 0x3A2F5A);   /* (yours: violet) */
        char b[24]; int m = 0;
        for (const char *q = p->sect < SC_COUNT ? SECT_NAME[p->sect] : "LOOP"; *q; q++) b[m++] = *q;
        if (w >= 70) { b[m++] = ' '; vg_itoa(pt_bars_of(k) * (SG.s[i].reps ? SG.s[i].reps : 1), b + m); } else b[m] = 0;
        if (of_text_width(b, VG_SMALL) > w - 4) { b[0] = 'P'; b[1] = (char)('0' + (k + 1) / 10); b[2] = (char)('0' + (k + 1) % 10); b[3] = 0; }   /* (no room for the name: the pattern's number, as the top bar has it) */
        of_text_fit(b, x0 + i * w + w / 2, 56, VG_SMALL, cur ? 0x070D12 : TEXT2, VG_CENTER, w - 4);
      }
    } else if (PUB.form && S.nsec) {                       /* the sections, the one playing lit */
      int n = S.nsec < 16 ? S.nsec : 16, w = 464 / n; if (w > 92) w = 92;   /* a strip across the top: the one playing lit */
      int x0 = 240 - n * w / 2;
      for (int i = 0; i < n; i++) {
        int cur = i == S.sec % S.nsec;
        vg_round(x0 + i * w + 1, 54, w - 2, 20, 4, cur ? SONG_COL : PANEL2);
        char b[24]; int k = 0; for (const char *q = SECT_NAME[S.sec_type[i] % SC_COUNT]; *q; q++) b[k++] = *q;
        if (w >= 70) { b[k++] = ' '; vg_itoa(S.sec_len[i], b + k); } else b[k] = 0;
        if (of_text_width(b, VG_SMALL) > w - 4) b[w >= 34 ? 3 : 2] = 0;   /* (no room: the name's first letters, VER, CHO, BRI) */
        of_text_fit(b, x0 + i * w + w / 2, 56, VG_SMALL, cur ? 0x070D12 : TEXT2, VG_CENTER, w - 4);
      }
    }                                                    /* (a loop: nothing to say) */
    const char *K[4] = { "FORM", "KEY CHANGE", "CHORD COLOUR", "CHORDS" }, *Vv[4] = { v[0], SET.keychg ? "LAST CHORUS UP" : "OFF", hc_text(), CH_LV_NAME[PUB.seventh % CH_LV_N] };
    if (PUB.form) {                                       /* the section now: what it is for, who plays in it */
      vg_rect(4, 238, 472, 44, PANEL);
      char b[96]; int n = 0;
      for (const char *q = SECT_NAME[PUB.sec_type % SC_COUNT]; *q; q++) b[n++] = *q;
      b[n++] = ':'; b[n++] = ' ';
      for (const char *q = SECT_DESC[PUB.sec_type % SC_COUNT]; *q && n < 90; q++) b[n++] = *q;
      b[n] = 0;
      of_text_fit(b, 240, 240, VG_BOLD, SONG_COL, VG_CENTER, 464);
      char p[120]; int k = 0, any = 0;
      for (const char *q = "PLAYS: "; *q; q++) p[k++] = *q;
      for (int i = 0; i < OF_LAYERS && k < 100; i++) {
        int r = PUB.role[i]; if (!r || r >= R_TAKE) continue;
        if (!(PUB.arr & (1u << r)) && !PUB.once[i]) continue;
        int dup = 0; for (int j = 0; j < i; j++) if (PUB.role[j] == r && ((PUB.arr & (1u << r)) || PUB.once[j])) dup = 1;
        if (dup) continue;
        if (any) p[k++] = ' ';
        for (const char *q = ROLE_NAME[r]; *q; q++) p[k++] = *q;
        any = 1;
      }
      if (!any) { const char *q = "NOTHING OF THIS BAND"; while (*q) p[k++] = *q++; }
      p[k] = 0;
      of_text_fit(p, 240, 261, VG_SMALL, TEXT2, VG_CENTER, 464);
    }
    (void)K; (void)Vv;                                  /* (the big knobs say it: no strip under them) */
    static const char *const F[6] = { "NEXT", 0, 0, 0, 0, 0 };   /* F1: on to the next section */
    fkeys(F, 0);
  } else if (ss_tab == SS_SEGUE) {
    sq_draw();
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
