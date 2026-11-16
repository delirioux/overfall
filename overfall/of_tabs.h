/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – a layer's tabs. Everything about a layer (a synth or a kit) is one row of tabs, each one set of four knobs:
 * LAYER, the sound's pages (TONE, OSCILLATORS ... KICK, SNARE ...), LFO 1, LFO 2, ARP, GATE, a tab per pedal on its FX
 * board, SEQ. DATA turns through them – nothing to go into, nothing to get out of; knobs 1-4 the values; the F keys the
 * tab's actions; RETURN or HOME back to the layers. K1-K6 still jump: SOUND, ENV, LFO, ARP, FX, SEQ.
 * (A take, a sample layer and the input keep their own pages: TAPE, TRACKER, LIVE.)
 */
#ifndef OF_TABS_H
#define OF_TABS_H

typedef struct { uint8_t page, sub; } lt_tab;
static int lt_edit = -1;                  /* a push went into the tab: DATA turns knob lt_edit + 1 (push: the next, RETURN: out);
                                            4: the F keys – DATA picks one, a push presses it */
static int lt_key;
#define LT_MAX 40

static int lt_ok(int l) { int r = PUB.role[l]; return u_song || (r && r < R_TAKE && PUB.engine[l] != E_SAMPLE); }
static int lt_page(int pg)
{
  if (u_song) return pg == PG_SONGSET || pg == PG_CHORDS || pg == PG_SONG;   /* the SONG lane's tabs */
  return pg == PG_LAYER || pg == PG_SOUND || pg == PG_LFO || pg == PG_ARP || pg == PG_SEQ || (pg == PG_LIVE && u_bt >= 0); }

static int lt_build(int l, lt_tab *t)
{
  int n = 0, rows, env;
  if (u_song) {                                          /* the SONG lane: TEMPO, CHORDS, FORM, PATTERNS, NEW */
    t[n++] = (lt_tab){ PG_SONGSET, SS_TEMPO }; t[n++] = (lt_tab){ PG_CHORDS, 0 }; t[n++] = (lt_tab){ PG_SONGSET, SS_FORM };
    t[n++] = (lt_tab){ PG_SONG, 0 }; t[n++] = (lt_tab){ PG_SONGSET, SS_NEW };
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
  t[n++] = (lt_tab){ PG_SEQ, 0 };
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
  case PG_SEQ: s = "SEQ"; break;
  case PG_SONGSET: s = t.sub == SS_TEMPO ? "TEMPO" : t.sub == SS_FORM ? "FORM" : "NEW"; break;
  case PG_CHORDS: s = "CHORDS"; break;
  case PG_SONG: s = "PATTERNS"; break;
  default: break;
  }
  while (*s && n < 22) o[n++] = *s++;
  o[n] = 0;
}

/* DATA's turn on a layer's tab: the next or the one before (taken before the page sees it) */
/* inside a tab (lt_edit >= 0): DATA is the knob in the frame – the event is handed on as that knob's turn */
static vibe_event lt_ev;
static const vibe_event *lt_rewrite(const vibe_event *e)
{
  if (lt_edit < 0) return e;
  if (!lt_page(u_page) || !lt_ok(u_sel)) { lt_edit = -1; return e; }
  if (lt_edit == 4) return e;                            /* (the keys: lt_event picks them) */
  if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA) { lt_ev = *e; lt_ev.id = (uint8_t)(VE_1 + lt_edit); return &lt_ev; }
  return e;
}
static int lt_event(const vibe_event *e)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l) || sv_open || u_pick >= 0) { lt_edit = -1; return 0; }
  if (lt_edit == 4) {                                    /* the F keys, by the wheel alone */
    if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA && e->value) { lt_key += e->value > 0 ? 1 : -1; if (lt_key < 0) lt_key = 0; if (lt_key > 5) lt_key = 5; return 1; }
    if (e->type == VIBE_EV_BUTTON && (e->id == VB_DATA_PUSH || e->id == VB_ENTER) && !u_shift) {
      if (e->down) {                                     /* a push presses the framed key */
        vibe_event k = *e; k.id = (uint8_t)(VB_F1 + lt_key);
        int pg = u_page; lt_edit = -1;
        vibe_on_event(&k); k.down = 0; vibe_on_event(&k);
        if (u_page == pg && lt_page(u_page)) lt_edit = 4;   /* still here: the keys stay in hand */
      }
      return 1;
    }
  }
  if (lt_edit >= 0 && lt_edit < 4 && e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_ENTER) && !u_shift) {
    if (++lt_edit == 4) lt_key = 0;                       /* the next knob; after the fourth, the F keys */
    return 1;
  }
  if (lt_edit >= 0) return 0;
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_ENTER) && !u_shift) { lt_edit = 0; return 1; }   /* into the tab (DATA push or ENTER) */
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

/* the tabs, over the page's title line: the layer, then the tabs around the one in view */
static void draw_ltabs(void)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l)) return;
  lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n);
  int right = u_page == PG_SEQ ? 380 : 476;              /* (SEQ keeps REC's state on the right) */
  vg_rect(0, 26, right, 21, BG);
  char b[24];
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int k = 3; for (const char *q = ROLE_NAME[PUB.role[l] % R_COUNT]; *q && k < 20; q++) b[k++] = *q; b[k] = 0; }
  if (u_song) { const char *q = "GROOVE"; int k = 0; while (*q) b[k++] = *q++; b[k] = 0; }
  int x0 = 8 + vg_text(b, 8, 29, VG_BOLD, u_song ? SONG_COL : ROLE_COLOUR[PUB.role[l] % R_COUNT], VG_LEFT) + 18;
  int w[LT_MAX];
  for (int i = 0; i < n; i++) { char s[24]; lt_name(l, t[i], s); w[i] = of_text_width(s, i == c ? VG_BOLD : VG_SMALL) + 14; }
  /* the window: the current tab in it, as many neighbours as fit */
  int a = c, z = c, room = right - 4 - x0 - w[c];
  for (;;) {
    int grew = 0;
    if (a > 0 && w[a - 1] <= room) { room -= w[--a]; grew = 1; }
    if (z < n - 1 && w[z + 1] <= room) { room -= w[++z]; grew = 1; }
    if (!grew) break;
  }
  int x = x0;
  if (a > 0) vg_text("<", x0 - 4, 29, VG_BOLD, FAINT, VG_RIGHT);
  for (int i = a; i <= z; i++) {
    char s[24]; lt_name(l, t[i], s);
    if (i == c) { vg_round(x, 27, w[i] - 2, 19, 4, TEAL); vg_text(s, x + (w[i] - 2) / 2, 29, VG_BOLD, BG, VG_CENTER); }
    else vg_text(s, x + (w[i] - 2) / 2, 31, VG_SMALL, t[i].page == PG_SOUND ? TEXT2 : DIM, VG_CENTER);
    x += w[i];
  }
  if (z < n - 1) vg_text(">", right - 2, 29, VG_BOLD, FAINT, VG_RIGHT);
  if (lt_edit >= 0) {                                    /* in the tab: the knob DATA turns (or the F key it picks), framed */
    char h[64]; int k = 0;
    if (lt_edit < 4) {
      vg_frame(lt_edit * 120 + 1, 238, 118, 42, 2, WARN);
      for (const char *q = "KNOB "; *q; q++) h[k++] = *q; h[k++] = (char)('1' + lt_edit);
      for (const char *q = ": DATA TURNS IT   PUSH: NEXT   RETURN: THE TABS"; *q; q++) h[k++] = *q;
    } else {
      vg_frame(lt_key * 80 + 2, 286, 76, 30, 2, WARN);
      for (const char *q = "THE KEYS: DATA PICKS ONE   PUSH: PRESS IT   RETURN: THE TABS"; *q; q++) h[k++] = *q;
    }
    h[k] = 0;
    vg_rect(0, 26, right, 21, BG);
    of_text_fit(h, 10, 29, VG_BOLD, WARN, VG_LEFT, right - 14);
  }
}

#endif
