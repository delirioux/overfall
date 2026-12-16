/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the TIMELINE (GROOVE lane, the tab after PATTERNS): the whole groove before your eyes, pattern after
 * pattern in one long line. On top the sequence's slots (as long as each plays), under it a row per layer with what it
 * plays in every bar (dark: it rests there). The playhead runs along; the cursor (DATA inside the tab, knobs 1 and 2)
 * picks a place.
 *
 *   KNOBS  1 the cursor by slot, 2 the cursor by bar, 3 the layer, 4 -
 *   F1 START (to the top)  F2 << (the slot before)  F3 >> (the next slot)  F4 GO HERE (from the cursor, at the next bar
 *   line; stopped: PLAY starts there)  F5 EDIT (that pattern loops from the cursor's bar, the layer's SEQ opens there:
 *   change a note, it sticks)  F6 PLAY SEQ (the sequence on from the cursor)
 *   PLAY: on from where it stopped; STOP: pause, again: back to the top.
 */
#ifndef OF_TLINEUI_H
#define OF_TLINEUI_H

#define TL_MAXB 512                      /* bars shown (a longer groove: the rest off the end) */
static int tl_cur;                       /* the cursor: the groove's bar */
static int tl_layer;                     /* the layer for EDIT */
static uint8_t tl_d[OF_LAYERS][TL_MAXB]; /* per layer and bar: notes (0 none, 255 rests in its section) */
static uint8_t tl_used[OF_LAYERS], tl_role[OF_LAYERS];
static int tl_nb;                        /* the groove's bars */
static uint64_t tl_at;                   /* when tl_d was worked out */

/* the groove's bar where slot s starts; s == SG.n: the total */
static int tl_slot_bar(int s)
{
  VIBE_ACQUIRE();
  int b = 0;
  for (int i = 0; i < s && i < SG.n; i++) { const of_pat *p = &PT[SG.s[i].pat % PT_N]; if (p->used) b += (p->bars ? p->bars : OF_BARS) * (SG.s[i].reps ? SG.s[i].reps : 1); }
  return b;
}
/* the slot a groove bar is in, and how far into it */
static int tl_slot_of(int bar, int *off)
{
  VIBE_ACQUIRE();
  int b = 0;
  for (int i = 0; i < SG.n; i++) {
    const of_pat *p = &PT[SG.s[i].pat % PT_N]; if (!p->used) continue;
    int len = (p->bars ? p->bars : OF_BARS) * (SG.s[i].reps ? SG.s[i].reps : 1);
    if (bar < b + len) { *off = bar - b; return i; }
    b += len;
  }
  *off = 0; return SG.n ? SG.n - 1 : -1;
}
/* the playhead's bar in the groove (-1: no sequence playing) */
static int tl_play_bar(void)
{
  if (PUB.pt_mode != PT_SONG) return -1;
  int s = PUB.sg_slot, k; { VIBE_ACQUIRE(); if (s >= SG.n) return -1; k = SG.s[s].pat % PT_N; }
  int pb; { VIBE_ACQUIRE(); pb = PT[k].bars ? PT[k].bars : OF_BARS; }
  return tl_slot_bar(s) + PUB.sg_rep * pb + PUB.pt_bar;
}

/* what every layer plays in every bar (a few times a second is plenty) */
static void tl_work(void)
{
  if (vibe_frames() - tl_at < (uint64_t)(SR / 4) && tl_at) return;
  tl_at = vibe_frames();
  memset(tl_used, 0, sizeof tl_used);
  VIBE_ACQUIRE();
  int b = 0;
  for (int s = 0; s < SG.n && b < TL_MAXB; s++) {
    const of_pat *p = &PT[SG.s[s].pat % PT_N]; if (!p->used) continue;
    int pb = p->bars ? p->bars : OF_BARS, reps = SG.s[s].reps ? SG.s[s].reps : 1;
    uint16_t roles = p->sect < SC_COUNT ? sect_roles(p->sect) : 0xFFFF;
    for (int i = 0; i < OF_LAYERS; i++) {
      const of_layer *ly = &p->L[i];
      if (ly->role) { tl_used[i] = 1; tl_role[i] = ly->role; }
    }
    for (int r = 0; r < reps; r++) for (int bar = 0; bar < pb && b < TL_MAXB; bar++, b++)
      for (int i = 0; i < OF_LAYERS; i++) {
        const of_layer *ly = &p->L[i];
        if (!ly->role || ly->role == R_INPUT) { tl_d[i][b] = 0; continue; }
        if (ly->mute || (ly->role < R_TAKE && !(roles & RB2(ly->role)))) { tl_d[i][b] = 255; continue; }
        if (ly->role >= R_TAKE) { tl_d[i][b] = 8; continue; }   /* (a take, a loop: it plays along) */
        int spb = ly_spb(ly), lb = ly->bars >= 1 && ly->bars <= ly_maxbars(ly) ? ly->bars : OF_BARS, at = (bar % lb) * spb, n = 0;
        for (int st = 0; st < spb && at + st < RT_STEPS_MAX; st++) n += ly->part[at + st].n ? 1 : 0;
        if (spb > OF_STEPS) n = n * OF_STEPS / spb;      /* (as busy as sixteen steps) */
        tl_d[i][b] = (uint8_t)n;
      }
  }
  tl_nb = b;
  if (tl_cur >= tl_nb) tl_cur = tl_nb ? tl_nb - 1 : 0;
  if (!tl_used[tl_layer]) for (int i = 0; i < OF_LAYERS; i++) if (tl_used[i]) { tl_layer = i; break; }
}

static void tl_locate(int bar, int hold)
{
  int off, s = tl_slot_of(bar, &off);
  if (s < 0) return;
  cmd_send(C_PAT, 0, PO_LOCATE, (uint8_t)s, (float)(off + (hold ? 4096 : 0)));
}

static int tline_event(const vibe_event *e)
{
  tl_work();
  int nb = tl_nb;
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_DATA || e->id == VE_2) { tl_cur += d; }
    else if (e->id == VE_1) {                            /* by slot: to its start */
      int off, s = tl_slot_of(tl_cur, &off);
      if (d < 0 && off) s++;
      s += d; if (s < 0) s = 0; if (s >= sg_n()) s = sg_n() - 1;
      tl_cur = tl_slot_bar(s);
    }
    else if (e->id == VE_3) { int i = tl_layer; do { i = (i + d + OF_LAYERS) % OF_LAYERS; } while (!tl_used[i] && i != tl_layer); tl_layer = i; }
    if (tl_cur >= nb) tl_cur = nb - 1;
    if (tl_cur < 0) tl_cur = 0;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (!sg_n() && e->id >= VB_F1 && e->id <= VB_F6) { toast("NO SEQUENCE YET: PATTERNS, F6 KEEP"); return 1; }
  switch (e->id) {
  case VB_F1: tl_cur = 0; tl_locate(0, 0); toast(u_playing ? "TO THE START, FROM THE NEXT BAR" : "AT THE START: PLAY"); return 1;
  case VB_F2: case VB_F3: {                             /* the slot before (or this one's start) / the next */
    int pb = tl_play_bar(), at = pb >= 0 ? pb : tl_cur, off, s = tl_slot_of(at, &off);
    if (e->id == VB_F2) { if (off < 2 && s > 0) s--; } else if (s < sg_n() - 1) s++;
    tl_cur = tl_slot_bar(s); tl_locate(tl_cur, 0);
    return 1; }
  case VB_F4: tl_locate(tl_cur, 0); toast(u_playing ? "FROM THE CURSOR, AT THE NEXT BAR" : "FROM THE CURSOR: PLAY"); return 1;
  case VB_F5: {                                          /* EDIT: the pattern there loops, the layer's SEQ at that bar */
    if (!tl_used[tl_layer]) return 1;
    int off, s = tl_slot_of(tl_cur, &off), k = slot_pat(s);
    if (k < 0) return 1;
    int pb, lb; { VIBE_ACQUIRE(); pb = PT[k].bars ? PT[k].bars : OF_BARS; lb = PT[k].L[tl_layer].bars ? PT[k].L[tl_layer].bars : OF_BARS; }
    tl_locate(tl_cur, 1);
    u_sel = tl_layer; u_song = 0; sq_tab = 0; sq_bar = (off % pb) % lb;
    u_page = PG_SEQ;
    pt_say("PATTERN ", k, ": CHANGE IT, IT STICKS");
    return 1; }
  case VB_F6:
    tl_locate(tl_cur, 0);
    if (!PUB.playing) ln_play(1);
    if (!u_playing) { u_playing = 1; cmd_send(C_PLAY, 0, 1, 0, 0.0f); }
    toast("THE SEQUENCE PLAYS FROM THE CURSOR");
    return 1;
  default: return 0;
  }
}

static void draw_tline(void)
{
  tl_work();
  char b[48];
  int nb = tl_nb;
  if (!nb) {
    vg_text("NO SEQUENCE YET", 240, 120, VG_BOLD, DIM, VG_CENTER);
    of_text_fit("PATTERNS: F6 KEEP MAKES THE FIRST, NEXT THE ONES AFTER IT", 240, 146, VG_SMALL, FAINT, VG_CENTER, 440);
    return;
  }
  const int X0 = 58, W = 416;
  #define TLX(bar) (X0 + (int)((long)(bar) * W / nb))
  /* the slots */
  int n = sg_n(), y0 = 52;
  int pbar = tl_play_bar(), cs, coff; cs = tl_slot_of(tl_cur, &coff);
  for (int s = 0; s < n; s++) {
    int a = tl_slot_bar(s), z = tl_slot_bar(s + 1); if (a >= nb) break; if (z > nb) z = nb;
    int k = slot_pat(s), sect, mine; { VIBE_ACQUIRE(); sect = PT[k].sect; mine = !(PT[k]._r & 0x80); }
    int on = pbar >= a && pbar < z;
    int x = TLX(a), w = TLX(z) - x - 1; if (w < 1) w = 1;
    vg_rect(x, y0, w, 16, on ? SONG_COL : mine ? 0x3A2F5A : s == cs ? 0x6A3C12 : SONG_DK);
    if (w > 26) of_text_fit(sect < SC_COUNT ? SECT_NAME[sect] : "LOOP", x + 3, y0 + 2, VG_SMALL, on ? 0x070D12 : TEXT2, VG_LEFT, w - 5);
  }
  vg_text("SLOTS", 8, y0 + 2, VG_SMALL, FAINT, VG_LEFT);
  /* the layers */
  int rows = 0; for (int i = 0; i < OF_LAYERS; i++) if (tl_used[i]) rows++;
  int ly0 = 74, avail = 156, rh = rows ? avail / rows : 16; if (rh > 20) rh = 20; if (rh < 9) rh = 9;
  int y = ly0;
  for (int i = 0; i < OF_LAYERS && y + rh <= ly0 + avail + 2; i++) {
    if (!tl_used[i]) continue;
    uint32_t rc = ROLE_COLOUR[tl_role[i] % R_COUNT];
    int sel = i == tl_layer;
    if (sel) vg_rect(4, y, 472, rh - 1, PANEL2);
    of_text_fit(ROLE_NAME[tl_role[i] % R_COUNT], 8, y + (rh - 12) / 2, VG_SMALL, sel ? FOAM : DIM, VG_LEFT, 48);
    for (int bar = 0; bar < nb; bar++) {
      int v = tl_d[i][bar], x = TLX(bar), w = TLX(bar + 1) - x - (nb < 120 ? 1 : 0); if (w < 1) w = 1;
      if (v == 255) { vg_rect(x, y + rh / 2, w, 1, LINE); continue; }
      if (!v) continue;
      int h = 3 + (rh - 6) * (v > 12 ? 12 : v) / 12;      /* busier: taller */
      vg_rect(x, y + (rh - 1 - h) / 2, w, h, sel ? rc : (rc & 0xFEFEFE) >> 1);
    }
    y += rh;
  }
  /* the cursor and the playhead */
  { int x = TLX(tl_cur), w = TLX(tl_cur + 1) - x; if (w < 2) w = 2; vg_frame(x, y0 - 1, w, y - y0 + 2, 1, WARN); }
  if (pbar >= 0 && pbar < nb) {
    int st = PUB.step < 0 ? 0 : PUB.step % g_bl;
    int x = X0 + (int)(((long)pbar * g_bl + st) * W / ((long)nb * g_bl));
    vg_rect(x, y0 - 2, 2, y - y0 + 4, FOAM);
  }
  #undef TLX
  /* the knobs, the keys */
  static char v1[24], v2[16], v3[16], v4[16];
  { int k = slot_pat(cs), sect; { VIBE_ACQUIRE(); sect = k >= 0 ? PT[k].sect : 255; }
    int q = 0; v1[q++] = 'P'; v1[q++] = (char)('0' + (k + 1) / 10); v1[q++] = (char)('0' + (k + 1) % 10); v1[q++] = ' ';
    for (const char *t = sect < SC_COUNT ? SECT_NAME[sect] : "LOOP"; *t && q < 20; t++) v1[q++] = *t; v1[q] = 0; }
  { vg_itoa(tl_cur + 1, v2); int q = (int)strlen(v2); v2[q++] = '/'; vg_itoa(nb, v2 + q); }
  { const char *t = ROLE_NAME[tl_role[tl_layer] % R_COUNT]; int q = 0; while (*t && q < 14) v3[q++] = *t++; v3[q] = 0; }
  { float sec = PUB.pt_mode == PT_SONG && SG.n ? sg_secs(tl_cur, 0) : (PUB.bpm > 0.0f ? tl_cur * (g_bl / 4.0f) * 60.0f / PUB.bpm : 0.0f); int m = (int)(sec / 60.0f), ss = (int)sec - m * 60;
    vg_itoa(m, v4); int q = (int)strlen(v4); v4[q++] = ':'; v4[q++] = (char)('0' + ss / 10); v4[q++] = (char)('0' + ss % 10); v4[q] = 0; }
  const char *K[4] = { "SLOT", "BAR", "TRACK", "AT" }, *Vv[4] = { v1, v2, v3, v4 };
  knobs4(K, Vv, 0x7);
  static const char *const F[6] = { "START", "<<", ">>", "GO HERE", "EDIT", "PLAY SEQ" };
  fkeys(F, 0);
  (void)b;
}

#endif
