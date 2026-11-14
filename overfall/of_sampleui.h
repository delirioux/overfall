/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SAMPLES page (ADD on the main page): the player's media as a browser, a WAV read into the pool
 * and published (of_samples.h), then loaded as a layer: a LOOP locked to the bar, a HIT, or one sample across the
 * keys PLAYed as a bass, chords, a pad, a lead, a pluck or a texture. Every media call is the control flow's
 * (events, draw); nothing here waits: VIBE_MEDIA_PENDING is asked again on the next frame or on READY.
 */
#ifndef OF_SAMPLEUI_H
#define OF_SAMPLEUI_H
#include "of_samples.h"

/* ---- the pool, the control flow's side ------------------------------------------------------------------------ */
static uint32_t sm_top;                 /* the pool's next free sample */
static char sm_name[SM_MAX][24];
static uint32_t sm_hash[SM_MAX];        /* the file a sample came from */
static uint8_t sm_wave[SM_MAX][96];     /* its outline, for the display */
static float sm_root[SM_MAX];           /* the pitch heard in it (MIDI), 0 = none */
static float sm_free_at;                /* see sm_reclaim */

static uint32_t fnv(const char *s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static int sm_find(const char *path) { uint32_t h = fnv(path); for (uint32_t i = 0; i < sm_n; i++) if (sm_hash[i] == h) return (int)i; return -1; }

/* the newest sample, when no layer plays it, gives its room back (a browse leaves no trail in memory) */
static int sm_used(int i) { for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.smp[l] == i) return 1; return 0; }

/* ---- reading a WAV: walk its chunks, then its data ------------------------------------------------------------ */
typedef struct {
  char path[VIBE_MEDIA_PATH];
  int state;                            /* 0 idle, 1 walking, 2 found, -1 not a WAV we read */
  uint64_t off, data_off, data_len;
  int fmt, ch, bits, have_fmt;
  float rate;
} of_wav;

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int sm_eq4(const uint8_t *p, const char *s) { return p[0] == s[0] && p[1] == s[1] && p[2] == s[2] && p[3] == s[3]; }

static void wav_begin(of_wav *w, const char *path)
{
  int n = 0; while (path[n] && n < VIBE_MEDIA_PATH - 1) { w->path[n] = path[n]; n++; } w->path[n] = 0;
  w->state = 1; w->off = 0; w->have_fmt = 0; w->data_off = w->data_len = 0;
}

/* a few reads; 1 = found, 0 = ask again later, -1 = no */
static int wav_walk(of_wav *w)
{
  uint8_t h[48];
  for (int tries = 0; tries < 24 && w->state == 1; tries++) {
    if (w->off == 0) {
      int r = vibe_media_read(w->path, 0, h, 12);
      if (r == VIBE_MEDIA_PENDING) return 0;
      if (r < 12 || !sm_eq4(h, "RIFF") || !sm_eq4(h + 8, "WAVE")) { w->state = -1; break; }
      w->off = 12; continue;
    }
    int r = vibe_media_read(w->path, w->off, h, 8 + 40);
    if (r == VIBE_MEDIA_PENDING) return 0;
    if (r < 8) { w->state = -1; break; }
    uint32_t size = rd32(h + 4);
    if (sm_eq4(h, "fmt ")) {
      if (r < 8 + 16) { w->state = -1; break; }
      w->fmt = h[8] | h[9] << 8; w->ch = h[10] | h[11] << 8; w->rate = (float)rd32(h + 12); w->bits = h[22] | h[23] << 8;
      if (w->fmt == 0xFFFE && r >= 8 + 26) w->fmt = h[32] | h[33] << 8;      /* WAVE_FORMAT_EXTENSIBLE: the subformat */
      w->have_fmt = 1;
    } else if (sm_eq4(h, "data")) {
      if (!w->have_fmt) { w->state = -1; break; }
      w->data_off = w->off + 8; w->data_len = size;
      int ok = (w->fmt == 1 && (w->bits == 8 || w->bits == 16 || w->bits == 24 || w->bits == 32)) || (w->fmt == 3 && w->bits == 32);
      w->state = ok && w->ch >= 1 && w->ch <= 8 && w->rate >= 4000.0f ? 2 : -1;
      break;
    }
    w->off += 8 + (uint64_t)size + (size & 1);
  }
  return w->state == 2 ? 1 : w->state == -1 ? -1 : 0;
}

/* ---- the loader: one file at a time, a slice per frame -------------------------------------------------------- */
enum { LD_IDLE, LD_HEAD, LD_DATA };
enum { THEN_NONE, THEN_PREVIEW, THEN_LAYER };
#define LD_BUF 65536
static struct {
  int state, then, idx;
  of_wav w;
  uint64_t pos;                         /* bytes of the data read so far */
  uint32_t out, cap;                    /* samples written into the pool, room for */
  uint8_t buf[LD_BUF + 64]; int carry;
} LD;

static void sb_after_load(int idx);

static void ld_start(const char *path, int then)
{
  int have = sm_find(path);
  if (have >= 0) { LD.then = then; sb_after_load(have); return; }
  if (LD.state != LD_IDLE) return;
  if (sm_n >= SM_MAX) { toast("64 SAMPLES ARE LOADED: NO ROOM FOR MORE"); return; }
  /* the newest sample gives its room back when no layer plays it */
  if (sm_n && !sm_used((int)sm_n - 1)) {
    cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
    uint32_t last = sm_n - 1;
    sm_n = last; VIBE_RELEASE();
    sm_top = SMP[last].off;
    sm_free_at = 1.0f;
  }
  wav_begin(&LD.w, path);
  LD.state = LD_HEAD; LD.then = then; LD.pos = 0; LD.carry = 0;
}

static inline float ld_sample(const uint8_t *p, int fmt, int bits)
{
  if (fmt == 3) { union { uint32_t u; float f; } c; c.u = rd32(p); return c.f; }
  switch (bits) {
  case 8:  return ((int)p[0] - 128) * (1.0f / 128.0f);
  case 16: return (int16_t)(p[0] | p[1] << 8) * (1.0f / 32768.0f);
  case 24: return (float)((int32_t)((uint32_t)p[0] << 8 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 24) >> 8) * (1.0f / 8388608.0f);
  default: return (float)(int32_t)rd32(p) * (1.0f / 2147483648.0f);
  }
}

static void ld_finish(void)
{
  int idx = (int)sm_n;
  of_smp *s = &SMP[idx];
  s->off = sm_top; s->len = LD.out; s->rate = LD.w.rate;
  sm_top += LD.out;
  /* its name: the file's, without folders and the extension */
  const char *nm = LD.w.path; for (const char *p = LD.w.path; *p; p++) if (*p == '/') nm = p + 1;
  int n = 0; while (nm[n] && nm[n] != '.' && n < 23) { char c = nm[n]; sm_name[idx][n] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c); n++; }
  sm_name[idx][n] = 0;
  sm_hash[idx] = fnv(LD.w.path);
  /* its outline */
  const int16_t *d = &sm_pool[s->off];
  for (int b = 0; b < 96; b++) {
    uint32_t a = (uint32_t)((uint64_t)s->len * b / 96), z = (uint32_t)((uint64_t)s->len * (b + 1) / 96);
    int pk = 0; for (uint32_t i = a; i < z; i += 7) { int v = d[i] < 0 ? -d[i] : d[i]; if (v > pk) pk = v; }
    sm_wave[idx][b] = (uint8_t)(pk >> 7);
  }
  /* the pitch in it (for PLAY): YIN on a window after the attack */
  sm_root[idx] = 0.0f;
  {
    int W = 1024, tmax = (int)(s->rate / 45.0f); if (tmax > 1400) tmax = 1400;
    uint32_t st = (uint32_t)(s->rate * 0.06f);
    if (st + (uint32_t)(W + tmax) < s->len) {
      static float df[1402];
      float run = 0.0f; int best = -1;
      for (int t = 1; t <= tmax; t++) {
        float sm = 0.0f;
        for (int i = 0; i < W; i += 2) { float x = (d[st + i] - d[st + i + t]) * (1.0f / 32768.0f); sm += x * x; }
        run += sm; df[t] = run > 0.0f ? sm * t / run : 1.0f;
        if (t > 8 && df[t - 1] < 0.15f && df[t] > df[t - 1]) { best = t - 1; break; }
      }
      if (best > 0) sm_root[idx] = 69.0f + 12.0f * vd_log2(s->rate / best / 440.0f);
    }
  }
  VIBE_RELEASE();
  sm_n = (uint32_t)idx + 1;
  LD.state = LD_IDLE;
  sb_after_load(idx);
}

static void ld_work(void)
{
  if (LD.state == LD_HEAD) {
    int r = wav_walk(&LD.w);
    if (r == 0) return;
    if (r < 0) { LD.state = LD_IDLE; toast("NOT A WAV OVERFALL CAN READ"); return; }
    uint32_t frames = (uint32_t)(LD.w.data_len / (uint64_t)(LD.w.ch * (LD.w.bits / 8)));
    uint32_t room = SM_POOL - sm_top, max = (uint32_t)(LD.w.rate * 60.0f);   /* a minute at most */
    if (frames > max) frames = max;
    if (frames > room) { LD.state = LD_IDLE; toast("SAMPLE MEMORY FULL"); return; }
    LD.cap = frames; LD.out = 0; LD.state = LD_DATA;
  }
  if (LD.state != LD_DATA) return;
  int fb = LD.w.ch * (LD.w.bits / 8);
  int16_t *dst = &sm_pool[sm_top];
  for (int reads = 0; reads < 4 && LD.out < LD.cap; reads++) {
    int want = LD_BUF - LD.carry;
    uint64_t left = LD.w.data_len - LD.pos; if ((uint64_t)want > left) want = (int)left;
    if (want <= 0) break;
    int r = vibe_media_read(LD.w.path, LD.w.data_off + LD.pos, LD.buf + LD.carry, want);
    if (r == VIBE_MEDIA_PENDING) return;
    if (r <= 0) break;
    LD.pos += (uint64_t)r;
    int have = LD.carry + r, nf = have / fb;
    for (int f = 0; f < nf && LD.out < LD.cap; f++) {
      const uint8_t *p = LD.buf + f * fb;
      float x = 0.0f;
      for (int c = 0; c < LD.w.ch; c++) x += ld_sample(p + c * (LD.w.bits / 8), LD.w.fmt, LD.w.bits);
      x /= (float)LD.w.ch;
      dst[LD.out++] = (int16_t)(vd_clamp(x, -1.0f, 1.0f) * 32767.0f);
    }
    LD.carry = have - nf * fb;
    for (int i = 0; i < LD.carry; i++) LD.buf[i] = LD.buf[nf * fb + i];
  }
  if (LD.out >= LD.cap || LD.pos >= LD.w.data_len) ld_finish();
}

/* ---- the browser ---------------------------------------------------------------------------------------------- */
#define SB_MAX 256
typedef struct { uint8_t kind; uint32_t bytes; char name[112]; } sb_entry;   /* kind: 0 file, 1 folder, 2 source */
static sb_entry sb_e[SB_MAX];
static char sb_key[SB_MAX][16];          /* the sources' keys */
static char sb_path[VIBE_MEDIA_PATH];   /* "" = the sources */
static char sb_label[48];               /* the source's label, for the path line */
static int sb_n, sb_sel, sb_top, sb_want = 1, sb_skip, sb_asked;
static int sb_pv = 2;                   /* PREVIEW: 0 off, 1 on, 2 in tempo */
static float sb_pv_db = -6.0f;
static int sb_as = 1, sb_as_set;        /* LOAD AS: 0 LOOP, 1 HIT, 2.. PLAY as a role; set by hand */
static of_wav sb_info;                  /* the selected file's header */
static int sb_info_for = -1;
static int sb_loop_bars = 2;            /* the guessed loop: 1 << n bars */
static float sb_loop_bpm;

static const char *const AS_NAME[8] = { "LOOP", "HIT", "BASS", "CHORDS", "PAD", "LEAD", "PLUCK", "TEXTURE" };

static int sb_is_wav(const char *n)
{
  int l = (int)strlen(n);
  if (l < 5) return 0;
  const char *e = n + l - 4;
  return e[0] == '.' && (e[1] | 32) == 'w' && (e[2] | 32) == 'a' && (e[3] | 32) == 'v';
}

static int sb_full(char *out, int i)    /* the selected entry's path */
{
  int n = 0;
  if (!sb_path[0]) { for (const char *p = sb_key[i]; *p; p++) out[n++] = *p; out[n] = 0; return n; }
  for (const char *p = sb_path; *p && n < VIBE_MEDIA_PATH - 2; p++) out[n++] = *p;
  out[n++] = '/';
  for (const char *p = sb_e[i].name; *p && n < VIBE_MEDIA_PATH - 1; p++) out[n++] = *p;
  out[n] = 0;
  return n;
}

static void sb_list(void)
{
  static char buf[8192];
  if (!sb_path[0]) {
    int r = vibe_media_sources(buf, sizeof buf);
    sb_asked = 1;
    if (r == VIBE_MEDIA_PENDING) return;
    sb_n = 0; sb_want = 0;
    if (r < 0) return;
    for (char *l = buf; *l && sb_n < SB_MAX; ) {
      char *e = l; while (*e && *e != '\n') e++;
      char *t1 = l; while (t1 < e && *t1 != '\t') t1++;
      char *t2 = t1 < e ? t1 + 1 : e; while (t2 < e && *t2 != '\t') t2++;
      int k = 0; for (char *p = l; p < t1 && k < 15; p++) sb_key[sb_n][k++] = *p; sb_key[sb_n][k] = 0;
      k = 0; for (char *p = t2 < e ? t2 + 1 : e; p < e && k < 111; p++) sb_e[sb_n].name[k++] = *p; sb_e[sb_n].name[k] = 0;
      sb_e[sb_n].kind = 2; sb_e[sb_n].bytes = 0;
      sb_n++;
      l = *e ? e + 1 : e;
    }
    return;
  }
  for (int pages = 0; pages < 8 && sb_want; pages++) {
    int r = vibe_media_list(sb_path, sb_skip, buf, sizeof buf);
    if (r == VIBE_MEDIA_PENDING) return;
    if (r <= 0) { sb_want = 0; break; }
    for (char *l = buf; *l; ) {
      char *e = l; while (*e && *e != '\n') e++;
      sb_skip++;
      char kind = l[0];
      char *t1 = l + 1; if (*t1 == '\t') t1++;
      uint32_t by = 0; while (t1 < e && *t1 >= '0' && *t1 <= '9') by = by * 10u + (uint32_t)(*t1++ - '0');
      if (t1 < e && *t1 == '\t') t1++;
      int k = 0; char nm[112];
      for (char *p = t1; p < e && k < 111; p++) nm[k++] = *p;
      nm[k] = 0;
      if (sb_n < SB_MAX && (int)(e - t1) < 111 && (kind == 'd' || sb_is_wav(nm))) {
        sb_e[sb_n].kind = kind == 'd'; sb_e[sb_n].bytes = by;
        for (int i = 0; i <= k; i++) sb_e[sb_n].name[i] = nm[i];
        sb_n++;
      }
      l = *e ? e + 1 : e;
    }
  }
}

static void sb_go(const char *path)
{
  int n = 0; while (path[n] && n < VIBE_MEDIA_PATH - 1) { sb_path[n] = path[n]; n++; } sb_path[n] = 0;
  sb_n = 0; sb_sel = 0; sb_top = 0; sb_skip = 0; sb_want = 1; sb_info_for = -1;
}

/* RETURN: a folder up; 0 = already at the sources */
static int sb_up(void)
{
  if (!sb_path[0]) return 0;
  int n = (int)strlen(sb_path), cut = -1;
  for (int i = 0; i < n; i++) if (sb_path[i] == '/') cut = i;
  char up[VIBE_MEDIA_PATH];
  for (int i = 0; i < n; i++) up[i] = sb_path[i];
  up[cut < 0 ? 0 : cut] = 0;
  sb_go(up);
  return 1;
}

/* a guess at what the selected file is: a loop (a tempo in the name, or a word), a hit (short) or a note */
static void sb_guess(void)
{
  const char *nm = sb_e[sb_sel].name;
  float dur = 0.0f;
  if (sb_info.state == 2 && sb_info.rate > 0.0f) dur = (float)sb_info.data_len / (float)(sb_info.ch * (sb_info.bits / 8)) / sb_info.rate;
  /* a number 60..200 in the name is a tempo */
  float named = 0.0f;
  for (const char *p = nm; *p; p++) {
    if (*p >= '0' && *p <= '9' && (p == nm || p[-1] < '0' || p[-1] > '9')) {
      int v = 0; const char *q = p; while (*q >= '0' && *q <= '9') v = v * 10 + (*q++ - '0');
      if (v >= 60 && v <= 200) named = (float)v;
    }
  }
  int word = 0;
  for (const char *p = nm; *p; p++) {
    char a = (char)(p[0] | 32), b = (char)(p[1] | 32), c = (char)(p[2] | 32), d = (char)(p[3] | 32);
    if ((a == 'l' && b == 'o' && c == 'o' && d == 'p') || (a == 'b' && b == 'r' && c == 'e' && d == 'a') || (a == 'b' && b == 'e' && c == 'a' && d == 't')) word = 1;
    if (!p[1] || !p[2] || !p[3]) break;
  }
  /* the loop's length: the bars that give a tempo nearest the one in the name, or the band's */
  float want = named > 0.0f ? named : PUB.bpm;
  sb_loop_bars = 2; sb_loop_bpm = want;
  if (dur > 0.0f) {
    float bd = 1e9f;
    for (int n = 0; n < 4; n++) {
      float bpm = (float)(1 << n) * 4.0f * 60.0f / dur;
      if (bpm < 60.0f || bpm > 200.0f) continue;
      float d = vd_absf(bpm - want);
      if (d < bd) { bd = d; sb_loop_bars = n; sb_loop_bpm = bpm; }
    }
  }
  if (sb_as_set) return;
  if ((named > 0.0f || word) && dur > 1.0f) sb_as = 0;
  else if (dur > 0.0f && dur < 0.7f) sb_as = 1;
  else if (dur > 2.5f) sb_as = 4;
  else sb_as = 6;
}

static void sb_after_load(int idx)
{
  if (LD.then == THEN_PREVIEW) {
    float ratio = 1.0f;
    if (sb_pv == 2 && sb_as == 0 && sb_loop_bpm > 0.0f) ratio = PUB.bpm / sb_loop_bpm;
    int g = (int)(vd_exp2(sb_pv_db / 6.0206f) * 255.0f); if (g > 255) g = 255;
    cmd_send(C_PREVIEW, (uint8_t)idx, (uint8_t)idx, (uint8_t)g, ratio);
  } else if (LD.then == THEN_LAYER) {
    int slot = -1;
    for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
    if (slot < 0) { toast("ALL 16 LAYERS ARE IN USE"); return; }
    float f = sb_as == 0 ? sb_loop_bpm : (sm_root[idx] > 0.0f ? sm_root[idx] : 60.0f);
    cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)idx, (uint8_t)(sb_as | (sb_loop_bars << 4)), f);
    u_sel = slot;
    toast(sb_as == 0 ? "A NEW LOOP LAYER" : sb_as == 1 ? "A NEW HIT LAYER" : "A NEW SAMPLE LAYER");
  }
  LD.then = THEN_NONE;
}

static void sb_open(void) { if (!sb_asked) sb_want = 1; }

/* the work of a frame (and of READY) */
static void sb_work(void)
{
  if (sb_want) sb_list();
  ld_work();
  if (sb_n && sb_e[sb_sel].kind == 0 && sb_path[0]) {
    if (sb_info_for != sb_sel) { char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel); wav_begin(&sb_info, p); sb_info_for = sb_sel; sb_as_set = 0; }
    if (sb_info.state == 1 && wav_walk(&sb_info) != 0) sb_guess();
  }
}

static void sb_media(const vibe_event *e)
{
  if (e->id == VIBE_MEDIA_EV_SOURCES) {
    if (!sb_path[0]) sb_want = 1;
    else if (!e->down) sb_go("");                         /* a stick was pulled: back to the sources */
  }
  sb_work();
}

static void sb_select(int d)
{
  if (!sb_n) return;
  sb_sel += d; if (sb_sel < 0) sb_sel = 0; if (sb_sel >= sb_n) sb_sel = sb_n - 1;
  if (sb_pv && sb_path[0] && sb_e[sb_sel].kind == 0) cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
}

static void sb_enter(void)
{
  if (!sb_n) return;
  char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel);
  if (!sb_path[0]) {
    int k = 0; for (const char *q = sb_e[sb_sel].name; *q && k < 47; q++) sb_label[k++] = *q; sb_label[k] = 0;
    sb_go(p);
  } else if (sb_e[sb_sel].kind == 1) sb_go(p);
  else ld_start(p, THEN_PREVIEW);
}

static int sample_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value; int d = t > 0 ? 1 : -1;
    if (e->id == VE_DATA) sb_select(d);
    else if (e->id == VE_1) { sb_pv += d; if (sb_pv < 0) sb_pv = 0; if (sb_pv > 2) sb_pv = 2; }
    else if (e->id == VE_2) sb_pv_db = vd_clamp(sb_pv_db + t * 0.5f, -30.0f, 6.0f);
    else if (e->id == VE_4) { sb_as += d; if (sb_as < 0) sb_as = 0; if (sb_as > 7) sb_as = 7; sb_as_set = 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_DATA_PUSH: case VB_ENTER: sb_enter(); return 1;
  case VB_F1:
    if (!sb_n || !sb_path[0] || sb_e[sb_sel].kind != 0) { sb_enter(); return 1; }
    { char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel); ld_start(p, THEN_LAYER); }
    return 1;
  case VB_F4: sb_go(""); return 1;
  case VB_F2: toast("KITS: COMING SOON"); return 1;
  case VB_F3: toast("FAVOURITES: COMING SOON"); return 1;
  case VB_F5: toast("GRAB: COMING SOON"); return 1;
  case VB_F6: toast("RESAMPLE: COMING SOON"); return 1;
  default: return 0;
  }
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */
static void sb_fmt1(char *o, float v)   /* one decimal */
{
  int t = (int)(v * 10.0f + 0.5f); char b[12]; vg_itoa(t / 10, b);
  int n = 0; for (const char *p = b; *p; p++) o[n++] = *p;
  o[n++] = '.'; o[n++] = (char)('0' + t % 10); o[n] = 0;
}
static int sb_cat(char *o, const char *s) { int n = (int)strlen(o); while (*s) o[n++] = *s++; o[n] = 0; return n; }

static void draw_samples(void)
{
  char buf[96];
  sb_work();
  vg_text("SAMPLES", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  /* the path: the source's label, then the folders */
  buf[0] = 0;
  if (sb_path[0]) {
    sb_cat(buf, sb_label);
    const char *f = sb_path; while (*f && *f != '/') f++;
    for (; *f && strlen(buf) < 60; f++) { if (*f == '/') sb_cat(buf, " / "); else { int n = (int)strlen(buf); buf[n] = (char)(*f >= 'a' && *f <= 'z' ? *f - 32 : *f); buf[n + 1] = 0; } }
  } else sb_cat(buf, "SOURCES");
  while (vg_text_width(buf, VG_SMALL) > 250) { int n = (int)strlen(buf); for (int i = 0; i < n; i++) buf[i] = buf[i + 1]; buf[0] = '.'; }
  vg_text(buf, 90, 31, VG_SMALL, TEAL, VG_LEFT);
  buf[0] = 0; sb_cat(buf, "MEM "); { char b[12]; sb_fmt1(b, sm_top * 2.0f / 1048576.0f); sb_cat(buf, b); } sb_cat(buf, " / 16 MB");
  vg_text(buf, 468, 31, VG_SMALL, DIM, VG_RIGHT);

  /* the list */
  vg_rect(0, 46, 236, 188, PANEL);
  if (sb_sel < sb_top) sb_top = sb_sel;
  if (sb_sel >= sb_top + 8) sb_top = sb_sel - 7;
  if (!sb_n) vg_text(sb_want ? "READING..." : sb_path[0] ? "NO WAV FILES HERE" : "NO MEDIA: A CARD OR A STICK", 118, 130, VG_SMALL, DIM, VG_CENTER);
  for (int r = 0; r < 8 && sb_top + r < sb_n; r++) {
    int i = sb_top + r, y = 50 + r * 23, sel = i == sb_sel;
    if (sel) { vg_rect(4, y, 228, 21, PANEL2); vg_rect(4, y, 3, 21, TEAL); }
    const sb_entry *en = &sb_e[i];
    vg_rect(14, y + 7, 8, 8, en->kind ? DIM : FAINT);
    char nm[40]; int n = 0;
    for (const char *p = en->name; *p && n < 30; p++) nm[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    nm[n] = 0;
    while (n > 3 && vg_text_width(nm, VG_MED) > 200) { nm[--n] = 0; nm[n - 1] = '.'; }
    vg_text(nm, 28, y + 2, VG_MED, sel ? FOAM : (en->kind ? TEXT2 : TEXT2), VG_LEFT);
  }
  if (sb_n > 8) { vg_rect(233, 50, 2, 182, LINE); vg_rect(233, 50 + 182 * sb_top / sb_n, 2, 182 * 8 / sb_n, FAINT); }

  /* the selected file */
  vg_rect(240, 46, 240, 188, PANEL);
  int file = sb_n && sb_path[0] && sb_e[sb_sel].kind == 0;
  if (file) {
    char nm[40]; int n = 0;
    for (const char *p = sb_e[sb_sel].name; *p && n < 30; p++) nm[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    nm[n] = 0;
    while (n > 3 && vg_text_width(nm, VG_BOLD) > 224) { nm[--n] = 0; nm[n - 1] = '.'; }
    vg_text(nm, 250, 52, VG_BOLD, FOAM, VG_LEFT);
    float dur = 0.0f;
    if (sb_info.state == 2) {
      dur = (float)sb_info.data_len / (float)(sb_info.ch * (sb_info.bits / 8)) / sb_info.rate;
      buf[0] = 0;
      sb_cat(buf, sb_info.ch == 1 ? "MONO " : sb_info.ch == 2 ? "STEREO " : "MULTI ");
      char b[12]; sb_fmt1(b, sb_info.rate / 1000.0f); sb_cat(buf, b); sb_cat(buf, " kHz  ");
      sb_fmt1(b, dur); sb_cat(buf, b); sb_cat(buf, " s  ");
      sb_fmt1(b, (float)sb_e[sb_sel].bytes / 1048576.0f); sb_cat(buf, b); sb_cat(buf, " MB");
      vg_text(buf, 250, 70, VG_SMALL, DIM, VG_LEFT);
    } else vg_text(sb_info.state < 0 ? "A WAV OVERFALL CAN'T READ" : "...", 250, 70, VG_SMALL, DIM, VG_LEFT);
    /* the outline once loaded */
    char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel);
    int idx = sm_find(p);
    vg_rect(250, 90, 220, 72, 0x0A141B);
    if (idx >= 0) {
      for (int b = 0; b < 96; b++) {
        int h = sm_wave[idx][b] * 34 / 255; if (h < 1) h = 1;
        vg_rect(254 + b * 222 / 100, 126 - h, 2, h * 2, TEAL);
      }
      if (PV.on && PV.smp == idx && SMP[idx].len) {
        int x = 254 + (int)(PV.pos / SMP[idx].len * 212.0);
        vg_rect(x, 92, 2, 68, FOAM);
      }
    } else if (LD.state != LD_IDLE) {
      vg_text("LOADING", 360, 112, VG_SMALL, DIM, VG_CENTER);
      if (LD.cap) hbar(270, 132, 180, 4, (float)LD.out / LD.cap, TEAL, LINE);
    } else vg_text("ENTER: HEAR IT", 360, 120, VG_SMALL, FAINT, VG_CENTER);
    /* how it would load */
    buf[0] = 0;
    if (sb_as == 0) {
      char b[12]; vg_itoa(1 << sb_loop_bars, b); sb_cat(buf, "LOOP  "); sb_cat(buf, b); sb_cat(buf, sb_loop_bars ? " BARS  " : " BAR  ");
      vg_itoa((int)(sb_loop_bpm + 0.5f), b); sb_cat(buf, b); sb_cat(buf, " BPM  > ");
      vg_itoa((int)(PUB.bpm + 0.5f), b); sb_cat(buf, b);
    } else if (sb_as == 1) { char b[12]; sb_cat(buf, "HIT  "); sb_fmt1(b, dur); sb_cat(buf, b); sb_cat(buf, " s"); }
    else {
      sb_cat(buf, "PLAY AS "); sb_cat(buf, AS_NAME[sb_as]);
      if (idx >= 0 && sm_root[idx] > 0.0f) { char b[8]; note_name((int)(sm_root[idx] + 0.5f), b); sb_cat(buf, "  ROOT "); sb_cat(buf, b); }
    }
    vg_text(buf, 250, 172, VG_SMALL, TEAL, VG_LEFT);
    vg_text("PREVIEW", 250, 194, VG_SMALL, DIM, VG_LEFT);
    vg_text(sb_pv == 0 ? "OFF" : sb_pv == 1 ? "AS IT IS" : "IN TEMPO", 310, 194, VG_SMALL, TEAL, VG_LEFT);
  } else {
    vg_text(sb_path[0] ? "A FOLDER: ENTER OPENS IT" : "A SOURCE: ENTER OPENS IT", 360, 112, VG_SMALL, FAINT, VG_CENTER);
    vg_text("WAV FILES ONLY; NONE ARE NEEDED", 360, 130, VG_SMALL, FAINT, VG_CENTER);
  }

  /* encoders, soft keys */
  char k2[16]; { char b[12]; sb_fmt1(b, sb_pv_db < 0 ? -sb_pv_db : sb_pv_db); k2[0] = 0; if (sb_pv_db < 0) sb_cat(k2, "-"); sb_cat(k2, b); sb_cat(k2, " dB"); }
  const char *K[4] = { "PREVIEW", "LEVEL", "SORT", "LOAD AS" };
  const char *Vv[4] = { sb_pv == 0 ? "OFF" : sb_pv == 1 ? "AS IT IS" : "IN TEMPO", k2, "NAME", AS_NAME[sb_as] };
  c_encoders(K, Vv);
  static const char *const F[6] = { "LOAD", "KIT", "FAV", "SOURCE", "GRAB", "RESAMPLE" };
  c_softkeys(F, 0);
}

#endif
