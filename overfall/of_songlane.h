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
enum { SS_TEMPO, SS_FORM, SS_NEW, SS_SEGUE, SS_ARC, SS_TAP, SS_N };   /* (ARC: a song COMPOSE A SONG made; TAP: 24 Nov) */
/* TAP: the tempo tapped – F1 or a DATA push; from the second tap the average of the last eight; two seconds still: anew */
static uint64_t tp_t[8];
static int tp_n;
static void tap_now(void)
{
  uint64_t now = vibe_frames();
  if (tp_n && now - tp_t[(tp_n - 1) % 8] > (uint64_t)(SR * 2.0f)) tp_n = 0;
  tp_t[tp_n % 8] = now; tp_n++;
  if (tp_n < 2) return;
  int k = tp_n < 8 ? tp_n : 8;
  double span = (double)(tp_t[(tp_n - 1) % 8] - tp_t[(tp_n - k) % 8]) / (k - 1);
  if (span <= 0.0) return;
  float bpm = (float)(60.0 * SR / span);
  while (bpm > 240.0f) bpm *= 0.5f; while (bpm < 40.0f) bpm *= 2.0f;
  bpm = (float)(int)(bpm + 0.5f);
  cmd_send(C_TEMPO, 0, 0, 0, bpm); PUB.bpm = bpm;
}
static int gx_pick = -1;                /* XFADE: the groove picked (its place) */
static int gx_list(int *o);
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
  /* its name big (none: the style it was made in); under it, small: the key, the chord now, the tempo */
  { char nm[16]; of_text_fit(gname_or_style(nm), 14, y + 1, VG_BIG, sel ? SONG_COL : (SONG_COL & 0xFEFEFE) >> 1 | 0x404040, VG_LEFT, 380); }
  { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) t[n++] = *q; t[n++] = ' ';
    for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) t[n++] = *q;
    if (PUB.composer != CM_OFF) { char c[16]; bar_name(PUB.chord_bar, c); for (const char *q = "   "; *q; q++) t[n++] = *q; for (const char *q = c; *q; q++) t[n++] = *q; }   /* (the composer off: no chord) */
    for (const char *q = "   "; *q; q++) t[n++] = *q;
    vg_itoa((int)(PUB.bpm + 0.5f), t + n); n = (int)strlen(t); for (const char *q = " BPM"; *q; q++) t[n++] = *q; t[n] = 0;
    of_text_fit(t, 14, y + 26, VG_SMALL, sel ? TEXT2 : FAINT, VG_LEFT, 380); }
  { char mv[16]; master_db(mv);                         /* its knob 1 on HOME: the mix's volume, at the lane's end, as a lane's */
    vg_text(mv, 470, y + 18, VG_BOLD, fg, VG_RIGHT); }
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
        int sb = PUB.pt_mode == PT_SONG ? PUB.pt_bar : PUB.sec_bar;   /* (a chain: the pattern's bar) */
        int done = lens[i] ? (sw - 1) * ((pass * (lens[i] / reps)) + sb + 1) / lens[i] : 0;
        vg_rect(x, sy + 12, done, 2, FOAM);
      }
      x += sw;
    }
    what = PUB.pt_mode == PT_SONG && cur >= 0 && typ[cur] < SC_COUNT ? SECT_NAME[typ[cur]] : PUB.pt_mode == PT_SONG ? "LOOP" : SECT_NAME[PUB.sec_type % SC_COUNT];
  }
  int chw = 0;                                           /* (the chord is small, in the line under the name) */
  {
    int k = 0;
    if (PUB.pt_mode == PT_HOLD && PUB.pt_cur >= 0) {     /* one pattern, looping */
      for (const char *q = "PATTERN "; *q; q++) t[k++] = *q; vg_itoa(PUB.pt_cur + 1, t + k); k = (int)strlen(t);
      for (const char *q = " LOOPS  "; *q; q++) t[k++] = *q;
      vg_itoa(PUB.pt_bar + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(PUB.pt_len, t + k); k = (int)strlen(t);
      if (PUB.pt_dirty) for (const char *q = "  NOT SAVED"; *q && k < 46; q++) t[k++] = *q;   /* (3 Dec: changed – F2 SAVE keeps it) */
      t[k] = 0;
      of_text_fit(t, x0, sy - 1, VG_SMALL, SONG_COL, VG_LEFT, 400 - chw - x0);
    } else if (what) {
      if (PUB.pt_mode == PT_SONG) {                      /* (3 Dec) a chain says so: CHAIN, its section if it has one, the pattern */
        for (const char *q = "CHAIN "; *q; q++) t[k++] = *q;
        if (cur >= 0 && typ[cur] < SC_COUNT) { for (const char *q = what; *q; q++) t[k++] = *q; t[k++] = ' '; }
        t[k++] = 'P'; t[k++] = (char)('0' + (PUB.pt_cur + 1) / 10 % 10); t[k++] = (char)('0' + (PUB.pt_cur + 1) % 10); t[k++] = ' ';
      } else { for (const char *q = what; *q; q++) t[k++] = *q; t[k++] = ' '; }
      { int sg = PUB.pt_mode == PT_SONG;                  /* (a chain: the pattern's bar – the form's section is not playing; 25 Nov: LOOP 1/0) */
        vg_itoa((sg ? PUB.pt_bar : PUB.sec_bar) + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(sg ? PUB.pt_len : PUB.sec_len, t + k); k = (int)strlen(t); }
      if (PUB.sec_loop && PUB.pt_mode != PT_SONG) { for (const char *q = " LOOP"; *q; q++) t[k++] = *q; }
      if (reps > 1) { t[k++] = ' '; t[k++] = '('; vg_itoa(pass + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(reps, t + k); k = (int)strlen(t); t[k++] = ')'; }
      t[k] = 0;
      of_text_fit(t, x0 + w + 8, sy - 1, VG_SMALL, TEXT2, VG_LEFT, 400 - chw - (x0 + w + 8));
    }                                                    /* (a loop, no form: nothing to say) */
  }
  /* the chord now */
  (void)step;
}

/* the GROOVE's TEMPO tab: the knobs */
static const int SL_KNOB[4] = { M_TEMPO, M_SWING, M_TEMPO, M_COMPOSER };   /* (knob 3: METER, its own) */

/* the SONG lane's own page: TEMPO, FORM and NEW (CHORDS and PATTERNS are their own pages, as tabs) */
/* STYLE (2 Dec: F6 on the first page): the style GENERATE follows, from a list – DATA or knob 1 through it, ENTER (or F6,
   or a tap on the picked row) takes it, RETURN not. Nothing written changes. */
static int sty_open, sty_sel;
static void sty_take(int s)
{
  cmd_send(C_STYLE, 0, (uint8_t)s, 0, 0.0f); PUB.style = (uint8_t)s;
  static char t[64] = "STYLE: "; int k = 7; const char *q = STYLE_NAME[s]; while (*q && k < 40) t[k++] = *q++;
  q = ": GENERATE FOLLOWS IT"; while (*q && k < 63) t[k++] = *q++; t[k] = 0; toast(t);
}
static int sty_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1 || e->id == VE_4)) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0, s = sty_sel;
    if (d) { do { s += d; } while (s >= 0 && s < ST_COUNT && !st_real(s)); if (s >= 0 && s < ST_COUNT) sty_sel = s; }
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) return 1;
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (e->id == VB_ENTER || e->id == VB_DATA_PUSH || e->id == VB_F6) { sty_open = 0; sty_take(sty_sel); return 1; }
  if (e->id == VB_RETURN || e->id == VB_HOME) { sty_open = 0; return 1; }
  return 1;
}
static void draw_sty(void)
{
  int x = 90, y = 50, w = 300, rh = 26, vis = 7, h = 34 + vis * rh + 6;
  int n = 0, at = 0, L[ST_COUNT]; for (int s = 0; s < ST_COUNT; s++) if (st_real(s)) { if (s == sty_sel) at = n; L[n++] = s; }
  int top = at - vis / 2; if (top > n - vis) top = n - vis; if (top < 0) top = 0;
  vg_round(x, y, w, h, 8, PANEL); vg_round(x, y, w, 4, 2, TEAL);
  vg_text("STYLE", x + 14, y + 10, VG_BOLD, FOAM, VG_LEFT);
  vg_text("ENTER: TAKE  RETURN: BACK", x + w - 12, y + 12, VG_SMALL, FAINT, VG_RIGHT);
  for (int i = 0; i < vis && top + i < n; i++) {
    int s = L[top + i], yy = y + 32 + i * rh, sel = s == sty_sel, cur = s == PUB.style;
    if (sel) { vg_rect(x + 8, yy, w - 16, rh - 2, PANEL2); vg_rect(x + 8, yy, 3, rh - 2, TEAL); }
    vg_text(STYLE_NAME[s], x + 20, yy + 4, VG_BOLD, sel ? FOAM : TEXT2, VG_LEFT);
    if (cur) vg_text("NOW", x + w - 18, yy + 6, VG_SMALL, TEAL, VG_RIGHT);
    tz_add(x + 8, yy, w - 16, rh - 2, TZ_STYLE, s);
  }
}

static int songset_event(const vibe_event *e)
{
  if (sty_open) { if (ss_tab != SS_TEMPO) sty_open = 0; else return sty_event(e); }
  if (e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_4) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (ss_tab == SS_TEMPO && e->id == VE_3) {            /* METER: the groove's bar (its parts laid out on it, the composer's written again) */
      int v = PUB.mt + d; if (v < 0) v = 0; if (v >= MT_COUNT) v = MT_COUNT - 1;
      if (v != PUB.mt) { cmd_send(C_METER, 0, (uint8_t)v, 0, 0.0f); PUB.mt = (uint8_t)v; PUB.bl = MT_BL[v]; toast(MT_WHAT[v]); }
    } else if (ss_tab == SS_TEMPO && e->id == VE_4) {     /* STYLE: the list opens, and goes on (KEY: on the KEY page, 2 Dec) */
      sty_open = 1; sty_sel = st_real(PUB.style) ? PUB.style : 0; while (!st_real(sty_sel)) sty_sel++;
      return sty_event(e);
    } else if (ss_tab == SS_TEMPO) menu_change(SL_KNOB[e->id - VE_1], (float)d);
    if (ss_tab == SS_TAP && e->id == VE_1) { menu_change(M_TEMPO, (float)d); tp_n = 0; return 1; }   /* (TEMPO: by hand after the taps) */
    if (ss_tab == SS_FORM && e->id == VE_1) {             /* KEY: the band a semitone up / down, every note with it (as TEMPO's) */
      cmd_send(C_KEY, 0, (uint8_t)(d > 0), 0, 0.0f); PUB.root = (uint8_t)((PUB.root + 12 + d) % 12); return 1; }
    if (ss_tab == SS_FORM && e->id == VE_2) {             /* SCALE: every note to the new scale's same step */
      int p = scale_pos(PUB.scale) + d; if (p < 0) p = 0; if (p >= S_COUNT) p = S_COUNT - 1;
      int s = SCALE_ORDER[p]; if (s != PUB.scale) { cmd_send(C_SCALE, 0, (uint8_t)s, 0, 0.0f); PUB.scale = (uint8_t)s; } return 1; }
    if (ss_tab == SS_FORM && (e->id == VE_3 || e->id == VE_4) && PUB.free) { toast("FREE: NO CHORDS – F1 TURNS FREE OFF"); return 1; }
    if (ss_tab == SS_FORM && e->id == VE_3) {             /* CHORD COLOUR: 0-100 %, in fives */
      int v = hc_pct(PUB.hcolour) + d * 5; if (v < 0) v = 0; if (v > 100) v = 100;
      cmd_send(C_PROG, 0, PO2_COLOUR, 0, (float)v); PUB.hcolour = hc_set(v);
      toast(v == 0 ? "THE KEY'S OWN CHORDS ONLY" : v < 40 ? "NOW AND THEN A CHORD FROM OUTSIDE THE KEY" : v < 70 ? "MORE CHORDS FROM OUTSIDE, MORE NINTHS" : "RICH: BORROWED CHORDS, NINTHS, ELEVENTHS, THIRTEENTHS"); }
    if (ss_tab == SS_FORM && e->id == VE_4) {
      int v = PUB.seventh + (d > 0 ? 1 : -1); if (v < 0) v = 0; if (v >= CH_LV_N) v = CH_LV_N - 1;
      cmd_send(C_PROG, 0, PO2_SEV, 0, (float)v); PUB.seventh = (uint8_t)v;
    }
    if (ss_tab == SS_ARC) {                              /* ARC: SHAPE, LENGTH, PEAK, KEY CHANGE */
      static const uint8_t SH[5] = { FORM_POP, FORM_CLUB, FORM_HIPHOP, FORM_AMBIENT, FORM_JAM };
      if (e->id == VE_1) { int k = 0; for (int i = 0; i < 5; i++) if (SH[i] == PUB.form) k = i; k += d; if (k < 0) k = 0; if (k > 4) k = 4;
        if (SH[k] != PUB.form) { cmd_send(C_ARC, 0, 1, 0, (float)SH[k]); toast(FORM_NAME[SH[k]]); } }
      else if (e->id == VE_2) { int v = PUB.arc_len + d; if (v >= 0 && v <= 2) cmd_send(C_ARC, 0, 2, 0, (float)v); }
      else if (e->id == VE_3) { int v = PUB.arc_peak + 5 * d; if (v < 5) v = 5; if (v > 100) v = 100; cmd_send(C_ARC, 0, 3, 0, (float)v); }
      else if (e->id == VE_4) cmd_send(C_ARC, 0, 4, 0, d > 0 ? 1.0f : 0.0f);
      return 1;
    }
    if (ss_tab == SS_SEGUE && e->id == VE_1) { int L[GS_MAX + 2], n = gx_list(L), k = 0; for (int i = 0; i < n; i++) if (L[i] == gx_pick) k = i; k += d; if (k < 0) k = 0; if (k >= n) k = n - 1; gx_pick = n ? L[k] : -1; }
    if (ss_tab == SS_SEGUE && e->id == VE_2) { gx_bars = d > 0 ? (gx_bars == 2 ? 4 : 8) : (gx_bars == 8 ? 4 : 2); }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (ss_tab == SS_TEMPO && e->id == VB_F6) { sty_open = 1; sty_sel = st_real(PUB.style) ? PUB.style : 0; while (!st_real(sty_sel)) sty_sel++; return 1; }   /* STYLE: the list */
  if (ss_tab == SS_FORM && e->id == VB_F1) {              /* FREE (28 Nov): no chord progression, the pads in all twelve notes */
    int on = !PUB.free; cmd_send(C_FREE, 0, (uint8_t)on, 0, 0.0f); PUB.free = (uint8_t)on;
    toast(on ? "FREE: ONE CHORD, ALL TWELVE NOTES ON THE PADS" : "CHORDS AGAIN: GENERATE ON GROOVE WRITES NEW ONES");
    return 1;
  }
  if (ss_tab == SS_SEGUE && e->id == VB_F1) {             /* XFADE into the groove picked (27 Nov) */
    if (ss_state == SS_GX) { toast("AN XFADE IS RUNNING"); return 1; }
    int L[GS_MAX + 2], n = gx_list(L), ok = 0; for (int i = 0; i < n; i++) if (L[i] == gx_pick) ok = 1;
    if (!ok) { toast("NO OTHER GROOVE SAVED YET"); return 1; }
    gx_begin(gx_pick);
    return 1;
  }
  if (ss_tab == SS_TEMPO && e->id == VB_F1) { nm_open(-1); return 1; }   /* NAME: the groove's */
  if (ss_tab == SS_TEMPO && e->id == VB_F2) { u_page = PG_HAND; return 1; }   /* HAND PLAY (25 Nov, from MENU > NOW PLAYING) */
  if (ss_tab == SS_TAP) {
    if (e->id == VB_F1 || e->id == VB_DATA_PUSH || e->id == VB_ENTER) { tap_now(); return 1; }
    if (e->id == VB_F2 || e->id == VB_F3) {             /* /2, x2: tapped the half or the double (F2, F3 – 25 Nov) */
      float b = e->id == VB_F2 ? PUB.bpm * 0.5f : PUB.bpm * 2.0f;
      if (b < 40.0f || b > 240.0f) { toast("OUT OF RANGE: 40 - 240 BPM"); return 1; }
      b = (float)(int)(b + 0.5f); cmd_send(C_TEMPO, 0, 0, 0, b); PUB.bpm = b; tp_n = 0; return 1;
    }
  }
  if (ss_tab == SS_NEW) {
    switch (e->id) {
    case VB_F1: wz_open(); return 1;
    case VB_F2: new_groove(); go_home(); return 1;
    case VB_F3: if (!gs_hold(empty_go, 0)) empty_go(0); return 1;   /* (this groove is kept: no F3 AGAIN) */
    case VB_F4: go_home(); demo_start(); return 1;
    default: break;
    }
  }
  return 0;
}

/* SEGUE: a composition's slot and the next one's, as two cards; between them what the two patterns in between do */
/* a composition in the SEGUE, as a big card filling half the page: where it is, its style, key and tempo, and how it
   goes – OUT: its drums and bass on (the bar), the rest fading (the wedge); IN: the same, the other way */
/* XFADE (27 Nov): the saved grooves, the last used first (not this one) */
static int gx_list(int *o)
{
  if (!ss_info_ok) ss_info_load();
  int n = 0;
  for (int s = 1; s < SS_SLOTS; s++) if (gs_ok(s) && s != ss_cur && ss_info[s].ok == 1) o[n++] = s;
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && gs_age(o[j]) > gs_age(o[j - 1]); j--) { int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
  return n;
}
static void sq_draw(void)
{
  int L[GS_MAX + 2], n = gx_list(L), ok = 0;
  for (int i = 0; i < n; i++) if (L[i] == gx_pick) ok = 1;
  if (!ok) gx_pick = n ? L[0] : -1;
  char t[40];
  if (gx_pick < 0) {
    vg_text("NO OTHER GROOVE SAVED YET", 240, 100, VG_BOLD, TEXT2, VG_CENTER);
    vg_text("SAVE ANOTHER GROOVE FIRST: THEN XFADE INTO IT", 240, 128, VG_SMALL, DIM, VG_CENTER);
  } else {
    const of_ssinfo *in = &ss_info[gx_pick];
    int k = 0; for (int i = 0; i < 13 && in->name[i]; i++) t[k++] = in->name[i]; t[k] = 0;
    if (!k) { t[0] = '-'; t[1] = 0; }
    vg_text("INTO", 240, 62, VG_SMALL, DIM, VG_CENTER);
    vg_text(t, 240, 80, VG_BIG, SONG_COL, VG_CENTER);
    k = 0; { char b[8]; vg_itoa((int)(in->bpm + 0.5f), b); for (char *q = b; *q; q++) t[k++] = *q; } t[k++] = ' '; t[k++] = 'B'; t[k++] = 'P'; t[k++] = 'M'; t[k] = 0;
    vg_text(t, 240, 116, VG_BOLD, TEXT2, VG_CENTER);
    int st = PUB.gx_state;
    vg_text(st == 1 ? "FADING OUT: DRUMS AND BASS STAY, THE TEMPO GLIDES" : st == 2 ? "IN: THE REST FADES IN" :
            "OUT, THEN THE NEXT GROOVE ON THE BAR: IT LOADS, THIS ONE GOES", 240, 150, VG_SMALL, st ? WARN : DIM, VG_CENTER);
  }
  char v2[12]; vg_itoa(gx_bars, v2); { int k = (int)strlen(v2); const char *q = " BARS"; while (*q) v2[k++] = *q++; v2[k] = 0; }
  const char *K[4] = { "GROOVE", "LENGTH", 0, 0 }, *Vv[4] = { gx_pick < 0 ? "-" : t, v2, 0, 0 };
  { static char g[16]; if (gx_pick >= 0) { int k = 0; for (int i = 0; i < 13 && ss_info[gx_pick].name[i]; i++) g[k++] = ss_info[gx_pick].name[i]; g[k] = 0; Vv[0] = g; } }
  knobs4(K, Vv, 0x3);
  static const char *const F[6] = { "XFADE", 0, 0, 0, 0, 0 };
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
    wz_knob(2, "TIME SIG", MT_NAME[PUB.mt % MT_COUNT], (float)(PUB.mt % MT_COUNT) / (MT_COUNT - 1), 0);   /* (MOOD: on HOME's GROOVE lane) */
    wz_knob(3, "STYLE", "", (float)(st_real(PUB.style) ? PUB.style : 0) / (ST_COUNT - 1), 0);
    { const char *nm = st_real(PUB.style) ? STYLE_NAME[PUB.style] : "ROLLED";   /* knob 4: STYLE (turn it, or F6: the list) – KEY went to the KEY page, 2 Dec */
      int cx = 3 * wz_kw + wz_kw / 2, n = 0, sp = -1; for (; nm[n]; n++) if (nm[n] == ' ') sp = n;
      if (n > 8 && sp > 0 && sp < 40) {                    /* (a long name: on two lines) */
        char a[40]; for (int i = 0; i < sp; i++) a[i] = nm[i]; a[sp] = 0;
        of_text_fit(a, cx, 194, VG_BOLD, FOAM, VG_CENTER, wz_kw - 4); of_text_fit(nm + sp + 1, cx, 212, VG_BOLD, FOAM, VG_CENTER, wz_kw - 4);
      } else of_text_fit(nm, cx, 202, VG_BIG, FOAM, VG_CENTER, wz_kw - 6); }
    wz_kw = 120;
    const char *F[6] = { "NAME", "HAND PLAY", 0, 0, 0, "STYLE" };
    fkeys(F, 0);
    if (sty_open) draw_sty();
  } else if (ss_tab == SS_TAP) {                        /* TAP: the tempo big, the taps as dots, what to press */
    char b[8]; vg_itoa((int)(PUB.bpm + 0.5f), b);
    vg_text(b, 240, 70, VG_BIG | VG_X2, FOAM, VG_CENTER);
    vg_text("BPM", 240, 128, VG_BOLD, DIM, VG_CENTER);
    int fresh = tp_n && vibe_frames() - tp_t[(tp_n - 1) % 8] < (uint64_t)(SR * 2.0f), shown = fresh ? (tp_n < 8 ? tp_n : 8) : 0;
    int flash = fresh && vibe_frames() - tp_t[(tp_n - 1) % 8] < (uint64_t)(SR * 0.12f);
    for (int i = 0; i < 8; i++) vg_round(240 - 4 * 22 + i * 22 + 4, 160, 14, 14, 7, i < shown ? (flash && i == shown - 1 ? FOAM : SONG_COL) : LINE);
    vg_text(fresh ? (tp_n < 4 ? "KEEP TAPPING" : "TAPPED") : "TAP F1 OR PUSH DATA, ON THE BEAT", 240, 190, VG_SMALL, fresh ? TEXT2 : DIM, VG_CENTER);
    menu_value(M_TEMPO, v[0]);
    const char *K[4] = { "TEMPO", 0, 0, 0 }, *Vv[4] = { v[0], 0, 0, 0 };
    knobs4(K, Vv, 0);
    static const char *const F[6] = { "TAP", "/2", "x2", 0, 0, 0 };
    fkeys(F, 0);
  } else if (ss_tab == SS_ARC) {                        /* ARC: the song drawn – its sections as blocks, as high as they go, the curve over them */
    static const float EN[SC_COUNT] = { 0.25f, 0.50f, 0.65f, 0.90f, 0.30f, 0.60f, 1.00f, 0.55f, 0.25f };
    static const char *const AB[SC_COUNT] = { "INTRO", "VERSE", "PRE", "CHORUS", "BREAK", "BUILD", "DROP", "BRIDGE", "OUTRO" };
    float pk = PUB.arc_peak / 100.0f, kk = 0.4f + 1.2f * pk;
    int n = 0, len[16], typ[16], tot = 0, cur = 0, cbar = PUB.sec_bar;
    VIBE_ACQUIRE();
    if (PUB.pt_mode == PT_SONG && sg_n()) {               /* (playing: the sequence of the song's patterns, a section each) */
      n = SG.n > 16 ? 16 : SG.n; cur = PUB.sg_slot;
      for (int i = 0; i < n; i++) { const of_pat *p = &PT[SG.s[i].pat % PT_N]; int rp = SG.s[i].reps ? SG.s[i].reps : 1;
        len[i] = (p->bars ? p->bars : OF_BARS) * rp; typ[i] = p->sect % SC_COUNT; tot += len[i];
        if (i == cur) cbar = PUB.sg_rep * (p->bars ? p->bars : OF_BARS) + PUB.pt_bar; }
    } else { n = S.nsec > 16 ? 16 : S.nsec; cur = n ? S.sec % n : 0;
      for (int i = 0; i < n; i++) { len[i] = S.sec_len[i] ? S.sec_len[i] : 4; typ[i] = S.sec_type[i] % SC_COUNT; tot += len[i]; } }
    const int X0 = 16, W = 448, YB = 206, H = 108;
    { int secs = (int)(tot * (60.0f / (PUB.bpm > 1.0f ? PUB.bpm : 120.0f)) * (MT_BL[PUB.mt % MT_COUNT] / 4.0f));
      char t[48]; int k = 0; const char *q;
      for (q = "THE GROOVE: "; *q; q++) t[k++] = *q; for (q = FORM_NAME[PUB.form % FORM_COUNT]; *q; q++) t[k++] = *q;
      for (q = "  "; *q; q++) t[k++] = *q; vg_itoa(secs / 60, t + k); k = (int)strlen(t); t[k++] = ':'; t[k++] = (char)('0' + secs % 60 / 10); t[k++] = (char)('0' + secs % 10);
      for (q = "  "; *q; q++) t[k++] = *q; vg_itoa(tot, t + k); k = (int)strlen(t); for (q = " BARS"; *q; q++) t[k++] = *q; t[k] = 0;
      vg_text(t, 14, 56, VG_SMALL, DIM, VG_LEFT); }
    vg_rect(X0, YB, W, 1, LINE);
    float px[34], py[34]; int m = 0, x = X0, playx = -1;
    for (int i = 0; i < n && tot; i++) {
      int sw = W * len[i] / tot, on = i == cur, t = typ[i];
      float e0 = 0.5f + (EN[t] - 0.5f) * kk, e1 = e0;
      if (t == SC_BUILD) { e0 = 0.5f + (0.55f - 0.5f) * kk; e1 = 0.5f + (0.95f - 0.5f) * kk; }   /* (the build: a slope) */
      if (t == SC_INTRO) { e0 = 0.5f + (0.15f - 0.5f) * kk; e1 = 0.5f + (0.35f - 0.5f) * kk; }
      if (t == SC_OUTRO) { e0 = 0.5f + (0.35f - 0.5f) * kk; e1 = 0.5f + (0.10f - 0.5f) * kk; }
      e0 = vd_clamp(e0, 0.05f, 1.0f); e1 = vd_clamp(e1, 0.05f, 1.0f);
      uint32_t c = on ? SONG_COL : (t == SC_CHORUS || t == SC_DROP) ? 0x7A4512 : SONG_DK;
      for (int xx = 0; xx < sw - 2; xx++) { float u = xx / (float)(sw > 3 ? sw - 3 : 1), e = e0 + (e1 - e0) * u; int hh = (int)(e * H); vg_rect(x + xx, YB - hh, 1, hh, c); }
      if (sw > 30) of_text_fit(AB[t], x + sw / 2, YB + 4, VG_SMALL, on ? FOAM : DIM, VG_CENTER, sw - 4);
      if (m < 32) { px[m] = (float)x + 1; py[m] = YB - e0 * H - 6; m++; px[m] = (float)(x + sw - 2); py[m] = YB - e1 * H - 6; m++; }
      if (on) playx = x + (sw - 2) * cbar / (len[i] ? len[i] : 1);
      x += sw;
    }
    for (int pass = 0; pass < 2; pass++) for (int i = 1; i < m; i++) vg_line(px[i - 1], py[i - 1], px[i], py[i], pass ? 2.0f : 6.0f, pass ? FOAM : 0x3A2A18);   /* the energy, over it all */
    if (playx >= 0) { vg_rect(playx, YB - H - 10, 2, H + 10, FOAM); vg_circle((float)playx + 1, (float)(YB - H - 12), 4.0f, FOAM); }
    char v1[12], v2[12], v3[12], v4[8];
    { const char *q = FORM_NAME[PUB.form % FORM_COUNT]; int k = 0; while (*q && k < 11) v1[k++] = *q++; v1[k] = 0; }
    { static const char *const L[3] = { "SHORT", "MEDIUM", "LONG" }; const char *q = L[PUB.arc_len % 3]; int k = 0; while (*q) v2[k++] = *q++; v2[k] = 0; }
    vg_itoa(PUB.arc_peak, v3); { int k = (int)strlen(v3); v3[k++] = ' '; v3[k++] = '%'; v3[k] = 0; }
    v4[0] = 0; { const char *q = PUB.keychg ? "ON" : "OFF"; int k = 0; while (*q) v4[k++] = *q++; v4[k] = 0; }
    const char *K[4] = { "SHAPE", "LENGTH", "PEAK", "KEY CHANGE" }, *Vv[4] = { v1, v2, v3, v4 };
    knobs4(K, Vv, 0);
    static const char *const F[6] = { 0, 0, 0, 0, 0, 0 };
    fkeys(F, 0);
  } else if (ss_tab == SS_FORM) {                       /* KEY: the key, its scale, and the chords GENERATE writes – how colourful, how far */
    if (PUB.free) vg_text("FREE: NO CHORD PROGRESSION, ALL TWELVE NOTES", 240, 58, VG_SMALL, WARN, VG_CENTER);
    else { const int8_t *sc = SCALE[PUB.scale % S_COUNT];      /* the key's seven chords, I to VII, along the top */
      static const char *const RN[7] = { "I", "II", "III", "IV", "V", "VI", "VII" }, *const RL[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
      for (int dg = 0; dg < 7; dg++) {
        int th = (sc[(dg + 2) % 7] - sc[dg] + 12) % 12, fi = (sc[(dg + 4) % 7] - sc[dg] + 12) % 12, cx = 34 + dg * 68;
        char nm[12], rn[8]; chord_name(dg, 0, nm);
        { const char *q = th == 4 ? RN[dg] : RL[dg]; int k = 0; while (*q) rn[k++] = *q++; if (fi == 6) rn[k++] = 'o'; else if (fi == 8) rn[k++] = '+'; rn[k] = 0; }
        vg_text(rn, cx - 2, 58, VG_SMALL, dg ? DIM : TEAL, VG_RIGHT);   /* (one line: the step, its chord) */
        of_text_fit(nm, cx + 2, 58, VG_SMALL, dg ? TEXT2 : FOAM, VG_LEFT, 40);
      } }
    wz_kw = 120;
    wz_knob(0, "KEY", NOTE_NAME[PUB.root % 12], (PUB.root % 12) / 11.0f, 0);
    wz_knob(1, "SCALE", SCALE_NAME[PUB.scale % S_COUNT], scale_pos(PUB.scale) / (float)(S_COUNT - 1), 0);
    if (PUB.free) { wz_knob(2, "CHORD COLOUR", "-", 0.0f, 0); wz_knob(3, "CHORDS", "-", 0.0f, 0); }
    else { wz_knob(2, "CHORD COLOUR", hc_text(), hc_pct(PUB.hcolour) / 100.0f, 0);
           wz_knob(3, "CHORDS", CH_LV_NAME[PUB.seventh % CH_LV_N], PUB.seventh / (float)(CH_LV_N - 1), 0); }
    const char *F[6] = { "FREE", 0, 0, 0, 0, 0 };          /* (STYLE: on the first page, F6 – 2 Dec) */
    fkeys(F, PUB.free ? 1 : 0);
  } else if (ss_tab == SS_SEGUE) {
    sq_draw();
  } else {
    static const char *const NM[4] = { "STEP BY STEP", "A NEW GROOVE", "START CLEAN", "THE DEMO" };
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
    static const char *const F[6] = { "STEPS", "GROOVE", "CLEAN", "DEMO", 0, 0 };
    fkeys(F, 0);
  }
}

#endif
