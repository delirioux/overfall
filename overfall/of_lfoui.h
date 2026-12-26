/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the LFO page (K3): two LFOs per layer, LFO 1 | LFO 2 as tabs (DATA, or F1 / F2 switch one on and go
 * there), four big knobs: SHAPE, RATE (in time or in Hz: F3), DEPTH, and WHERE it goes – the level, the place, the
 * pitch, or any setting on the layer's SOUND pages. The wave is drawn with the point where it is now.
 */
#ifndef OF_LFOUI_H
#define OF_LFOUI_H

static int lf_tab;
static const char *const LFS_NAME[LFS_COUNT] = { "SINE", "TRIANGLE", "RAMP UP", "RAMP DOWN", "SQUARE", "RANDOM", "DRIFT" };
static const char *const LF_SYNC_NAME[LF_NSYNC] = { "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS" };
static const char *const LFD_NAME[4] = { "NOWHERE", "LEVEL", "PLACE", "PITCH" };

/* a field of LFO k: in the copy now, to the audio flow */
static void lf_send(int l, int k, int field, float v)
{
  if (ul_for == l) {
    of_lfo *o = &UL.lfo[k];
    switch (field) {
    case LF_ON: o->on = (uint8_t)(v > 0.5f); break;
    case LF_SHAPE: o->shape = (uint8_t)v; break;
    case LF_SYNC: o->sync = (uint8_t)(v > 0.5f); o->rate = o->sync ? 4.0f : 2.0f; break;
    case LF_RATE: o->rate = v; break;
    case LF_DEPTH: o->depth = v; break;
    case LF_DEST: o->dest = (uint8_t)v; break;
    case LF_OFF: o->off = (uint16_t)v; break;
    case LF_LO: o->lo = v; break;
    case LF_HI: o->hi = v; break;
    case LF_PID: o->pid = (uint16_t)((int)v & 0xFFFF); o->log = (uint8_t)(((int)v >> 16) & 1); break;
    default: break;
    }
    ul_hold = vibe_frames() + (uint64_t)(SR * 0.4f);
  }
  cmd_send(C_LFO, (uint8_t)l, (uint8_t)k, (uint8_t)field, v);
}

/* where it can go: the four, then every setting the SOUND pages show (a float); the list's n-th: its pid, -1 none */
static int lf_targets(int l, int *pids, int max)
{
  int n = 0, rows, env;
  const of_prow *R = ptab(PUB.engine[l], &rows, &env);
  if (!R || PUB.role[l] == R_AUDIO || PUB.role[l] == R_INPUT) return 0;
  for (int r = 0; r < rows; r++)
    for (int k = 0; k < 4; k++) {
      const of_par *p = &R[r].p[k];
      if (!p->name || p->ty != PT_F || !par_shown(p, l) || n >= max) continue;
      pids[n++] = (PUB.engine[l] << 8) | (r << 2) | k;
    }
  return n;
}
static int lf_dest_idx(int l, const of_lfo *o, const int *pids, int n)
{
  if (o->dest != LFD_SOUND) return o->dest < 4 ? o->dest : 0;
  for (int i = 0; i < n; i++) if (pids[i] == o->pid) return 4 + i;
  return 0;
}
static void lf_dest_set(int l, int k, int idx, const int *pids, int n)
{
  if (idx < 4) { lf_send(l, k, LF_DEST, (float)idx); return; }
  int pid = pids[idx - 4];
  const of_par *p = par_of(pid);
  if (!p) return;
  lf_send(l, k, LF_DEST, (float)LFD_NONE);                 /* (not while its setting changes) */
  lf_send(l, k, LF_OFF, (float)p->off); lf_send(l, k, LF_LO, p->lo); lf_send(l, k, LF_HI, p->hi);
  lf_send(l, k, LF_PID, (float)(pid | (par_is_exp(p) ? 1 << 16 : 0)));
  lf_send(l, k, LF_DEST, (float)LFD_SOUND);
}

/* switched on the first time: a bar-long sine at half depth on the level, not a still 0.01 Hz nothing */
static void lf_on(int l, int k, int on)
{
  if (ul_for != l) return;
  of_lfo *o = &UL.lfo[k];
  if (on && o->rate == 0.0f) { lf_send(l, k, LF_SHAPE, LFS_SINE); lf_send(l, k, LF_SYNC, 1.0f); lf_send(l, k, LF_RATE, 4.0f); }
  if (on && o->depth == 0.0f) lf_send(l, k, LF_DEPTH, 0.5f);   /* (each part on its own: a RATE turned first still gets */
  if (on && !o->dest) lf_send(l, k, LF_DEST, LFD_LEVEL);       /*  a depth and a target; a depth below 0 is meant) */
  lf_send(l, k, LF_ON, on ? 1.0f : 0.0f);
  toast(on ? (k ? "LFO 2 ON" : "LFO 1 ON") : (k ? "LFO 2 OFF" : "LFO 1 OFF"));
}

static int lfo_event(const vibe_event *e)
{
  int l = u_sel;
  if (!PUB.role[l]) return 0;
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { lf_tab = e->value > 0 ? 1 : 0; return 1; }
    if (e->id > VE_4 || ul_for != l) return e->id <= VE_4;
    of_lfo *o = &UL.lfo[lf_tab];
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    switch (e->id) {
    case VE_1: lf_send(l, lf_tab, LF_SHAPE, (float)((o->shape + LFS_COUNT + d) % LFS_COUNT)); break;
    case VE_2:
      if (o->sync) { int r = (int)o->rate + d; if (r >= 0 && r < LF_NSYNC) lf_send(l, lf_tab, LF_RATE, (float)r); }
      else { float hz = vd_maxf(o->rate, 0.02f) * vd_exp2(e->value * (u_shift ? 0.005f : 0.05f)); lf_send(l, lf_tab, LF_RATE, vd_clamp(hz, 0.02f, 30.0f)); }
      break;
    case VE_3: lf_send(l, lf_tab, LF_DEPTH, vd_clamp(o->depth + e->value * (u_shift ? 0.001f : 0.01f), -1.0f, 1.0f)); break;
    case VE_4: {
      int pids[64], n = lf_targets(l, pids, 64);
      int i = lf_dest_idx(l, o, pids, n) + d, tot = (n ? 4 + n : 4);
      if (i >= 0 && i < tot) lf_dest_set(l, lf_tab, i, pids, n);
      break; }
    default: break;
    }
    if (!o->on && e->id != VE_DATA) lf_on(l, lf_tab, 1);       /* a turned knob: it plays */
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: case VB_F2: { int k = e->id == VB_F2; lf_tab = k; lf_on(l, k, !(ul_for == l && UL.lfo[k].on)); return 1; }
  case VB_F3: if (ul_for == l) { int s = !UL.lfo[lf_tab].sync; lf_send(l, lf_tab, LF_SYNC, (float)s); toast(s ? "RATE: IN TIME" : "RATE: FREE (Hz)"); } return 1;
  case VB_F4: if (ul_for == l) { lf_send(l, lf_tab, LF_DEPTH, -UL.lfo[lf_tab].depth); toast("THE OTHER WAY ROUND"); } return 1;
  case VB_DATA_PUSH: if (u_shift) { cue_toggle(); return 1; } return 0;   /* (a push pages; ENTER: on / off – 27 Nov) */
  /* Mk1: F1, F2 */
  case VB_ENTER: lf_on(l, lf_tab, !(ul_for == l && UL.lfo[lf_tab].on)); return 1;
  case VB_F6: u_page = PG_LAYER; return 1;
  default: return 0;
  }
}

/* a wave's value at phase t, as the audio flow makes it (the random ones: a fixed picture) */
static float lf_pic(int shape, float t)
{
  static const float RND[8] = { 0.3f, -0.7f, 0.8f, -0.1f, 0.55f, -0.9f, 0.1f, 0.7f };
  switch (shape) {
  case LFS_TRI: return t < 0.5f ? t * 4.0f - 1.0f : 3.0f - t * 4.0f;
  case LFS_UP: return t * 2.0f - 1.0f;
  case LFS_DOWN: return 1.0f - t * 2.0f;
  case LFS_SQUARE: return t < 0.5f ? 1.0f : -1.0f;
  case LFS_SH: return RND[(int)(t * 8.0f) & 7];
  case LFS_DRIFT: { float x = t * 8.0f; int i = (int)x; float f = x - i; f = f * f * (3.0f - 2.0f * f); float a = RND[i & 7], b = RND[(i + 1) & 7]; return a + (b - a) * f; }
  default: return vd_sin(t);
  }
}

static void draw_lfo(void)
{
  int l = u_sel, ok = ul_for == l;
  lp_title("LFO", l);
  for (int r = 0; r < 2 && !lt_ok(l); r++) {
    int x = 4 + r * 236, sel = r == lf_tab, on = ok && UL.lfo[r].on;
    vg_round(x + 1, 48, 234, 20, 4, sel ? TEAL : PANEL2); tz_add(x, 44, 236, 26, TZ_LFO, r);   /* (TOUCH) */
    vg_text(r ? (on ? "LFO 2  ON" : "LFO 2  OFF") : (on ? "LFO 1  ON" : "LFO 1  OFF"), x + 118, 51, VG_BOLD, sel ? BG : on ? TEAL : DIM, VG_CENTER);
  }
  vg_round(4, 74, 472, 206, 6, PANEL);
  of_lfo z; memset(&z, 0, sizeof z);
  const of_lfo *o = ok ? &UL.lfo[lf_tab] : &z;
  uint32_t col = o->on ? TEAL : TEAL_D;
  /* the knobs: SHAPE, RATE, DEPTH, TO */
  int pids[64], n = ok ? lf_targets(l, pids, 64) : 0, di = lf_dest_idx(l, o, pids, n);
  for (int k = 0; k < 4; k++) {
    int cx = k * 120 + 60;
    if (k) vg_rect(k * 120, 84, 1, 96, LINE);
    char b[24] = ""; float v = 0.0f;
    static const char *const NM[4] = { "SHAPE", "RATE", "DEPTH", "TO" };
    switch (k) {
    case 0: { const char *s = LFS_NAME[o->shape % LFS_COUNT]; int i = 0; while (s[i]) { b[i] = s[i]; i++; } b[i] = 0; v = (float)o->shape / (LFS_COUNT - 1); break; }
    case 1:
      if (o->sync) { const char *s = LF_SYNC_NAME[(int)o->rate % LF_NSYNC]; int i = 0; while (s[i]) { b[i] = s[i]; i++; } b[i] = 0; v = o->rate / (LF_NSYNC - 1); }
      else { of_par hz = { "", 0, PT_F, UN_HZ, 0.02f, 30.0f, 0 }; par_text(&hz, vd_maxf(o->rate, 0.02f), b); v = par_norm(&hz, vd_maxf(o->rate, 0.02f)); }
      break;
    case 2: { of_par bi = { "", 0, PT_F, UN_BI, -1.0f, 1.0f, 0 }; par_text(&bi, o->depth, b); v = (o->depth + 1.0f) * 0.5f; break; }
    default:
      if (di < 4) { const char *s = LFD_NAME[di]; int i = 0; while (s[i]) { b[i] = s[i]; i++; } b[i] = 0; }
      else { const of_par *p = par_of(pids[di - 4]); const char *s = p ? p->name : "?"; int i = 0; while (s[i] && i < 22) { b[i] = s[i]; i++; } b[i] = 0; }
      v = n + 3 > 0 ? (float)di / (float)(n + 3) : 0.0f;
      break;
    }
    vg_text(NM[k], cx, 80, VG_MED, TEXT2, VG_CENTER);
    big_knob(cx, 124, 28, vd_clamp(v, 0.0f, 1.0f), col);
    vg_text(b, cx, 158, k == 3 && di >= 4 ? VG_MED : VG_BIG, o->on ? FOAM : TEXT2, VG_CENTER);
  }
  /* the wave, two cycles of it, and where it is now */
  int wx = 16, wy = 196, ww = 448, wh = 64, mid = wy + wh / 2;
  vg_rect(wx, mid, ww, 1, LINE);
  float dep = vd_clamp(o->depth, -1.0f, 1.0f);          /* the wave as large as the DEPTH: flat at 0, upside down below */
  float px = 0, py = 0, gx = 0, gy = 0;
  for (int i = 0; i <= 96; i++) {
    float t = (float)i / 96.0f * 2.0f, ph = t - (float)(int)t;
    float x = wx + ww * i / 96.0f, w = lf_pic(o->shape, ph);
    float y = mid - w * dep * (wh / 2 - 3), g = mid - w * (dep < 0 ? -1.0f : 1.0f) * (wh / 2 - 3);
    if (i) { vg_line(gx, gy, x, g, 1.0f, LINE); vg_line(px, py, x, y, 2.0f, col); }   /* (faint: the full swing) */
    px = x; py = y; gx = x; gy = g;
  }
  if (o->on && o->dest) {
    float now = PUB.lfo_v[l][lf_tab] * dep;
    int y = (int)(mid - now * (wh / 2 - 3));
    vg_rect(wx + ww + 4, y - 3, 8, 6, FOAM);
  }
  if (!o->dest && o->on) vg_text("TURN KNOB 4: WHERE IT GOES", 240, 256, VG_SMALL, WARN, VG_CENTER);
  if (PUB.role[l] == R_AUDIO || PUB.role[l] == R_INPUT) vg_text("AUDIO AND THE INPUT: LEVEL, PLACE, PITCH", 240, 256, VG_SMALL, DIM, VG_CENTER);
  static const char *const F[6] = { "LFO 1", "LFO 2", "SYNC/FREE", "INVERT", 0, "TRACK" };
  fkeys(F, ok ? (UL.lfo[0].on ? 1 : 0) | (UL.lfo[1].on ? 2 : 0) | (o->sync ? 4 : 0) : 0);
}

#endif
