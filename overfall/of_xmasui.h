/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – CHRISTMAS, the control flow's part (MENU > SYSTEM > CHRISTMAS, kept on the device as "xmas"): on by default.
 * On: the CHRISTMAS theme unless another was picked, Jingle Bells at power-on (of_xmas.h; not when the band starts by
 * itself), holly and two golden bells in the top bar that swing to the beat – and dance while the jingle plays – and a
 * bigger sprig with snow on the start page. Off: the look goes back, nothing plays, nothing hangs.
 */
#ifndef OF_XMASUI_H
#define OF_XMASUI_H

static uint8_t u_xmas = 1;
static int th_xmas(void) { for (int i = 0; i < N_THEME; i++) if (THEMES[i].name[0] == 'C' && THEMES[i].name[1] == 'H') return i; return 0; }
static void xmas_save(void) { uint8_t v = (uint8_t)!u_xmas; vibe_store_write("xmas", &v, 1); }
/* at power-on, before the first frame */
static void xmas_init(void)
{
  xm_score();                                            /* the score, sorted, before the audio runs */
  uint8_t v = 0;
  if (vibe_store_read("wheel", &v, 1) == 1) u_wflip = v ? 1 : 0;   /* (MENU > SYSTEM > DATA IN LISTS, read with the look) */
  if (vibe_store_read("toast", &v, 1) == 1 && v < TS_N) u_toast_s = v;   /* (MENU > SYSTEM > MESSAGES) */
  v = 0;
  if (vibe_store_read("xmas", &v, 1) == 1) u_xmas = !v;
  if (!u_xmas) return;
  if (!u_theme_set) u_theme = th_xmas();
  if (!SET.autostart && !gs_demo) XM_REQ = 3;          /* (not when THE DEMO starts at power-on: it would play under it – 15 Dec) */
}
static void xmas_set(int on)
{
  u_xmas = (uint8_t)(on != 0); xmas_save();
  if (on) { u_theme = th_xmas(); theme_save(); XM_REQ = 1; toast("MERRY CHRISTMAS"); }
  else { if (u_theme == th_xmas()) { u_theme = 0; theme_save(); } XM_REQ = 2; }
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
/* the top bar: a small sprig in the gap between the song's place (left ends at x) and the tempo (right starts at xr) */
static void xmas_topbar(int x, int xr)
{
  if (!u_xmas) return;
  int cx = xr - 26;
  if (cx - 18 < x) return;                               /* no room: nothing hangs */
  xm_sprig((float)cx, 9.0f, 8.0f);
}
/* the start page: a sprig by the question, a big one in the corner when the list leaves room (its rows end at ybot),
   snow while the jingle plays */
static void xmas_snow(void)                              /* (behind the rows) */
{
  if (!u_xmas) return;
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
  if (!u_xmas) return;
  xm_sprig(300.0f, 36.0f, 12.0f);
  if (ybot < 236) xm_sprig(420.0f, 256.0f, 18.0f);
}

#endif
