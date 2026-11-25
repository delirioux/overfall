/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – its text, a size up from the SDK's (of_font.h): easier on the eyes, every screen. VG_SMALL, VG_BOLD,
 * VG_MED and VG_BIG are drawn from Overfall's own tables straight into the frame; anything else (VG_HUGE, a sign the
 * tables lack) goes to the SDK as before. After this header, vg_text / vg_text_width / vg_font_height are these.
 */
#ifndef OF_TEXT_H
#define OF_TEXT_H
#include "vibe_gfx.h"
#include "of_font.h"

static uint16_t *of_fb;                  /* the frame drawn into: the display's, or the stage's */
static int of_w = 480, of_h = 320;
static int of_vf_on;                     /* FOCUS (SDK 10): while drawing, a soft key's caption registers its key */

static uint32_t of_utf8(const char **s)
{
  const unsigned char *p = (const unsigned char *)*s; uint32_t c = *p;
  if (c < 0x80) { *s += 1; return c; }
  if ((c >> 5) == 6 && p[1]) { c = ((c & 31) << 6) | (p[1] & 63); *s += 2; return c; }
  if ((c >> 4) == 14 && p[1] && p[2]) { c = ((c & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); *s += 3; return c; }
  *s += 1; return '?';
}
static const of_glyph *of_glyph_of(const of_font *f, uint32_t cp)
{
  if (cp >= 32 && cp < 127 && f->g[cp - 32].cp == cp) return &f->g[cp - 32];
  for (int i = 95; i < f->count; i++) if (f->g[i].cp == cp) return &f->g[i];
  return 0;
}
#define OF_UP 0x200                     /* or it into a font: a step larger – the picked row of a list (Overfall's own sizes only) */
#define OF_SEL(font, sel) ((sel) ? (font) | OF_UP : (font))
static int of_own(int font) { int b = font & 0xFF; return b >= VG_SMALL && b <= VG_BIG && !(font & ~(0xFF | VG_X2 | OF_UP)); }
static const of_font *of_face(int font) { return &OF_FONTS[(font & 0xFF) + ((font & VG_X2) ? 4 : (font & OF_UP) ? 8 : 0)]; }   /* | VG_X2: the stage's sizes; | OF_UP: a step up */

static int of_text_width(const char *t, int font)
{
  if (!of_own(font)) return vg_text_width(t, font);
  const of_font *f = of_face(font); int w = 0;
  while (*t) {
    const char *s0 = t; uint32_t cp = of_utf8(&t);
    const of_glyph *g = of_glyph_of(f, cp);
    if (g) w += g->adv;
    else { char one[5]; int n = (int)(t - s0); for (int i = 0; i < n; i++) one[i] = s0[i]; one[n] = 0; w += vg_text_width(one, font & ~OF_UP); }
  }
  return w;
}
static int of_font_height(int font) { return of_own(font) ? of_face(font)->height : vg_font_height(font); }

static inline void of_blend(int x, int y, uint32_t c, int a15)
{
  if ((unsigned)x >= (unsigned)of_w || (unsigned)y >= (unsigned)of_h) return;
  uint16_t *p = &of_fb[y * of_w + x];
  if (a15 >= 15) { *p = (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c & 0xFF) >> 3)); return; }
  uint32_t d = *p;
  int dr = (int)((d >> 11) & 31) << 3, dg = (int)((d >> 5) & 63) << 2, db = (int)(d & 31) << 3;
  int sr = (int)(c >> 16) & 255, sg = (int)(c >> 8) & 255, sb = (int)c & 255;
  int r = dr + (sr - dr) * a15 / 15, g = dg + (sg - dg) * a15 / 15, b = db + (sb - db) * a15 / 15;
  *p = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

/* the soft keys' captions as drawn this frame: the physical keys get them (of_ui.h fk_flush) – every page, whoever draws
   its key row (23 Nov: they kept HOME's ADD .. SONG everywhere) */
static char of_fklab[6][8];
static int of_text(const char *t, int x, int y, int font, uint32_t c, int align)
{
  if (y == 293 && align == VG_CENTER && x % 80 == 40 && x >= 0 && x < 480) {
    char *o = of_fklab[x / 80]; int n = 0; while (t[n] && n < 7) { o[n] = t[n]; n++; } o[n] = 0; }
  if (!of_own(font) || !of_fb) return vg_text(t, x, y, font, c, align);
  const of_font *f = of_face(font);
  if (font & OF_UP && !(font & VG_X2)) y -= f->ascent - of_face(font & ~OF_UP)->ascent;   /* a step up: on the same baseline */
  if (of_vf_on && y == 293 && font == VG_BOLD && align == VG_CENTER && x % 80 == 40 && x < 480 && *t)
    vf_key(VB_F1 + x / 80, x - 37, 287, 74, 28);          /* FOCUS: a soft key with a caption is a stop on the walk */
  int w = of_text_width(t, font);
  if (align == VG_CENTER) x -= w / 2; else if (align == VG_RIGHT) x -= w;
  while (*t) {
    const char *s0 = t; uint32_t cp = of_utf8(&t);
    const of_glyph *g = of_glyph_of(f, cp);
    if (!g) {                                              /* a sign Overfall's tables lack: the SDK draws it */
      char one[5]; int n = (int)(t - s0); for (int i = 0; i < n; i++) one[i] = s0[i]; one[n] = 0;
      x += vg_text(one, x, y + (f->ascent - 13) / 2, font & ~OF_UP, c, VG_LEFT);
      continue;
    }
    const uint8_t *bits = OF_BITS + g->off;
    for (int j = 0, k = 0; j < g->h; j++) for (int i = 0; i < g->w; i++, k++) {
      int v = (bits[k >> 1] >> ((k & 1) * 4)) & 15;
      if (v) of_blend(x + g->x + i, y + g->y + j, c, v);
    }
    x += g->adv;
  }
  return w;
}

/* a hint where room is short: at Overfall's size if it fits in maxw, else a smaller one of Overfall's, else the SDK's, else not at all */
static int of_text_fit(const char *t, int x, int y, int font, uint32_t c, int align, int maxw)
{
  if (maxw <= 0) return 0;
  if (y == 293 && align == VG_CENTER && x % 80 == 40 && x >= 0 && x < 480) {   /* (a soft key's caption, shrunk or not) */
    char *o = of_fklab[x / 80]; int n = 0; while (t[n] && n < 7) { o[n] = t[n]; n++; } o[n] = 0; }
  if (of_text_width(t, font) <= maxw) return of_text(t, x, y, font, c, align);
  if (of_own(font)) {                                      /* a step down Overfall's own sizes first, kept on the same middle */
    int b = font & 0xFF, x2 = font & VG_X2, h0 = of_font_height(font);
    static const int DOWN[2] = { VG_MED, VG_SMALL };
    for (int i = b == VG_BIG ? 0 : b == VG_MED ? 1 : 2; i < 2; i++) {
      int f2 = DOWN[i] | x2;
      if (of_text_width(t, f2) <= maxw) return of_text(t, x, y + (h0 - of_font_height(f2)) / 2, f2, c, align);
    }
  }
  if (of_own(font) && vg_text_width(t, font & ~OF_UP) <= maxw) return vg_text(t, x, y + 1, font & ~OF_UP, c, align);
  { char b[64]; int n = 0, f = of_own(font) ? (VG_SMALL | (font & VG_X2)) : font;   /* never nothing: cut, with ".." */
    while (t[n] && n < 60) { b[n] = t[n]; n++; }
    b[n] = 0;
    while (n > 1) { b[n - 1] = '.'; b[n] = '.'; b[n + 1] = 0; if (of_text_width(b, f) <= maxw) return of_text(b, x, y, f, c, align); n--; }
  }
  return 0;
}

/* the SDK's own, smaller size: for a footnote that must fit */
static int of_text_sdk(const char *t, int x, int y, int font, uint32_t c, int align) { return vg_text(t, x, y, font, c, align); }

#define vg_text of_text
#define vg_text_width of_text_width
#define vg_font_height of_font_height
#endif
