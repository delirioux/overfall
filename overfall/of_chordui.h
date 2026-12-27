/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the CHORDS page (SHIFT + F5, MENU > NOW PLAYING > CHORDS): the chord progression by hand. A chord per bar,
 * 4, 8 or 16 bars: the key's own (I-VII, the scale gives each its kind) or one from outside it (bII, bIII, #IV, bVI,
 * bVII...), with its kind and its extension (Ebm11, E7, Abmaj7). Once you change it it is yours (LOCK lit): the composer
 * no longer writes new ones, a song form plays it in every section, the layers follow from the next bar – a chord from
 * outside the scale brings its own notes to every part.
 *
 *   DATA  the bar      KNOB 1 its chord (the key's I-VII, then the roots outside it)
 *   KNOB 2 KIND (as the key, major, minor, dominant, diminished, sus4)   KNOB 3 EXTENSION (7th, 9th, 11th, 13th, add9)
 *   KNOB 4 the slot for SAVE / LOAD
 *   PADS 1-7  the key's chord I-VII into the bar     PADS 9-13  a root outside the key (major); the bar stays picked
 *   F1 LOCK  F2 SAVE  F3 LOAD  F4 BARS (4 / 8 / 16; SHIFT: COPY bars 1-4 over the rest)  F5 NEW (an idea)  F6 back
 * SEVENTHS and CHORD COLOUR (how often the composer reaches outside the scale): the GROOVE lane's FORM tab.
 */
#ifndef OF_CHORDUI_H
#define OF_CHORDUI_H

#define PBK_N 16
static void chord_name(int deg, int seventh, char *out);
static void bar_name(int bar, char *out);    /* (of_ui.h) */
static void bar_roman(int bar, char *out);
static void roman_in_key(int semi, int kind, char *out);   /* (of_ui.h) */
typedef struct { uint8_t used, len, sev, _r; uint8_t prog[OF_MAXBARS]; char name[12]; } of_progbank1;   /* (before colour) */
typedef struct { uint8_t used, len, sev, _r; uint8_t prog[OF_MAXBARS], hx[OF_MAXBARS], hq[OF_MAXBARS]; char name[12]; } of_progbank;
static of_progbank PBK[PBK_N];
static int ch_bar, ch_slot;

static void pbk_load(void)
{
  if (vibe_store_read("progs2", PBK, sizeof PBK) == (int)sizeof PBK) return;
  memset(PBK, 0, sizeof PBK);
  static of_progbank1 old[PBK_N];                        /* the banks from before colour: kept */
  if (vibe_store_read("progs", old, sizeof old) == (int)sizeof old)
    for (int i = 0; i < PBK_N; i++) { PBK[i].used = old[i].used; PBK[i].len = old[i].len; PBK[i].sev = old[i].sev; memcpy(PBK[i].prog, old[i].prog, OF_MAXBARS); memcpy(PBK[i].name, old[i].name, 12); }
}
static void pbk_save(void) { vibe_store_write("progs2", PBK, sizeof PBK); }

static const char *const ROMAN[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };

static void ch_send(int op, int bar, float v) { cmd_send(C_PROG, 0, (uint8_t)op, (uint8_t)bar, v); }

static void ch_set(int bar, int deg)
{
  ch_send(PO2_SET, bar, (float)deg);
  PUB.prog[bar % OF_MAXBARS] = (uint8_t)deg; PUB.puser = 1;     /* (shown at once; the audio flow says the same soon) */
}

/* the chords knob 1 walks: the key's seven, then the roots outside it (as semitones above the key, + 100) */
static int ch_list(int *out)
{
  const int8_t *sc = SCALE[PUB.scale % S_COUNT]; int n = 0;
  for (int d = 0; d < 7; d++) out[n++] = d;
  for (int s = 1; s < 12; s++) { int in = 0; for (int d = 0; d < 7; d++) if (sc[d] == s) in = 1; if (!in) out[n++] = 100 + s; }
  return n;
}
static int ch_now(int bar) { return PUB.hx[bar] ? 100 + PUB.hx[bar] - 1 : PUB.prog[bar] % 7; }
/* turning a chord (24 Nov): the list knob 1 walks shows while you turn – the key's I-VII, then the roots outside it */
static int u_cpop_bar = -1;
static uint64_t u_cpop_until;
static void ch_item_name(int item, char *rn, char *nm)   /* "vi" "Am" / "bVI" "Ab" */
{
  const int8_t *sc = SCALE[PUB.scale % S_COUNT];
  if (item < 100) {
    int d = item % 7, r = sc[d], t = (sc[(d + 2) % 7] - r + 12) % 12, f = (sc[(d + 4) % 7] - r + 12) % 12;
    roman_in_key(r, f == 6 ? CQ_DIM : t == 3 ? CQ_MIN : CQ_MAJ, rn);
    chord_name(d, 0, nm);
  } else {
    int s = (item - 100) % 12, n = 0;
    roman_in_key(s, CQ_MAJ, rn);
    for (const char *q = NOTE_NAME[(PUB.root + s) % 12]; *q; q++) nm[n++] = *q; nm[n] = 0;
  }
}
static void draw_cpop(void)
{
  int lst[16], n = ch_list(lst), at = 0, now = ch_now(u_cpop_bar);
  for (int i = 0; i < n; i++) if (lst[i] == now) at = i;
  enum { ROWS = 6, RH = 25, Y0 = 77 };
  vg_rect(6, 50, 468, 184, PANEL);
  { char t[24]; const char *q = "CHORD "; int k = 0; while (*q) t[k++] = *q++; vg_itoa(u_cpop_bar + 1, t + k);
    vg_text(t, 16, 55, VG_SMALL, TEAL, VG_LEFT); }
  vg_text("THE KEY'S FIRST, THEN FROM OUTSIDE IT", 240, 55, VG_SMALL, DIM, VG_CENTER);
  { char b[12]; vg_itoa(at + 1, b); int k = (int)strlen(b); b[k++] = ' '; b[k++] = '/'; b[k++] = ' '; vg_itoa(n, b + k); vg_text(b, 464, 55, VG_SMALL, DIM, VG_RIGHT); }
  int top = at - ROWS / 2; if (top > n - ROWS) top = n - ROWS; if (top < 0) top = 0;
  for (int r = 0; r < ROWS && top + r < n; r++) {
    int i = top + r, y = Y0 + r * RH, sel = i == at, out = lst[i] >= 100;
    char rn[8], nm[16]; ch_item_name(lst[i], rn, nm);
    if (sel) { vg_rect(8, y, 462, RH - 1, PANEL2); vg_rect(8, y, 3, RH - 1, TEAL); }
    vg_text(rn, 22, y + 3, OF_SEL(VG_MED, sel), out ? VIOLET : sel ? FOAM : TEXT2, VG_LEFT);   /* (from outside the key: violet, as the bars) */
    vg_text(nm, 120, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    if (i == 7) vg_rect(14, y - 1, 450, 1, LINE);       /* (where the key ends) */
  }
  if (n > ROWS) { int h = ROWS * RH * ROWS / n, y = Y0 + ROWS * RH * top / n; vg_rect(469, Y0, 2, ROWS * RH, LINE); vg_rect(469, y, 2, h < 6 ? 6 : h, DIM); }
}
static void ch_col(int bar, int x, int q)
{
  ch_send(PO2_COL, bar, (float)(x | q << 8));
  PUB.hx[bar % OF_MAXBARS] = (uint8_t)x; PUB.hq[bar % OF_MAXBARS] = (uint8_t)q; PUB.puser = 1;
}
static void ch_pick(int bar, int item)                   /* a degree, or a root outside the key (major) */
{
  int e = PUB.hq[bar % OF_MAXBARS] & 0xF0;
  if (item < 100) { ch_set(bar, item); PUB.hx[bar % OF_MAXBARS] = 0; PUB.hq[bar % OF_MAXBARS] = (uint8_t)e; }
  else ch_col(bar, item - 100 + 1, CQ_MAJ | e);
}

static int chords_event(const vibe_event *e)
{
  if (PUB.free && ((e->type == VIBE_EV_BUTTON && e->down && e->id != VB_DATA_PUSH && e->id != VB_HOME && e->id != VB_RETURN && e->id != VB_SHIFT)
                   || (e->type == VIBE_EV_ENCODER && e->id != VE_DATA) || e->type == VIBE_EV_PAD)) {   /* FREE (28 Nov): nothing to edit */
    if (e->type != VIBE_EV_ENCODER || e->value) toast("FREE: NO CHORDS – KEY F1 TURNS FREE OFF");
    return 1;
  }
  int L = PUB.plen == 8 || PUB.plen == 16 ? PUB.plen : 4;
  if (ch_bar >= L) ch_bar = L - 1;
  if (e->type == VIBE_EV_PAD) {
    if (!e->down) return 1;
    if (e->id < 7) ch_pick(ch_bar, e->id);            /* I-VII into the bar picked (it stays picked: turn a knob for another bar) */
    else if (e->id >= 8 && e->id < 13) {                 /* the roots outside the key */
      int lst[16], n = ch_list(lst);
      if (7 + e->id - 8 < n) ch_pick(ch_bar, lst[7 + e->id - 8]);
    }
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    /* knobs 1-4: the chords of the four bars in view (turned: that bar is the one picked); SHIFT + knob 1 its KIND,
       2 its EXTENSION, 3 the row of four (8 or 16 bars), 4 the bank's slot (SAVE / LOAD). DATA turns the pages */
    if (e->id > VE_4) return 0;
    if (u_shift) {
      int b = ch_bar;
      if (e->id == VE_1) { int k = (PUB.hq[b] & 15) + d; if (k < 0) k = 0; if (k >= CQ_COUNT) k = CQ_COUNT - 1;
        if (!k && PUB.hx[b]) k = 1;                       /* (a root outside the key has no "as the key") */
        ch_col(b, PUB.hx[b], k | (PUB.hq[b] & 0xF0)); return 1; }
      if (e->id == VE_2) { int x = (PUB.hq[b] >> 4) + d; if (x < 0) x = 0; if (x >= CE_COUNT) x = CE_COUNT - 1;
        ch_col(b, PUB.hx[b], (PUB.hq[b] & 15) | x << 4); return 1; }
      if (e->id == VE_3) { int r = ch_bar / 4 + d, rows = L / 4; if (r < 0) r = 0; if (r >= rows) r = rows - 1; ch_bar = r * 4 + ch_bar % 4; return 1; }
      ch_slot = (ch_slot + PBK_N + d) % PBK_N; return 1;
    }
    { int b = (ch_bar / 4) * 4 + e->id; if (b >= L) return 1;
      ch_bar = b;
      int lst[16], n = ch_list(lst), at = 0, now = ch_now(b);
      for (int i = 0; i < n; i++) if (lst[i] == now) at = i;
      ch_pick(b, lst[(at + n + d) % n]);
      u_cpop_bar = b; u_cpop_until = vibe_frames() + (uint64_t)(SR * 1.5f);   /* (the list shows) */
      return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: ch_send(PO2_LOCK, 0, PUB.puser ? 0.0f : 1.0f); toast(PUB.puser ? "THE COMPOSER'S CHORDS AGAIN" : "YOUR CHORDS: NOTHING REWRITES THEM"); return 1;
  case VB_F2: {
    of_progbank *b = &PBK[ch_slot];
    b->len = (uint8_t)L; b->sev = PUB.seventh; for (int k = 0; k < OF_MAXBARS; k++) { b->prog[k] = PUB.prog[k]; b->hx[k] = PUB.hx[k]; b->hq[k] = PUB.hq[k]; }
    if (!b->used) { const char *a = "PROG"; int n = 0; while (*a) b->name[n++] = *a++; b->name[n++] = (char)('0' + (ch_slot + 1) / 10); b->name[n++] = (char)('0' + (ch_slot + 1) % 10); b->name[n] = 0; }
    b->used = 1; pbk_save();
    toast("SAVED"); return 1; }
  case VB_F3: {
    const of_progbank *b = &PBK[ch_slot];
    if (!b->used) { toast("NOTHING IN THIS SLOT"); return 1; }
    if (b->len != L) ch_send(PO2_LEN, 0, (float)b->len);
    for (int k = 0; k < b->len && k < OF_MAXBARS; k++) { ch_set(k, b->prog[k] % 7); if (b->hx[k] || b->hq[k]) ch_col(k, b->hx[k], b->hq[k]); }
    ch_send(PO2_SEV, 0, (float)(b->sev < CH_LV_N ? b->sev : 1));
    toast("LOADED: THE TRACKS FOLLOW FROM THE NEXT BAR"); return 1; }
  case VB_F4:
    if (u_shift) { if (L > 4) { ch_send(PO2_COPY, 0, 0.0f); toast("BARS 1-4 OVER THE REST"); } return 1; }
    ch_send(PO2_LEN, 0, (float)(L == 4 ? 8 : L == 8 ? 16 : 4)); return 1;   /* BARS: 4, 8, 16, 4... */
  case VB_F5: ch_send(PO2_NEW, 0, 0.0f); toast("A NEW PROGRESSION"); return 1;
  case VB_F6: if (ch_from_menu) u_page = PG_MENU; else go_home(); return 1;
  default: return 0;
  }
}

static void draw_chords(void)
{
  if (PUB.free) {
    vg_text("FREE", 240, 90, VG_BIG, WARN, VG_CENTER);
    vg_text("NO CHORD PROGRESSION: EVERY BAR THE KEY'S CHORD", 240, 130, VG_SMALL, TEXT2, VG_CENTER);
    vg_text("KEY PAGE, F1: FREE OFF – THEN THE CHORDS CAN BE EDITED", 240, 152, VG_SMALL, DIM, VG_CENTER);
    return;
  }
  int L = PUB.plen == 8 || PUB.plen == 16 ? PUB.plen : 4;
  if (ch_bar >= L) ch_bar = L - 1;
  int tx = 12 + vg_text("CHORDS", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  { char k[24]; int n = 0; const char *q = NOTE_NAME[PUB.root % 12]; while (*q) k[n++] = *q++; k[n++] = ' ';
    for (q = SCALE_NAME[PUB.scale % S_COUNT]; *q && n < 20; q++) k[n++] = *q; k[n] = 0;
    tx += vg_text(k, tx, 31, VG_SMALL, TEAL, VG_LEFT) + 12; }
  of_text_fit(PUB.puser ? "YOURS: NOTHING REWRITES THEM" : "THE COMPOSER'S: TURN ONE TO MAKE THEM YOURS", 472, 31, VG_SMALL, PUB.puser ? WARN : DIM, VG_RIGHT, 472 - tx);
  /* the bars: four a row */
  int rows = L / 4, ch = rows == 1 ? 120 : rows == 2 ? 86 : 44;
  int now = PUB.step >= 0 ? (PUB.step / g_bl) % L : -1;
  for (int b = 0; b < L; b++) {
    int x = 6 + (b % 4) * 117, y = 50 + (b / 4) * (ch + 4), w = 113;
    int sel = b == ch_bar, play = b == now;
    vg_round(x, y, w, ch, 5, sel ? PANEL2 : PANEL);       /* (27 Dec: the bar playing is a thin line under it, not a fill –
                                                           the one picked stays the one picked while the band plays) */
    if (sel) { vg_rect(x, y, w, 2, FOAM); vg_rect(x, y + ch - 2, w, 2, FOAM); }
    if (play) vg_rect(x + 8, y + ch + 1, w - 16, 2, TEAL);
    char t[16]; vg_itoa(b + 1, t);
    vg_text(t, x + 6, y + 4, VG_SMALL, sel ? FOAM : DIM, VG_LEFT);
    char rn[8]; bar_name(b, t); bar_roman(b, rn);
    uint32_t rc = PUB.hx[b] ? VIOLET : sel ? TEAL : DIM;  /* (from outside the key: violet) */
    if (ch >= 80) {
      of_text_fit(t, x + w / 2, y + ch / 2 - 16, VG_BIG, sel ? FOAM : TEXT2, VG_CENTER, w - 6);
      vg_text(rn, x + w / 2, y + ch / 2 + 12, VG_BOLD, rc, VG_CENTER);
    } else {
      of_text_fit(t, x + w / 2, y + 14, VG_MED, sel ? FOAM : TEXT2, VG_CENTER, w - 6);
      vg_text(rn, x + w - 6, y + 4, VG_SMALL, rc, VG_RIGHT);
    }
  }
  if (u_cpop_bar >= 0 && u_cpop_bar < L && vibe_frames() < u_cpop_until && !u_shift) draw_cpop();
  /* the knobs, the keys */
  static char kv[4][20];
  static char kn[4][12]; const char *K[4];
  if (u_shift) {                                         /* SHIFT: the picked bar's KIND, EXTENSION, the row, the slot */
    { const char *q = (PUB.hq[ch_bar] & 15) ? CQ_NAME[PUB.hq[ch_bar] & 15] : PUB.hx[ch_bar] ? "MAJOR" : CQ_NAME[0]; int n = 0; while (*q && n < 18) kv[0][n++] = *q++; kv[0][n] = 0; }
    { const char *q = CE_NAME[(PUB.hq[ch_bar] >> 4) % CE_COUNT]; int n = 0; while (*q) kv[1][n++] = *q++; kv[1][n] = 0; }
    { vg_itoa(ch_bar / 4 * 4 + 1, kv[2]); int n = (int)strlen(kv[2]); kv[2][n++] = '-'; vg_itoa(ch_bar / 4 * 4 + 4, kv[2] + n); }
    { const char *q = "SLOT "; int n = 0; while (*q) kv[3][n++] = *q++; vg_itoa(ch_slot + 1, kv[3] + n); }
    K[0] = "KIND"; K[1] = "EXTENSION"; K[2] = "BARS"; K[3] = "SAVE / LOAD";
  } else for (int i = 0; i < 4; i++) {                  /* the four chords in view */
    int b = ch_bar / 4 * 4 + i;
    { const char *q = "CHORD "; int n = 0; while (*q) kn[i][n++] = *q++; vg_itoa(b + 1, kn[i] + n); } K[i] = kn[i];
    if (b < L) bar_name(b, kv[i]); else { kv[i][0] = '-'; kv[i][1] = 0; }
  }
  const char *Vv[4] = { kv[0], kv[1], kv[2], kv[3] };
  knobs4(K, Vv, 0xF);
  char bl[12] = "BARS: "; vg_itoa(L, bl + 6);
  static char sv[16], ld[16];                            /* SAVE / LOAD the bank's slot (SHIFT + knob 4 picks it) */
  { const of_progbank *b = &PBK[ch_slot]; const char *q = "SAVE "; int n = 0; while (*q) sv[n++] = *q++; vg_itoa(ch_slot + 1, sv + n);
    q = b->used ? "LOAD " : "LOAD -"; n = 0; while (*q) ld[n++] = *q++; if (b->used) vg_itoa(ch_slot + 1, ld + n); else ld[n] = 0; }
  const char *F[6] = { "LOCK", sv, ld, u_shift ? "COPY 1-4" : bl, "NEW", "BACK" };
  fkeys(F, PUB.puser ? 1 : 0);
}

static void ch_leds(void)
{
  int lst[16], n = ch_list(lst), now = ch_now(ch_bar % OF_MAXBARS);
  for (int p = 0; p < 16; p++) {
    int item = p < 7 ? lst[p] : (p >= 8 && p < 13 && 7 + p - 8 < n) ? lst[7 + p - 8] : -1;
    if (item < 0) { vibe_led_pad(p, 0, 0.0f); continue; }
    vibe_led_pad(p, item == now ? FOAM : item >= 100 ? VIOLET : TEAL, item == now ? 1.0f : 0.3f);   /* the key's: teal, outside it: violet */
  }
}

#endif
