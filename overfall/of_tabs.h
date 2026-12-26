/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – a layer's pages (once tabs). Everything about a layer (a synth or a kit) is one row of pages, each one set of four knobs:
 * LAYER, the sound's pages (TONE, OSCILLATORS ... KICK, SNARE ...), LFO 1, LFO 2, ARP, GATE, a tab per pedal on its FX
 * board, SEQ. < > page through them (held: the first / the last); the header says which page, n / N; knobs 1-4 the
 * values; the F keys the page's actions; RETURN or HOME back to the layers. K1-K6 still jump: SOUND, ENV, LFO, ARP, FX,
 * SEQ. DATA pages too, always: a page's bars, slots and cursor are on its knobs.
 * Another lane on the same tab: ◀ ▶ or DATA.
 * (A take, a sample layer and the input keep their own pages: TAPE, TRACKER, LIVE.)
 */
#ifndef OF_TABS_H
#define OF_TABS_H

typedef struct { uint8_t page, sub; } lt_tab;
#define LT_MAX 40

/* every lane but the live input (its own page, LIVE) has its pages; a synth's are the most */
static int lt_ok(int l) { return u_song || PUB.role[l]; }   /* (the input lane too, 23 Nov: LAYER, its pedals, GATE, LEVELS, SPACE) */
static int lt_input(int l) { return !u_song && PUB.role[l] == R_INPUT; }
/* a lane's board: the input lane's is LIVE's (1 or 2), every other lane's its own */
static of_pedal *lt_board(int l, int *n)
{
  if (lt_input(l)) { int two = LV2.on && LV2.slot == l; *n = two ? u_board2_n : u_board_n; return two ? u_board2 : u_board; }
  *n = u_lboard_n[l] > BOARD_N ? BOARD_N : u_lboard_n[l]; return u_lboard[l];
}
static int lt_synth(int l) { int r = PUB.role[l]; return r && r < R_TAKE && PUB.engine[l] != E_SAMPLE; }
static int lt_page(int pg)
{
  if (u_song) return pg == PG_SONGSET || pg == PG_CHORDS || pg == PG_SONG || pg == PG_TLINE || pg == PG_FEEL;   /* the GROOVE lane's pages */
  return pg == PG_LAYER || pg == PG_MIX || pg == PG_SOUND || pg == PG_LFO || pg == PG_ARP || pg == PG_SEQ || pg == PG_FEEL || pg == PG_SPACE
      || pg == PG_TRACKER || (pg == PG_LIVE && (u_bt >= 0 || lt_input(u_sel))); }

static int lt_build(int l, lt_tab *t)
{
  int n = 0, rows, env;
  if (u_song) {                                          /* the SONG lane: TEMPO, FEEL, CHORDS, HARMONY, PATTERNS, SONG, TIMELINE, SEGUE */
    t[n++] = (lt_tab){ PG_SONGSET, SS_TEMPO }; t[n++] = (lt_tab){ PG_SONGSET, SS_TAP }; if (PUB.arc_on) t[n++] = (lt_tab){ PG_SONGSET, SS_ARC };   /* (ARC: a song COMPOSE A SONG made) */
    t[n++] = (lt_tab){ PG_FEEL, 0 }; t[n++] = (lt_tab){ PG_FEEL, 1 };   /* (FEEL: the whole band) */
    t[n++] = (lt_tab){ PG_SONGSET, SS_FORM }; t[n++] = (lt_tab){ PG_CHORDS, 0 };   /* KEY, then the progression */
    t[n++] = (lt_tab){ PG_SONG, 0 }; t[n++] = (lt_tab){ PG_SONG, 1 }; t[n++] = (lt_tab){ PG_TLINE, 0 };   /* PATTERNS, SONG */ t[n++] = (lt_tab){ PG_SONGSET, SS_SEGUE };   /* (NEW: the MENU's START PAGE has it all) */
    return n;
  }
  int audio = PUB.role[l] == R_AUDIO;
  t[n++] = (lt_tab){ PG_LAYER, 0 };
  if (sl_track(l)) t[n++] = (lt_tab){ PG_SLICE, 0 };     /* SLICES: its cut and its slices (2 Dec) */
  if (lt_input(l)) {                                     /* the input lane: its pedals (LIVE's board), GATE, LEVELS, SPACE */
    int pn; lt_board(l, &pn);
    if (!pn) t[n++] = (lt_tab){ PG_LIVE, 255 };
    for (int i = 0; i < pn; i++) t[n++] = (lt_tab){ PG_LIVE, (uint8_t)i };
    t[n++] = (lt_tab){ PG_ARP, 1 }; t[n++] = (lt_tab){ PG_MIX, 0 }; t[n++] = (lt_tab){ PG_SPACE, 0 };
    return n;
  }
  if (audio) { }                                         /* a take or a loop: its SAMPLE page is its sound (TAPE went, 29 Nov) */
  else if (!lt_synth(l)) t[n++] = (lt_tab){ PG_TRACKER, 0 };                       /* a sample layer: TRACKER */
  else {
    const of_prow *R = ptab(PUB.engine[l], &rows, &env);
    if (R) for (int r = 0; r < rows && n < LT_MAX - 20; r++) t[n++] = (lt_tab){ PG_SOUND, (uint8_t)r };
    t[n++] = (lt_tab){ PG_LFO, 0 };                    /* (one page: F1 / F2 pick LFO 1 or 2) */
    if (!arp_drum_ui(l)) t[n++] = (lt_tab){ PG_ARP, 0 };
    t[n++] = (lt_tab){ PG_ARP, 1 };
  }
  int pn = u_lboard_n[l]; if (pn > BOARD_N) pn = BOARD_N;
  if (!pn) t[n++] = (lt_tab){ PG_LIVE, 255 };            /* an empty board: one FX page (ADD) */
  for (int i = 0; i < pn; i++) t[n++] = (lt_tab){ PG_LIVE, (uint8_t)i };
  t[n++] = (lt_tab){ PG_MIX, 0 }; t[n++] = (lt_tab){ PG_SPACE, 0 };
  if (audio && ul_for == l && UL.byhand == 2) t[n++] = (lt_tab){ PG_SEQ, 0 };   /* ON STEPS: its steps (29 Nov) */
  if (!audio) {
    t[n++] = (lt_tab){ PG_FEEL, 0 }; t[n++] = (lt_tab){ PG_FEEL, 1 };
    t[n++] = (lt_tab){ PG_SEQ, 0 }; t[n++] = (lt_tab){ PG_SEQ, 1 }; t[n++] = (lt_tab){ PG_SEQ, 2 };   /* SEQ, WRITE, PLAYS */
  }
  return n;
}
static int lt_cur(int l, const lt_tab *t, int n)
{
  for (int i = 0; i < n; i++) {
    if (t[i].page != u_page) continue;
    switch (u_page) {
    case PG_SOUND: if (t[i].sub == pg_row) return i; break;
    case PG_ARP: if (t[i].sub == arp_row) return i; break;
    case PG_LIVE: if (t[i].sub == 255 || t[i].sub == u_pedal_sel) return i; break;
    case PG_SONGSET: if (t[i].sub == ss_tab) return i; break;
    case PG_SEQ: if (t[i].sub == sq_tab) return i; break;
    case PG_SONG: if (t[i].sub == u_sg_view) return i; break;
    case PG_FEEL: if (t[i].sub == fl_bank) return i; break;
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
  case PG_ARP: arp_row = t.sub; break;
  case PG_LIVE:
    if (lt_input(l)) { u_bt = -1; live_open(); u_pick = -1; u_pedal_sel = t.sub == 255 ? 0 : t.sub; break; }   /* (the input: LIVE's board) */
    u_bt = l; u_pick = -1; u_pedal_sel = t.sub == 255 ? 0 : t.sub; u_fx_back = PG_LAYER; break;
  case PG_SONGSET: ss_tab = t.sub; break;
  case PG_SEQ: sq_tab = t.sub; break;
  case PG_CHORDS: ch_from_menu = 0; break;
  case PG_FEEL: fl_bank = t.sub; break;
  case PG_SONG: u_sg_view = t.sub; break;
  case PG_SPACE: sp_room = 0; break;
  default: break;
  }
  u_page = t.page;
}
static int spg_lane(int l);
static void lt_name(int l, lt_tab t, char *o)
{
  const char *s = "TRACK"; int n = 0;
  switch (t.page) {
  case PG_LAYER: if (spg_lane(l)) s = "SAMPLE"; break;
  case PG_SOUND: { int rows, env; const of_prow *R = ptab(PUB.engine[l], &rows, &env); s = R && t.sub < rows ? R[t.sub].title : "SOUND"; break; }
  case PG_LFO: s = lf_tab ? "LFO 2" : "LFO 1"; break;
  case PG_SLICE: s = "SLICES"; break;
  case PG_ARP: s = t.sub ? "GATE" : "ARP"; break;
  case PG_LIVE: if (t.sub == 255) s = "FX"; else { for (const char *q = "FX "; *q; q++) o[n++] = *q; int pn; const of_pedal *b = lt_board(l, &pn); s = PEDAL_NAME[b[t.sub % BOARD_N].type % PD_COUNT]; } break;
  case PG_SEQ: s = t.sub == 2 ? "PLAYS" : t.sub ? "GENERATE" : "SEQ"; break;
  case PG_SONGSET: s = t.sub == SS_TEMPO ? "TEMPO & STYLE" : t.sub == SS_FORM ? "KEY" : t.sub == SS_SEGUE ? "XFADE" : t.sub == SS_ARC ? "ARC" : t.sub == SS_TAP ? "TAP" : "NEW"; break;
  case PG_CHORDS: s = "CHORDS"; break;
  case PG_SONG: s = t.sub ? "CHAIN" : "PATTERNS"; break;
  case PG_TLINE: s = "TIMELINE"; break;
  case PG_MIX: s = "LEVELS"; break;
  case PG_SPACE: s = "SPACE"; break;
  case PG_FEEL: s = !t.sub ? "FEEL 1-4" : (!u_song && (PUB.role[u_sel] == R_PAD || PUB.role[u_sel] == R_TEXTURE)) ? "FEEL 5" : "FEEL 5-6"; break;
  case PG_TRACKER: s = "TRACKER"; break;
  default: break;
  }
  while (*s && n < 22) o[n++] = *s++;
  o[n] = 0;
}

/* DATA's turn on a layer's tab: the next or the one before (taken before the page sees it) */
/* (the wheel inside a tab: nothing to hand on) */
static const vibe_event *lt_rewrite(const vibe_event *e) { return e; }
static int lt_event(const vibe_event *e)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l) || sv_open || u_pick >= 0 || ps_on) return 0;   /* (a list open over the page – SAVE, a pedal to add, PRESETS – has DATA and < >) */
  /* Mk1: DATA turned or pushed goes tab by tab */
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_LEFT || e->id == VB_RIGHT) && !u_shift) {   /* < >: the tab before, after; held: the first, the last */
    static uint64_t at; static int dir;
    lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n);
    if (e->down) { dir = e->id == VB_RIGHT ? 1 : -1; at = vibe_frames(); c += dir; }
    else { if (!at || vibe_frames() - at < (uint64_t)(SR * 0.5f)) { at = 0; return 1; } c = dir > 0 ? n - 1 : 0; at = 0; }
    if (c < 0) c = 0;
    if (c >= n) c = n - 1;
    lt_go(l, t[c]);
    return 1;
  }
  /* pages, not tabs: DATA and < > page to page, always – a page's bars, slots and cursor are its knobs'; ENTER and a
     DATA push are the page's */
  if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA && e->value) {
    lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n) + (e->value > 0 ? 1 : -1);
    if (c < 0) c = 0;
    if (c >= n) c = n - 1;
    lt_go(l, t[c]);
    return 1;
  }
  if (u_song && e->type == VIBE_EV_BUTTON && e->down && e->id == VB_DATA_PUSH && !u_shift) {   /* the GROOVE: a DATA push the next page; after the last, home (as a lane's) */
    lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n) + 1;
    if (c >= n) go_home(); else lt_go(l, t[c]);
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
  case PG_LFO: return ok && (UL.lfo[0].on || UL.lfo[1].on) ? TEAL : DIM;
  case PG_ARP: return ok && (t.sub ? UL.gt_on : UL.arp_on) ? TEAL : DIM;
  case PG_SOUND: { int rows, env; ptab(PUB.engine[l], &rows, &env); return t.sub == env ? WARN : TEXT2; }
  case PG_LIVE: { int pn; const of_pedal *b = lt_board(l, &pn); return t.sub != 255 && t.sub < pn && !b[t.sub].on ? FAINT : TEXT2; }
  default: return TEXT2;
  }
}

static void lane_db(int li, char *a);   /* (of_ui.h) */
/* LEVELS: the lane in the band – how loud, how it pumps, how hard it plays, how wide */
static void draw_mix(void)
{
  int l = u_sel;
  lp_title("LEVELS", l);
  vg_round(4, 50, 472, 186, 6, PANEL);
  char a[16], c[16], d[16], w[16];
  lane_db(l, a);
  vg_itoa((int)(u_pump[l] * 100.0f + 0.5f), c); { int k = (int)strlen(c); c[k] = ' '; c[k + 1] = '%'; c[k + 2] = 0; }
  vg_itoa((int)(u_energy[l] * 100.0f + 0.5f), d);
  vg_itoa((int)(PUB.width[l] * 100.0f + 0.5f), w); { int k = (int)strlen(w); w[k] = ' '; w[k + 1] = '%'; w[k + 2] = 0; }
  wz_kw = 120;
  float lv = vd_clamp((of_db(u_level[l] * u_level[l] * 1.4f) + 40.0f) / 46.0f, 0.0f, 1.0f);
  wz_knob(0, "VOLUME", a, u_level[l] <= 0.001f ? 0.0f : lv, 0);
  if (has_kick()) wz_knob(1, "PUMP", c, u_pump[l], 0); else vg_rect(wz_kw, 84, 1, 186, LINE);   /* (6 Dec: no kick, no PUMP) */
  wz_knob(2, "ENERGY", d, u_energy[l], 0);
  wz_knob(3, "WIDTH", w, PUB.width[l], 0);
  static const char *const F[6] = { 0, 0, 0, 0, 0, 0 };
  fkeys(F, 0);
}
static int mix_event(const vibe_event *e)
{
  int l = u_sel;
  if (e->type != VIBE_EV_ENCODER || !PUB.role[l]) return 0;
  float t = e->value;
  if (e->id == VE_1) set_level(l, u_level[l] + t * 0.01f);
  else if (e->id == VE_2) { if (has_kick()) set_pump(l, u_pump[l] + t * 0.01f); }
  else if (e->id == VE_3) set_energy(l, u_energy[l] + t * 0.01f);
  else if (e->id == VE_4) u_width_set(l, t);
  else return 0;
  return 1;
}

/* the page's header, over its title line: the lane, the page's name, where it is in the row (< n / N >) */
static void draw_ltabs(void)
{
  int l = u_sel;
  if (!lt_page(u_page) || !lt_ok(l)) return;
  lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n);
  int right = u_page == PG_SEQ ? 380 : 476;              /* (SEQ keeps REC's state on the right) */
  vg_rect(0, 26, right, 22, BG);
  char b[24];
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int k = 3; for (const char *q = lane_rname(l); *q && k < 20; q++) b[k++] = *q; b[k] = 0; }
  if (u_song) { const char *q = "GROOVE"; int k = 0; while (*q) b[k++] = *q++; b[k] = 0; }
  int x = 8 + vg_text(b, 8, 30, VG_SMALL, u_song ? SONG_COL : ROLE_COLOUR[PUB.role[l] % R_COUNT], VG_LEFT) + 12;
  char s[24]; lt_name(l, t[c], s);
  if (u_page == PG_SOUND && ps_on) { const char *q = "PRESETS"; int k = 0; while (*q) s[k++] = *q++; s[k] = 0; }
  vg_text(s, x, 28, VG_MED | OF_UP, lt_col(l, t[c]) == FAINT ? FAINT : FOAM, VG_LEFT);
  char pn[16]; int k = 0;
  if (c > 0) { pn[k++] = '<'; pn[k++] = ' '; }
  vg_itoa(c + 1, pn + k); k = (int)strlen(pn); pn[k++] = ' '; pn[k++] = '/'; pn[k++] = ' '; vg_itoa(n, pn + k); k = (int)strlen(pn);
  if (c < n - 1) { pn[k++] = ' '; pn[k++] = '>'; }
  pn[k] = 0;
  int pw = vg_text(pn, right - 4, 30, VG_SMALL, DIM, VG_RIGHT);
  if (c > 0) tz_add(right - 4 - pw - 30, 24, 30 + pw / 2, 26, TZ_PAGE, -1);   /* TOUCH: < and > (30 Nov) */
  if (c < n - 1) tz_add(right - 4 - pw / 2, 24, pw / 2 + 8, 26, TZ_PAGE, 1);
}

#endif
