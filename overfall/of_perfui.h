/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the LIVE page (23 Nov; one map 25 Nov): what you do live, on the pads – four rows, one kind each: FILLS,
 * DROPS, MOVES, STUTTER (of_ui.h has the pads, of_dropfill.h the sound; SCENES: the pads' SCENE mode). Knob 1 FADE
 * (CUT .. 2 BARS); F6 or RETURN home. Without pads (the VIBE Box, 24 Nov): DATA picks a row,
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
    (void)lv_lane_step;                                    /* (25 Nov: BUILD fixed, THE LANE gone) */
    if (e->id == VE_DATA) { lv_row += wl(d) > 0 ? 1 : -1; if (lv_row < 0) lv_row = 0; if (lv_row > 3) lv_row = 3; return 1; }   /* (the row K1-K4 play) */
    return e->id == VE_4;
  }
  if (e->type == VIBE_EV_BUTTON && e->id >= VB_K1 && e->id <= VB_K4) { df_pad(lv_row * 4 + (e->id - VB_K1), e->down, 0.9f); return 1; }   /* K1-K4: the row's four, as pads */
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_K5 || e->id == VB_K6)) return 1;
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: case VB_F2: case VB_F3: {                  /* (27 Dec) the song moves: INTER, DRAMA, END – from the next bar */
    static const uint8_t MV[3] = { DF_INTER, DF_DRAMA, DF_END };
    static const char *const SAY[3] = { "INTER: ONE TRACK FOR TWO BARS, THEN THE BAND BACK", "DRAMA: THE PADS ALONE, THEN IN AGAIN A TONE UP", "END: DOWN TO THE BASS, THEN THE BAND STOPS" };
    int k = e->id - VB_F1;
    if (!u_playing && !PUB.playing) { toast("PLAY FIRST: A SONG MOVE STARTS ON THE NEXT BAR"); return 1; }
    cmd_send(C_DF, 0, MV[k], 1, 0.0f);
    toast(PUB.mv_now == MV[k] ? "OFF AGAIN" : SAY[k]);
    return 1; }
  case VB_F6: go_home(); return 1;
  case VB_F4: case VB_F5: case VB_DATA_PUSH: return 1;
  default: return 0;
  }
}

static void draw_perf(void)
{
  lv_bank = 0;                                           /* (one map) */
  vg_text("LIVE", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text("HOLD A PAD: IT PLAYS AS LONG AS YOU HOLD", 470, 31, VG_SMALL, FAINT, VG_RIGHT);
  for (int r = 0; r < 4; r++) vg_text(LV_ROW[r], 8, 66 + r * 46, VG_SMALL, LV_COL[0][r], VG_LEFT);
  for (int p = 0; p < 16; p++) {
    uint32_t c = LV_COL[0][p / 4];
    int x = 66 + (p % 4) * 103, y = 52 + (p / 4) * 46, h = df_held[p] || df_lit(p), row = p / 4 == lv_row;
    vg_round(x, y, 100, 43, 4, h ? c : row ? SELBG : PANEL2);
    vg_rect(x, y, 100, 3, c);
    const of_lvpad *d = &LV_PAD[0][p];
    of_text_fit(d->name, x + 50, y + 6, VG_BOLD, h ? BG : FOAM, VG_CENTER, 96);
    of_text_fit(d->sub, x + 50, y + 25, VG_SMALL, h ? BG : DIM, VG_CENTER, 96);
    if (row) { char kb[3] = { 'K', (char)('1' + p % 4), 0 }; vg_text(kb, x + 5, y + 6, VG_SMALL, h ? BG : c, VG_LEFT); }   /* (no pads: the K key that plays it) */
  }
  static char kv[16];
  { const char *q = LV_FADE_NAME[lv_fade % 5]; int n = 0; while (*q) kv[n++] = *q++; kv[n] = 0; }
  const char *K[4] = { "FADE", 0, 0, 0 }, *Vv[4] = { kv, 0, 0, 0 };
  knobs4(K, Vv, 0);
  static const char *const F[6] = { "INTER", "DRAMA", "END", 0, 0, "BACK" };   /* (27 Dec: the song moves, lit while one runs) */
  fkeys(F, PUB.mv_now == DF_INTER ? 1 : PUB.mv_now == DF_DRAMA ? 2 : PUB.mv_now == DF_END ? 4 : 0);
}

#endif
