/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – NAME: the groove's name. Before a new groove from the start page (PLAY FREELY, COMPOSE …), and from the
 * GROOVE's TEMPO page (F1 NAME). A keyboard on the display:
 *   DATA, ◀ ▶, knob 1   along the keys          knob 2   up and down a row
 *   ENTER, DATA pushed  types the key (DONE, picked first: the name as it is)            F1 DELETE (the last letter)   F2 SPACE   F3 abc / ABC
 *   F5 CLEAR            F6 DONE                  RETURN   back (nothing changed)
 * A new groove starts as Groove001, Groove002 … (COMPOSE A SONG: Song001; STEP BY STEP: named once built, the style's
 * proposed, Downtempo001); no name at all: the groove shows its style.
 */
#ifndef OF_NAMEUI_H
#define OF_NAMEUI_H

#define NM_LEN 13
#define NM_COLS 10
#define NM_ROWS 4
static const char NM_KEYS[NM_ROWS][NM_COLS + 1] = { "1234567890", "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ-.  " };
#define NM_DONE 38                                   /* the last two keys of the bottom row: one wide DONE */
static char nm_buf[NM_LEN + 1];
static int nm_len, nm_key, nm_lower, nm_then = -1, nm_back;   /* nm_then: the start page's choice after it (-1: a rename) */
static char u_gname_next[NM_LEN + 1];                 /* a name waiting for the new groove it belongs to (u_gname_pend: of_ui.h) */
static void sp_do(int what);                          /* (of_startui.h) */

static char nm_char(int k)
{
  char c = NM_KEYS[(k / NM_COLS) % NM_ROWS][k % NM_COLS];
  return nm_lower && c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}
/* the groove's name to the audio flow, a letter at a time (it lives in the session: saved with it, in its song files) */
static void gname_send(const char *nm)
{
  int n = 0;
  for (; n < NM_LEN && nm[n]; n++) cmd_send(C_GNAME, 0, (uint8_t)n, (uint8_t)nm[n], 0.0f);
  cmd_send(C_GNAME, 0, (uint8_t)n, 0, 0.0f);
  for (int i = 0; i <= NM_LEN; i++) PUB.gname[i] = i < n ? nm[i] : 0;
}
/* a new groove was just set going (empty_groove, new_groove, NEW SONG built): the name picked before it, if any */
static void gname_flush(void) { if (u_gname_pend) { u_gname_pend = 0; gname_send(u_gname_next); } }

/* what the groove is called: its NAME, else the style it was made in */
static const char *gname_or_style(char *o)
{
  int n = 0; for (; n < NM_LEN && PUB.gname[n]; n++) o[n] = PUB.gname[n];
  o[n] = 0;
  if (n) return o;
  int s1 = PUB.style1;
  return s1 == 255 ? "A GENERATED GROOVE" : s1 == 254 ? "AN EMPTY GROOVE" : s1 >= 1 && s1 <= ST_COUNT ? STYLE_NAME[s1 - 1] : "GROOVE";
}

/* the next Groove001, Groove002 … (taken: the number counts on). 24 Nov: named after the style where there is one
 * (Downtempo001, TechHouse001 …: each style counts on its own), Song001 for COMPOSE A SONG, else Groove001 */
#define GN_GROOVE -1
#define GN_SONG GN_GROOVE                 /* (COMPOSE A GROOVE: Groove001 too – 24 Nov: everything is a groove) */
static const char *const ST_SHORT[ST_COUNT] = { "House", "TechHouse", "DeepHouse", "Disco", "Eurodance", "Trance", "AmbTechno",
  "Oldskool", "80sPop", "Synthwave", "LoFi", "Latin", "Jazz", "Chamber", "DnB", "", "BigBand", "Fanfare", "Lounge", "Ambient",
  "Cosmic", "BossaNova", "Downtempo", "NuMetal", "NuBallad", "Trap", "Melodic", "EpicScore", "SciFi" };
static int gn_kind(int style) { return style >= 0 && style < ST_COUNT && ST_SHORT[style][0] ? style : GN_GROOVE; }
/* the next number (24 Nov): one past the highest among your saved grooves of that name (and the one playing) – a
   groove you never kept takes no number. (take: kept for the callers; nothing is counted any more) */
static int gname_num(const char *nm, const char *pre)
{
  int n = 0; while (pre[n]) { if (nm[n] != pre[n]) return 0; n++; }
  int v = 0, d = 0; while (nm[n] >= '0' && nm[n] <= '9' && d < 4) { v = v * 10 + nm[n] - '0'; n++; d++; }
  return d && !nm[n] ? v : 0;
}
static void gname_next(char *o, int take, int kind)
{
  (void)take;
  const char *pre = kind == GN_GROOVE || kind == GN_SONG ? "Groove" : ST_SHORT[kind];
  int hi = 0;
  if (!ss_info_ok) ss_info_load();
  for (int s = 1; s < SS_SLOTS; s++) if (gs_ok(s) && ss_info[s].ok == 1) { int v = gname_num(ss_info[s].name, pre); if (v > hi) hi = v; }
  { char cur[16]; int k = 0; for (; k < 14 && PUB.gname[k]; k++) cur[k] = PUB.gname[k]; cur[k] = 0;
    int v = gname_num(cur, pre); if (v > hi) hi = v; }
  int k = hi % 999 + 1, n = 0;
  for (const char *q = pre; *q; q++) o[n++] = *q;
  o[n++] = (char)('0' + k / 100); o[n++] = (char)('0' + k / 10 % 10); o[n++] = (char)('0' + k % 10); o[n] = 0;
}
/* a groove saved without a name gets one (of_session.h): its style's, else Groove */
static void gname_default(void) { char b[NM_LEN + 1]; int s1 = PUB.style1; gname_next(b, 1, gn_kind(s1 >= 1 && s1 <= ST_COUNT ? s1 - 1 : -1)); gname_send(b); }
/* STEP BY STEP (24 Nov): the name after the style – once built, the page proposes the style's (NuMetal001 …) */
#define NM_AFTER -2
static int nm_kind;
static void nm_open_after(int style)
{
  memset(nm_buf, 0, sizeof nm_buf);
  nm_kind = gn_kind(style); gname_next(nm_buf, 0, nm_kind);
  nm_len = (int)strlen(nm_buf); nm_lower = 0;
  nm_then = NM_AFTER; nm_back = PG_MAIN; nm_key = NM_DONE;
  u_page = PG_NAME;
}

static void nm_open(int then)
{
  memset(nm_buf, 0, sizeof nm_buf);
  if (then >= 0) {                                       /* a new groove: Groove001, Song001 … (the next number) */
    gname_next(nm_buf, 0, then == SP_SONG ? GN_SONG : GN_GROOVE);
    nm_lower = 0;
  } else {                                               /* a rename: as it is */
    for (int i = 0; i < NM_LEN && PUB.gname[i]; i++) nm_buf[i] = PUB.gname[i];
  }
  nm_len = (int)strlen(nm_buf);
  nm_then = then; nm_back = u_page; nm_key = NM_DONE;   /* (on DONE: a push takes the name as it is) */
  u_page = PG_NAME;
}

static void nm_done(void)
{
  while (nm_len > 0 && nm_buf[nm_len - 1] == ' ') nm_buf[--nm_len] = 0;   /* (no spaces at the end) */
  if (nm_then >= 0) {
    int kind = nm_then == SP_SONG ? GN_SONG : GN_GROOVE;
    char t[NM_LEN + 1]; gname_next(t, 0, kind);
    if (!strcmp(t, nm_buf)) gname_next(t, 1, kind);     /* (taken as proposed: the number counts on) */
    memcpy(u_gname_next, nm_buf, sizeof u_gname_next); u_gname_pend = 1;
    int then = nm_then; nm_then = -1;
    u_page = PG_START;
    sp_do(then);                                         /* the groove itself (its name goes with it, gname_flush) */
    gname_flush();
  } else if (nm_then == NM_AFTER) {                      /* STEP BY STEP, built: its name */
    char t[NM_LEN + 1]; gname_next(t, 0, nm_kind);
    if (!strcmp(t, nm_buf)) gname_next(t, 1, nm_kind);
    if (nm_len) gname_send(nm_buf);
    nm_then = -1; go_home();
  } else {
    gname_send(nm_buf);
    u_page = nm_back;
  }
}

static int name_event(const vibe_event *e)
{
  int nk = NM_ROWS * NM_COLS;
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_DATA || e->id == VE_1) { nm_key = ((nm_key + d) % nk + nk) % nk; if (nm_key == NM_DONE + 1) nm_key = d > 0 ? 0 : NM_DONE; }
    else if (e->id == VE_2) { nm_key = ((nm_key + d * NM_COLS) % nk + nk) % nk; if (nm_key == NM_DONE + 1) nm_key = NM_DONE; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (!e->down) return 1;
  switch (e->id) {
  /* Mk1: DATA, KNOB 1 (KNOB 2 by rows) */
  case VB_LEFT: nm_key = (nm_key + nk - 1) % nk; if (nm_key == NM_DONE + 1) nm_key = NM_DONE; return 1;
  case VB_RIGHT: nm_key =   /* Mk1: as above */  (nm_key + 1) % nk; if (nm_key == NM_DONE + 1) nm_key = 0; return 1;
  case VB_ENTER: case VB_DATA_PUSH: if (nm_key == NM_DONE) { nm_done(); return 1; }
    if (nm_len < NM_LEN) { nm_buf[nm_len++] = nm_char(nm_key); nm_buf[nm_len] = 0; } return 1;
  case VB_F1: if (nm_len > 0) nm_buf[--nm_len] = 0; return 1;
  case VB_F2: if (nm_len > 0 && nm_len < NM_LEN) { nm_buf[nm_len++] = ' '; nm_buf[nm_len] = 0; } return 1;
  case VB_F3: nm_lower = !nm_lower; return 1;
  case VB_F5: memset(nm_buf, 0, sizeof nm_buf); nm_len = 0; return 1;
  case VB_F6: nm_done(); return 1;
  case VB_RETURN: if (nm_then == NM_AFTER) { nm_then = -1; go_home(); return 1; }   /* (no name now: SAVE gives it the style's) */
    u_page = nm_then >= 0 ? PG_START : nm_back; nm_then = -1; return 1;
  default: return 0;
  }
}

static void draw_name(void)
{
  vg_text(nm_then >= 0 || nm_then == NM_AFTER ? "NAME YOUR GROOVE" : "THE GROOVE'S NAME", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_rect(4, 50, 472, 54, PANEL);
  int w = vg_text(nm_len ? nm_buf : " ", 20, 56, VG_BIG, nm_len ? FOAM : FAINT, VG_LEFT);
  if (!nm_len) w = 0;
  if (nm_len < NM_LEN && (vibe_frames() / (uint64_t)(SR / 2)) % 2 == 0) vg_rect(22 + w, 60, 3, 36, TEAL);   /* the cursor, blinking */
  { char c[8]; vg_itoa(nm_len, c); int n = (int)strlen(c); c[n++] = '/'; c[n++] = '1'; c[n++] = '3'; c[n] = 0;
    vg_text(c, 466, 86, VG_SMALL, DIM, VG_RIGHT); }
  for (int r = 0; r < NM_ROWS; r++) for (int k = 0; k < NM_COLS; k++) {
    int i = r * NM_COLS + k, x = 12 + k * 46, y = 112 + r * 42, sel = i == nm_key;
    if (i == NM_DONE + 1) continue;
    if (i == NM_DONE) { vg_round(x, y, 90, 38, 4, sel ? TEAL : PANEL2); vg_text("DONE", x + 45, y + 8, VG_BOLD, sel ? BG : FOAM, VG_CENTER); continue; }   /* (wide: two keys) */
    vg_round(x, y, 44, 38, 4, sel ? TEAL : PANEL2);
    char s[2] = { nm_char(i), 0 };
    vg_text(s, x + 22, y + 4, VG_BIG, sel ? BG : FOAM, VG_CENTER);
  }
  static const char *const F[6] = { "DELETE", "SPACE", "abc", 0, "CLEAR", "DONE" };
  static const char *const F2[6] = { "DELETE", "SPACE", "ABC", 0, "CLEAR", "DONE" };
  fkeys(nm_lower ? F2 : F, 0);
}

#endif
