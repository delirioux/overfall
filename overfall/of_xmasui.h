/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – HOLIDAY, the control flow's part (MENU > SYSTEM > HOLIDAY, kept on the device as "xmas"): OFF, CHRISTMAS or
 * NEW YEAR (15 Dec; a fresh device starts with it). Both: their own theme unless another was picked, a tune at power-on
 * (of_xmas.h; never with the band, THE DEMO least of all) and something in the top bar and on the start page.
 * CHRISTMAS: Jingle Bells, holly and two golden bells that swing to the beat, snow while the tune plays.
 * NEW YEAR: Auld Lang Syne, fireworks, and LIVE's BUILD counts its last ten beats down on the screen and the stage, with
 * fireworks on the 1 (only the picture: the sound is the build's own; not in THE DEMO).
 */
#ifndef OF_XMASUI_H
#define OF_XMASUI_H

enum { HO_OFF, HO_XMAS, HO_NY, HO_N };
static uint8_t u_xmas = HO_NY;
static int th_holiday(int h) { const char *nm = h == HO_XMAS ? "CHRISTMAS" : "NEW YEAR"; for (int i = 0; i < N_THEME; i++) if (!strcmp(THEMES[i].name, nm)) return i; return 0; }
static int xmas_band(void) { return PUB.playing || u_playing || a_cin || ss_play_after; }   /* the band plays, or is about to: no tune */
/* kept as 0 CHRISTMAS, 1 OFF (as before 15 Dec), 2 NEW YEAR */
static void xmas_save(void) { uint8_t v = u_xmas == HO_XMAS ? 0 : u_xmas == HO_OFF ? 1 : 2; vibe_store_write("xmas", &v, 1); }
/* at power-on, before the first frame */
static void xmas_init(void)
{
  xm_score();                                            /* the scores, sorted, before the audio runs */
  uint8_t v = 0;
  if (vibe_store_read("wheel", &v, 1) == 1) u_wflip = v ? 1 : 0;   /* (MENU > SYSTEM > DATA IN LISTS, read with the look) */
  if (vibe_store_read("toast", &v, 1) == 1 && v < TS_N) u_toast_s = v;   /* (MENU > SYSTEM > MESSAGES) */
  v = 0;
  if (vibe_store_read("xmas", &v, 1) == 1) u_xmas = v == 0 ? HO_XMAS : v == 2 ? HO_NY : HO_OFF;
  XM_TUNE = u_xmas != HO_XMAS;
  if (!u_xmas) { if (pw_mode == PW_TUNE && !SET.autostart) XM_REQ = 3; return; }   /* (AT POWER-ON: THE HOLIDAY TUNE, with HOLIDAY off too) */
  if (!u_theme_set) u_theme = th_holiday(u_xmas);
  if (!SET.autostart && !gs_demo && !ss_songboot) XM_REQ = 3;          /* (not when THE DEMO starts at power-on: it would play under it – 15 Dec) */
}
static void xmas_set(int h)
{
  int worn = !u_theme || u_theme == th_holiday(HO_XMAS) || u_theme == th_holiday(HO_NY);   /* (another look was picked: it stays) */
  u_xmas = (uint8_t)h; xmas_save();
  if (worn) { u_theme = h ? th_holiday(h) : 0; theme_save(); }
  if (h) XM_TUNE = h == HO_NY;
  XM_REQ = h && !xmas_band() ? 1 : 2;
  if (h) toast(h == HO_NY ? "HAPPY NEW YEAR" : "MERRY CHRISTMAS");
}

/* ---- the decorations ---------------------------------------------------------------------------------------------- */
#define XC_HOLLY 0x1F6B2E
#define XC_HOLLY2 0x2E8B3E
#define XC_VEIN 0x7FCF8A
#define XC_BERRY 0xD32F2F
#define XC_GOLD 0xF4C542
#define XC_GOLD_D 0xB8862B
#define XC_BOW 0xC62828

/* a holly leaf from (x0, y0) to (x1, y1), w its half width: an oval body, three spikes a side */
static void xm_leaf(float x0, float y0, float x1, float y1, float w, uint32_t c)
{
  float dx = x1 - x0, dy = y1 - y0, L = vd_sqrt(dx * dx + dy * dy); if (L < 1.0f) return;
  float nx = -dy / L, ny = dx / L;
  float px[9], py[9], hw[9];
  for (int k = 0; k <= 8; k++) {
    float t = k / 8.0f; px[k] = x0 + dx * t; py[k] = y0 + dy * t;
    hw[k] = w * vd_sin(t * 0.5f) * (k == 8 ? 0.0f : 1.0f);   /* half a sine: round at the stem, a point at the tip */
  }
  for (int k = 0; k < 8; k++) {                          /* the body: a band of quads along the vein */
    float ax = px[k] + nx * hw[k], ay = py[k] + ny * hw[k], bx = px[k + 1] + nx * hw[k + 1], by = py[k + 1] + ny * hw[k + 1];
    float cx = px[k] - nx * hw[k], cy = py[k] - ny * hw[k], ex = px[k + 1] - nx * hw[k + 1], ey = py[k + 1] - ny * hw[k + 1];
    vg_tri(ax, ay, bx, by, ex, ey, c); vg_tri(ax, ay, ex, ey, cx, cy, c);
  }
  for (int k = 2; k <= 6; k += 2) for (int sd = -1; sd <= 1; sd += 2) {   /* the spikes, pointing out and on */
    float bx = px[k] + nx * hw[k] * sd, by = py[k] + ny * hw[k] * sd;
    float tx = bx + nx * w * 0.35f * sd + dx / L * w * 0.3f, ty = by + ny * w * 0.35f * sd + dy / L * w * 0.3f;
    vg_tri(px[k - 1] + nx * hw[k - 1] * sd * 0.8f, py[k - 1] + ny * hw[k - 1] * sd * 0.8f, px[k + 1] + nx * hw[k + 1] * sd * 0.8f, py[k + 1] + ny * hw[k + 1] * sd * 0.8f, tx, ty, c);
  }
  vg_line(x0, y0, x1 - dx * 0.1f, y1 - dy * 0.1f, 1.0f, XC_VEIN);
}
/* a golden bell hung at (x, y), size s, swung by a (turns): the shell, the lip, the clapper */
static void xm_bell(float x, float y, float s, float a)
{
  float cs = vd_sin(a + 0.25f), sn = vd_sin(a);
  #define XR(px, py, ox, oy) do { ox = x + (px) * cs - (py) * sn; oy = y + (px) * sn + (py) * cs; } while (0)
  float p[6][2] = { { -0.32f, 0.32f }, { 0.32f, 0.32f }, { -0.46f, 0.88f }, { 0.46f, 0.88f }, { -0.58f, 1.04f }, { 0.58f, 1.04f } };
  float q[6][2];
  for (int i = 0; i < 6; i++) XR(p[i][0] * s, p[i][1] * s, q[i][0], q[i][1]);
  float tx, ty; XR(0.0f, 0.34f * s, tx, ty);
  vg_circle(tx, ty, 0.33f * s, XC_GOLD);
  vg_tri(q[0][0], q[0][1], q[1][0], q[1][1], q[3][0], q[3][1], XC_GOLD);
  vg_tri(q[0][0], q[0][1], q[3][0], q[3][1], q[2][0], q[2][1], XC_GOLD);
  vg_tri(q[2][0], q[2][1], q[3][0], q[3][1], q[5][0], q[5][1], XC_GOLD_D);
  vg_tri(q[2][0], q[2][1], q[5][0], q[5][1], q[4][0], q[4][1], XC_GOLD_D);
  float cx, cy; XR(0.0f, 1.12f * s, cx, cy);
  vg_circle(cx, cy, 0.14f * s, XC_GOLD_D);
  #undef XR
}
/* how the bells swing now: with the beat while the band plays, dancing while the jingle plays, else hardly */
static float xm_swing(int which)
{
  float t = (float)(vibe_frames() % (uint64_t)(SR * 600.0f)) / SR;
  if (XM_PLAYING) return 0.06f * vd_sin(t * 1.4f + which * 0.5f);
  if (PUB.playing && PUB.step >= 0) { float ph = (float)(PUB.step % 4) / 4.0f; return 0.035f * vd_sin(ph * 0.5f + which * 0.5f); }
  return 0.008f * vd_sin(t * 0.25f + which * 0.3f);
}
/* a sprig: two holly leaves, three berries over a red bow, two bells hanging from it, at (x, y), size s */
static void xm_sprig(float x, float y, float s)
{
  xm_leaf(x - 0.1f * s, y - 0.1f * s, x - 1.7f * s, y - 0.75f * s, 0.5f * s, XC_HOLLY);
  xm_leaf(x + 0.1f * s, y - 0.1f * s, x + 1.7f * s, y - 0.65f * s, 0.5f * s, XC_HOLLY2);
  xm_bell(x - 0.55f * s, y + 0.1f * s, 0.85f * s, xm_swing(0));
  xm_bell(x + 0.55f * s, y + 0.1f * s, 0.85f * s, -xm_swing(1));
  vg_tri(x, y, x - 0.45f * s, y - 0.28f * s, x - 0.45f * s, y + 0.22f * s, XC_BOW);
  vg_tri(x, y, x + 0.45f * s, y - 0.28f * s, x + 0.45f * s, y + 0.22f * s, XC_BOW);
  vg_circle(x, y, 0.14f * s, XC_BOW);
  vg_circle(x - 0.22f * s, y - 0.55f * s, 0.2f * s, XC_BERRY);
  vg_circle(x + 0.2f * s, y - 0.58f * s, 0.2f * s, XC_BERRY);
  vg_circle(x - 0.01f * s, y - 0.78f * s, 0.2f * s, XC_BERRY);
}
/* a firework at (x, y), age 0..1: up to r wide, the sparks slow down, sink a little and go out */
static const uint32_t NY_COL[5] = { 0xF4C95D, 0xFF4F7B, 0x6FD3FF, 0xB98CFF, 0x8CF2A0 };
static void ny_burst(float x, float y, float r, float age, uint32_t h)
{
  if (age < 0.0f || age >= 1.0f) return;
  int n = r < 14.0f ? 8 : 14; float o = 1.0f - (1.0f - age) * (1.0f - age), tail = o - 0.22f * (1.0f - age), dot = (r < 14.0f ? 1.0f : r * 0.045f) * (1.0f - age) + 0.4f;
  uint32_t c = NY_COL[h % 5u], c2 = NY_COL[(h / 5u) % 5u];
  if (tail < 0.0f) tail = 0.0f;
  for (int k = 0; k < n; k++) {
    float a = (float)k / n + (float)(h >> 8 & 63) / 256.0f, q = k & 1 ? 0.68f : 1.0f, cs = vd_sin(a + 0.25f) * r * q, sn = vd_sin(a) * r * q, g = r * 0.3f * age * age;
    if (age < 0.7f) vg_line(x + cs * tail, y + sn * tail + g, x + cs * o, y + sn * o + g, 1.0f, k & 1 ? c2 : c);
    vg_circle(x + cs * o, y + sn * o + g, dot, k & 1 ? c2 : c);
  }
}
static float ny_secs(void) { return (float)(vibe_frames() % (uint64_t)(SR * 600.0f)) / SR; }
/* one that comes back every `every` seconds, elsewhere each time, in the box given (k: which one) */
static void ny_again(int k, float every, float x0, float y0, float w, float hh, float r)
{
  float t = ny_secs() / every + k * 0.37f; uint32_t h = ((uint32_t)(int)t * 31u + (uint32_t)k + 1u) * 2654435761u; h ^= h >> 15;
  ny_burst(x0 + w * (float)(h & 255) / 255.0f, y0 + hh * (float)(h >> 8 & 255) / 255.0f, r, (t - (float)(int)t) * 1.25f, h >> 4);
}
/* the countdown: the build-up's last ten beats in the middle of the picture (show: this page has it), then the fireworks
   of its 1. The device and the stage each draw it */
static void ny_draw(int show, int cx, int cy, int x2)
{
  static uint8_t seen; static uint64_t t0; static int lit;   /* (the last end seen, when, and whether it is celebrated) */
  uint8_t e = PUB.df_end;
  if (e != seen) { seen = e; t0 = vibe_frames(); lit = u_xmas == HO_NY && !gs_demo && PUB.playing; }
  if (!show || u_xmas != HO_NY || gs_demo || !PUB.playing) return;
  float z = x2 ? 2.2f : 1.0f; int left = PUB.df_left;
  if (left > 0 && left <= 10) {
    char b[8]; vg_itoa(left, b);
    int w = (int)(104 * z), h = (int)(76 * z);
    vg_round(cx - w / 2 - 3, cy - h / 2 - 3, w + 6, h + 6, 10, left <= 3 ? HOT : TEAL);
    vg_round(cx - w / 2, cy - h / 2, w, h, 8, BG);
    vg_text(b, cx, cy - vg_font_height(VG_HUGE | x2) / 2, VG_HUGE | x2, left <= 3 ? HOT : TEAL, VG_CENTER);
    return;
  }
  if (!lit) return;
  float t = (float)(vibe_frames() - t0) / SR;
  if (t > 4.0f) { lit = 0; return; }
  for (int k = 0; k < 9; k++) {                          /* the 1: three at once, then the rest one by one */
    uint32_t h = (uint32_t)(k + 1 + seen * 9) * 2654435761u; h ^= h >> 15;
    float at = k < 3 ? 0.0f : 0.25f + (k - 3) * 0.35f;
    float x = cx + ((float)(k * 4 % 9) - 4.0f) * 48.0f * z + (float)(h & 15), y = cy + ((float)(h >> 8 & 127) - 74.0f) * z;
    ny_burst(x, y, (40.0f + (float)(h >> 16 & 31)) * z, (t - at) / 1.5f, h >> 4);
  }
}
/* the top bar: a small sprig in the gap between the song's place (left ends at x) and the tempo (right starts at xr) */
static void xmas_topbar(int x, int xr)
{
  if (!u_xmas) return;
  int cx = xr - 26;
  if (cx - 18 < x) return;                               /* no room: nothing hangs */
  if (u_xmas == HO_NY) {                                 /* a small firework: one a beat with the band, else now and then */
    if (PUB.playing && PUB.step >= 0) ny_burst((float)cx, 13.0f, 10.0f, 0.12f + (float)(PUB.step % 4) * 0.2f, (uint32_t)(PUB.step / 4) * 2654435761u >> 7);
    else ny_again(0, XM_PLAYING ? 1.0f : 3.0f, (float)cx, 13.0f, 0.0f, 0.0f, 10.0f);
    return;
  }
  xm_sprig((float)cx, 9.0f, 8.0f);
}
/* the start page: a sprig by the question, a big one in the corner when the list leaves room (its rows end at ybot),
   snow while the jingle plays (NEW YEAR: fireworks) */
static void xmas_snow(void)                              /* (behind the rows) */
{
  if (!u_xmas) return;
  if (u_xmas == HO_NY) {                                 /* the sky: full while the tune plays, else one now and then */
    for (int k = 0; k < (XM_PLAYING ? 5 : 1); k++) ny_again(k, XM_PLAYING ? 2.2f : 4.0f, 290.0f, 80.0f, 140.0f, 150.0f, 34.0f);
    return;
  }
  if (XM_PLAYING) {
    float t = (float)(vibe_frames() % (uint64_t)(SR * 600.0f)) / SR;
    for (int k = 0; k < 28; k++) {
      uint32_t h = (uint32_t)k * 2654435761u;
      float sp = 14.0f + (h >> 8 & 15);                  /* px a second */
      float x = (float)(h % 470u) + 6.0f * vd_sin(t * 0.3f + k * 0.13f);
      float y = t * sp + (float)(h >> 12 & 255); y = 30.0f + y - 250.0f * (float)(int)(y / 250.0f);
      vg_circle(x, y, 1.0f + (h >> 20 & 1), 0x9FB8A6);
    }
  }
}
static void xmas_start(int ybot)
{
  if (u_xmas != HO_XMAS) return;
  xm_sprig(300.0f, 36.0f, 12.0f);
  if (ybot < 236) xm_sprig(420.0f, 256.0f, 18.0f);
}

#endif
