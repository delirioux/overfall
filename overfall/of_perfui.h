/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the LIVE page (23 Nov): what you do live, on the pads – the map is drawn here (of_ui.h has the pads,
 * of_dropfill.h the sound). F1 DRUMS, F2 BAND, F3 SCENES (or < >); knob 1 FADE (CUT .. 2 BARS), knob 2 BUILD (how hard
 * it rises), knob 3 the lane THE LANE fades; F6 or RETURN home. Without pads (the VIBE Box, 24 Nov): DATA picks a row,
 * K1-K4 play its four – held as a pad is held.
 */
#ifndef OF_PERFUI_H
#define OF_PERFUI_H

static const char *const LV_FADE_NAME[5] = { "CUT", "1 BEAT", "2 BEATS", "1 BAR", "2 BARS" };

static void lv_lane_step(int d)                          /* THE LANE: the next lane, as DATA on HOME */
{
  int list[OF_LAYERS], n = active_list(list), at = -1;
  if (!n) return;
  for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
  at = at < 0 ? 0 : at + d; if (at < 0) at = 0; if (at >= n) at = n - 1;
  u_sel = list[at]; u_song = 0;
}

static int perf_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_1) { lv_fade += d; if (lv_fade < 0) lv_fade = 0; if (lv_fade > 4) lv_fade = 4; return 1; }
    if (e->id == VE_2) { lv_build += d * 5; if (lv_build < 0) lv_build = 0; if (lv_build > 100) lv_build = 100; return 1; }
    if (e->id == VE_3) { lv_lane_step(d); return 1; }
    if (e->id == VE_DATA) { lv_row += wl(d) > 0 ? 1 : -1; if (lv_row < 0) lv_row = 0; if (lv_row > 3) lv_row = 3; return 1; }   /* (the row K1-K4 play) */
    return e->id == VE_4;
  }
  if (e->type == VIBE_EV_BUTTON && e->id >= VB_K1 && e->id <= VB_K4) { df_pad(lv_row * 4 + (e->id - VB_K1), e->down, 0.9f); return 1; }   /* K1-K4: the row's four, as pads */
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_K5 || e->id == VB_K6)) return 1;
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: lv_bank = 0; return 1;
  case VB_F2: lv_bank = 1; return 1;
  case VB_F3: lv_bank = 2; return 1;
  case VB_F6: go_home(); return 1;
  case VB_F4: case VB_F5: case VB_ENTER: case VB_DATA_PUSH: return 1;
  default: return 0;
  }
}

static void draw_perf(void)
{
  int b = lv_bank % 3;
  static const char *const BN[3] = { "DRUMS", "BAND", "SCENES" };
  int tx = 12 + vg_text("LIVE", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 10;
  vg_text(BN[b], tx, 31, VG_BOLD, LV_COL[b][0], VG_LEFT);
  vg_text("DATA: THE ROW K1-K4 PLAY", 470, 31, VG_SMALL, FAINT, VG_RIGHT);
  for (int p = 0; p < 16; p++) {
    uint32_t c = LV_COL[b][p / 4];
    int x = 6 + (p % 4) * 118, y = 52 + (p / 4) * 46, h = df_held[p] || df_lit(p), row = p / 4 == lv_row;
    vg_round(x, y, 114, 43, 4, h ? c : row ? SELBG : PANEL2);
    vg_rect(x, y, 114, 3, c);
    char nm[16], kb[4] = { 'K', (char)('1' + p % 4), 0, 0 };
    const char *name, *sub;
    if (b == 2) {                                        /* SCENES: the patterns */
      int k = 0; for (const char *q = "SCENE "; *q; q++) nm[k++] = *q; if (p + 1 >= 10) nm[k++] = '1'; nm[k++] = (char)('0' + (p + 1) % 10); nm[k] = 0;
      name = nm; sub = PUB.pt_cue == p ? "NEXT BAR" : (PUB.pt_cur == p && PUB.pt_mode != PT_FREE) ? "PLAYING" : pt_used(p) ? "SAVED" : "EMPTY";   /* (tap: plays it, or saves; held: saves over) */
    } else {
      const of_lvpad *d = &LV_PAD[b][p];
      name = d->name; sub = d->sub;
      if (d->kind == LK_FADE && d->arg == 0 && !u_song && PUB.role[u_sel]) sub = ROLE_NAME[PUB.role[u_sel] % R_COUNT];   /* (THE LANE: which) */
    }
    vg_text(name, x + 57, y + 6, VG_BOLD, h ? BG : FOAM, VG_CENTER);
    of_text_fit(sub, x + 57, y + 25, VG_SMALL, h ? BG : DIM, VG_CENTER, 108);
    if (row) vg_text(kb, x + 6, y + 6, VG_SMALL, h ? BG : c, VG_LEFT);   /* (the K key that plays it) */
  }
  static char kv[4][16];
  { const char *q = LV_FADE_NAME[lv_fade % 5]; int n = 0; while (*q) kv[0][n++] = *q++; kv[0][n] = 0; }
  vg_itoa(lv_build, kv[1]); { int n = (int)strlen(kv[1]); kv[1][n++] = ' '; kv[1][n++] = '%'; kv[1][n] = 0; }
  if (!u_song && PUB.role[u_sel]) { kv[2][0] = (char)('0' + (u_sel + 1) / 10); kv[2][1] = (char)('0' + (u_sel + 1) % 10); kv[2][2] = ' ';
    int n = 3; for (const char *q = ROLE_NAME[PUB.role[u_sel] % R_COUNT]; *q && n < 15; q++) kv[2][n++] = *q; kv[2][n] = 0; }
  else { kv[2][0] = '-'; kv[2][1] = 0; }
  kv[3][0] = 0;
  const char *K[4] = { "FADE", "BUILD", "THE LANE", "" }, *Vv[4] = { kv[0], kv[1], kv[2], kv[3] };
  knobs4(K, Vv, 0);
  static const char *const F[6] = { "DRUMS", "BAND", "SCENES", 0, 0, "BACK" };
  fkeys(F, 1 << b);
}

#endif
