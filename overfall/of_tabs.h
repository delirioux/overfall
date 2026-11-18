/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – a layer's tabs. Everything about a layer (a synth or a kit) is one row of tabs, each one set of four knobs:
 * LAYER, the sound's pages (TONE, OSCILLATORS ... KICK, SNARE ...), LFO 1, LFO 2, ARP, GATE, a tab per pedal on its FX
 * board, SEQ. DATA or < > turn through them (< > held: the first / the last); knobs 1-4 the values; the F keys the
 * tab's actions; RETURN or HOME back to the layers. K1-K6 still jump: SOUND, ENV, LFO, ARP, FX, SEQ. Where the wheel has
 * a job of its own (CHORDS, PATTERNS, TIMELINE, SEQ, a pedal) ENTER hands it the wheel, framed, and ENTER takes it back.
 * Another lane on the same tab: the pads in SELECT (SHIFT + pad 5).
 * (A take, a sample layer and the input keep their own pages: TAPE, TRACKER, LIVE.)
 */
#ifndef OF_TABS_H
#define OF_TABS_H

typedef struct { uint8_t page, sub; } lt_tab;
static int lt_edit = -1;                  /* 0: a push went into the tab – the wheel rests, knobs 1-4 change, a push goes back to the tabs */
#define LT_MAX 40

static int lt_ok(int l) { int r = PUB.role[l]; return u_song || (r && r < R_TAKE && PUB.engine[l] != E_SAMPLE); }
static int lt_page(int pg)
{
  if (u_song) return pg == PG_SONGSET || pg == PG_CHORDS || pg == PG_SONG || pg == PG_TLINE;   /* the SONG lane's tabs */
  return pg == PG_LAYER || pg == PG_SOUND || pg == PG_LFO || pg == PG_ARP || pg == PG_SEQ || (pg == PG_LIVE && u_bt >= 0); }

static int lt_build(int l, lt_tab *t)
{
  int n = 0, rows, env;
  if (u_song) {                                          /* the SONG lane: TEMPO, CHORDS, FORM, PATTERNS, TIMELINE, NEW */
    t[n++] = (lt_tab){ PG_SONGSET, SS_TEMPO }; t[n++] = (lt_tab){ PG_CHORDS, 0 }; t[n++] = (lt_tab){ PG_SONGSET, SS_FORM };
    t[n++] = (lt_tab){ PG_SONG, 0 }; t[n++] = (lt_tab){ PG_TLINE, 0 }; t[n++] = (lt_tab){ PG_SONGSET, SS_SEGUE }; t[n++] = (lt_tab){ PG_SONGSET, SS_NEW };
    return n;
  }
  t[n++] = (lt_tab){ PG_LAYER, 0 };
  const of_prow *R = ptab(PUB.engine[l], &rows, &env);
  if (R) for (int r = 0; r < rows && n < LT_MAX - 16; r++) t[n++] = (lt_tab){ PG_SOUND, (uint8_t)r };
  t[n++] = (lt_tab){ PG_LFO, 0 }; t[n++] = (lt_tab){ PG_LFO, 1 };
  if (!arp_drum_ui(l)) t[n++] = (lt_tab){ PG_ARP, 0 };
  t[n++] = (lt_tab){ PG_ARP, 1 };
  int pn = u_lboard_n[l]; if (pn > BOARD_N) pn = BOARD_N;
  if (!pn) t[n++] = (lt_tab){ PG_LIVE, 255 };            /* an empty board: one FX tab (ADD) */
  for (int i = 0; i < pn; i++) t[n++] = (lt_tab){ PG_LIVE, (uint8_t)i };
  t[n++] = (lt_tab){ PG_SEQ, 0 }; t[n++] = (lt_tab){ PG_SEQ, 1 }; t[n++] = (lt_tab){ PG_SEQ, 2 };   /* SEQ, WRITE, PLAYS */
  return n;
}
static int lt_cur(int l, const lt_tab *t, int n)
{
  for (int i = 0; i < n; i++) {
    if (t[i].page != u_page) continue;
    switch (u_page) {
    case PG_SOUND: if (t[i].sub == pg_row) return i; break;
    case PG_LFO: if (t[i].sub == lf_tab) return i; break;
    case PG_ARP: if (t[i].sub == arp_row) return i; break;
    case PG_LIVE: if (t[i].sub == 255 || t[i].sub == u_pedal_sel) return i; break;
    case PG_SONGSET: if (t[i].sub == ss_tab) return i; break;
    case PG_SEQ: if (t[i].sub == sq_tab) return i; break;
    default: return i;
    }
  }
  (void)l;
  return 0;
}
static void lt_go(int l, lt_tab t)
{
  if (u_page == PG_LIVE && t.page != PG_LIVE) u_bt = -1;
  switch (t.page) {
  case PG_SOUND: pg_row = t.sub; break;
  case PG_LFO: lf_tab = t.sub; break;
  case PG_ARP: arp_row = t.sub; break;
  case PG_LIVE: u_bt = l; u_pick = -1; u_pedal_sel = t.sub == 255 ? 0 : t.sub; u_fx_back = PG_LAYER; break;
  case PG_SONGSET: ss_tab = t.sub; break;
  case PG_SEQ: sq_tab = t.sub; break;
  case PG_CHORDS: ch_from_menu = 0; break;
  default: break;
  }
  u_page = t.page;
}
static void lt_name(int l, lt_tab t, char *o)
{
  const char *s = "LAYER"; int n = 0;
  switch (t.page) {
  case PG_SOUND: { int rows, env; const of_prow *R = ptab(PUB.engine[l], &rows, &env); s = R && t.sub < rows ? R[t.sub].title : "SOUND"; break; }
  case PG_LFO: s = t.sub ? "LFO 2" : "LFO 1"; break;
  case PG_ARP: s = t.sub ? "GATE" : "ARP"; break;
  case PG_LIVE: if (t.sub == 255) s = "FX"; else { for (const char *q = "FX "; *q; q++) o[n++] = *q; s = PEDAL_NAME[u_lboard[l][t.sub].type % PD_COUNT]; } break;
  case PG_SEQ: s = t.sub == 2 ? "PLAYS" : t.sub ? "WRITE" : "SEQ"; break;
  case PG_SONGSET: s = t.sub == SS_TEMPO ? "TEMPO" : t.sub == SS_FORM ? "FORM" : t.sub == SS_SEGUE ? "SEGUE" : "NEW"; break;
  case PG_CHORDS: s = "CHORDS"; break;
  case PG_SONG: s = "PATTERNS"; break;
  case PG_TLINE: s = "TIMELINE"; break;
  default: break;
  }
  while (*s && n < 22) o[n++] = *s++;
  o[n] = 0;
}

/* DATA's turn on a layer's tab: the next or the one before (taken before the page sees it) */
/* (the wheel inside a tab: nothing to hand on) */
static const vibe_event *lt_rewrite(const vibe_event *e) { if (lt_edit >= 0 && (!lt_page(u_page) || !lt_ok(u_sel))) lt_edit = -1; return e; }
static int lt_event(const vibe_event *e)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l) || sv_open || u_pick >= 0) { lt_edit = -1; return 0; }
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_LEFT || e->id == VB_RIGHT) && !u_shift) {   /* < >: the tab before, after; held: the first, the last */
    static uint64_t at; static int dir;
    lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n);
    if (e->down) { dir = e->id == VB_RIGHT ? 1 : -1; at = vibe_frames(); c += dir; }
    else { if (!at || vibe_frames() - at < (uint64_t)(SR * 0.5f)) { at = 0; return 1; } c = dir > 0 ? n - 1 : 0; at = 0; }
    if (c < 0) c = 0;
    if (c >= n) c = n - 1;
    lt_edit = -1;
    lt_go(l, t[c]);
    return 1;
  }
  if (lt_edit >= 0) {                                    /* in the tab: the wheel rests, a push goes back to the tabs */
    if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA)      /* the wheel: the page's own where it has one (a bar, a slot, a pedal) */
      return !(u_page == PG_CHORDS || u_page == PG_SONG || u_page == PG_TLINE || u_page == PG_SEQ || u_page == PG_LIVE);
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_ENTER) && !u_shift) { lt_edit = -1; return 1; }
    if (e->type == VIBE_EV_BUTTON && (e->id == VB_DATA_PUSH || e->id == VB_ENTER)) return 1;
    return 0;
  }

  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_ENTER) && !u_shift) {   /* the wheel to the tab (DATA push or ENTER) – where it has a job there */
    if (u_page == PG_CHORDS || u_page == PG_SONG || u_page == PG_TLINE || u_page == PG_SEQ || u_page == PG_LIVE) lt_edit = 0;
    else toast("KNOBS 1-4 CHANGE THIS PAGE   DATA OR < >: THE NEXT");
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA && e->value) {
    lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n) + (e->value > 0 ? 1 : -1);
    if (c < 0) c = 0;
    if (c >= n) c = n - 1;
    lt_go(l, t[c]);
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_RETURN) { go_home(); u_bt = -1; return 1; }   /* RETURN: back to the layers */
  return 0;
}

/* a tab's colour says its state: an LFO, ARP or GATE that is on, the envelope's page, a pedal bypassed */
static uint32_t lt_col(int l, lt_tab t)
{
  int ok = ul_for == l;
  switch (t.page) {
  case PG_LFO: return ok && UL.lfo[t.sub & 1].on ? TEAL : DIM;
  case PG_ARP: return ok && (t.sub ? UL.gt_on : UL.arp_on) ? TEAL : DIM;
  case PG_SOUND: { int rows, env; ptab(PUB.engine[l], &rows, &env); return t.sub == env ? WARN : TEXT2; }
  case PG_LIVE: return t.sub != 255 && !u_lboard[l][t.sub].on ? FAINT : TEXT2;
  default: return TEXT2;
  }
}

/* the tabs, over the page's title line: the layer, then the tabs around the one in view */
static void draw_ltabs(void)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l)) return;
  lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n);
  int right = u_page == PG_SEQ ? 380 : 476;              /* (SEQ keeps REC's state on the right) */
  vg_rect(0, 26, right, 22, BG);
  char b[24];
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int k = 3; for (const char *q = ROLE_NAME[PUB.role[l] % R_COUNT]; *q && k < 20; q++) b[k++] = *q; b[k] = 0; }
  if (u_song) { const char *q = "GROOVE"; int k = 0; while (*q) b[k++] = *q++; b[k] = 0; }
  int x0 = 8 + vg_text(b, 8, 30, VG_SMALL, u_song ? SONG_COL : ROLE_COLOUR[PUB.role[l] % R_COUNT], VG_LEFT) + 14;
  int w[LT_MAX];
  for (int i = 0; i < n; i++) { char s[24]; lt_name(l, t[i], s); w[i] = of_text_width(s, i == c ? (VG_MED | OF_UP) : VG_MED) + 18; }
  /* the one in view in the middle, its neighbours either side as far as they fit */
  int cx = (x0 + right) / 2, L = cx - w[c] / 2, R = L + w[c];
  if (L < x0) { L = x0; R = L + w[c]; }
  int a = c, z = c, xl = L, xr = R;
  while (a > 0 && xl - w[a - 1] >= x0 + 8) xl -= w[--a];
  while (z < n - 1 && xr + w[z + 1] <= right - 8) xr += w[++z];
  if (a > 0) vg_text("<", x0 - 2, 29, VG_BOLD, FAINT, VG_RIGHT);
  for (int i = a, x = xl; i <= z; x += w[i], i++) {
    char s[24]; lt_name(l, t[i], s);
    uint32_t col = lt_col(l, t[i]);
    if (i == c) { vg_round(x + 1, 27, w[i] - 2, 21, 4, TEAL); vg_text(s, x + w[i] / 2, 28, VG_MED | OF_UP, BG, VG_CENTER); }
    else vg_text(s, x + w[i] / 2, 29, VG_MED, col, VG_CENTER);
  }
  if (z < n - 1) vg_text(">", right - 2, 29, VG_BOLD, FAINT, VG_RIGHT);
  if (lt_edit >= 0) {                                    /* in the tab: the knobs framed, the tab row says so */
    if (u_page == PG_SONGSET) vg_frame(1, 74, 478, 206, 2, WARN);   /* (the big knobs: framed whole) */
    else vg_frame(1, 238, 478, 42, 2, WARN);
    vg_rect(0, 26, right, 22, BG);
    char h[48]; lt_name(l, t[c], h);
    int x = 10 + vg_text(h, 10, 28, VG_MED | OF_UP, WARN, VG_LEFT) + 12;
    const char *w = u_page == PG_CHORDS ? "DATA: THE BAR   KNOBS 1-4   PUSH: THE TABS" : u_page == PG_SONG ? "DATA: THE SLOT   KNOBS 1-4   PUSH: THE TABS" : u_page == PG_TLINE ? "DATA: THE CURSOR   KNOBS 1-3   PUSH: THE TABS"
                  : u_page == PG_SEQ ? "DATA: THE BAR   KNOBS 1-4   PUSH: THE TABS" : u_page == PG_LIVE ? "DATA: THE PEDAL   KNOBS 1-4   PUSH: THE TABS"
                  : "KNOBS 1-4 CHANGE IT   PUSH: BACK TO THE TABS";
    of_text_fit(w, x, 29, VG_BOLD, FOAM, VG_LEFT, right - x - 4);
  }
}

#endif
