/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – CATCH, the control flow's part: the page, and the analysis of a take. The pitch tracker (YIN) runs a few
 * frames per call, spread over the drawing, so the sound is never interrupted. From the pitch track come the notes,
 * from the notes the key (Krumhansl profiles) and a chord per bar, and from all of it the take's name.
 */
#ifndef OF_CATCHUI_H
#define OF_CATCHUI_H
#include "of_catch.h"

/* ---- the pitch tracker ---------------------------------------------------------------------------------------- */
#define YW 384                         /* window, at the analysis rate (~16 kHz) */
#define YTAU 260                       /* longest period looked for (~62 Hz) */
#define YHOP 256
#define MAXHOP 4200

static float yin_x[YW + YTAU + 4];
static float yin_d[YTAU + 2];

/* the take, decimated by d, from rec sample `start`; returns 0 if not enough samples */
static int yin_load(uint32_t start, int d, uint32_t len)
{
  int need = YW + YTAU;
  if (start + (uint32_t)(need * d) > len) return 0;
  for (int i = 0; i < need; i++) {
    int acc = 0;
    for (int k = 0; k < d; k++) acc += rec_buf[start + (uint32_t)(i * d + k)];
    yin_x[i] = acc * (1.0f / 32768.0f) / d;
  }
  return 1;
}

/* YIN on yin_x: returns the MIDI pitch (float) or -1, and the window's RMS */
static float yin_run(float fs, float *rms_out)
{
  float e = 0.0f;
  for (int i = 0; i < YW; i++) e += yin_x[i] * yin_x[i];
  *rms_out = vd_sqrt(e / YW);
  if (*rms_out < 0.004f) return -1.0f;
  int tmin = (int)(fs / 1100.0f); if (tmin < 2) tmin = 2;
  int tmax = (int)(fs / 62.0f); if (tmax > YTAU) tmax = YTAU;
  float run = 0.0f;
  yin_d[0] = 1.0f;
  int best = -1;
  for (int t = 1; t <= tmax; t++) {
    float s = 0.0f;
    for (int i = 0; i < YW; i++) { float df = yin_x[i] - yin_x[i + t]; s += df * df; }
    run += s;
    yin_d[t] = run > 0.0f ? s * t / run : 1.0f;
    if (t >= tmin + 1 && best < 0 && yin_d[t - 1] < 0.15f && yin_d[t] > yin_d[t - 1]) best = t - 1;
  }
  if (best < 0) {                      /* no dip under the threshold: the lowest one, if it is clear enough */
    float lo = 1.0f;
    for (int t = tmin; t <= tmax; t++) if (yin_d[t] < lo) { lo = yin_d[t]; best = t; }
    if (lo > 0.3f) return -1.0f;
  }
  /* parabolic interpolation */
  float tau = (float)best;
  if (best > 1 && best < tmax) {
    float a = yin_d[best - 1], b = yin_d[best], c = yin_d[best + 1], den = a - 2.0f * b + c;
    if (den > 1e-9f) tau += 0.5f * (a - c) / den;
  }
  float f = fs / tau;
  return 69.0f + 12.0f * vd_log2(f / 440.0f);
}

/* ---- the analysis --------------------------------------------------------------------------------------------- */
typedef struct { uint16_t step, len; uint8_t note, vel; float at; } ct_note;   /* at: where it began, in sixteenths (unsnapped) */
#define CT_NOTES 400

static struct {
  int stage;                           /* 0 none, 1 pitch tracking, 2 done */
  uint32_t take;                       /* CT.take_no it belongs to */
  int d; float fs; uint32_t len; int lat;
  int nh, h;                           /* hops in the take, hops done */
  float midi[MAXHOP], rms[MAXHOP];
  ct_note note[CT_NOTES]; int nn;
  int root, scale;                     /* found key: S_IONIAN or S_AEOLIAN */
  uint8_t chord[OF_MAXBARS];           /* scale degree per bar */
  int bars; float bpm;
  int grid;                            /* SNAP: RT_* – the notes land on that grid, and the layer is on it */
  int oct;                             /* octave shift */
  int sel;                             /* selected note */
  char name[24];
  int is_bass;
  int src;                             /* AK_*: where the notes came from */
  int nc, c, cd; float cfs;            /* chords from the sound: frames, frames done, decimation, their rate */
  float chb[OF_MAXBARS][12], chl[OF_MAXBARS][12], cht[12];   /* per bar: the notes sounding, the lowest; the whole take */
} A;
enum { AK_VOICE, AK_KEYS, AK_CHORDS };   /* one voice heard (sung, one line played) / the keys played / chords heard */


static float steps_per_hop(void) { return (float)(YHOP * A.d) / CT.rate * A.bpm / 60.0f * 4.0f; }

static int c_lane_mode;                 /* REC on a lane (of the CATCH globals below) */
static void an_start(void)
{
  A.take = CT.take_no;
  A.len = CT.len;
  VIBE_ACQUIRE();
  A.d = (int)(CT.rate / 16000.0f + 0.5f); if (A.d < 1) A.d = 1;
  A.fs = CT.rate / A.d;
  A.lat = CT.lat;
  A.bpm = CT.bpm > 0.0f ? CT.bpm : 120.0f;
  A.bars = CT.bars_done ? CT.bars_done : 1;
  A.nh = (int)((A.len > (uint32_t)A.lat ? A.len - (uint32_t)A.lat : 0) / (uint32_t)(YHOP * A.d));
  if (A.nh > MAXHOP) A.nh = MAXHOP;
  A.h = 0; A.stage = 1; A.nn = 0; A.sel = 0; A.oct = 0;
  A.grid = RT_16;                                       /* (SNAP: found when the take is read) */
  A.src = ctm_n >= 3 && !c_lane_mode ? AK_KEYS : AK_VOICE;   /* keys played: they are the take, exactly (REC on a lane: the input only) */
  if (A.src == AK_KEYS) A.nh = 0;
  A.nc = A.c = 0;
}

/* ---- chords from the sound: what sounds at once, in 12 pitch classes, per bar (a 4096-point FFT at ~8 kHz, a frame
   every quarter second) – for a take of chords, which the pitch tracker (one voice) cannot follow ---------------- */
#define CF_N 4096
#define CF_HOP 2048
static float ch_re[CF_N], ch_im[CF_N], ch_cos[CF_N / 2], ch_sin[CF_N / 2], ch_win[CF_N];
static int ch_ready;
static void ch_fft(void)
{
  if (!ch_ready) {
    for (int i = 0; i < CF_N / 2; i++) { ch_cos[i] = vd_sin((float)i / CF_N + 0.25f); ch_sin[i] = -vd_sin((float)i / CF_N); }
    for (int i = 0; i < CF_N; i++) ch_win[i] = 0.5f - 0.5f * vd_sin((float)i / CF_N + 0.25f);
    ch_ready = 1;
  }
  for (int i = 1, j = 0; i < CF_N; i++) {
    int bit = CF_N >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { float t = ch_re[i]; ch_re[i] = ch_re[j]; ch_re[j] = t; t = ch_im[i]; ch_im[i] = ch_im[j]; ch_im[j] = t; }
  }
  for (int len = 2; len <= CF_N; len <<= 1) {
    int st = CF_N / len;
    for (int i = 0; i < CF_N; i += len)
      for (int k = 0; k < len / 2; k++) {
        float wr = ch_cos[k * st], wi = ch_sin[k * st];
        float *ar = &ch_re[i + k], *ai = &ch_im[i + k], *br = &ch_re[i + k + len / 2], *bi = &ch_im[i + k + len / 2];
        float tr = *br * wr - *bi * wi, ti = *br * wi + *bi * wr;
        *br = *ar - tr; *bi = *ai - ti; *ar += tr; *ai += ti;
      }
  }
}

static void ch_start(void)
{
  memset(A.chb, 0, sizeof A.chb); memset(A.chl, 0, sizeof A.chl); memset(A.cht, 0, sizeof A.cht);
  A.cd = (int)(CT.rate / 8000.0f + 0.5f); if (A.cd < 1) A.cd = 1;
  A.cfs = CT.rate / A.cd;
  uint32_t use = A.len > (uint32_t)A.lat ? A.len - (uint32_t)A.lat : 0, need = (uint32_t)(CF_N * A.cd);
  A.nc = use > need ? (int)((use - need) / (uint32_t)(CF_HOP * A.cd)) + 1 : 0;
  A.c = 0;
}

/* one frame: its pitch classes into its bar */
static void ch_frame(int c)
{
  uint32_t start = (uint32_t)A.lat + (uint32_t)(c * CF_HOP * A.cd);
  if (start + (uint32_t)(CF_N * A.cd) > A.len) return;
  float e = 0.0f;
  for (int i = 0; i < CF_N; i++) {
    int acc = 0;
    for (int k = 0; k < A.cd; k++) acc += rec_buf[start + (uint32_t)(i * A.cd + k)];
    float x = acc * (1.0f / 32768.0f) / A.cd;
    e += x * x; ch_re[i] = x * ch_win[i]; ch_im[i] = 0.0f;
  }
  if (vd_sqrt(e / CF_N) < 0.006f) return;                        /* silence */
  ch_fft();
  float bw = A.cfs / CF_N;
  int k0 = (int)(52.0f / bw), k1 = (int)(2100.0f / bw); if (k1 > CF_N / 2 - 2) k1 = CF_N / 2 - 2;
  float top = 0.0f;
  for (int k = k0; k <= k1; k++) { float m = vd_sqrt(ch_re[k] * ch_re[k] + ch_im[k] * ch_im[k]); ch_im[k] = m; if (m > top) top = m; }
  if (top <= 0.0f) return;
  float w[12] = { 0 }, sum = 0.0f; int low = -1;
  for (int k = k0 + 1; k < k1; k++) {
    float a = ch_im[k - 1], b = ch_im[k], cc = ch_im[k + 1];
    if (b < top * 0.1f || b <= a || b < cc) continue;                /* the peaks only: the notes, not the spread between them */
    float den = a - 2.0f * b + cc, p = den < -1e-9f ? 0.5f * (a - cc) / den : 0.0f;
    float midi = 69.0f + 12.0f * vd_log2((k + p) * bw / 440.0f);
    int pc = (((int)(midi + 0.5f)) % 12 + 12) % 12;
    w[pc] += b; sum += b;
    if (low < 0 && b > top * 0.25f) low = pc;                         /* the lowest clear note: the bass */
  }
  if (sum <= 0.0f) return;
  float spbar = CT.rate * 60.0f / A.bpm * (g_bl / 4.0f);              /* rec samples per bar (the METER) */
  int bar = (int)((c * CF_HOP * A.cd + CF_N * A.cd / 2) / spbar);
  if (bar < 0 || bar >= A.bars || bar >= OF_MAXBARS) return;
  for (int k = 0; k < 12; k++) { A.chb[bar][k] += w[k] / sum; A.cht[k] += w[k] / sum; }
  if (low >= 0) A.chl[bar][low] += 1.0f;
}

/* one voice, or chords? A voice the pitch tracker follows most of the time; chords it mostly cannot */
static int an_is_chords(void)
{
  float top = 0.0f;
  for (int h = 0; h < A.nh; h++) if (A.rms[h] > top) top = A.rms[h];
  float gate = vd_maxf(0.006f, top * 0.08f);
  int loud = 0, pitched = 0;
  for (int h = 0; h < A.nh; h++) if (A.rms[h] >= gate) { loud++; if (A.midi[h] > 0.0f) pitched++; }
  return loud > 20 && pitched * 2 < loud;
}

/* the keys played, onto SNAP's grid: chords stay chords */
static void an_from_keys(void)
{
  int spb = rt_spb(A.grid), total = A.bars * spb;
  float gs = (float)spb / (float)g_bl, k16 = A.bpm / 60.0f * 4.0f / CT.rate;   /* rec samples -> sixteenths */
  int n = ctm_n; VIBE_ACQUIRE();
  A.nn = 0;
  for (int i = 0; i < n && A.nn < CT_NOTES; i++) {
    const ct_mev *m = &ctm[i];
    uint32_t t1 = m->t1 ? m->t1 : A.len;
    float at = m->t0 * k16, en = t1 * k16;
    int s = (int)(at * gs + 0.5f), e = (int)(en * gs + 0.5f);
    if (s >= total) continue;
    if (e <= s) e = s + 1;
    if (e > total) e = total;
    int dup = 0;
    for (int j = 0; j < A.nn; j++) if (A.note[j].step == s && A.note[j].note == m->note) dup = 1;
    if (dup) continue;
    ct_note *o = &A.note[A.nn++];
    o->step = (uint16_t)s; o->len = (uint16_t)(e - s); o->note = m->note; o->vel = m->vel; o->at = at;
  }
}

/* chords heard: the found chord of every bar as notes, held the bar (a layer of what you played) */
static void an_chord_notes(void)
{
  const int8_t *sc = SCALE[A.scale];
  int spb = rt_spb(A.grid);
  A.nn = 0;
  for (int b = 0; b < A.bars && A.nn + 3 <= CT_NOTES; b++) {
    float t = 0.0f; for (int k = 0; k < 12; k++) t += A.chb[b][k];
    if (t <= 0.0f) continue;                                        /* a silent bar: no chord played */
    int dg = A.chord[b], r = (A.root + sc[dg]) % 12;
    int iv[3] = { 0, (sc[(dg + 2) % 7] - sc[dg] + 12) % 12, (sc[(dg + 4) % 7] - sc[dg] + 12) % 12 };
    for (int k = 0; k < 3; k++) {
      ct_note *o = &A.note[A.nn++];
      o->step = (uint16_t)(b * spb); o->len = (uint16_t)spb; o->note = (uint8_t)(48 + r + iv[k]); o->vel = 90; o->at = (float)(b * g_bl);
    }
  }
}

/* the hops' pitches into notes (or the keys played, or the chords heard) */
static void an_chords(void);
static void an_segment(void)
{
  if (A.src == AK_KEYS) { an_from_keys(); return; }
  if (A.src == AK_CHORDS) { an_chord_notes(); return; }
  /* a 5-point median on the pitch track */
  static float med[MAXHOP];
  for (int h = 0; h < A.nh; h++) {
    float w[5]; int n = 0;
    for (int k = -2; k <= 2; k++) { int j = h + k; if (j >= 0 && j < A.nh && A.midi[j] > 0.0f) w[n++] = A.midi[j]; }
    if (A.midi[h] <= 0.0f || n < 3) { med[h] = -1.0f; continue; }
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && w[j] < w[j - 1]; j--) { float t = w[j]; w[j] = w[j - 1]; w[j - 1] = t; }
    med[h] = w[n / 2];
  }
  float top = 0.0f;
  for (int h = 0; h < A.nh; h++) if (A.rms[h] > top) top = A.rms[h];
  float gate = vd_maxf(0.006f, top * 0.08f);
  float sph = steps_per_hop();
  int spb = rt_spb(A.grid), total = A.bars * spb;
  float gs = (float)spb / (float)g_bl;               /* sixteenths of the METER onto the grid's steps */
  A.nn = 0;
  int h = 0;
  while (h < A.nh && A.nn < CT_NOTES) {
    if (med[h] < 0.0f || A.rms[h] < gate) { h++; continue; }
    int h0 = h; float sum = 0.0f; int cnt = 0; float pk = 0.0f;
    float ref = med[h];
    while (h < A.nh && med[h] > 0.0f && A.rms[h] >= gate) {
      if (vd_absf(med[h] - ref) > 0.7f && h - h0 >= 2) {
        /* a new pitch held for 2 hops ends this note */
        if (h + 1 < A.nh && med[h + 1] > 0.0f && vd_absf(med[h + 1] - ref) > 0.7f) break;
      }
      /* a fresh attack (the level jumps after a dip) also ends it */
      if (h - h0 >= 3 && A.rms[h] > A.rms[h - 1] * 1.8f && A.rms[h - 1] < A.rms[h - 2]) break;
      sum += med[h]; cnt++; if (A.rms[h] > pk) pk = A.rms[h];
      if (cnt <= 4) ref = sum / cnt;
      h++;
    }
    if (cnt < 2) { if (h == h0) h++; continue; }
    float st = h0 * sph * gs, en = h * sph * gs;
    int s = (int)(st + 0.5f);
    int e = (int)(en + 0.5f); if (e <= s) e = s + 1;
    if (s >= total) break;
    if (e > total) e = total;
    ct_note *n = &A.note[A.nn];
    int note = (int)(sum / cnt + 0.5f);
    if (A.nn && A.note[A.nn - 1].step == s) continue;                 /* two notes on one step: the first stays */
    if (A.nn && A.note[A.nn - 1].step + A.note[A.nn - 1].len > s) A.note[A.nn - 1].len = (uint16_t)(s - A.note[A.nn - 1].step);
    n->step = (uint16_t)s; n->len = (uint16_t)(e - s); n->note = (uint8_t)note; n->at = h0 * sph;
    n->vel = (uint8_t)vd_clamp(60.0f + 60.0f * pk / vd_maxf(top, 1e-6f), 40.0f, 120.0f);
    A.nn++;
  }
}

static void an_chords(void)
{
  const int8_t *sc = SCALE[A.scale];
  for (int b = 0; b < A.bars; b++) {
    float w[12] = { 0 };
    float first = -1.0f;
    if (A.src == AK_CHORDS) {                           /* what sounded in the bar; its bass counts as the first note */
      float lb = 0.0f;
      for (int k = 0; k < 12; k++) { w[k] = A.chb[b][k]; if (A.chl[b][k] > lb) { lb = A.chl[b][k]; first = (float)k; } }
    } else for (int i = 0; i < A.nn; i++) {
      const ct_note *n = &A.note[i];
      if (n->step / rt_spb(A.grid) != b) continue;
      int pc = ((n->note + 12 * A.oct) % 12 + 12) % 12;
      w[pc] += n->len;
      if (first < 0.0f) first = (float)pc;
    }
    int best = b ? A.chord[b - 1] : 0; float bs = 0.01f;
    for (int dg = 0; dg < 7; dg++) {
      int r = (A.root + sc[dg]) % 12, t = (A.root + sc[(dg + 2) % 7]) % 12, f = (A.root + sc[(dg + 4) % 7]) % 12;
      float s = w[r] * 1.3f + w[t] + w[f] * 0.8f;
      if ((int)first == r) s += A.src == AK_CHORDS ? 0.3f : 0.5f;
      if (dg == 0) s *= 1.1f;
      if (s > bs) { bs = s; best = dg; }
    }
    A.chord[b] = (uint8_t)best;
  }
}

static void an_name(void)
{
  int lo = 127, hi = 0; long sum = 0;
  for (int i = 0; i < A.nn; i++) { int n = A.note[i].note; if (n < lo) lo = n; if (n > hi) hi = n; sum += n; }
  int avg = A.nn ? (int)(sum / A.nn) : 60;
  A.is_bass = avg < 52;
  if (A.src != AK_VOICE) A.is_bass = 0;
  const char *kind = A.nn == 0 ? "TAKE" : A.src != AK_VOICE ? "KEYS" : (A.is_bass ? "BASS" : "VOX");
  int n = 0;
  for (const char *p = kind; *p; p++) A.name[n++] = *p;
  A.name[n++] = '_';
  for (const char *p = NOTE_NAME[A.root]; *p; p++) A.name[n++] = *p;
  if (A.scale == S_AEOLIAN) A.name[n++] = 'm';
  A.name[n++] = '_';
  char b[8]; vg_itoa((int)(A.bpm + 0.5f), b);
  for (const char *p = b; *p; p++) A.name[n++] = *p;
  A.name[n] = 0;
}

/* the bass of bar b (the lowest key played, or the lowest note heard most): -1 when nothing sounds there */
static int an_bass(int b)
{
  if (A.src == AK_CHORDS) { float lb = 0.0f; int pc = -1; for (int k = 0; k < 12; k++) if (A.chl[b][k] > lb) { lb = A.chl[b][k]; pc = k; } return pc; }
  int lo = 128, spb = rt_spb(A.grid);
  for (int i = 0; i < A.nn; i++) if (A.note[i].step / spb == b && A.note[i].note < lo) lo = A.note[i].note;
  return lo < 128 ? lo % 12 : -1;
}

static void an_key(void)
{
  float w[12] = { 0 };
  if (A.src == AK_CHORDS) for (int k = 0; k < 12; k++) w[k] = A.cht[k];
  else for (int i = 0; i < A.nn; i++) w[((A.note[i].note % 12) + 12) % 12] += A.note[i].len;
  int b_first = -1, b_last = -1;
  for (int b = 0; b < A.bars; b++) { int pc = an_bass(b); if (pc >= 0) { if (b_first < 0) b_first = pc; b_last = pc; } }
  float best = -1e9f; int br = 0, bm = 0;
  for (int r = 0; r < 12; r++) for (int m = 0; m < 2; m++) {
    const float *p = m ? KRUM_MIN : KRUM_MAJ;
    float s = 0.0f;
    for (int k = 0; k < 12; k++) s += w[(r + k) % 12] * p[k];
    if (A.src != AK_VOICE) {                               /* chords: a song tends to start and end on its home chord */
      if (r == b_first) s *= 1.04f;
      if (r == b_last) s *= 1.02f;
    }
    if (s > best) { best = s; br = r; bm = m; }
  }
  A.root = br; A.scale = bm ? S_AEOLIAN : S_IONIAN;
}

/* SNAP found by itself: a take sung in threes lands on 1/8T (or 1/16T, in a fast triplet run) – the grid its onsets sit
 * closest to, where a triplet grid must fit them clearly better than the sixteenths (it would fit anything a little) */
static int c_snap_ok(int g);
static float an_off(int g)
{
  float k = (float)rt_spb(g) / (float)g_bl, sum = 0.0f;   /* sixteenths -> the grid's steps */
  for (int i = 0; i < A.nn; i++) { float x = A.note[i].at * k; float d = x - (float)(int)(x + 0.5f); sum += (d < 0.0f ? -d : d) / k; }
  return A.nn ? sum / A.nn : 0.0f;                         /* the mean distance, in sixteenths */
}
static float an_fit(int g) { return an_off(g) / (0.25f * (float)g_bl / (float)rt_spb(g)); }   /* 1: no better than chance */
static void an_snap_auto(void)
{
  A.grid = RT_16;
  if (A.src == AK_CHORDS) return;                          /* chords held a bar: no grid to find */
  an_segment();
  if (A.nn < 4) return;
  if (A.src == AK_KEYS) {                                  /* chords: few onsets, and few fit any grid by chance */
    int on = 0; for (int i = 0; i < A.nn; i++) if (!i || A.note[i].step != A.note[i - 1].step) on++;
    if (on < 8) return;
  }
  float f16 = an_fit(RT_16), f8t = c_snap_ok(RT_8T) ? an_fit(RT_8T) : 9.0f, f16t = c_snap_ok(RT_16T) ? an_fit(RT_16T) : 9.0f;
  if (f8t < f16 * 0.6f && f8t <= f16t) A.grid = RT_8T;
  else if (f16t < f16 * 0.6f) A.grid = RT_16T;
}

/* a slice of the work; call often (draw, events). Stage 1: the pitch track; 3: the chords from the sound; 2: done */
static void an_finish(void)
{
  if (A.src == AK_CHORDS) { A.grid = RT_16; an_key(); an_chords(); an_segment(); }
  else { an_snap_auto(); an_segment(); an_key(); an_chords(); }
  an_name();
  A.stage = 2;
}
static void an_work(void)
{
  if (CT.state == CT_DONE && CT.take_no != A.take) an_start();
  if (A.stage == 1) {
    int per = 24;
    while (per-- > 0 && A.h < A.nh) {
      uint32_t start = (uint32_t)A.lat + (uint32_t)(A.h * YHOP * A.d);
      float r = 0.0f, m = -1.0f;
      if (yin_load(start, A.d, A.len)) m = yin_run(A.fs, &r);
      A.midi[A.h] = m; A.rms[A.h] = r;
      A.h++;
    }
    if (A.h < A.nh) return;
    if (A.src == AK_VOICE && an_is_chords()) { A.src = AK_CHORDS; ch_start(); A.stage = 3; return; }
    an_finish();
  } else if (A.stage == 3) {
    int per = 6;
    while (per-- > 0 && A.c < A.nc) ch_frame(A.c++);
    if (A.c >= A.nc) an_finish();
  }
}

/* how far the calculating is, 0..1 */
static float an_progress(void)
{
  float done = (float)A.h + 4.0f * A.c, all = (float)A.nh + 4.0f * (A.stage == 3 ? A.nc : A.nh / 8);
  return all > 0.0f ? vd_clamp(done / all, 0.0f, 1.0f) : 1.0f;
}

/* ---- the page ------------------------------------------------------------------------------------------------- */
static int c_bars = 8, c_band = 1, c_click = 0, c_input = 0;
static float c_gain_db = 0.0f;
static int c_input_asked;
static int c_slot = -1, c_kept;         /* the take's layer while previewed / kept */
/* REC on a lane (24 Nov): the take goes straight into that lane (c_target; -1: a new lane), then a short review */
static int c_target = -1, c_new_lane, c_applied;
static int c_stretch;
static int c_fit;                       /* FIT BAND done on this take (UNDO takes it back too) */                   /* STRETCH (26 Nov): a take shorter than the pattern, drawn out over all of it */
static uint8_t c_smp;                   /* REC on a SAMPLE lane (25 Nov): the take is its sample, not notes */
static void lane_sample_done(void);     /* (of_samplingui.h) */
static uint32_t c_done_take;
static float c_live_midi = -1.0f, c_live_rms;

static int preset_index(const char *name)
{
  for (int i = 0; i < N_PRESET; i++) if (strcmp(PRESET[i].name, name) == 0) return i;
  return 0;
}

static void c_open(void)
{
  if (!c_input_asked) { vibe_request(VIBE_REQ_AUDIO_INPUT); c_input_asked = 1; }
}

static void c_arm(void)
{
  float g = vd_exp2(c_gain_db / 6.0206f);
  int cnt = c_lane_mode && !c_smp;                      /* a TAKE: 1 2 3 4 first, also with the band running (26 Nov) */
  cmd_send(C_CT_ARM, 0, (uint8_t)c_bars, (uint8_t)(c_band | (c_input << 1) | (c_click << 2) | (cnt << 3)), g);
  A.stage = 0;
  u_playing = 1;
}

static void c_kill_preview(void)
{
  if (c_slot >= 0 && !c_kept) cmd_send(C_TAKE_KILL, (uint8_t)c_slot, 0, 0, 0.0f);
  c_slot = -1; c_kept = 0;
}

/* the lane's length for the take: its bars, to the next of 1, 2, 4, 8, 16 (24 Nov: 1 and 2 too) */
static int c_take_bars(void) { int b = c_lane_mode ? c_bars : A.bars; return b <= 1 ? 1 : b <= 2 ? 2 : b <= 4 ? 4 : b <= 8 ? 8 : 16; }
/* a note of the take as the lane gets it: STRETCH drawn out to the pattern, and (rot) turned to where it was played –
   a lane plays from the pattern's bar 1, the take began on the bar it began on (26 Nov) */
static void c_note_at(const ct_note *n, int rot, int *step, int *len)
{
  int bars = c_take_bars(), spb = rt_spb(A.grid), tot = bars * spb;
  float f = c_stretch && A.bars < bars ? (float)bars / (float)A.bars : 1.0f;
  int s = (int)(n->step * f + 0.5f), ln = (int)(n->len * f + 0.5f); if (ln < 1) ln = 1;
  if (rot) s += (CT.bar0 % bars) * spb;
  *step = tot > 0 ? s % tot : s; *len = ln;
}
/* SNAP: 1/8, 1/8T, 1/16, QUINT, 1/16T (coarse to fine) – the grids that fit the METER and the take's bars */
static int c_snap_ok(int g)
{
  int bars = c_take_bars();
  return rt_fits(g) && bars * rt_spb(g) <= RT_STEPS_MAX;
}
static int c_snap_step(int d)
{
  static const uint8_t ORD[5] = { RT_8, RT_8T, RT_16, RT_5, RT_16T };
  int k = 0; while (k < 5 && ORD[k] != A.grid) k++;
  if (k >= 5) k = 2;
  for (int j = k + d; j >= 0 && j < 5; j += d) if (c_snap_ok(ORD[j])) { A.grid = ORD[j]; return 1; }
  return 0;
}

static int c_make_layer(void)
{
  if (c_slot >= 0) return 1;
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return 0; }
  int bars = c_take_bars();
  cmd_send(C_TAKE_MAKE, (uint8_t)slot, (uint8_t)bars, (uint8_t)preset_index(c_lane_mode || A.src != AK_VOICE ? "E PIANO" : A.is_bass ? "ROUND BASS" : "SOFT LEAD"), (float)(A.grid + (A.src == AK_KEYS ? 100 : 0)));   /* (on SNAP's grid; keys: the sound they were played with, +100) */
  for (int i = 0; i < A.nn; i++) {
    const ct_note *n = &A.note[i];
    int note = n->note + 12 * A.oct;
    if (note < 0 || note > 127) continue;
    int st, ln; c_note_at(n, 1, &st, &ln);
    int lq = ln * 4 - 1; if (lq > 255) lq = 255; if (lq < 1) lq = 1;
    cmd_send(C_TAKE_NOTE, (uint8_t)slot, (uint8_t)note, (uint8_t)lq, (float)(st * 256 + n->vel));
  }
  c_slot = slot; c_kept = 0;
  return 1;
}

/* the take's notes into a lane: its part replaced (the first time kept for UNDO), or a new lane made */
/* OVERDUB (26 Nov): the takes so far, as the lane has them (its steps at c_od_spb a bar); the next take adds to them */
static struct { uint16_t step, len; uint8_t note, vel; } c_od[CT_NOTES];
static int c_odn, c_od_spb;
static int c_od_has(int note, int st, int tol)          /* a note there already (in the take's grid) */
{
  int spb = rt_spb(A.grid);
  for (int i = 0; i < c_odn; i++) if (c_od[i].note == note) { int s = c_od[i].step * spb / c_od_spb, d = s - st; if (d <= tol && d >= -tol) return 1; }
  return 0;
}
static void c_od_keep(void)                             /* the lane's notes now (this take and the ones before) kept */
{
  int spb = rt_spb(A.grid);
  if (c_odn && c_od_spb != spb) for (int i = 0; i < c_odn; i++) { c_od[i].step = (uint16_t)(c_od[i].step * spb / c_od_spb); c_od[i].len = (uint16_t)(c_od[i].len * spb / c_od_spb ? c_od[i].len * spb / c_od_spb : 1); }
  c_od_spb = spb;
  for (int i = 0; i < A.nn && c_odn < CT_NOTES; i++) {
    int note = A.note[i].note + 12 * A.oct, st, ln; if (note < 0 || note > 127) continue;
    c_note_at(&A.note[i], 1, &st, &ln);
    if (c_od_has(note, st, 0)) continue;
    c_od[c_odn].step = (uint16_t)st; c_od[c_odn].len = (uint16_t)ln; c_od[c_odn].note = (uint8_t)note; c_od[c_odn].vel = A.note[i].vel; c_odn++;
  }
}
static void c_send_notes(int slot)
{
  int spb = rt_spb(A.grid), tot = c_take_bars() * spb;
  for (int i = 0; i < c_odn; i++) {                      /* (OVERDUB: what was there stays) */
    int st = c_od[i].step * spb / c_od_spb, ln = c_od[i].len * spb / c_od_spb; if (ln < 1) ln = 1;
    if (tot > 0) st %= tot;
    int lq = ln * 4 - 1; if (lq > 255) lq = 255; if (lq < 1) lq = 1;
    cmd_send(C_TAKE_NOTE, (uint8_t)slot, c_od[i].note, (uint8_t)lq, (float)(st * 256 + c_od[i].vel));
  }
  for (int i = 0; i < A.nn; i++) {
    const ct_note *n = &A.note[i];
    int note = n->note + 12 * A.oct;
    if (note < 0 || note > 127) continue;
    int st, ln; c_note_at(n, 1, &st, &ln);
    if (c_odn && c_od_has(note, st, 1)) continue;        /* (there already) */
    int lq = ln * 4 - 1; if (lq > 255) lq = 255; if (lq < 1) lq = 1;
    cmd_send(C_TAKE_NOTE, (uint8_t)slot, (uint8_t)note, (uint8_t)lq, (float)(st * 256 + n->vel));
  }
}
static void c_apply(void)
{
  if (!A.nn && !c_odn) return;                          /* (nothing clear: the lane stays as it was) */
  if (c_target < 0) {                                   /* a new lane: made once, then written over like any lane */
    if (!c_make_layer()) return;
    c_target = c_slot; c_slot = -1; c_kept = 1; c_applied = 1; u_sel = c_target;
    return;
  }
  int bars = c_take_bars();
  cmd_send(C_TAKE_INTO, (uint8_t)c_target, (uint8_t)bars, (uint8_t)(!c_applied && !c_new_lane), (float)A.grid);
  c_send_notes(c_target);
  c_applied = 1;
}
static void c_undo(void)
{
  if (!c_applied || c_target < 0) return;
  if (c_new_lane) { cmd_send(C_TAKE_KILL, (uint8_t)c_target, 1, 0, 0.0f); c_target = -1; }
  else cmd_send(C_TAKE_UNDO, (uint8_t)c_target, 0, 0, 0.0f);
  c_applied = 0;
}
static void c_lane_arm(void)
{
  c_kill_preview(); c_open();
  /* one pattern long, on the click (26 Nov): it stops by itself at the pattern's end – REC sooner stops it sooner.
     (a SAMPLE lane: up to 8 bars – the longest loop it keeps – no click: a mic would hear it) */
  { int pl = PUB.pt_len ? PUB.pt_len : OF_BARS; c_bars = c_smp ? 8 : pl > 16 ? 16 : pl; }
  c_band = 1; c_click = !c_smp; c_applied = 0; c_stretch = 0; c_fit = 0;
  c_lane_mode = 1;
  c_arm();
  u_page = PG_CATCH;
}
/* leaving the review: the lane keeps the take */
static void c_lane_leave(int undo)
{
  if (undo && c_fit) cmd_send(C_UNDO, 0, 0, 0, 0.0f);    /* (FIT BAND: the key, the chords and the band back) */
  c_fit = 0;
  if (undo) c_undo();
  c_odn = 0;
  cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); A.stage = 0;
  c_lane_mode = 0;
  if (c_target >= 0) { u_sel = c_target; u_song = 0; u_page = PG_LAYER; } else u_page = PG_MAIN;
  toast(undo ? "UNDONE: THE TRACK AS IT WAS" : "THE TAKE IS IN THE TRACK");
}

static void c_lane_cancel(void)
{
  cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); A.stage = 0; c_lane_mode = 0; c_smp = 0; c_odn = 0;
  if (c_target >= 0) { u_sel = c_target; u_song = 0; u_page = PG_LAYER; } else u_page = PG_MAIN;
  toast("REC CANCELLED");
}

/* SHIFT + LAYER: the take kept as sound */
static int c_make_audio(void)
{
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return 0; }
  if (!PUB.au_free) { toast("AUDIO MEMORY FULL: DROP AN AUDIO TRACK FIRST"); return 0; }
  int bars = A.bars <= 4 ? 4 : A.bars <= 8 ? 8 : 16;   /* (tape: 4, 8, 16) */
  cmd_send(C_AUDIO_MAKE, (uint8_t)slot, (uint8_t)bars, 0, 0.0f);
  u_lboard_n[slot] = 0; tape_ui_new(slot);
  u_sel = slot;
  return 1;
}

/* FIT BAND (26 Nov): the take's key, its chords where it was played (or stretched), the composer's lanes made again */
static void c_fit_band(void)
{
  int L = c_take_bars(), rot = CT.bar0 % L;
  cmd_send(C_SEED_PROG, 1, 200, (uint8_t)A.root, (float)A.scale);
  for (int p = 0; p < L; p++) {
    int pos = ((p - rot) % L + L) % L, tb = c_stretch && A.bars < L ? pos * A.bars / L : pos;
    if (tb < A.bars) cmd_send(C_SEED_PROG, 1, (uint8_t)p, A.chord[tb % OF_MAXBARS], 0.0f);
  }
  cmd_send(C_SEED_PROG, 1, 201, (uint8_t)c_target, (float)L);
  c_fit = 1;
}
static void c_seed(void)
{
  cmd_send(C_SEED_KEY, 0, (uint8_t)A.root, (uint8_t)A.scale, 0.0f);
  for (int b = 0; b < OF_BARS; b++) cmd_send(C_SEED_PROG, 0, (uint8_t)b, A.chord[b % (A.bars ? A.bars : 1)], 0.0f);
  cmd_send(C_RESEED, 0, 0, 0, 0.0f);
}

/* returns 1 when the event was CATCH's */
static int page_main(void);
static void catch_to_sample(void);
static int catch_event(const vibe_event *e)
{
  an_work();
  int st = CT.state;
  int result = st == CT_DONE && A.stage == 2;
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value;
    if (result) {
      if (e->id == VE_DATA && A.nn) { A.sel += t > 0 ? 1 : -1; if (A.sel < 0) A.sel = 0; if (A.sel >= A.nn) A.sel = A.nn - 1; }
      else if (e->id == VE_1) { int k = A.root + (A.scale == S_AEOLIAN ? 12 : 0) + (t > 0 ? 1 : -1); k = (k + 24) % 24; A.root = k % 12; A.scale = k >= 12 ? S_AEOLIAN : S_IONIAN; an_chords(); if (A.src == AK_CHORDS) an_segment(); an_name(); }
      else if (e->id == VE_2) { A.oct += t > 0 ? 1 : -1; if (A.oct < -2) A.oct = -2; if (A.oct > 2) A.oct = 2; }
      else if (e->id == VE_3 && A.src == AK_CHORDS) toast("CHORDS: ONE A BAR");
      else if (e->id == VE_3) { if (c_snap_step(t > 0 ? 1 : -1)) { an_segment(); an_chords(); if (A.sel >= A.nn) A.sel = A.nn ? A.nn - 1 : 0; toast(RT_WHAT[A.grid]); } }
      else if (e->id == VE_4 && A.nn) { int n = A.note[A.sel].note + (t > 0 ? 1 : -1); A.note[A.sel].note = (uint8_t)vd_clamp((float)n, 24.0f, 108.0f); }
      if (c_lane_mode && e->id != VE_DATA) c_apply();   /* (heard in the lane as you fix it) */
      else if (c_slot >= 0 && !c_kept && e->id != VE_DATA) { c_kill_preview(); }
    } else if (c_lane_mode) {
      if (e->id == VE_2) c_input = t > 0 ? 1 : 0;
      else if (e->id == VE_3) c_gain_db = vd_clamp(c_gain_db + t, -12.0f, 30.0f);
    } else {
      if (e->id == VE_1) { int b = c_bars == 4 ? (t > 0 ? 8 : 4) : c_bars == 8 ? (t > 0 ? 16 : 4) : (t > 0 ? 16 : 8); c_bars = b; }
      else if (e->id == VE_2) c_input = t > 0 ? 1 : 0;
      else if (e->id == VE_3) c_gain_db = vd_clamp(c_gain_db + t, -12.0f, 30.0f);
      else if (e->id == VE_4) c_band = t > 0 ? 1 : 0;
    }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (c_lane_mode) {                                     /* REC on a lane: REC stops, then DONE / RETRY / UNDO */
    int busy = st == CT_REC || st == CT_COUNT || st == CT_WAIT;
    switch (e->id) {
    case VB_REC: case VB_F1:
      if (busy && st != CT_REC) c_lane_cancel();        /* (before the take began: off) */
      else if (busy) cmd_send(C_CT_STOP, 0, 0, 0, 0.0f);
      else if (result && e->id == VB_F1) c_lane_leave(0);
      else if (result || st == CT_IDLE) { c_undo(); if (c_new_lane) c_target = -1; c_lane_arm(); }
      return 1;
    case VB_F2:
      if (result && !u_shift) {
        if (!A.nn) return 1;
        if (A.bars >= c_take_bars()) { toast("IT FILLS THE PATTERN ALREADY"); return 1; }
        c_stretch = !c_stretch; c_apply();
        toast(c_stretch ? "STRETCHED OVER THE WHOLE PATTERN" : "AS PLAYED AGAIN");
        return 1;
      }
      if (result && u_shift) { c_undo(); if (c_make_audio()) { cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); c_lane_mode = 0; toast("A NEW AUDIO TRACK"); page_main(); } } return 1;
    case VB_F3:
      if (result && u_shift) { c_undo(); c_lane_mode = 0; catch_to_sample(); return 1; }
      if (result && c_target >= 0 && c_applied) {         /* OVERDUB: keep what is in the lane, play over it, add what is new */
        c_od_keep(); c_new_lane = 0; c_lane_arm(); toast("OVERDUB: PLAY OVER IT, NEW NOTES ARE ADDED");
      }
      return 1;
    case VB_F4: if (result && !u_shift) { if (!A.nn) { toast("NOTHING CLEAR TO FIT TO"); return 1; } c_fit_band(); toast("THE BAND FITS THE TAKE: ITS KEY AND CHORDS"); } return 1;
    case VB_F5: if (result) { c_undo(); if (c_new_lane) c_target = -1; c_lane_arm(); } return 1;
    case VB_F6:
      if (busy) c_lane_cancel();
      else c_lane_leave(1);
      return 1;
    default: return 1;
    }
  }
  switch (e->id) {
  case VB_REC:
    if (st == CT_IDLE || st == CT_DONE) { c_kill_preview(); c_arm(); }
    else if (st == CT_REC) cmd_send(C_CT_STOP, 0, 0, 0, 0.0f);
    return 1;
  case VB_F1:
    if (result && u_shift) { c_kill_preview(); if (c_make_audio()) { cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); toast("A NEW AUDIO TRACK"); page_main(); } }
    else if (result) { if (c_make_layer()) { cmd_send(C_MUTE, (uint8_t)c_slot, 0, 0, 0.0f); c_kept = 1; u_sel = c_slot; cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); toast("A NEW TRACK"); page_main(); } }
    else if (st == CT_IDLE) { c_kill_preview(); c_arm(); }
    else if (st == CT_REC) cmd_send(C_CT_STOP, 0, 0, 0, 0.0f);
    else cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f);
    return 1;
  case VB_F2:
    if (result && u_shift) { catch_to_sample(); return 1; }
    if (result) { c_kill_preview(); c_seed(); cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); toast("THE BAND FOLLOWS YOUR TAKE"); page_main(); }
    else c_band = !c_band;
    return 1;
  case VB_F3:
    if (result) {
      if (c_make_layer()) { c_kept = 1; u_sel = c_slot; c_seed(); cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); toast("A NEW TRACK, AND THE BAND FOLLOWS"); page_main(); }
    } else c_click = !c_click;
    return 1;
  case VB_F4:
    if (result) {
      if (c_slot < 0) { if (c_make_layer()) toast("PREVIEW"); }
      else { c_kill_preview(); toast("PREVIEW OFF"); }
    } else c_bars = c_bars == 4 ? 8 : c_bars == 8 ? 16 : 4;
    return 1;
  case VB_F5:
    if (result) { c_kill_preview(); c_arm(); }
    else c_input = !c_input;
    return 1;
  case VB_F6:
    c_kill_preview();
    cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f); A.stage = 0;
    if (result) toast("TAKE DROPPED");
    return 1;
  default: return 0;
  }
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */
static void c_softkeys(const char *const *f, int lit)
{
  for (int i = 0; i < 6; i++) {
    int x = i * 80;
    vg_round(x + 3, 287, 74, 28, 4, i == lit ? TEAL_D : PANEL2);
    fk_mark(i, f[i]);
    if (f[i] && f[i][0]) vg_text(f[i], x + 40, 293, VG_BOLD, i == lit ? FOAM : DIM, VG_CENTER);
    else if (i < 4 && (u_kn >> i & 1)) of_text_fit(u_kn_txt[i], x + 40, 293, VG_BOLD, FAINT, VG_CENTER, 70);   /* (an empty key: the knob over it) */
  }
}

static void c_encoders(const char *const *k, const char *const *v)
{
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 4; i++) {
    int x = i * 120;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    kn_mark(i, k[i]);
    vg_text(k[i], x + 10, 242, VG_SMALL, DIM, VG_LEFT);
    kv_text(v[i], x + 10, FOAM);
  }
}

static void note_name(int note, char *out)
{
  const char *nm = NOTE_NAME[((note % 12) + 12) % 12];
  int n = 0; while (*nm) out[n++] = *nm++;
  int o = note / 12 - 1;
  if (o < 0) { out[n++] = '-'; o = -o; }
  out[n++] = (char)('0' + o % 10); out[n] = 0;
}

static void c_lane_title(char *o)                       /* "01 BASS" / "NEW TRACK" */
{
  int n = 0;
  if (c_target < 0) { for (const char *q = "NEW TRACK"; *q; q++) o[n++] = *q; o[n] = 0; return; }
  o[n++] = (char)('0' + (c_target + 1) / 10); o[n++] = (char)('0' + (c_target + 1) % 10); o[n++] = ' ';
  for (const char *q = lane_rname(c_target); *q && n < 20; q++) o[n++] = *q; o[n] = 0;
}
static void draw_catch_rec(int st)
{
  char buf[24], b2[24], b3[16], tl[24];
  int bars = st == CT_REC || st == CT_DONE ? CT.bars : c_bars;
  if (c_lane_mode) {                                     /* (as long as it takes: the bars so far, in 4, 8, 16) */
    bars = c_smp ? (st == CT_REC ? CT.bars_done + 1 : CT.bars_done) : c_bars;   /* (one pattern) */
    bars = bars <= 4 ? 4 : bars <= 8 ? 8 : 16;
    if (!c_smp) bars = c_bars;
    c_lane_title(tl);
  } else { tl[0] = 'C'; tl[1] = 'A'; tl[2] = 'T'; tl[3] = 'C'; tl[4] = 'H'; tl[5] = 0; }
  /* title */
  if (st == CT_REC) { vg_circle(14, 38, 5, HOT); { int w = vg_text(tl, 24, 31, VG_BOLD, FOAM, VG_LEFT); vg_text("RECORDING", 24 + w + 10, 31, VG_BOLD, HOT, VG_LEFT); } }
  else if (st == CT_COUNT) { vg_circle(14, 38, 5, WARN); { int w = vg_text(tl, 24, 31, VG_BOLD, FOAM, VG_LEFT); vg_text("COUNT-IN", 24 + w + 10, 31, VG_BOLD, WARN, VG_LEFT); } }
  else if (st == CT_WAIT) { vg_circle(14, 38, 5, WARN); { int w = vg_text(tl, 24, 31, VG_BOLD, FOAM, VG_LEFT); vg_text("ON THE NEXT BAR", 24 + w + 10, 31, VG_BOLD, WARN, VG_LEFT); } }
  else if (st == CT_DONE) { { int w = vg_text(tl, 12, 31, VG_BOLD, FOAM, VG_LEFT); vg_text("CALCULATING", 12 + w + 10, 31, VG_BOLD, TEAL, VG_LEFT); } }
  else { { int w = vg_text(tl, 12, 31, VG_BOLD, FOAM, VG_LEFT); vg_text("PRESS REC", 12 + w + 10, 31, VG_BOLD, TEAL, VG_LEFT); } }
  if (st == CT_REC) {
    vg_text("BAR", c_lane_mode ? 222 : 160, 31, VG_BOLD, FOAM, VG_LEFT);
    vg_itoa(CT.bars_done + 1 > bars ? bars : CT.bars_done + 1, buf); int n = (int)strlen(buf); buf[n++] = ' '; buf[n++] = '/'; buf[n++] = ' '; vg_itoa(bars, buf + n);
    if (c_lane_mode && c_smp) vg_itoa(CT.bars_done + 1, buf);
    vg_text(buf, c_lane_mode ? 258 : 188, 31, VG_BOLD, FOAM, VG_LEFT);
  }
  if (!c_lane_mode) vg_text(c_band ? "BAND ON" : "BAND OFF", 250, 31, VG_SMALL, DIM, VG_LEFT);
  vg_text(c_input ? "IN 2" : "IN 1", 370, 31, VG_SMALL, DIM, VG_LEFT);
  hbar(400, 36, 72, 6, vd_clamp((of_db(CT.peak) + 48.0f) / 48.0f, 0.0f, 1.0f), CT.peak > 0.9f ? HOT : TEAL, LINE);

  int x0 = 8, y0 = 52, w = 464, h = 178;
  vg_rect(x0, y0, w, h, PANEL);
  for (int b = 0; b <= bars; b++) vg_rect(x0 + w * b / bars, y0, 1, h, LINE);
  for (int b = 0; b < bars; b++) {
    vg_itoa(b + 1, buf);
    int cur = st == CT_REC && b == CT.bars_done;
    vg_text(buf, x0 + w * b / bars + 4, y0 + 2, VG_SMALL, cur ? TEAL : (st == CT_REC && b < CT.bars_done ? DIM : FAINT), VG_LEFT);
  }
  if (st == CT_IDLE || st == CT_WAIT || st == CT_COUNT) {
    if (st == CT_COUNT && PUB.step >= 0) {               /* the count-in, big: 1 2 3 4 */
      int bt = 0; for (int s = 0; s <= PUB.step % g_bl; s++) bt += mt_beat(s);   /* (the METER's beats: the clicks) */
      char cb[4]; vg_itoa(bt < 1 ? 1 : bt, cb);
      vg_text(cb, 240, 96, VG_BIG, WARN, VG_CENTER);
      vg_text("RECORDING STARTS ON THE NEXT 1", 240, 150, VG_SMALL, DIM, VG_CENTER);
    }
    if (st == CT_IDLE) {
      vg_text("SING OR PLAY", 240, 104, VG_BIG, FOAM, VG_CENTER);   /* (what to do, big; how it goes is on the cheat sheet) */
      vg_text("REC", 240, 150, VG_BOLD, HOT, VG_CENTER);
    }
  } else {
    /* the waveform so far, and the notes heard live */
    uint32_t len = CT.len;
    VIBE_ACQUIRE();
    float spb = CT.rate * 60.0f / (CT.bpm > 0.0f ? CT.bpm : 120.0f) * (g_bl / 4.0f);   /* rec samples per bar (the METER) */
    float total = spb * bars;
    int mid = y0 + 128;
    int done = x0 + (int)(w * vd_clamp(len / total, 0.0f, 1.0f));
    for (int x = x0; x < done; x++) {
      uint32_t a = (uint32_t)((x - x0) / (float)w * total), b = (uint32_t)((x - x0 + 1) / (float)w * total);
      if (b > len) b = len;
      int pk = 0;
      for (uint32_t i = a; i < b; i += 7) { int v = rec_buf[i]; if (v < 0) v = -v; if (v > pk) pk = v; }
      int hgt = pk * 42 / 32768;
      vg_rect(x, mid - hgt, 1, 2 * hgt + 1, TEAL_D);
    }
    if (st == CT_REC) {
      vg_rect(done, y0, 2, h, HOT);
      /* a quick pitch of the newest window */
      int d = (int)(CT.rate / 16000.0f + 0.5f); if (d < 1) d = 1;
      int need = (YW + YTAU) * d;
      if (len > (uint32_t)need && yin_load(len - (uint32_t)need, d, len)) c_live_midi = yin_run(CT.rate / d, &c_live_rms);
      else c_live_midi = -1.0f;
      if (c_live_midi > 0.0f) {
        int nn = (int)(c_live_midi + 0.5f);
        int cents = (int)((c_live_midi - nn) * 100.0f);
        int ny = y0 + 84 - (int)((c_live_midi - 64.0f) * 3.0f);
        ny = ny < y0 + 14 ? y0 + 14 : ny > y0 + 100 ? y0 + 100 : ny;
        vg_round(done - 18, ny, 16, 5, 2, FOAM);
        note_name(nn, b2);
        vg_text(b2, done + 6, ny - 6, VG_BOLD, FOAM, VG_LEFT);
        vg_itoa(cents, b3); { int n = (int)strlen(b3); b3[n] = ' '; b3[n + 1] = 'c'; b3[n + 2] = 't'; b3[n + 3] = 0; }
        if (cents > 0) { b2[0] = '+'; int n = 0; while (b3[n]) { b2[n + 1] = b3[n]; n++; } b2[n + 1] = 0; vg_text(b2, done + 6, ny + 8, VG_SMALL, DIM, VG_LEFT); }
        else vg_text(b3, done + 6, ny + 8, VG_SMALL, DIM, VG_LEFT);
      }
    }
    if (st == CT_DONE && (A.stage == 1 || A.stage == 3)) {
      vg_text("CALCULATING", 240, y0 + 34, VG_BIG, FOAM, VG_CENTER);
      hbar(140, y0 + 72, 200, 6, an_progress(), TEAL, LINE);
    }
  }

  vg_itoa(c_bars, b3); { int n = (int)strlen(b3); b3[n++] = ' '; b3[n++] = 'B'; b3[n++] = 'A'; b3[n++] = 'R'; b3[n++] = 'S'; b3[n] = 0; }
  vg_ftoa(c_gain_db, 0, b2); { int n = (int)strlen(b2); b2[n++] = ' '; b2[n++] = 'd'; b2[n++] = 'B'; b2[n] = 0; }
  const char *K[4] = { "LENGTH", "INPUT", "GAIN", "BAND" };
  const char *Vv[4] = { b3, c_input ? "IN 2" : "IN 1", b2, c_band ? "ON" : "OFF" };
  if (c_lane_mode) {
    const char *KL[4] = { "", "INPUT", "GAIN", "" }, *VL[4] = { "", Vv[1], b2, "" };
    c_encoders(KL, VL);
    static const char *const FL1[6] = { "REC", "", "", "", "", "CANCEL" }, *const FL2[6] = { "STOP", "", "", "", "", "CANCEL" };
    c_softkeys(st == CT_REC || st == CT_COUNT || st == CT_WAIT ? FL2 : FL1, st == CT_REC ? 0 : -1);
    return;
  }
  c_encoders(K, Vv);
  static const char *const F1[6] = { "REC", "BAND", "CLICK", "LENGTH", "INPUT", "CANCEL" };
  static const char *const F2[6] = { "STOP", "BAND", "CLICK", "LENGTH", "INPUT", "CANCEL" };
  c_softkeys(st == CT_REC || st == CT_COUNT || st == CT_WAIT ? F2 : F1, st == CT_REC ? 0 : (c_click ? 2 : -1));
}

static void draw_catch_result(void)
{
  char buf[24], k1[16], k2[8], k3[8], k4[16];
  if (c_lane_mode) { char tl[24]; c_lane_title(tl); vg_text(tl, 12, 31, VG_BOLD, TEAL, VG_LEFT); }
  else { vg_text("CATCH", 12, 31, VG_BOLD, FOAM, VG_LEFT); vg_text(A.name, 60, 31, VG_BOLD, TEAL, VG_LEFT); }
  int x = 206;
  x += vg_text("FOUND", x, 31, VG_SMALL, DIM, VG_LEFT) + 6;
  buf[0] = 0; { int n = 0; for (const char *p = NOTE_NAME[A.root]; *p; p++) buf[n++] = *p; buf[n++] = ' '; for (const char *p = A.scale == S_AEOLIAN ? "MINOR" : "MAJOR"; *p; p++) buf[n++] = *p; buf[n] = 0; }
  x += vg_text(buf, x, 31, VG_BOLD, FOAM, VG_LEFT) + 10;
  if (A.src == AK_CHORDS) { const char *s = "CHORDS"; int n = 0; while (*s) buf[n++] = *s++; buf[n] = 0; }
  else { vg_itoa(A.nn, buf); int n = (int)strlen(buf); const char *s = " NOTES"; while (*s) buf[n++] = *s++; buf[n] = 0; }
  vg_text(buf, x, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_itoa(A.bars, buf); { int n = (int)strlen(buf); const char *s = A.bars == 1 ? " BAR" : " BARS"; while (*s) buf[n++] = *s++; buf[n] = 0; }
  vg_text(buf, 472, 31, VG_SMALL, DIM, VG_RIGHT);

  int x0 = 36, y0 = 70, w = 436, h = 160, bars = c_lane_mode ? c_take_bars() : A.bars;
  float tbw = c_stretch || !c_lane_mode ? (float)w / A.bars : (float)w / bars;   /* (a bar of the take, wide) */
  /* chord lane */
  const int8_t *sc = SCALE[A.scale];
  for (int b = 0; b < A.bars; b++) {
    int bx = x0 + (int)(tbw * b), bw = (int)tbw;
    vg_round(bx + 1, 50, bw - 2, 16, 3, PANEL2);
    int dg = A.chord[b], r = sc[dg], t = sc[(dg + 2) % 7], f = sc[(dg + 4) % 7];
    int third = (t - r + 12) % 12, fifth = (f - r + 12) % 12;
    int n = 0; for (const char *p = NOTE_NAME[(A.root + r) % 12]; *p; p++) buf[n++] = *p;
    if (fifth == 6) { buf[n++] = 'd'; buf[n++] = 'i'; buf[n++] = 'm'; } else if (third == 3) buf[n++] = 'm';
    buf[n] = 0;
    int same = b && A.chord[b] == A.chord[b - 1];
    if (bw > 22) vg_text(buf, bx + bw / 2, 51, VG_BOLD, same ? FAINT : TEAL, VG_CENTER);
  }
  vg_rect(x0, y0, w, h, PANEL);
  /* the range of the notes */
  int lo = 127, hi = 0;
  for (int i = 0; i < A.nn; i++) { int nn = A.note[i].note + 12 * A.oct; if (nn < lo) lo = nn; if (nn > hi) hi = nn; }
  if (c_lane_mode) for (int i = 0; i < c_odn; i++) { if (c_od[i].note < lo) lo = c_od[i].note; if (c_od[i].note > hi) hi = c_od[i].note; }
  if (!A.nn && !(c_lane_mode && c_odn)) { lo = 60; hi = 72; }
  lo -= 2; hi += 2; if (hi - lo < 12) { int c = (hi + lo) / 2; lo = c - 6; hi = c + 6; }
  float rh = (float)h / (hi - lo + 1);
  for (int nn = lo; nn <= hi; nn++) {
    int ry = y0 + h - (int)((nn - lo + 1) * rh);
    int pc = ((nn - A.root) % 12 + 12) % 12, inkey = 0;
    for (int k = 0; k < 7; k++) if (sc[k] == pc) inkey = 1;
    if (inkey) vg_rect(x0, ry, w, (int)rh, WELL);
    if (pc == 0) { note_name(nn, buf); vg_text(buf, 32, ry - 4, VG_SMALL, TEAL, VG_RIGHT); }
  }
  for (int b = 0; b <= bars; b++) vg_rect(x0 + w * b / bars, y0, 1, h, b % 4 == 0 ? FAINT : LINE);
  int total = bars * rt_spb(A.grid);
  if (c_lane_mode && c_odn) {                           /* OVERDUB: what was there, dim, under the new take */
    int spb = rt_spb(A.grid), rot = (CT.bar0 % bars) * spb;
    for (int i = 0; i < c_odn; i++) {
      int st = ((c_od[i].step * spb / c_od_spb - rot) % total + total) % total, ln = c_od[i].len * spb / c_od_spb; if (ln < 1) ln = 1;
      int nx = x0 + w * st / total + 1, nw = w * ln / total - 2; if (nw < 2) nw = 2;
      int ny = y0 + h - (int)((c_od[i].note - lo + 1) * rh) + 1;
      vg_round(nx, ny, nw, (int)rh - 2 > 3 ? (int)rh - 2 : 3, 2, FAINT);
    }
  }
  for (int i = 0; i < A.nn; i++) {
    const ct_note *n = &A.note[i];
    int nn = n->note + 12 * A.oct, st = n->step, ln = n->len;
    if (c_lane_mode) c_note_at(n, 0, &st, &ln);
    int nx = x0 + w * st / total + 1, nw = w * ln / total - 2; if (nw < 2) nw = 2;
    int ny = y0 + h - (int)((nn - lo + 1) * rh) + 1;
    vg_round(nx, ny, nw, (int)rh - 2 > 3 ? (int)rh - 2 : 3, 2, i == A.sel ? FOAM : TEAL);
    if (i == A.sel) vg_frame(nx - 2, ny - 2, nw + 4, (int)rh + 2, 1, FOAM);
  }
  if (!A.nn) vg_text("NOTHING CLEAR: RETRY, A LITTLE LOUDER", 254, y0 + 70, VG_SMALL, DIM, VG_CENTER);
  if (c_lane_mode && c_applied && PUB.step >= 0) {      /* where the lane is playing (26 Nov) */
    int L = bars * g_bl, p = ((PUB.step - (CT.bar0 % bars) * g_bl) % L + L) % L;
    vg_rect(x0 + (int)((int64_t)w * p / L), y0, 2, h, FOAM);
  }

  int n = 0; for (const char *p = NOTE_NAME[A.root]; *p; p++) k1[n++] = *p; k1[n++] = ' ';
  for (const char *p = A.scale == S_AEOLIAN ? "MINOR" : "MAJOR"; *p; p++) k1[n++] = *p; k1[n] = 0;
  if (A.oct == 0) { k2[0] = '0'; k2[1] = 0; } else { k2[0] = A.oct > 0 ? '+' : '-'; k2[1] = (char)('0' + (A.oct > 0 ? A.oct : -A.oct)); k2[2] = 0; }
  { const char *q = RT_NAME[A.grid % RT_COUNT]; int m = 0; while (*q) k3[m++] = *q++; k3[m] = 0; }
  if (A.nn) note_name(A.note[A.sel].note + 12 * A.oct, k4); else { k4[0] = '-'; k4[1] = 0; }
  const char *K[4] = { "KEY", "OCTAVE", "SNAP", "NOTE" };
  const char *Vv[4] = { k1, k2, k3, k4 };
  c_encoders(K, Vv);
  static const char *const F[6] = { "TRACK", "SEED", "BOTH", "PLAY", "RETRY", "DROP" };
  static const char *const FS[6] = { "AUDIO", "SAMPLE", "BOTH", "PLAY", "RETRY", "DROP" };
  static const char *const FL[6] = { "OKAY", "STRETCH", "OVERDUB", "FIT BAND", "RETRY", "UNDO" }, *const FLS[6] = { "OKAY", "AUDIO", "SAMPLE", "", "RETRY", "UNDO" };
  if (c_lane_mode) c_softkeys(u_shift ? FLS : FL, c_stretch && !u_shift ? 1 : -1);
  else c_softkeys(u_shift ? FS : F, c_slot >= 0 && !c_kept ? 3 : -1);
}

static void draw_catch(void)
{
  an_work();
  int st = CT.state;
  if (c_lane_mode && c_smp && st == CT_DONE) { lane_sample_done(); return; }   /* a SAMPLE lane: its sample, then TRIM */
  if (c_lane_mode && st == CT_DONE && A.stage == 2 && A.take == CT.take_no && c_done_take != A.take) { c_done_take = A.take; c_apply(); }   /* in the lane at once */
  if (st == CT_DONE && A.stage == 2 && A.take == CT.take_no) draw_catch_result();
  else draw_catch_rec(st);
}

#endif
