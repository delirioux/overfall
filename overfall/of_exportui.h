/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – EXPORT and IMPORT (MENU > SESSIONS > EXPORT), the control flow's part. Into "VIBE FM/<id>/" on the media:
 *  - the SONG FILE (".overfall"): the whole session – layers, parts, sounds, feel, form, patterns and the song, the
 *    samples and takes it uses – as one file, to keep, to send, to load on another VIBE FM (IMPORT: a .overfall picked
 *    in the sample browser, or dropped on the window);
 *  - the MIX (a stereo WAV, after the master) and the STEMS (a stereo WAV per layer as it sits in the mix, and FX: the
 *    reverb and the delay), 16-bit at the host's rate: the song plays once from the top, in real time, while they are
 *    written. LENGTH: the whole song (its form, or the song of patterns) or a number of bars; then 3 s of tail.
 * The song file's format: "OVFSONG1", a 32-bit count, then per file: a name's length (8 bits), the name, a 32-bit size,
 * the bytes – the files of a session slot as it is kept on the device (little-endian, as WASM is).
 */
#ifndef OF_EXPORTUI_H
#define OF_EXPORTUI_H

enum { XW_SONG, XW_MIX, XW_STEMS, XW_MIXSTEMS, XW_ALL, XW_N };
static const char *const XW_NAME[XW_N] = { "GROOVE FILE", "MIX", "STEMS", "MIX + STEMS", "EVERYTHING" };
static const uint16_t XL_BARS[] = { 0, 4, 8, 16, 32, 64, 128 };   /* 0 = the song */
#define XL_N 7
static int xu_what = XW_ALL, xu_len = 0, xu_fmt = 0;
enum { XF_STUDIO, XF_24, XF_16, XF_N };
static const char *const XF_NAME[XF_N] = { "STUDIO", "24-BIT", "16-BIT" };
static const char *const XF_WHAT[XF_N] = { "32-BIT FLOAT, AS OVERFALL RUNS: FOR MIXING AND MASTERING", "24-BIT: STREAMING, VIDEO, DISTRIBUTION", "16-BIT, DITHERED: CD, SMALL FILES" };
static const int XF_BYTES[XF_N] = { 4, 3, 2 };
/* the file's rate: as Overfall runs, or an industry standard – 44.1 kHz (music, CD, streaming), 48 kHz (video,
 * broadcast), 88.2 / 96 kHz (high resolution); another rate than the running one is converted with a windowed sinc */
static const uint32_t XR_HZ[] = { 0, 44100, 48000, 88200, 96000 };
#define XR_N 5
static int xu_rate;
static uint32_t xu_out_rate(void) { return XR_HZ[xu_rate] ? XR_HZ[xu_rate] : (uint32_t)(SR + 0.5f); }

enum { XS_IDLE, XS_SAVE, XS_BUNDLE, XS_OPEN, XS_RUN, XS_FINISH };
static struct {
  int state, want_audio;
  char base[40];                         /* "OVERFALL_F#m_124" */
  /* the song file */
  int bh, bi, bn; uint32_t boff, bsize; int bhead;
  char bnames[96][32];
  /* the audio */
  int srcs[OF_LAYERS + 2], nsrc, pass, npass, done_files;
  int fh[XP_SLOTS]; uint32_t fpos[XP_SLOTS]; int fhead[XP_SLOTS], nopen, opened;
  int conv; double ratio; uint32_t out_total;      /* converting: input frames per output frame, the file's frames */
  uint32_t total, bars;
  char msg[48];
} XU;
static uint8_t xu_buf[65536];

static int xu_busy(void) { return XU.state != XS_IDLE; }

/* ---- the song's length ------------------------------------------------------------------------------------------ */
static int xu_song_bars(void)
{
  if (PUB.pt_mode == PT_SONG && SG.n) {
    int b = 0;
    for (int i = 0; i < SG.n; i++) { int p = SG.s[i].pat; if (p < PT_N && PT[p].used) b += PT[p].bars * (SG.s[i].reps ? SG.s[i].reps : 1); }
    return b;
  }
  if (PUB.form != FORM_LOOP && S.nsec) { int b = 0; for (int i = 0; i < S.nsec && i < 16; i++) b += S.sec_len[i]; return b; }
  return 0;
}
static int xu_bars(void) { int s = xu_song_bars(); return xu_len == 0 ? (s ? s : 16) : XL_BARS[xu_len]; }

static void xu_name(char *o, const char *tail, const char *ext)
{
  int n = 0;
  for (const char *p = XU.base; *p; p++) o[n++] = *p;
  if (tail) { o[n++] = '_'; for (const char *p = tail; *p && n < 60; p++) o[n++] = (*p == ' ' || *p == '/') ? '_' : *p; }
  for (const char *p = ext; *p; p++) o[n++] = *p;
  o[n] = 0;
}

/* ---- the song file: the session saved into slot 9, then its files into one ------------------------------------------ */
static int xu_list_slot(void)
{
  static char buf[8192];
  int r = vibe_store_list(buf, (int)sizeof buf - 1);
  if (r <= 0) return 0;
  buf[r] = 0;
  const char *pre = "sessions/9/"; int pl = 11;
  XU.bn = 0;
  for (char *l = buf; *l && XU.bn < 96; ) {
    char *e = l; while (*e && *e != '\n') e++;
    int k = 0; while (k < pl && l + k < e && l[k] == pre[k]) k++;
    if (k == pl && e - l - pl < 31) { int n = 0; for (char *q = l + pl; q < e; q++) XU.bnames[XU.bn][n++] = *q; XU.bnames[XU.bn][n] = 0; XU.bn++; }
    l = *e ? e + 1 : e;
  }
  return XU.bn;
}

static int xu_append(int h, const void *d, int n)       /* 1 taken, 0 later, -1 failed */
{
  int r = vibe_media_append(h, d, n);
  return r == 0 ? 1 : r == VIBE_MEDIA_PENDING ? 0 : -1;
}

static void xu_fail(const char *why)
{
  if (XU.bh > 0) vibe_media_close(XU.bh, 0);
  for (int k = 0; k < XU.nopen; k++) if (XU.fh[k] > 0) vibe_media_close(XU.fh[k], 0);
  XU.bh = 0; XU.nopen = 0;
  if (XP.state != XP_OFF) cmd_send(C_EXPORT, 0, 255, 0, 0.0f);
  XU.state = XS_IDLE;
  toast(why);
}

static void xu_bundle_work(void)
{
  if (XU.bh == 0) {
    if (!xu_list_slot()) { xu_fail("THE GROOVE FILE: NOTHING TO WRITE"); return; }
    char nm[80], path[VIBE_MEDIA_PATH]; xu_name(nm, 0, ".overfall");
    int h = vibe_media_create(nm, path, sizeof path);
    if (h == VIBE_MEDIA_PENDING) return;
    if (h < 0) { xu_fail("NO MEDIA TO WRITE TO"); return; }
    XU.bh = h; XU.bi = -1; XU.bhead = 1;
  }
  for (int guard = 0; guard < 8; guard++) {
    if (XU.bhead) {                                        /* the file's head, or the next entry's */
      uint8_t hd[64]; int n = 0;
      if (XU.bi < 0) { const char *m = "OVFSONG1"; for (int i = 0; i < 8; i++) hd[n++] = (uint8_t)m[i]; wr_put32(hd + n, (uint32_t)XU.bn); n += 4; }
      else {
        char full[48]; int k = 0; for (const char *p = "sessions/9/"; *p; p++) full[k++] = *p; for (const char *p = XU.bnames[XU.bi]; *p; p++) full[k++] = *p; full[k] = 0;
        int sz = vibe_store_size(full); XU.bsize = sz > 0 ? (uint32_t)sz : 0; XU.boff = 0;
        int l = (int)strlen(XU.bnames[XU.bi]);
        hd[n++] = (uint8_t)l; for (int i = 0; i < l; i++) hd[n++] = (uint8_t)XU.bnames[XU.bi][i];
        wr_put32(hd + n, XU.bsize); n += 4;
      }
      int r = xu_append(XU.bh, hd, n);
      if (r == 0) return;
      if (r < 0) { xu_fail("WRITING FAILED: THE MEDIA IS FULL?"); return; }
      XU.bhead = 0;
      if (XU.bi < 0) { XU.bi = 0; XU.bhead = 1; continue; }
    }
    if (XU.boff >= XU.bsize) {                             /* this one is done: the next */
      XU.bi++;
      if (XU.bi >= XU.bn) {
        vibe_media_close(XU.bh, 1); XU.bh = 0;
        XU.done_files++;
        if (XU.want_audio) { XU.state = XS_OPEN; XU.pass = 0; } else { XU.state = XS_IDLE; toast("THE GROOVE FILE IS WRITTEN"); }
        return;
      }
      XU.bhead = 1; continue;
    }
    char full[48]; int k = 0; for (const char *p = "sessions/9/"; *p; p++) full[k++] = *p; for (const char *p = XU.bnames[XU.bi]; *p; p++) full[k++] = *p; full[k] = 0;
    uint32_t want = XU.bsize - XU.boff; if (want > sizeof xu_buf) want = sizeof xu_buf;
    int got = vibe_store_read_at(full, (int)XU.boff, xu_buf, (int)want);
    if (got <= 0) { xu_fail("THE GROOVE FILE: A PART WOULD NOT READ"); return; }
    int r = xu_append(XU.bh, xu_buf, got);
    if (r == 0) return;
    if (r < 0) { xu_fail("WRITING FAILED: THE MEDIA IS FULL?"); return; }
    XU.boff += (uint32_t)got;
  }
}

/* ---- the audio: a pass opens its files, the song plays, the rings go into them ------------------------------------ */
static void xu_wav_head(uint8_t *hd, uint32_t frames)
{
  const char *a = "RIFF", *b = "WAVEfmt ", *c = "data";
  for (int i = 0; i < 4; i++) { hd[i] = (uint8_t)a[i]; hd[36 + i] = (uint8_t)c[i]; }
  for (int i = 0; i < 8; i++) hd[8 + i] = (uint8_t)b[i];
  int bps = XF_BYTES[xu_fmt];
  uint32_t bytes = frames * 2u * (uint32_t)bps, rate = xu_out_rate();
  wr_put32(hd + 4, 36 + bytes); wr_put32(hd + 16, 16);
  hd[20] = (uint8_t)(xu_fmt == XF_STUDIO ? 3 : 1); hd[21] = 0; hd[22] = 2; hd[23] = 0;   /* IEEE float or PCM, stereo */
  wr_put32(hd + 24, rate); wr_put32(hd + 28, rate * 2u * (uint32_t)bps);
  hd[32] = (uint8_t)(2 * bps); hd[33] = 0; hd[34] = (uint8_t)(8 * bps); hd[35] = 0;
  wr_put32(hd + 40, bytes);
}

/* frames from a ring into the file's format, in xu_buf: the bytes */
static uint32_t xu_dither = 0x9E3779B9u;
static int xu_pack(const float *src, uint32_t frames)
{
  uint8_t *o = xu_buf; int n = (int)frames * 2;
  if (xu_fmt == XF_STUDIO) { memcpy(o, src, (size_t)n * 4); return n * 4; }
  for (int i = 0; i < n; i++) {
    float v = src[i]; v = v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
    if (xu_fmt == XF_24) {
      int32_t q = (int32_t)(v * 8388607.0f);
      o[0] = (uint8_t)q; o[1] = (uint8_t)(q >> 8); o[2] = (uint8_t)(q >> 16); o += 3;
    } else {                                               /* 16-bit with a little triangular dither */
      xu_dither = xu_dither * 1664525u + 1013904223u; float d1 = (float)(xu_dither >> 9) / 8388608.0f;
      xu_dither = xu_dither * 1664525u + 1013904223u; float d2 = (float)(xu_dither >> 9) / 8388608.0f;
      float f = v * 32767.0f + (d1 - d2);
      int32_t q = (int32_t)(f < 0.0f ? f - 0.5f : f + 0.5f); if (q > 32767) q = 32767; if (q < -32768) q = -32768;
      o[0] = (uint8_t)q; o[1] = (uint8_t)(q >> 8); o += 2;
    }
  }
  return (int)(o - xu_buf);
}

static void xu_open_work(void)
{
  int first = XU.pass * XP_SLOTS, n = XU.nsrc - first; if (n > XP_SLOTS) n = XP_SLOTS;
  if (n <= 0) { XU.state = XS_IDLE; return; }
  while (XU.opened < n) {
    int s = XU.srcs[first + XU.opened];
    char tail[32], nm[96], path[VIBE_MEDIA_PATH];
    if (s == XP_MIX) { const char *q = "MIX"; int k = 0; while (*q) tail[k++] = *q++; tail[k] = 0; }
    else if (s == XP_FX) { const char *q = "FX"; int k = 0; while (*q) tail[k++] = *q++; tail[k] = 0; }
    else { int k = 0; tail[k++] = (char)('0' + (s + 1) / 10); tail[k++] = (char)('0' + (s + 1) % 10); tail[k++] = '_';
           for (const char *q = ROLE_NAME[PUB.role[s] % R_COUNT]; *q && k < 30; q++) tail[k++] = *q; tail[k] = 0; }
    xu_name(nm, tail, ".wav");
    int h = vibe_media_create(nm, path, sizeof path);
    if (h == VIBE_MEDIA_PENDING) return;
    if (h < 0) { xu_fail(XU.opened ? "THE MEDIA TAKES NO MORE FILES AT ONCE" : "NO MEDIA TO WRITE TO"); return; }
    XU.fh[XU.opened] = h; XU.fpos[XU.opened] = 0; XU.fhead[XU.opened] = 1;
    XU.opened++; XU.nopen = XU.opened;
  }
  /* all open: the audio flow plays it from the top */
  XP.total = XU.total; XP.bars = XU.bars; XP.n = (uint8_t)n;
  for (int k = 0; k < n; k++) XP.src[k] = (uint8_t)XU.srcs[first + k];
  VIBE_RELEASE();
  cmd_send(C_EXPORT, 0, (uint8_t)XU.pass, 0, 0.0f);
  XU.state = XS_RUN;
}

/* ---- the rate converter: a Kaiser-windowed sinc, 32 taps, 512 phases (interpolated) --------------------------- */
#define XK_H 16
#define XK_PH 512
static float xk[XK_PH + 1][2 * XK_H];
static float xu_tmp[4096 * 2];
static double xk_sin(double x)                          /* sin(x), for the table only */
{
  const double PI = 3.14159265358979323846;
  x = x - 2.0 * PI * (double)(int64_t)(x / (2.0 * PI)); if (x > PI) x -= 2.0 * PI; if (x < -PI) x += 2.0 * PI;
  double x2 = x * x, t = x, s = x;
  for (int k = 1; k < 12; k++) { t *= -x2 / ((2 * k) * (2 * k + 1)); s += t; }
  return s;
}
static double xk_i0(double x) { double s = 1.0, t = 1.0; for (int k = 1; k < 30; k++) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; }
static void xk_build(double ratio)                        /* ratio: input frames per output frame */
{
  const double PI = 3.14159265358979323846, beta = 8.6;
  double c = (ratio > 1.0 ? 1.0 / ratio : 1.0) * 0.96;  /* the cut: below both rates' Nyquist */
  for (int p = 0; p <= XK_PH; p++) {
    double fr = (double)p / XK_PH, sum = 0.0;
    for (int j = 0; j < 2 * XK_H; j++) {
      double d = (double)(j - XK_H + 1) - fr, x = d / XK_H;
      double w = (x <= -1.0 || x >= 1.0) ? 0.0 : xk_i0(beta * __builtin_sqrt(1.0 - x * x)) / xk_i0(beta);
      double sn = d == 0.0 ? 1.0 : xk_sin(PI * c * d) / (PI * c * d);
      xk[p][j] = (float)(c * sn * w); sum += c * sn * w;
    }
    for (int j = 0; j < 2 * XK_H; j++) xk[p][j] = (float)(xk[p][j] / sum);   /* (unity at DC) */
  }
}
static inline float xk_in(int k, int64_t i, int ch) { return (i < 0 || i >= (int64_t)XU.total) ? 0.0f : xp_ring[k][(i & (XP_RING - 1)) * 2 + ch]; }
/* the next `cnt` output frames of file k, from output frame o, into xu_tmp */
static void xk_run(int k, uint32_t o, int cnt)
{
  for (int n = 0; n < cnt; n++) {
    double t = (double)(o + (uint32_t)n) * XU.ratio;
    int64_t i0 = (int64_t)t; double fr = t - (double)i0;
    double ph = fr * XK_PH; int p = (int)ph; float pf = (float)(ph - p);
    const float *a = xk[p], *b = xk[p + 1];
    float l = 0.0f, r = 0.0f;
    int64_t base = i0 - XK_H + 1;
    for (int j = 0; j < 2 * XK_H; j++) { float c = a[j] + (b[j] - a[j]) * pf; l += c * xk_in(k, base + j, 0); r += c * xk_in(k, base + j, 1); }
    xu_tmp[n * 2] = l; xu_tmp[n * 2 + 1] = r;
  }
}

static void xu_run_work(void)
{
  uint32_t w = XP.w;
  VIBE_ACQUIRE();
  int n = XP.n, all = 1;
  for (int k = 0; k < n; k++) {
    if (XU.fh[k] <= 0) continue;
    if (XU.fhead[k]) {
      uint8_t hd[44]; xu_wav_head(hd, XU.conv ? XU.out_total : XU.total);
      int r = xu_append(XU.fh[k], hd, 44);
      if (r < 0) { xu_fail("WRITING FAILED: THE MEDIA IS FULL?"); return; }
      if (r == 0) { all = 0; continue; }
      XU.fhead[k] = 0;
    }
    if (XU.conv) {                                       /* another rate: what the input so far can give */
      int64_t avail = (XP.state == XP_DONE || w >= XU.total) ? (int64_t)XU.total + XK_H + 1 : (int64_t)w;
      for (int guard = 0; guard < 4 && XU.fpos[k] < XU.out_total; guard++) {
        int64_t omax = (int64_t)(((double)(avail - XK_H - 1)) / XU.ratio);   /* (the taps it needs are in) */
        if (omax > (int64_t)XU.out_total) omax = XU.out_total;
        if (omax <= (int64_t)XU.fpos[k]) break;
        int64_t oldest = (int64_t)(XU.fpos[k] * XU.ratio) - XK_H;
        if ((int64_t)w - oldest > XP_RING - 2048) { xu_fail("THE MEDIA IS TOO SLOW FOR THIS MANY FILES"); return; }
        int cnt = (int)(omax - XU.fpos[k]); if (cnt > 4096) cnt = 4096;
        xk_run(k, XU.fpos[k], cnt);
        int bytes = xu_pack(xu_tmp, (uint32_t)cnt);
        int r = xu_append(XU.fh[k], xu_buf, bytes);
        if (r < 0) { xu_fail("WRITING FAILED: THE MEDIA IS FULL?"); return; }
        if (r == 0) break;
        XU.fpos[k] += (uint32_t)cnt;
      }
      if (XU.fpos[k] < XU.out_total) all = 0;
      continue;
    }
    for (int guard = 0; guard < 6 && XU.fpos[k] < w; guard++) {
      if (w - XU.fpos[k] > XP_RING - 2048) { xu_fail("THE MEDIA IS TOO SLOW FOR THIS MANY FILES"); return; }
      uint32_t at = XU.fpos[k] & (XP_RING - 1), cnt = w - XU.fpos[k];
      if (cnt > XP_RING - at) cnt = XP_RING - at;          /* up to the ring's end */
      if (cnt > 8192) cnt = 8192;                              /* (8192 float frames: xu_buf's 64 KB) */
      int bytes = xu_pack(&xp_ring[k][at * 2], cnt);
      int r = xu_append(XU.fh[k], xu_buf, bytes);
      if (r < 0) { xu_fail("WRITING FAILED: THE MEDIA IS FULL?"); return; }
      if (r == 0) break;
      XU.fpos[k] += cnt;
    }
    if (XU.fpos[k] < XU.total) all = 0;
  }
  if (!all) return;
  /* this pass is written */
  for (int k = 0; k < n; k++) if (XU.fh[k] > 0) { vibe_media_close(XU.fh[k], 1); XU.fh[k] = 0; XU.done_files++; }
  XU.nopen = 0; XU.opened = 0;
  XU.pass++;
  if (XU.pass < XU.npass) { XU.state = XS_OPEN; return; }
  cmd_send(C_EXPORT, 0, 255, 0, 0.0f);
  XU.state = XS_IDLE;
  int k = 0; vg_itoa(XU.done_files, XU.msg); k = (int)strlen(XU.msg);
  for (const char *q = XU.done_files == 1 ? " FILE WRITTEN: VIBE FM / OVERFALL" : " FILES WRITTEN: VIBE FM / OVERFALL"; *q; q++) XU.msg[k++] = *q;
  XU.msg[k] = 0;
  toast(XU.msg);
}

static void xu_work(void)
{
  switch (XU.state) {
  case XS_SAVE:
    if (ss_x_done == 0) return;
    if (ss_x_done < 0) { xu_fail("THE GROOVE FILE: SAVING FAILED"); return; }
    XU.state = XS_BUNDLE; XU.bh = 0;
    break;
  case XS_BUNDLE: xu_bundle_work(); break;
  case XS_OPEN: xu_open_work(); break;
  case XS_RUN: xu_run_work(); break;
  default: break;
  }
}

static struct { int on, i, n; uint64_t off; uint32_t size, got; char path[VIBE_MEDIA_PATH], name[32]; int stage, mem; } XI;

static void xu_start(void)
{
  if (xu_busy()) return;
  if (XI.on) { toast("STILL IMPORTING"); return; }
  if (PUB.lead == 1) { toast("THE HOST LEADS THE TRANSPORT: EXPORT FROM ITS OWN SIDE"); return; }
  memset(&XU, 0, sizeof XU);
  { int k = 0;                                           /* the groove's NAME (letters, digits, - and .; the rest as _), else OVERFALL */
    for (int i = 0; i < 13 && PUB.gname[i]; i++) { char c = PUB.gname[i]; XU.base[k++] = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.' ? c : '_'; }
    if (!k) for (const char *q = "OVERFALL"; *q; q++) XU.base[k++] = *q;
    XU.base[k] = 0;
    name_tail(XU.base, PUB.root, PUB.scale == S_AEOLIAN || PUB.scale == S_DORIAN || PUB.scale == S_PHRYGIAN || PUB.scale == S_HARMMINOR, PUB.bpm); }
  int song = xu_what == XW_SONG || xu_what == XW_ALL;
  if (song && gs_demo) { toast("THE DEMO: NO GROOVE FILE - THE MIX AND STEMS ARE FINE"); return; }   /* (THE DEMO is never saved) */
  int mix = xu_what == XW_MIX || xu_what == XW_MIXSTEMS || xu_what == XW_ALL;
  int stems = xu_what == XW_STEMS || xu_what == XW_MIXSTEMS || xu_what == XW_ALL;
  if (mix) XU.srcs[XU.nsrc++] = XP_MIX;
  if (stems) { for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) XU.srcs[XU.nsrc++] = i; XU.srcs[XU.nsrc++] = XP_FX; }
  XU.want_audio = XU.nsrc > 0;
  XU.npass = (XU.nsrc + XP_SLOTS - 1) / XP_SLOTS;
  XU.bars = (uint32_t)xu_bars();
  float bpm = PUB.bpm > 20.0f ? PUB.bpm : 120.0f;
  { double sec = xu_len == 0 && PUB.pt_mode == PT_SONG && SG.n ? (double)sg_secs(-1, 1)   /* (each slot in its METER and tempo) */
                                                       : (double)XU.bars * (MT_BL[PUB.mt % MT_COUNT] / 4.0) * 60.0 / bpm;
    XU.total = (uint32_t)(sec * SR + 3.0 * SR); }
  { uint32_t to = xu_out_rate(), from = (uint32_t)(SR + 0.5f);
    XU.conv = to != from;
    if (XU.conv) { XU.ratio = (double)from / (double)to; XU.out_total = (uint32_t)((double)XU.total / XU.ratio); xk_build(XU.ratio); } }
  if (song) { if (ss_state != SS_IDLE) { toast("A SESSION IS BEING SAVED: TRY AGAIN"); return; } ss_x_done = 0; ss_save(SS_XSLOT); XU.state = XS_SAVE; }
  else XU.state = XS_OPEN;
  toast(XU.npass > 1 ? "EXPORT: THE GROOVE PLAYS ONCE FOR EVERY 7 FILES" : "EXPORT: THE GROOVE PLAYS FROM THE TOP");
}

static void xu_stop(void) { if (xu_busy()) xu_fail("EXPORT STOPPED"); }

/* ---- IMPORT: a .overfall into slot 9, then loaded ------------------------------------------------------------- */
static uint8_t *xi_data; static uint32_t xi_cap;
#define xi_mem xp_mem.imp                                /* a part is gathered here before it is stored (EXPORT's rings, idle now) */
_Static_assert(sizeof(of_ssfile) <= sizeof xp_mem.imp, "the session file must fit the import buffer");

static int xi_is_song(const char *n)
{
  int l = (int)strlen(n); const char *x = ".overfall";
  if (l < 10) return 0;
  for (int i = 0; i < 9; i++) if ((n[l - 9 + i] | 32) != x[i]) return 0;
  return 1;
}
static char xi_wait[VIBE_MEDIA_PATH];
static void xi_go(int a) { (void)a; xi_start(xi_wait); }
static void xi_start(const char *path)
{
  if (XI.on || xu_busy()) { toast("STILL BUSY"); return; }
  if (path != xi_wait) { int n = 0; while (path[n] && n < VIBE_MEDIA_PATH - 1) { xi_wait[n] = path[n]; n++; } xi_wait[n] = 0; }
  if (gs_hold(xi_go, 0)) return;                         /* (the groove now saved first) */
  memset(&XI, 0, sizeof XI);
  int n = 0; while (path[n] && n < VIBE_MEDIA_PATH - 1) { XI.path[n] = path[n]; n++; } XI.path[n] = 0;
  XI.on = 1; XI.stage = 0; xi_data = xi_mem; xi_cap = sizeof xi_mem;
  toast("IMPORTING THE GROOVE ...");
}
/* the demo, built in (of_demo.h): unpacked at the end of the import buffer, read from there as a file would be */
#include "of_demo.h"
#define DEMO_AT (sizeof xi_mem - DEMO_RAW)
_Static_assert(DEMO_RAW + 2u * sizeof(of_ssfile) <= sizeof xp_mem.imp, "the demo must fit the import buffer");
static int xi_take(void *d, uint64_t off, int n)       /* as vibe_media_read: from the media, or the demo */
{
  if (!XI.mem) return vibe_media_read(XI.path, off, d, n);
  if (off >= DEMO_RAW) return 0;
  if ((uint64_t)n > DEMO_RAW - off) n = (int)(DEMO_RAW - off);
  memcpy(d, xi_mem + DEMO_AT + off, (size_t)n);
  return n;
}
static void demo_go(int a) { (void)a; demo_start(); }
static void demo_start(void)
{
  if (XI.on || xu_busy()) { toast("STILL BUSY"); return; }
  if (gs_hold(demo_go, 0)) return;                       /* (the groove now saved first) */
  uint8_t *o = xi_mem + DEMO_AT; uint32_t n = 0, p = 0;
  while (p < DEMO_PACKED && n < DEMO_RAW) {             /* the packing: tools/mkdemo.py */
    uint32_t t = DEMO_Z[p++];
    if (t < 0x80) { for (uint32_t k = 0; k <= t && n < DEMO_RAW; k++) o[n++] = DEMO_Z[p++]; }
    else { uint32_t l = (t & 0x7F) + 3, off = DEMO_Z[p] | (uint32_t)DEMO_Z[p + 1] << 8; p += 2; if (!off || off > n) break; for (uint32_t k = 0; k < l && n < DEMO_RAW; k++, n++) o[n] = o[n - off]; }
  }
  if (n != DEMO_RAW) { toast("THE DEMO IS DAMAGED"); return; }
  memset(&XI, 0, sizeof XI);
  XI.on = 1; XI.mem = 1; XI.stage = 0; xi_data = xi_mem; xi_cap = (uint32_t)DEMO_AT;
  ss_play_after = 1;
  toast("THE DEMO IS ON ITS WAY ...");
}
static int xi_read(void *d, uint32_t n)               /* 1 read, 0 later, -1 failed */
{
  int r = xi_take(d, XI.off, (int)n);
  if (r == VIBE_MEDIA_PENDING) return 0;
  if (r != (int)n) return r < 0 ? -1 : (r == 0 ? -1 : 0);   /* (a short read: ask again for the whole) */
  XI.off += n;
  return 1;
}
static void xi_work(void)
{
  if (!XI.on) return;
  for (int guard = 0; guard < 16; guard++) {
    if (XI.stage == 0) {                                   /* the head */
      uint8_t hd[12]; int r = xi_read(hd, 12);
      if (r == 0) return;
      const char *m = "OVFSONG1"; int ok = r > 0; for (int i = 0; i < 8 && ok; i++) if (hd[i] != (uint8_t)m[i]) ok = 0;
      if (!ok) { XI.on = 0; toast("NOT AN OVERFALL GROOVE FILE"); return; }
      XI.n = (int)(hd[8] | hd[9] << 8 | hd[10] << 16 | (uint32_t)hd[11] << 24); XI.i = 0; XI.stage = 1;
      { static const char *const G[6] = { "sessions/9/gm", "sessions/9/gl", "sessions/9/gc", "sessions/9/gp",   /* (an earlier song's gig setup: gone – this one brings its own, or none) */
                                          "sessions/9/sh", "sessions/9/th" };   /* (and what the card was said to hold: the files change now) */
        for (int k = 0; k < 6; k++) vibe_store_delete(G[k]); }
    } else if (XI.stage == 1) {                            /* an entry's name and size */
      if (XI.i >= XI.n) { XI.on = 0; ss_load(SS_XSLOT); return; }
      uint8_t l; int r = xi_read(&l, 1); if (r == 0) return;
      if (r < 0 || l == 0 || l > 30) { XI.on = 0; toast("THE GROOVE FILE IS DAMAGED"); return; }
      XI.stage = 2; XI.name[0] = (char)l;
    } else if (XI.stage == 2) {
      int l = (uint8_t)XI.name[0]; uint8_t b[36];
      int r = xi_read(b, (uint32_t)l + 4); if (r == 0) return;
      if (r < 0) { XI.on = 0; toast("THE GROOVE FILE IS DAMAGED"); return; }
      for (int i = 0; i < l; i++) { char c = (char)b[i]; if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-')) { XI.on = 0; toast("THE GROOVE FILE IS DAMAGED"); return; } XI.name[i] = c; }
      XI.name[l] = 0;
      XI.size = b[l] | b[l + 1] << 8 | b[l + 2] << 16 | (uint32_t)b[l + 3] << 24; XI.got = 0;
      if (XI.size > xi_cap) { XI.on = 0; toast("A PART OF THE GROOVE IS TOO BIG"); return; }
      XI.stage = 3;
    } else {                                               /* its bytes, then into the slot */
      while (XI.got < XI.size) {
        uint32_t want = XI.size - XI.got; if (want > 65536) want = 65536;
        int r = xi_take(xi_data + XI.got, XI.off, (int)want);
        if (r == VIBE_MEDIA_PENDING) return;
        if (r <= 0) { XI.on = 0; toast("THE GROOVE FILE ENDS TOO SOON"); return; }
        XI.got += (uint32_t)r; XI.off += (uint64_t)r;
        if (++guard > 24) return;
      }
      char full[48]; int k = 0; for (const char *p = "sessions/9/"; *p; p++) full[k++] = *p; for (const char *p = XI.name; *p; p++) full[k++] = *p; full[k] = 0;
      if (vibe_store_write(full, xi_data, (int)XI.size) != 0) { XI.on = 0; toast("STORING FAILED: THE CARD IS FULL?"); return; }
      XI.i++; XI.stage = 1;
    }
  }
}

/* ---- the page --------------------------------------------------------------------------------------------------- */
static int export_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (xu_busy() || !d) return 1;
    if (e->id == VE_1 || e->id == VE_DATA) { xu_what = (xu_what + d + XW_N) % XW_N; return 1; }
    if (e->id == VE_2) { xu_len += d; if (xu_len < 0) xu_len = 0; if (xu_len >= XL_N) xu_len = XL_N - 1; return 1; }
    if (e->id == VE_3) { xu_fmt += d; if (xu_fmt < 0) xu_fmt = 0; if (xu_fmt >= XF_N) xu_fmt = XF_N - 1; return 1; }
    if (e->id == VE_4) { xu_rate += d; if (xu_rate < 0) xu_rate = 0; if (xu_rate >= XR_N) xu_rate = XR_N - 1; return 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_ENTER: case VB_DATA_PUSH: case VB_F6: if (xu_busy()) xu_stop(); else xu_start(); return 1;
  case VB_STOP: if (xu_busy()) { xu_stop(); return 1; } return 0;
  default: return 0;
  }
}

static void draw_export(void)
{
  int tx = 12 + vg_text("EXPORT", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 12;
  of_text_fit("INTO VIBE FM / OVERFALL ON THE MEDIA", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 472 - tx);
  vg_round(4, 48, 472, 232, 6, PANEL);
  int song = xu_what == XW_SONG || xu_what == XW_ALL;
  int mix = xu_what == XW_MIX || xu_what == XW_MIXSTEMS || xu_what == XW_ALL;
  int stems = xu_what == XW_STEMS || xu_what == XW_MIXSTEMS || xu_what == XW_ALL;
  int nl = 0; for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) nl++;
  int bars = xu_bars();
  float bpm = PUB.bpm > 20.0f ? PUB.bpm : 120.0f;
  int secs = (int)(bars * 4 * 60.0f / bpm + 3.0f);
  char b[64]; int n;
  int y = 56;
  if (!xu_busy()) {
    vg_text(XW_NAME[xu_what], 16, y, VG_BIG, TEAL, VG_LEFT); y += 36;
    if (song) { vg_text("THE GROOVE FILE (.OVERFALL): ALL OF IT, TO LOAD AGAIN", 16, y, VG_SMALL, TEXT2, VG_LEFT); y += 22; }
    if (mix) { vg_text("THE MIX: A STEREO WAV, AFTER THE MASTER", 16, y, VG_SMALL, TEXT2, VG_LEFT); y += 22; }
    if (stems) {
      n = 0; vg_itoa(nl, b); n = (int)strlen(b);
      for (const char *q = " STEMS (A WAV PER LAYER) + FX (THE ROOM AND THE DELAY)"; *q; q++) b[n++] = *q; b[n] = 0;
      of_text_fit(b, 16, y, VG_SMALL, TEXT2, VG_LEFT, 450); y += 22;
    }
    if (mix || stems) {
      int files = (mix ? 1 : 0) + (stems ? nl + 1 : 0), passes = (files + XP_SLOTS - 1) / XP_SLOTS;
      n = 0; vg_itoa(bars, b); n = (int)strlen(b);
      for (const char *q = " BARS + 3 S TAIL = "; *q; q++) b[n++] = *q;
      vg_itoa(secs / 60, b + n); n = (int)strlen(b); b[n++] = ':'; b[n++] = (char)('0' + secs % 60 / 10); b[n++] = (char)('0' + secs % 10);
      if (passes > 1) { for (const char *q = ", PLAYED "; *q; q++) b[n++] = *q; vg_itoa(passes, b + n); n = (int)strlen(b); for (const char *q = " TIMES"; *q; q++) b[n++] = *q; }
      b[n] = 0;
      vg_text(b, 16, y + 6, VG_MED, FOAM, VG_LEFT); y += 32;
      vg_text(XF_WHAT[xu_fmt], 16, y, VG_SMALL, TEXT2, VG_LEFT); y += 20;
      vg_text("IT PLAYS IN REAL TIME, FROM THE TOP: LET IT RUN", 16, y, VG_SMALL, DIM, VG_LEFT);
    }
    vg_text("ENTER: EXPORT", 240, 250, VG_BOLD, TEAL, VG_CENTER);
  } else {
    const char *what = XU.state == XS_SAVE || XU.state == XS_BUNDLE ? "WRITING THE GROOVE FILE" : XU.state == XS_OPEN ? "OPENING THE FILES" : "RECORDING";
    vg_text(what, 16, y, VG_BIG, WARN, VG_LEFT); y += 40;
    if (XU.state == XS_RUN || XU.state == XS_OPEN) {
      uint32_t w = XP.w; float f = XU.total ? (float)w / (float)XU.total : 0.0f; if (f > 1.0f) f = 1.0f;
      vg_round(16, y, 448, 18, 4, PANEL2); vg_round(16, y, (int)(448 * f), 18, 4, TEAL); y += 28;
      n = 0; for (const char *q = "PASS "; *q; q++) b[n++] = *q; vg_itoa(XU.pass + 1, b + n); n = (int)strlen(b); b[n++] = '/'; vg_itoa(XU.npass, b + n); n = (int)strlen(b);
      for (const char *q = "   "; *q; q++) b[n++] = *q;
      int left = (int)((XU.total > w ? XU.total - w : 0) / SR); vg_itoa(left / 60, b + n); n = (int)strlen(b); b[n++] = ':'; b[n++] = (char)('0' + left % 60 / 10); b[n++] = (char)('0' + left % 10);
      for (const char *q = " LEFT"; *q; q++) b[n++] = *q; b[n] = 0;
      vg_text(b, 16, y, VG_MED, FOAM, VG_LEFT); y += 30;
    } else if (XU.state == XS_BUNDLE && XU.bn) {
      float f = (float)XU.bi / (float)XU.bn; if (f < 0.0f) f = 0.0f;
      vg_round(16, y, 448, 18, 4, PANEL2); vg_round(16, y, (int)(448 * f), 18, 4, TEAL); y += 28;
    }
    vg_text("ENTER OR STOP: STOP (THE FILES ARE THROWN AWAY)", 240, 250, VG_SMALL, DIM, VG_CENTER);
  }
  const char *len = xu_len == 0 ? (xu_song_bars() ? "THE GROOVE" : "16 BARS") : 0;
  char lb[16]; if (!len) { vg_itoa(XL_BARS[xu_len], lb); int k = (int)strlen(lb); const char *q = " BARS"; while (*q) lb[k++] = *q++; lb[k] = 0; len = lb; }
  char rate[24];
  { uint32_t hz = xu_out_rate(); int k = 0; vg_itoa((int)(hz / 1000), rate); k = (int)strlen(rate);
    if (hz % 1000) { rate[k++] = '.'; rate[k++] = (char)('0' + (hz % 1000) / 100); }
    const char *q = xu_rate ? " kHz" : " kHz AS IS"; while (*q) rate[k++] = *q++; rate[k] = 0; }
  const char *K[4] = { "WHAT", "LENGTH", "FORMAT", "RATE" };
  const char *V[4] = { XW_NAME[xu_what], len, XF_NAME[xu_fmt], rate };
  knobs4(K, V, 0);
  static const char *const F[6] = { 0, 0, 0, 0, 0, "EXPORT" };
  fkeys(F, xu_busy() ? 32 : 0);
}

#endif
