/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the FEEL page (F5 on the main page): seven controls per layer – energy, density, swing, groove, bright,
 * mood, complexity – and HUMANIZE (each note a little off the grid, a little softer or harder; at once). A change does not jump: what shapes the part (energy, density, mood, complexity) takes over at the
 * next bar line, what shapes the sound and the timing (bright, groove, swing) glides there. Control flow only.
 */
#ifndef OF_FEELUI_H
static int lt_ok(int l);                 /* (of_tabs.h) */
#define OF_FEELUI_H

static const char *const FEEL_NAME[F_COUNT + 1] = { "ENERGY", "DENSITY", "SWING", "GROOVE", "BRIGHT", "MOOD", "COMPLEX", "HUMANIZE" };
static const char *const FEEL_TOP[F_COUNT + 1]  = { "wild", "busy", "shuffle", "pushed", "bright", "warm", "intricate", "loose" };
static const char *const FEEL_LOW[F_COUNT + 1]  = { "calm", "sparse", "straight", "laid back", "dark", "tense", "simple", "on grid" };
static int fl_bank;                     /* encoders 1-4 work controls 1-4 (0) or 5-7 (1) */
static float fl_clip[F_COUNT + 1]; static int fl_has_clip;

/* the eighth control, HUMANIZE, is the layer's own byte (not a feel that glides): F_COUNT here */
#define FEEL_N (F_COUNT + 1)
/* the controls shown (1 Dec): MOOD and COMPLEX did next to nothing on most tracks (measured, OF_KNOBCHK) – they stay
   the style's own, out of sight; DENSITY not on a pad or SFX (nothing there to make busier) */
static int fl_user(int f) { return f != F_MOOD && f != F_COMPLEX; }
static int fl_list(int *o)
{
  static const int A[6] = { F_ENERGY, F_DENSITY, F_SWING, F_GROOVE, F_BRIGHT, F_COUNT };
  int n = 0, l = u_sel, ro = PUB.role[l], en = PUB.engine[l];
  if (!u_song && (ro == R_INPUT || ro == R_AUDIO)) return 0;   /* (6 Dec) live sound and a recording: no notes to shape */
  /* (6 Dec) a control is shown where it does something: DENSITY where the composer writes the part by it,
     BRIGHT where the engine's tone takes it (a drum kit, a sample, grains do not) */
  int nod = !u_song && (ro == R_PAD || ro == R_TEXTURE || ro >= R_TAKE || PUB.comp[l] == LC_ANSWER);
  int nob = !u_song && !(en == E_ANALOG || en == E_FM || en == E_WAVE || en == E_PHYS || en == E_REEL);
  /* SWING where the grid swings: sixteenths, or eighths in a simple METER (triplets, fives, 32nds do not) */
  int rt = PUB.rate[l], nos = !u_song && !(rt == RT_16 || (rt == RT_8 && (MT_BL[g_meter % MT_COUNT] == 16 || !mt_eighths(g_meter))));
  for (int i = 0; i < 6; i++) if (!(nod && A[i] == F_DENSITY) && !(nob && A[i] == F_BRIGHT) && !(nos && A[i] == F_SWING)) o[n++] = A[i];
  return n;
}
static int fl_at(int i) { int o[6], n = fl_list(o); return i >= 0 && i < n ? o[i] : -1; }
static float fl_now(int l, int f) { return f == F_COUNT ? PUB.hum[l] * 0.01f : PUB.feel[l][f]; }
static float fl_to(int l, int f)  { return f == F_COUNT ? PUB.hum[l] * 0.01f : PUB.feel_to[l][f]; }

/* the GROOVE's FEEL (its pages, with the GROOVE lane picked): the whole band – each control the lanes' average, turned:
   every lane moves by as much, so they keep their differences */
static int fl_band(void) { return u_song; }
static int fl_lane_ok(int l) { return PUB.role[l] && PUB.role[l] < R_TAKE; }
static int fl_any(void) { for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) return 1; return 0; }   /* (an empty groove: no band to feel) */
static float fl_avg(int f, int to)
{
  float a = 0.0f; int k = 0;
  for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) { a += to ? fl_to(l, f) : fl_now(l, f); k++; }
  return k ? a / (float)k : 0.5f;
}
static float fv_now(int f) { return fl_band() ? fl_avg(f, 0) : fl_now(u_sel, f); }
static float fv_to(int f)  { return fl_band() ? fl_avg(f, 1) : fl_to(u_sel, f); }

static int fl_last;                      /* the feel control turned last (DATA push puts it back) */
static void fl_set(int l, int f, float v)
{
  v = vd_clamp(v, 0.0f, 1.0f);
  if (f < F_COUNT) PUB.feel_to[l][f] = v;   /* (HUMANIZE is hum's, below) shown at once; the audio flow publishes it again */
  if (f == F_ENERGY) u_energy[l] = v;
  if (f == F_COUNT) PUB.hum[l] = (uint8_t)(v * 100.0f + 0.5f);
  cmd_send(C_FEEL, (uint8_t)l, (uint8_t)f, 0, v);
}

static int feel_band_event(const vibe_event *e)
{
  if (!fl_any() && ((e->type == VIBE_EV_ENCODER && e->id <= VE_4) || (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_F5 || e->id == VB_F6 || e->id == VB_DATA_PUSH)))) {
    toast("NO TRACKS YET: ADD ONE ON HOME (F1)"); return 1; }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id > VE_4) return 0;
    int f = fl_at(e->id + fl_bank * 4);
    if (f < 0) return 1;
    for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) fl_set(l, f, fl_to(l, f) + e->value * 0.01f);
    fl_last = f;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_DATA_PUSH: case VB_ENTER:                     /* the control turned last, every lane back to the middle (on the GROOVE: ENTER, a push pages) */
    for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) fl_set(l, fl_last, fl_last == F_SWING || fl_last == F_COUNT ? 0.0f : 0.5f);
    toast("THE BAND: BACK TO THE MIDDLE"); return 1;
  case VB_F1: fl_bank = 0; return 1;
  case VB_F2: fl_bank = 1; return 1;
  case VB_F5: {                                         /* RANDOM: the band nudged as one – each control the same way for every lane
                                                            (a lane's own nudges alone cancel out in the average), a little each its own */
    uint32_t r = (uint32_t)vibe_frames() * 2654435761u;
    float band[F_COUNT]; for (int f = 0; f < F_COUNT; f++) { float v = of_rf(&r) - 0.5f; band[f] = (v < 0.0f ? v - 0.15f : v + 0.15f) * 0.6f; }   /* (±0.09 to ±0.39) */
    for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) for (int f = 0; f < F_COUNT; f++) if (fl_user(f)) fl_set(l, f, fl_to(l, f) + band[f] + (of_rf(&r) - 0.5f) * 0.1f);
    toast("A NEW FEEL FOR THE BAND"); return 1; }
  case VB_F6:
    for (int l = 0; l < OF_LAYERS; l++) if (fl_lane_ok(l)) for (int f = 0; f < FEEL_N; f++) if (fl_user(f)) fl_set(l, f, f == F_SWING || f == F_COUNT ? 0.0f : 0.5f);
    toast("THE BAND'S FEEL RESET"); return 1;
  default: return 0;
  }
}

static int feel_event(const vibe_event *e)
{
  if (fl_band()) return feel_band_event(e);
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) {
      int list[OF_LAYERS], n = active_list(list), at = 0;
      for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
      at += wl(e->value > 0 ? 1 : -1); if (at < 0) at = 0; if (at >= n) at = n - 1;
      if (n) u_sel = list[at];
      return 1;
    }
    if (e->id <= VE_4) {
      int f = fl_at(e->id + fl_bank * 4);
      if (f < 0) return 1;
      fl_set(u_sel, f, fl_to(u_sel, f) + e->value * 0.01f);
      fl_last = f;
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_DATA_PUSH: if (u_shift) { cue_toggle(); return 1; } return 0;   /* (a push pages – 27 Nov) */
  case VB_F6: if (!u_shift) goto all;                    /* SHIFT + F6 (10 Dec, the Mk1 has no ENTER): only the last one */
  /* fall through */
  case VB_ENTER:                                         /* the control turned last, back to the middle (Mk1: SHIFT + F6) */
    fl_set(u_sel, fl_last, 0.5f); toast("BACK TO THE MIDDLE");
    return 1;
  case VB_F1: fl_bank = 0; return 1;
  case VB_F2: fl_bank = 1; return 1;
  case VB_F3:                                           /* TO ALL: this layer's feel on every layer */
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && l != u_sel) for (int f = 0; f < FEEL_N; f++) if (fl_user(f)) fl_set(l, f, fl_to(u_sel, f));
    toast("THIS FEEL ON EVERY TRACK");
    return 1;
  case VB_F4:                                           /* COPY, then PASTE */
    if (!fl_has_clip || u_shift) { for (int f = 0; f < FEEL_N; f++) fl_clip[f] = fl_to(u_sel, f); fl_has_clip = 1; toast("FEEL COPIED"); }
    else { for (int f = 0; f < FEEL_N; f++) if (fl_user(f)) fl_set(u_sel, f, fl_clip[f]); fl_has_clip = 0; toast("FEEL PASTED"); }
    return 1;
  case VB_F5: {                                         /* RANDOM: a nudge, not a dice roll */
    uint32_t r = (uint32_t)vibe_frames() * 2654435761u + (uint32_t)u_sel;
    for (int f = 0; f < F_COUNT; f++) if (fl_user(f)) fl_set(u_sel, f, fl_to(u_sel, f) + (of_rf(&r) - 0.5f) * 0.4f);
    toast("A NEW FEEL");
    return 1; }
  all:
    for (int f = 0; f < FEEL_N; f++) if (fl_user(f)) fl_set(u_sel, f, f == F_SWING || f == F_COUNT ? 0.0f : 0.5f);
    toast("FEEL RESET");
    return 1;
  default: return 0;
  }
}

static void draw_feel(void)
{
  char b[24];
  vg_text("FEEL", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  b[0] = (char)('0' + (u_sel + 1) / 10); b[1] = (char)('0' + (u_sel + 1) % 10); b[2] = ' '; b[3] = 0;
  { int n = 3; for (const char *p = lane_rname(u_sel); *p; p++) b[n++] = *p; b[n] = 0; }
  if (fl_band()) { const char *p = "THE BAND"; int n = 0; while (*p) b[n++] = *p++; b[n] = 0; }
  int tx = 12 + vg_text_width("FEEL", VG_BOLD) + 8;
  tx += vg_text(b, tx, 31, VG_BOLD, TEAL, VG_LEFT) + 12;
  of_text_fit("MOVES WITHIN A BEAT", 468, 31, VG_SMALL, DIM, VG_RIGHT, 468 - tx);
  /* the layers as tabs – not on a lane's own pages (the header names the lane) */
  int list[OF_LAYERS], n = lt_ok(u_sel) ? 0 : active_list(list), at = 0;
  for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
  int first = at - 3; if (first > n - 8) first = n - 8; if (first < 0) first = 0;
  for (int t = 0; t < 8 && first + t < n; t++) {
    int l = list[first + t], x = 4 + t * 59, sel = l == u_sel;
    vg_round(x, 47, 56, 17, 3, sel ? TEAL_D : PANEL2); tz_add(x, 42, 56, 26, TZ_PICK, l);   /* (TOUCH) */
    of_text_fit(lane_rname(l), x + 28, 46, VG_SMALL, sel ? FOAM : DIM, VG_CENTER, 54);
  }
  /* the sliders: the controls shown */
  int fo[6], fn = fl_list(fo), cw = 468 / (fn ? fn : 1);
  if (!fn) vg_text("NOTHING TO SHAPE: LIVE SOUND OR A RECORDING", 240, 170, VG_BOLD, FAINT, VG_CENTER);
  for (int i = 0; i < fn; i++) {
    int f = fo[i], x = 6 + i * cw, w = cw - 4, y0 = 70, h = 160;
    int act = (i >= fl_bank * 4 && i < fl_bank * 4 + 4);
    vg_rect(x, y0, w, h, act ? PANEL2 : PANEL);
    of_text_fit(f == F_COUNT ? "HUMAN" : FEEL_NAME[f], x + w / 2, y0 + 4, VG_BOLD, act ? FOAM : DIM, VG_CENTER, w + 3);
    vg_text(FEEL_TOP[f], x + w / 2, y0 + 20, VG_SMALL, FAINT, VG_CENTER);
    vg_text(FEEL_LOW[f], x + w / 2, y0 + h - 16, VG_SMALL, FAINT, VG_CENTER);
    int ty = y0 + 38, th = h - 60;
    vg_rect(x + w / 2 - 1, ty, 3, th, LINE);
    float now = fv_now(f), to = fv_to(f);
    int yn = ty + (int)((1.0f - now) * th), yt = ty + (int)((1.0f - to) * th);
    vg_rect(x + w / 2 - 1, yn, 3, ty + th - yn, act ? TEAL : FAINT);
    if (vd_absf(to - now) > 0.005f) vg_rect(x + 10, yt, w - 20, 1, FOAM);   /* where it goes */
    vg_round(x + 12, yn - 4, w - 24, 9, 2, act ? FOAM : DIM);
  }
  /* encoders */
  char v[4][16]; const char *K[4], *Vv[4];
  for (int i = 0; i < 4; i++) {
    int f = fl_at(fl_bank * 4 + i);
    if (f < 0) { K[i] = ""; v[i][0] = 0; Vv[i] = v[i]; continue; }
    K[i] = f == F_COUNT ? "HUMAN" : FEEL_NAME[f];
    int a = (int)(fv_now(f) * 100.0f + 0.5f), z = (int)(fv_to(f) * 100.0f + 0.5f);
    vg_itoa(a, v[i]);
    if (a != z) { int k = (int)strlen(v[i]); v[i][k++] = ' '; v[i][k++] = '>'; v[i][k++] = ' '; vg_itoa(z, v[i] + k); }
    Vv[i] = v[i];
  }
  c_encoders(K, Vv);
  const char *b2 = fn > 5 ? "5-6" : "5";
  const char *F[6] = { "1-4", b2, "TO ALL", "COPY", "RANDOM", "RESET" };
  const char *FP[6] = { "1-4", b2, "TO ALL", "PASTE", "RANDOM", "RESET" };
  const char *FB[6] = { "1-4", b2, "", "", "RANDOM", "RESET" };   /* (the band: no TO ALL, no COPY) */
  c_softkeys(fl_band() ? FB : fl_has_clip ? FP : F, fl_bank);
  if (fl_band() && !fl_any()) {                         /* an empty groove: nothing to feel yet */
    vg_rect(40, 110, 400, 60, PANEL); vg_frame(40, 110, 400, 60, 2, LINE);
    vg_text("NO TRACKS YET", 240, 116, VG_BOLD, FOAM, VG_CENTER);
    vg_text("ADD ONE ON HOME (F1)", 240, 142, VG_SMALL, TEXT2, VG_CENTER);
  }
}

#endif
