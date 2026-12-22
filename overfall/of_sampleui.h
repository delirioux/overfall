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

static char sm_name[SM_MAX][24];
static uint32_t sm_hash[SM_MAX];        /* the file a sample came from */
static uint8_t sm_wave[SM_MAX][96];     /* its outline, for the display */
static float sm_root[SM_MAX];           /* the pitch heard in it (MIDI), 0 = none */
static float sm_free_at;                /* see sm_reclaim */
/* TRIM (of_trimui.h): a sample's whole recording, as it came in – the trim moves SMP's off and len inside it */
static uint32_t tr_full_off[SM_MAX], tr_full_len[SM_MAX], tr_full_ls[SM_MAX], tr_full_le[SM_MAX];
static uint8_t tr_known[SM_MAX];

static uint32_t fnv(const char *s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static int sm_find(const char *path) { uint32_t h = fnv(path); for (uint32_t i = 0; i < sm_n; i++) if (sm_hash[i] == h) return (int)i; return -1; }

/* the newest sample, when no layer plays it, gives its room back (a browse leaves no trail in memory) */
static uint8_t sm_pinned[SM_MAX];       /* in a kit or under a layer: never gives its room back */
static char kit_name[KIT_MAX][24];
static int kb_active;                   /* a kit is being loaded */
static int sm_used(int i) { if (sm_pinned[i]) return 1; for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.smp[l] == i) return 1; return 0; }

/* ---- reading a WAV: walk its chunks, then its data ------------------------------------------------------------ */
typedef struct {
  char path[VIBE_MEDIA_PATH];
  int state;                            /* 0 idle, 1 walking, 2 found, -1 not a WAV we read */
  uint64_t off, data_off, data_len;
  int fmt, ch, bits, have_fmt;
  float rate;
  int root;                             /* the smpl chunk's: the note (-1 none), a loop */
  uint32_t ls, le;
} of_wav;

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int sm_eq4(const uint8_t *p, const char *s) { return p[0] == s[0] && p[1] == s[1] && p[2] == s[2] && p[3] == s[3]; }

static void wav_begin(of_wav *w, const char *path)
{
  int n = 0; while (path[n] && n < VIBE_MEDIA_PATH - 1) { w->path[n] = path[n]; n++; } w->path[n] = 0;
  w->state = 1; w->off = 0; w->have_fmt = 0; w->data_off = w->data_len = 0; w->root = -1; w->ls = w->le = 0;
}

/* a few reads; 1 = found, 0 = ask again later, -1 = no */
static int wav_walk(of_wav *w)
{
  uint8_t h[64];
  for (int tries = 0; tries < 24 && w->state == 1; tries++) {
    if (w->off == 0) {
      int r = vibe_media_read(w->path, 0, h, 12);
      if (r == VIBE_MEDIA_PENDING) return 0;
      if (r < 12 || !sm_eq4(h, "RIFF") || !sm_eq4(h + 8, "WAVE")) { w->state = -1; break; }
      w->off = 12; continue;
    }
    int r = vibe_media_read(w->path, w->off, h, 8 + 40 + 12);
    if (r == VIBE_MEDIA_PENDING) return 0;
    if (r < 8) { w->state = -1; break; }
    uint32_t size = rd32(h + 4);
    if (sm_eq4(h, "fmt ")) {
      if (r < 8 + 16) { w->state = -1; break; }
      w->fmt = h[8] | h[9] << 8; w->ch = h[10] | h[11] << 8; w->rate = (float)rd32(h + 12); w->bits = h[22] | h[23] << 8;
      if (w->fmt == 0xFFFE && r >= 8 + 26) w->fmt = h[32] | h[33] << 8;      /* WAVE_FORMAT_EXTENSIBLE: the subformat */
      w->have_fmt = 1;
    } else if (sm_eq4(h, "smpl") && r >= 8 + 36) {         /* the note, and a loop (before the data: Overfall's pack) */
      uint32_t unity = rd32(h + 8 + 12);
      if (unity > 0 && unity < 128) w->root = (int)unity;
      if (rd32(h + 8 + 28) >= 1 && r >= 8 + 52) { w->ls = rd32(h + 8 + 36 + 8); w->le = rd32(h + 8 + 36 + 12) + 1; if (w->le <= w->ls) w->ls = w->le = 0; }
    } else if (sm_eq4(h, "data")) {
      if (!w->have_fmt) { w->state = -1; break; }
      w->data_off = w->off + 8; w->data_len = size;
      int ok = (w->fmt == 1 && (w->bits == 8 || w->bits == 16 || w->bits == 24 || w->bits == 32)) || (w->fmt == 3 && w->bits == 32);
      w->state = ok && w->ch >= 1 && w->ch <= 8 && w->rate >= 4000.0f && w->rate <= 768000.0f ? 2 : -1;
      break;
    }
    w->off += 8 + (uint64_t)size + (size & 1);
  }
  return w->state == 2 ? 1 : w->state == -1 ? -1 : 0;
}

/* ---- the loader: one file at a time, a slice per frame -------------------------------------------------------- */
enum { LD_IDLE, LD_HEAD, LD_DATA };
enum { THEN_NONE, THEN_PREVIEW, THEN_LAYER, THEN_KIT, THEN_DROP, THEN_IMPORT };
static void import_lane(int idx);         /* (of_samplingui.h) */
#define LD_BUF 65536
static struct {
  int state, then, idx;
  of_wav w;
  uint64_t pos;                         /* bytes of the data read so far */
  uint32_t out, cap;                    /* samples written into the pool, room for */
  uint8_t buf[LD_BUF + 64]; int carry;
} LD;

static void sb_after_load(int idx);
static void grab(void);
static void resample_start(int layer);
static int kb_n, kb_i, kb_multi, kb_idx[KIT_E];
static int kb_target = -1;               /* the pack (of_pack.h): the layer a kit is loaded for */
static void pk_built(int k);
static void pk_sources_changed(void);
static int xi_is_song(const char *n);
static void xi_start(const char *path);
static void kb_next(void);
static void kit_build(void);
static int sb_into = -1, sb_onto;        /* the sample track the browser was opened from (SHIFT + F1 LOAD), or -1: a new track; sb_onto: the last load went onto it */
static void ml_drop_sound(int l, int pid);
/* where a loaded WAV or kit goes: the track it was opened from (emptied first, as DELETE does), else the first free one */
static int sb_slot(void)
{
  int l = sb_into; sb_into = -1; sb_onto = 0;
  if (l >= 0 && l < OF_LAYERS && PUB.role[l] && PUB.engine[l] == E_SAMPLE) {
    cmd_send(C_TAKE_KILL, (uint8_t)l, 1, 0, 0.0f); ml_drop_sound(l, -1);   /* (the queue keeps the order: empty, then the new sample) */
    u_lboard_n[l] = 0; sb_onto = 1; return l;
  }
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) return i;
  toast("ALL 16 TRACKS ARE IN USE"); return -1;
}

static void ld_start(const char *path, int then)
{
  int have = sm_find(path);
  if (have >= 0) { LD.then = then; sb_after_load(have); return; }
  if (LD.state != LD_IDLE) return;
  if (sm_n >= SM_MAX) { toast("192 SAMPLES ARE LOADED: NO ROOM FOR MORE"); return; }
  /* the newest sample gives its room back when no layer plays it */
  if (sm_n && !kb_active && !sm_used((int)sm_n - 1)) {
    cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
    uint32_t last = sm_n - 1;
    sm_n = last; VIBE_RELEASE();
    sm_top = tr_known[last] ? tr_full_off[last] : SMP[last].off; tr_known[last] = 0;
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

/* a new sample's outline and pitch, then published: the samples written into the pool at its end (sm_top) */
static void sm_analyse(int idx)
{
  of_smp *s = &SMP[idx];
  const int16_t *d = &sm_pool[s->off];
  for (int b = 0; b < 96; b++) {
    uint32_t a = (uint32_t)((uint64_t)s->len * b / 96), z = (uint32_t)((uint64_t)s->len * (b + 1) / 96);
    int pk = 0; for (uint32_t i = a; i < z; i += 7) { int v = d[i] < 0 ? -d[i] : d[i]; if (v > pk) pk = v; }
    sm_wave[idx][b] = (uint8_t)(pk >> 7);
  }
  /* the pitch in it (for PLAY): YIN on a window after the attack */
  sm_root[idx] = 0.0f;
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

/* len samples already at sm_pool[sm_top]: a sample named name; returns its number */
static int sm_publish_new(uint32_t len, float rate, const char *name, uint32_t hash)
{
  int idx = (int)sm_n;
  of_smp *s = &SMP[idx];
  s->off = sm_top; s->len = len; s->rate = rate; s->ls = s->le = 0; tr_known[idx] = 0;
  sm_top += len;
  int n = 0; while (name[n] && n < 23) { char c = name[n]; sm_name[idx][n] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c); n++; }
  sm_name[idx][n] = 0;
  sm_hash[idx] = hash;
  sm_analyse(idx);
  VIBE_RELEASE();
  sm_n = (uint32_t)idx + 1;
  return idx;
}

static void ld_finish(void)
{
  /* its name: the file's, without folders and the extension */
  const char *nm = LD.w.path; for (const char *p = LD.w.path; *p; p++) if (*p == '/') nm = p + 1;
  char b[24]; int n = 0; while (nm[n] && nm[n] != '.' && n < 23) { b[n] = nm[n]; n++; } b[n] = 0;
  int idx = sm_publish_new(LD.out, LD.w.rate, b, fnv(LD.w.path));
  if (LD.w.le > LD.w.ls && LD.w.le <= LD.out) { SMP[idx].ls = LD.w.ls; SMP[idx].le = LD.w.le; VIBE_RELEASE(); }
  if (LD.w.root > 0) sm_root[idx] = (float)LD.w.root;      /* the file says its note: no guessing */
  LD.state = LD_IDLE;
  sb_after_load(idx);
}

static void ld_work(void)
{
  if (LD.state == LD_HEAD) {
    int r = wav_walk(&LD.w);
    if (r == 0) return;
    if (r < 0) {
      LD.state = LD_IDLE;
      if (LD.then == THEN_KIT) { LD.then = THEN_NONE; kb_idx[kb_i++] = -1; if (kb_i < kb_n) kb_next(); else kit_build(); return; }
      toast("NOT A WAV OVERFALL CAN READ"); return;
    }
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
enum { AS_LOOP, AS_SLICED, AS_HIT, AS_BASS, AS_CHORDS, AS_PAD, AS_LEAD, AS_PLUCK, AS_TEXTURE, AS_GRAIN, AS_COUNT };
static int sb_as = AS_HIT, sb_as_set;   /* LOAD AS; set by hand */
static int as_cmd(int a) { return a == AS_LOOP ? 0 : a == AS_HIT ? 1 : a == AS_GRAIN ? 11 : a - 1; }   /* the audio flow's numbers */
static of_wav sb_info;                  /* the selected file's header */
static int sb_info_for = -1;
static int sb_loop_bars = 2;            /* the guessed loop: 1 << n bars */
static float sb_loop_bpm;

/* favourites, kept on the device ("favs"): a source of their own at the top of the sources */
#define FV_N 32
#define FV_L 200
typedef struct { uint8_t n; char p[FV_N][FV_L]; } of_favs;
static of_favs FV; static int fv_loaded;
static void fv_load(void) { if (fv_loaded) return; fv_loaded = 1; if (vibe_store_read("favs", &FV, sizeof FV) != (int)sizeof FV) FV.n = 0; if (FV.n > FV_N) FV.n = 0; for (int i = 0; i < FV_N; i++) FV.p[i][FV_L - 1] = 0; }
static int fv_find(const char *path) { fv_load(); for (int i = 0; i < FV.n; i++) if (!strcmp(FV.p[i], path)) return i; return -1; }
static int sb_fav_mode(void) { return sb_path[0] == '*'; }
static int sb_sort;                      /* 0 NAME (as the host lists), 1 SIZE */
static int sb_seek, sb_seek_i, sb_src_n; /* MENU > SESSIONS > LOAD A GROOVE: each source's "VIBE FM/overfall" tried in turn */
static void sb_go(const char *path);
static void sb_seek_next(void)
{
  while (sb_seek_i < sb_src_n && sb_key[sb_seek_i][0] == '*') sb_seek_i++;
  if (sb_seek_i >= sb_src_n) { sb_seek = 0; sb_go(""); return; }   /* (none: the list says NO SONG FILES HERE – once) */
  char p[VIBE_MEDIA_PATH]; int n = 0;
  for (const char *q = sb_key[sb_seek_i++]; *q && n < 15; q++) p[n++] = *q;
  for (const char *q = "/VIBE FM/overfall"; *q; q++) p[n++] = *q;
  p[n] = 0; sb_go(p);
}

static const char *const AS_NAME[AS_COUNT] = { "LOOP", "SLICED", "HIT", "BASS", "CHORDS", "PAD", "LEAD", "PLUCK", "SFX", "GRAIN" };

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
  if (sb_path[0] == '*') { int f = sb_e[i].bytes; for (const char *p = FV.p[f % FV_N]; *p && n < VIBE_MEDIA_PATH - 1; p++) out[n++] = *p; out[n] = 0; return n; }
  if (!sb_path[0]) { for (const char *p = sb_key[i]; *p; p++) out[n++] = *p; out[n] = 0; return n; }
  for (const char *p = sb_path; *p && n < VIBE_MEDIA_PATH - 2; p++) out[n++] = *p;
  out[n++] = '/';
  for (const char *p = sb_e[i].name; *p && n < VIBE_MEDIA_PATH - 1; p++) out[n++] = *p;
  out[n] = 0;
  return n;
}

static void sb_sort_size(void)          /* the files by size, smallest first; folders stay on top */
{
  for (int i = 1; i < sb_n; i++) for (int j = i; j > 0; j--) {
    sb_entry *a = &sb_e[j - 1], *b = &sb_e[j];
    if (a->kind != 0 || b->kind != 0 || a->bytes <= b->bytes) break;
    sb_entry t = *a; *a = *b; *b = t;
  }
}

static void sb_list(void)
{
  static char buf[8193];
  if (!sb_path[0]) {
    int r = vibe_media_sources(buf, (int)sizeof buf - 1);
    sb_asked = 1;
    if (r == VIBE_MEDIA_PENDING) return;
    sb_n = 0; sb_want = 0;
    fv_load();
    if (FV.n) { sb_e[0].kind = 3; sb_e[0].bytes = 0; { const char *q = "FAVOURITES"; int k = 0; while (*q) sb_e[0].name[k++] = *q++; sb_e[0].name[k] = 0; } sb_key[0][0] = '*'; sb_key[0][1] = 0; sb_n = 1; }
    if (r < 0) return;
    buf[r < (int)sizeof buf ? r : (int)sizeof buf - 1] = 0;   /* the host gives a length, not an end */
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
    sb_src_n = sb_n;
    if (sb_seek) { sb_seek_i = 0; sb_seek_next(); }
    return;
  }
  if (sb_fav_mode()) {
    sb_n = 0;
    for (int f = 0; f < FV.n && sb_n < SB_MAX; f++) {
      const char *nm = FV.p[f]; for (const char *q = FV.p[f]; *q; q++) if (*q == '/') nm = q + 1;
      int k = 0; while (nm[k] && k < 111) { sb_e[sb_n].name[k] = nm[k]; k++; } sb_e[sb_n].name[k] = 0;
      sb_e[sb_n].kind = 0; sb_e[sb_n].bytes = (uint32_t)f;   /* in favourites: bytes holds the favourite's number */
      sb_n++;
    }
    sb_want = 0;
    return;
  }
  for (int pages = 0; pages < 8 && sb_want; pages++) {
    int r = vibe_media_list(sb_path, sb_skip, buf, (int)sizeof buf - 1);
    if (r == VIBE_MEDIA_PENDING) return;
    if (r <= 0) {
      sb_want = 0; if (sb_sort) sb_sort_size();
      if (sb_seek) { int songs = 0; for (int i = 0; i < sb_n; i++) if (xi_is_song(sb_e[i].name)) songs++;
                     if (songs) sb_seek = 0; else sb_seek_next(); }
      break;
    }
    buf[r < (int)sizeof buf ? r : (int)sizeof buf - 1] = 0;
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
      if (sb_n < SB_MAX && (int)(e - t1) < 111 && (kind == 'd' || sb_is_wav(nm) || xi_is_song(nm))) {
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
static void guess_from(const char *nm, float dur, int *as, int *lbars, float *lbpm)
{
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
  *lbars = 2; *lbpm = want;
  if (dur > 0.0f) {
    float bd = 1e9f;
    for (int n = 0; n < 4; n++) {
      float bpm = (float)(1 << n) * 4.0f * 60.0f / dur;
      if (bpm < 60.0f || bpm > 200.0f) continue;
      float d = vd_absf(bpm - want);
      if (d < bd) { bd = d; *lbars = n; *lbpm = bpm; }
    }
  }
  if ((named > 0.0f || word) && dur > 1.0f) *as = AS_LOOP;
  else if (dur > 0.0f && dur < 0.7f) *as = AS_HIT;
  else if (dur > 2.5f) *as = AS_PAD;
  else *as = AS_PLUCK;
}

static void sb_guess(void)
{
  float dur = 0.0f;
  if (sb_info.state == 2 && sb_info.rate > 0.0f) dur = (float)sb_info.data_len / (float)(sb_info.ch * (sb_info.bits / 8)) / sb_info.rate;
  int as;
  guess_from(sb_e[sb_sel].name, dur, &as, &sb_loop_bars, &sb_loop_bpm);
  if (!sb_as_set) sb_as = as;
}

/* ---- kits ------------------------------------------------------------------------------------------------------ */
static int kit_new(int kind, const char *name)
{
  if (kit_n >= KIT_MAX) { toast("16 KITS ARE LOADED: NO ROOM FOR MORE"); return -1; }
  int k = (int)kit_n;
  memset(&KIT[k], 0, sizeof KIT[k]);
  memset(KIT[k].map, 255, sizeof KIT[k].map);
  KIT[k].kind = (uint8_t)kind;
  int n = 0; while (name[n] && n < 23) { kit_name[k][n] = name[n]; n++; } kit_name[k][n] = 0;
  return k;
}
static void kit_publish(int k) { VIBE_RELEASE(); kit_n = (uint32_t)k + 1; }

/* a loop cut where it hits: every 16th that starts with a rise in level becomes a slice (32 at most) */
/* SLICES' cut (2 Dec): kit k from sample idx, over `steps` steps – mode 0 at its hits (5 ms frames, a rise well over the
   frames before; SENSITIVITY: how much of a rise, how soft, how close), mode 1..3 in 8, 16 or 32 equal parts. Each slice on
   its nearest step, one a step, 32 at most; a slice's own settings start fresh */
static void kit_cut(int k, int idx, float sens, int mode, int steps)
{
  of_kit *kt = &KIT[k];
  const of_smp *sp = &SMP[idx];
  const int16_t *d = &sm_pool[sp->off];
  float sps = sp->len / (float)steps;                    /* the source's samples per step */
  kt->n = 0;
  for (int i = 0; i < 128; i++) kt->map[i] = 255;
  if (mode >= 1 && mode <= 3) {
    int parts = 8 << (mode - 1); if (parts > KIT_E) parts = KIT_E;
    for (int i = 0; i < parts; i++) {
      of_kitent *en = &kt->e[kt->n++]; memset(en, 0, sizeof *en);
      en->smp = (uint8_t)idx; en->off = (uint32_t)((uint64_t)sp->len * i / parts); en->root = 60.0f;
      int j = i * steps / parts; en->step = (uint8_t)(j < steps ? j : steps - 1);
    }
  } else {
    float ratio = 6.0f * vd_exp2(vd_log2(1.6f / 6.0f) * sens), floor_ = 0.01f * vd_exp2(-3.32f * sens);
    int fr = (int)(sp->rate * 0.005f); if (fr < 16) fr = 16;
    int nf = (int)(sp->len / (uint32_t)fr);
    float top = 0.0f;
    for (int f = 0; f < nf; f++) { float e = 0.0f; for (int i = 0; i < fr; i++) { float v = d[f * fr + i]; e += v * v; } e /= fr; if (e > top) top = e; }
    float h1 = 0.0f, h2 = 0.0f, h3 = 0.0f; int lastf = -1000, gap = (int)((0.10f - 0.08f * sens) / 0.005f), lastj = -1;
    for (int f = 0; f < nf && kt->n < KIT_E; f++) {
      float e = 0.0f; for (int i = 0; i < fr; i++) { float v = d[f * fr + i]; e += v * v; } e /= fr;
      float before = (h1 + h2 + h3) / 3.0f;
      int hit = f == 0 ? e > top * floor_ : (e > before * ratio && e > top * floor_ && f - lastf >= gap);
      h3 = h2; h2 = h1; h1 = e;
      if (!hit) continue;
      lastf = f;
      uint32_t a = (uint32_t)(f * fr); a = a > (uint32_t)(fr / 2) ? a - (uint32_t)(fr / 2) : 0;   /* (a little before: the attack whole) */
      int j = (int)(a / sps + 0.5f); if (j >= steps) j = steps - 1;
      if (j <= lastj) j = lastj + 1; if (j >= steps) break;  /* (one slice a step) */
      lastj = j;
      of_kitent *en = &kt->e[kt->n++]; memset(en, 0, sizeof *en);
      en->smp = (uint8_t)idx; en->step = (uint8_t)j; en->off = a; en->root = 60.0f;
    }
    if (!kt->n) { of_kitent *en = &kt->e[kt->n++]; memset(en, 0, sizeof *en); en->smp = (uint8_t)idx; en->root = 60.0f; }
  }
  for (int i = 0; i < kt->n; i++) {
    uint32_t end = i + 1 < kt->n ? kt->e[i + 1].off : sp->len;
    kt->e[i].len = end > kt->e[i].off ? end - kt->e[i].off : 1;
    kt->map[36 + i] = (uint8_t)i;
  }
  if (kt->spare[KS_CHOP] > kt->n) kt->spare[KS_CHOP] = 0.0f;
}
static int kit_slices(int idx)
{
  int k = kit_new(SM_SLICE, sm_name[idx]);
  if (k < 0) return -1;
  of_kit *kt = &KIT[k];
  kt->spare[KS_CHOKE] = 1.0f; kt->spare[KS_SENS] = 0.5f; kt->spare[KS_CUT] = 0.0f; kt->spare[KS_CHOP] = 0.0f;   /* (new: CHOKE on – tight) */
  kit_cut(k, idx, 0.5f, 0, (1 << sb_loop_bars) * OF_STEPS);
  sm_pinned[idx] = 1;
  kit_publish(k);
  return k;
}
static int sl_track(int l) { if (l < 0 || l >= OF_LAYERS) return 0; int k = PUB.engine[l] == E_SAMPLE ? PUB.kit[l] : 255; return k < (int)kit_n && KIT[k].kind == SM_SLICE; }   /* a SLICES track */

/* a note name in a file name ("PIANO_C3", "Eb4", "A#2"): the MIDI note with C4 = 60, or -1 */
static int name_note(const char *nm)
{
  for (const char *p = nm; *p; p++) {
    char c = *p;
    if (c < 'A' || c > 'G') continue;
    if (p > nm && ((p[-1] >= 'A' && p[-1] <= 'Z') || (p[-1] >= 'a' && p[-1] <= 'z'))) continue;
    static const int PC[7] = { 9, 11, 0, 2, 4, 5, 7 };
    int pc = PC[c - 'A'], i = 1;
    if (p[i] == '#') { pc++; i++; } else if (p[i] == 'b') { pc--; i++; }
    int neg = 0; if (p[i] == '-') { neg = 1; i++; }
    if (p[i] < '0' || p[i] > '9') continue;
    int oct = p[i] - '0'; if (neg) oct = -oct;
    if (p[i + 1] >= '0' && p[i + 1] <= '9') continue;
    return 12 * (oct + 1) + pc;
  }
  return -1;
}

/* a word in a lower-case name: long words anywhere, short ones (2 letters) only on their own */
static int sb_find(const char *t, const char *w)
{
  int lw = (int)strlen(w), lt = (int)strlen(t);
  for (int i = 0; i + lw <= lt; i++) {
    int ok = 1; for (int k = 0; k < lw; k++) if (t[i + k] != w[k]) { ok = 0; break; }
    if (!ok) continue;
    if (lw >= 3) return 1;
    char a = i ? t[i - 1] : ' ', b = t[i + lw];
    int la = a >= 'a' && a <= 'z', lb = b >= 'a' && b <= 'z';
    if (!la && !lb) return 1;
  }
  return 0;
}

/* what kind of drum a file name says, of_synth.h's D_*; -1 = it doesn't say */
static int name_drum(const char *nm)
{
  char t[112]; int n = 0;
  for (const char *p = nm; *p && n < 110; p++) t[n++] = (char)(*p >= 'A' && *p <= 'Z' ? *p + 32 : *p);
  t[n] = 0;
  #define HAS(w) (sb_find(t, w))
  if (HAS("kick") || HAS("bd") || HAS("bassdrum")) return D_KICK;
  if (HAS("snare") || HAS("sd") || HAS("snr")) return D_SNARE;
  if (HAS("clap") || HAS("cp")) return D_CLAP;
  if (HAS("ohh") || HAS("open") || HAS("oh")) return D_OHH;
  if (HAS("hat") || HAS("hh") || HAS("chh") || HAS("ch")) return D_CHH;
  if (HAS("tom")) return (HAS("lo") || HAS("low") || HAS("floor")) ? D_TOMLO : D_TOMHI;
  if (HAS("rim") || HAS("rs") || HAS("stick")) return D_RIM;
  if (HAS("shak") || HAS("shk") || HAS("tamb") || HAS("perc")) return D_SHAKER;
  #undef HAS
  return -1;
}

/* the kit job: every WAV of the folder, one after the other */
static char kb_folder[VIBE_MEDIA_PATH];
static char kb_file[KIT_E][112];

static void kit_build(void)
{
  kb_active = 0;
  const char *fn = kb_folder; for (const char *p = kb_folder; *p; p++) if (*p == '/') fn = p + 1;
  char nm[24]; int n = 0; while (fn[n] && n < 23) { nm[n] = (char)(fn[n] >= 'a' && fn[n] <= 'z' ? fn[n] - 32 : fn[n]); n++; } nm[n] = 0;
  int k = kit_new(kb_multi ? SM_MULTI : SM_KIT, nm);
  if (k < 0) return;
  of_kit *kt = &KIT[k];
  if (kb_multi) {
    for (int i = 0; i < kb_n && kt->n < KIT_E; i++) {
      int idx = kb_idx[i]; if (idx < 0) continue;
      int nn = name_note(kb_file[i]);
      float root = sm_root[idx] > 0.0f ? sm_root[idx] : (float)nn;
      if (nn >= 0 && sm_root[idx] > 0.0f && vd_absf(sm_root[idx] - nn) > 1.5f) root = (float)nn;   /* the name wins over a doubtful ear */
      if (root <= 0.0f) continue;
      of_kitent *en = &kt->e[kt->n++];
      en->smp = (uint8_t)idx; en->off = 0; en->len = SMP[idx].len; en->root = root;
      sm_pinned[idx] = 1;
    }
    for (int note = 0; note < 128; note++) {           /* each key: the sample with the nearest root */
      int best = -1; float bd = 1e9f;
      for (int i = 0; i < kt->n; i++) { float d = vd_absf(kt->e[i].root - note); if (d < bd) { bd = d; best = i; } }
      if (best >= 0) kt->map[note] = (uint8_t)best;
    }
  } else {
    int type_of[KIT_E], taken[D_COUNT] = { 0 };
    for (int i = 0; i < kb_n; i++) { type_of[i] = kb_idx[i] >= 0 ? name_drum(kb_file[i]) : -2; if (type_of[i] >= 0) { if (taken[type_of[i]]) type_of[i] = -1; else taken[type_of[i]] = 1; } }
    static const int FREE[9] = { D_RIM, D_SHAKER, D_TOMHI, D_TOMLO, D_CLAP, D_OHH, D_CHH, D_SNARE, D_KICK };
    for (int i = 0; i < kb_n; i++) if (type_of[i] == -1) for (int f = 0; f < 9; f++) if (!taken[FREE[f]]) { type_of[i] = FREE[f]; taken[FREE[f]] = 1; break; }
    int ent_of_type[D_COUNT]; for (int t = 0; t < D_COUNT; t++) ent_of_type[t] = -1;
    for (int i = 0; i < kb_n && kt->n < KIT_E; i++) {
      if (type_of[i] < 0) continue;
      int idx = kb_idx[i];
      of_kitent *en = &kt->e[kt->n];
      en->smp = (uint8_t)idx; en->off = 0; en->len = SMP[idx].len; en->root = 60.0f;
      ent_of_type[type_of[i]] = kt->n++;
      sm_pinned[idx] = 1;
    }
    for (int note = 0; note < 128; note++) { int t = drum_type(note); if (ent_of_type[t] >= 0) kt->map[note] = (uint8_t)ent_of_type[t]; }
  }
  if (!kt->n) { toast("NO SAMPLES FOR A KIT HERE"); kb_target = -1; return; }
  if (kb_target >= 0) { pk_built(k); return; }           /* the pack's: onto the layer it was asked for */
  kit_publish(k);
  int slot = sb_slot();
  if (slot < 0) return;
  int role = sb_as >= AS_BASS ? sb_as - AS_BASS + 2 : 0;  /* the role a multisample plays as (AS_ROLE2 in the audio flow) */
  cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)k, (uint8_t)((kb_multi ? 9 : 8) | (role << 4)), 0.0f);
  u_sel = slot;
  tape_ui_new(slot);
  toast(sb_onto ? (kb_multi ? "ON THIS TRACK: A MULTISAMPLED INSTRUMENT" : "ON THIS TRACK: A KIT") : kb_multi ? "A NEW MULTISAMPLED INSTRUMENT" : "A NEW KIT");
}

static void kb_next(void)
{
  char p[VIBE_MEDIA_PATH]; int n = 0;
  for (const char *q = kb_folder; *q && n < VIBE_MEDIA_PATH - 2; q++) p[n++] = *q;
  p[n++] = '/';
  for (const char *q = kb_file[kb_i]; *q && n < VIBE_MEDIA_PATH - 1; q++) p[n++] = *q;
  p[n] = 0;
  ld_start(p, THEN_KIT);
}

static void kb_start(void)
{
  if (!sb_path[0] || sb_want || sb_fav_mode()) { toast("OPEN A FOLDER OF SAMPLES FIRST"); return; }
  if (LD.state != LD_IDLE || kb_active) { toast("STILL LOADING"); return; }
  kb_n = 0; int notes = 0;
  for (int i = 0; i < sb_n && kb_n < KIT_E; i++) if (sb_e[i].kind == 0) {
    int k = 0; for (const char *q = sb_e[i].name; *q && k < 111; q++) kb_file[kb_n][k++] = *q; kb_file[kb_n][k] = 0;
    if (name_note(kb_file[kb_n]) >= 0) notes++;
    kb_n++;
  }
  if (!kb_n) { toast("NO WAV FILES HERE"); return; }
  kb_multi = notes >= 2;
  if (!kb_multi && kb_n > 16) kb_n = 16;
  int n = 0; for (const char *q = sb_path; *q && n < VIBE_MEDIA_PATH - 1; q++) kb_folder[n++] = *q; kb_folder[n] = 0;
  kb_active = 1; kb_i = 0;
  toast(kb_multi ? "LOADING A MULTISAMPLE" : "LOADING A KIT");
  kb_next();
}

/* ---- drag & drop (the plugin, the browser): a file let go on the window becomes a layer -------------------------- */
#define DQ_N 8
static char dq[DQ_N][VIBE_MEDIA_PATH];
static int dq_n;
static void drop_take(void)
{
  char p[VIBE_MEDIA_PATH]; int pad, x, y;
  while (dq_n < DQ_N && vibe_media_dropped(p, sizeof p, &pad, &x, &y) == 1) {
    int n = 0; while (p[n] && n < VIBE_MEDIA_PATH - 1) { dq[dq_n][n] = p[n]; n++; } dq[dq_n][n] = 0;
    dq_n++;
  }
}
static void drop_work(void)
{
  if (!dq_n || LD.state != LD_IDLE || kb_active) return;
  char p[VIBE_MEDIA_PATH]; int n = 0; while (dq[0][n]) { p[n] = dq[0][n]; n++; } p[n] = 0;
  for (int i = 1; i < dq_n; i++) { int k = 0; while (dq[i][k]) { dq[i - 1][k] = dq[i][k]; k++; } dq[i - 1][k] = 0; }
  dq_n--;
  if (xi_is_song(p)) { xi_start(p); return; }             /* a song file let go on the window: IMPORT */
  ld_start(p, THEN_DROP);
}

static void sb_after_load(int idx)
{
  if (LD.then == THEN_IMPORT) { LD.then = THEN_NONE; import_lane(idx); return; }
  if (LD.then == THEN_DROP) {
    LD.then = THEN_NONE;
    int slot = -1;
    for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
    if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return; }
    int as, lb; float lbpm;
    guess_from(sm_name[idx], SMP[idx].len / SMP[idx].rate, &as, &lb, &lbpm);
    if (as == AS_PLUCK && sm_root[idx] > 0.0f && sm_root[idx] < 48.0f) as = AS_BASS;
    float f = as == AS_LOOP ? lbpm : (sm_root[idx] > 0.0f ? sm_root[idx] : 60.0f);
    cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)idx, (uint8_t)(as_cmd(as) | (lb << 4)), f);
    sm_pinned[idx] = 1; u_lboard_n[slot] = 0; tape_ui_new(slot); u_sel = slot;
    toast(as == AS_LOOP ? "DROPPED: A LOOP" : as == AS_HIT ? "DROPPED: A HIT" : "DROPPED: A SAMPLE TRACK");
    return;
  }
  if (LD.then == THEN_KIT) {
    LD.then = THEN_NONE;
    kb_idx[kb_i++] = idx;
    if (kb_i < kb_n) kb_next(); else kit_build();
    return;
  }
  if (LD.then == THEN_PREVIEW) {
    float ratio = 1.0f;
    if (sb_pv == 2 && (sb_as == AS_LOOP || sb_as == AS_SLICED) && sb_loop_bpm > 0.0f) ratio = PUB.bpm / sb_loop_bpm;
    int g = (int)(vd_exp2(sb_pv_db / 6.0206f) * 255.0f); if (g > 255) g = 255;
    cmd_send(C_PREVIEW, (uint8_t)idx, (uint8_t)idx, (uint8_t)g, ratio);
  } else if (LD.then == THEN_LAYER) {
    int slot = sb_slot();
    if (slot < 0) return;
    if (sb_as == AS_SLICED) {
      int k = kit_slices(idx);
      if (k < 0) return;
      cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)k, 10, (float)(1 << sb_loop_bars));
      tape_ui_new(slot);
    } else {
      float f = sb_as == AS_LOOP ? sb_loop_bpm : (sm_root[idx] > 0.0f ? sm_root[idx] : 60.0f);
      cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)idx, (uint8_t)(as_cmd(sb_as) | (sb_loop_bars << 4)), f);
      if (sb_as != AS_LOOP) sm_pinned[idx] = 1;
    }
    u_lboard_n[slot] = 0; tape_ui_new(slot);
    if (sb_as != AS_SLICED) sm_pinned[idx] = 1;
    u_sel = slot;
    if (sb_onto) toast(sb_as == AS_LOOP ? "ON THIS TRACK: A LOOP" : sb_as == AS_SLICED ? "ON THIS TRACK: A SLICED LOOP" : "ON THIS TRACK: THE SAMPLE");
    else toast(sb_as == AS_LOOP ? "A NEW LOOP TRACK" : sb_as == AS_SLICED ? "A NEW SLICED LOOP" : sb_as == AS_HIT ? "A NEW HIT TRACK" : "A NEW SAMPLE TRACK");
  }
  LD.then = THEN_NONE;
}

static int sb_songs, sf_sel;             /* LOAD A GROOVE: the browser as a loader (THE DEMO, the saved slots, the song files) */
static int sb_imp;                      /* IMPORT (MENU): the browser as a WAV picker – ENTER makes it an audio lane, nothing else */
static void sb_open(void) { if (!sb_asked) sb_want = 1; sb_songs = 0; sb_imp = 0; }
static void sb_open_for(int l) { sb_into = l; sb_open(); u_page = PG_SAMPLES; }   /* (22 Dec) a sample track's SHIFT + F1 LOAD (F6 SAMPLES on a kit's): LOAD and KIT put it on that track */
static void sb_open_songs(void) { sb_go(""); sb_seek = 1; sb_songs = 1; sf_sel = 0; sb_imp = 0; sb_into = -1; }
static void sb_open_import(void) { if (!sb_asked) sb_want = 1; sb_songs = 0; sb_imp = 1; sb_into = -1; }   /* the song files: straight to the first VIBE FM/overfall that has some */

/* the work of a frame (and of READY) */
static void sb_work(void)
{
  if (sb_want) sb_list();
  ld_work();
  drop_work();
  if (sb_n && sb_e[sb_sel].kind == 0 && sb_path[0]) {
    if (sb_info_for != sb_sel) { char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel); wav_begin(&sb_info, p); sb_info_for = sb_sel; sb_as_set = 0; }
    if (sb_info.state == 1 && wav_walk(&sb_info) != 0) sb_guess();
  }
}

static void sb_media(const vibe_event *e)
{
  if (e->id == VIBE_MEDIA_EV_DROPPED) { drop_take(); sb_work(); return; }
  if (e->id == VIBE_MEDIA_EV_SOURCES) {
    pk_sources_changed();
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
    sb_go(sb_e[sb_sel].kind == 3 ? "*" : p);
  } else if (sb_e[sb_sel].kind == 1) sb_go(p);
  else if (xi_is_song(sb_e[sb_sel].name)) xi_start(p);     /* a song file: IMPORT */
  else ld_start(p, THEN_PREVIEW);
}

/* the song loader's rows: -1 THE DEMO, -2 - n the groove in place n (the last used on top; 0: THE LAST SESSION from before), then the
 * browser's sources, folders and song files (no WAVs) */
static int sf_slot_ok(int slot);                 /* (of_menu.h) */
static void sf_slot_info(int slot, char *o);
static const char *sf_slot_name(int slot, const char *dflt);   /* (of_menu.h: its NAME, else SLOT n) */
static void ss_load(int slot);                   /* (of_session.h) */
static unsigned gs_age(int s);                   /* (of_session.h: the groove's order, newest highest) */
static void gs_delete(int s);
#define SF_SONG (-999)                          /* THE OVERFALL SONG's row (4 Dec): built in, after THE DEMO */
static int sf_slot(int i) { return i < -1 && i != SF_SONG; }   /* (a saved groove's row: -2 - its slot) */
static int sf_rows(int *r)
{
  int n = 0; r[n++] = -1; r[n++] = SF_SONG;
  int m = n;
  for (int k = 1; k < SS_SLOTS; k++) if (sf_slot_ok(k)) {   /* (newest first: put in by its order) */
    int j = n++; while (j > m && gs_age(-2 - r[j - 1]) < gs_age(k)) { r[j] = r[j - 1]; j--; } r[j] = -2 - k;
  }
  if (sf_slot_ok(0)) r[n++] = -2;
  for (int i = 0; i < sb_n && n < SB_MAX + 1; i++) if (sb_e[i].kind != 0 || xi_is_song(sb_e[i].name)) r[n++] = i;
  return n;
}
static void demo_start(void);
static int ss_cur;                      /* (of_session.h: the groove playing's place) */
static int songfile_event(const vibe_event *e)
{
  static int r[SB_MAX + SS_SLOTS + 1]; int n = sf_rows(r);
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA || e->id == VE_1) { sf_sel += e->id == VE_DATA ? wl(e->value > 0 ? 1 : -1) : (e->value > 0 ? 1 : -1); if (sf_sel < 0) sf_sel = 0; if (sf_sel >= n) sf_sel = n - 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  static int del_armed = -99;
  if (e->id == VB_F2 && sf_slot(r[sf_sel % n])) {             /* DELETE a groove: pushed twice */
    int i = r[sf_sel % n];
    if (-2 - i == ss_cur) { toast("CAN'T DELETE CURRENT GROOVE"); return 1; }   /* (it plays on, and AUTOSAVE would bring it back – 26 Nov) */
    if (del_armed != i) { del_armed = i; toast("F2 AGAIN: DELETE THIS GROOVE"); return 1; }
    del_armed = -99; gs_delete(-2 - i); toast("DELETED"); return 1;
  }
  del_armed = -99;
  if (e->id == VB_ENTER || e->id == VB_DATA_PUSH || e->id == VB_F1) {
    int i = r[sf_sel % n];
    if (i == -1) { go_home(); demo_start(); return 1; }
    if (i == SF_SONG) { go_home(); song_start(); return 1; }
    if (sf_slot(i)) { go_home(); ss_load(-2 - i); return 1; }   /* a saved slot */
    sb_sel = i; sb_enter(); sf_sel = 0; return 1;
  }
  return e->id >= VB_F2 && e->id <= VB_F6;               /* (none of the sample tools here) */
}

static int sample_event(const vibe_event *e)
{
  if (sb_songs) return songfile_event(e);
  if (sb_imp) {                                          /* IMPORT: DATA walks, ENTER opens a folder or takes the WAV or the groove file */
    if (e->type == VIBE_EV_ENCODER) { if (e->id == VE_DATA) sb_select(wl(u_accel(e->value))); return 1; }
    if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
    if (e->id == VB_F2) { sb_go(""); return 1; }
    if (e->id != VB_ENTER && e->id != VB_DATA_PUSH && e->id != VB_F1) return e->id >= VB_F1 && e->id <= VB_F6;
    if (!sb_n || !sb_path[0] || sb_e[sb_sel].kind != 0) { sb_enter(); return 1; }
    if (xi_is_song(sb_e[sb_sel].name)) { sb_enter(); return 1; }   /* (16 Dec) a groove file: loaded, as when it is dropped on the window */
    if (LD.state != LD_IDLE) return 1;
    { char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel); ld_start(p, THEN_IMPORT); }
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value; int d = t > 0 ? 1 : -1;
    if (e->id == VE_DATA) sb_select(wl(u_accel(e->value)));
    else if (e->id == VE_1) { sb_pv += d; if (sb_pv < 0) sb_pv = 0; if (sb_pv > 2) sb_pv = 2; }
    else if (e->id == VE_2) sb_pv_db = vd_clamp(sb_pv_db + t * 0.5f, -30.0f, 6.0f);
    else if (e->id == VE_3) { int v = d > 0; if (v != sb_sort) { sb_sort = v; if (sb_path[0] && !sb_fav_mode()) sb_go(sb_path); } }
    else if (e->id == VE_4) { sb_as += d; if (sb_as < 0) sb_as = 0; if (sb_as >= AS_COUNT) sb_as = AS_COUNT - 1; sb_as_set = 1; }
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
  case VB_F2: kb_start(); return 1;
  case VB_F3: {                                         /* FAV: the file in or out of the favourites */
    if (!sb_n || !sb_path[0] || sb_e[sb_sel].kind != 0) { toast("FAV WORKS ON A FILE"); return 1; }
    char p[VIBE_MEDIA_PATH]; int n = sb_full(p, sb_sel);
    if (n >= FV_L) { toast("THAT PATH IS TOO LONG FOR A FAVOURITE"); return 1; }
    int f = fv_find(p);
    if (f >= 0) { for (int i = f; i < FV.n - 1; i++) memcpy(FV.p[i], FV.p[i + 1], FV_L); FV.n--; toast("NOT A FAVOURITE ANY MORE"); if (sb_fav_mode()) sb_go("*"); }
    else if (FV.n >= FV_N) { toast("32 FAVOURITES: REMOVE ONE FIRST"); return 1; }
    else { memcpy(FV.p[FV.n], p, (size_t)n + 1); FV.n++; toast("A FAVOURITE"); }
    vibe_store_write("favs", &FV, sizeof FV);
    return 1; }
  case VB_F5: grab(); return 1;
  case VB_F6: resample_start(u_shift ? u_sel : 255); return 1;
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

static void fkeys(const char *const F[6], int lit);   /* (of_layerui.h) */
static int sf_nslots(const int *r, int n) { int k = 0; for (int j = 0; j < n; j++) if (sf_slot(r[j])) k++; return k; }
static void draw_songfiles(void)
{
  vg_text("LOAD A GROOVE", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  static int r[SB_MAX + SS_SLOTS + 1]; int n = sf_rows(r);
  if (sf_sel >= n) sf_sel = n - 1;
  static int top; if (sf_sel < top) top = sf_sel; if (sf_sel >= top + 7) top = sf_sel - 6;
  vg_rect(4, 50, 472, 230, PANEL);
  for (int k = 0; k < 7 && top + k < n; k++) {
    int row = top + k, i = r[row], y = 56 + k * 32, sel = row == sf_sel;
    tz_add(4, y, 472, 32, TZ_FILE, row);                /* (TOUCH) */
    if (sel) { vg_rect(10, y, 460, 29, PANEL2); vg_rect(10, y, 3, 29, TEAL); }
    char nm[48]; int m = 0;
    char sl[8] = "SLOT 0"; if (sf_slot(i)) sl[5] = (char)('0' + (-2 - i) % 10);   /* (unnamed: only the old slots 1-8) */
    const char *src = i == -1 ? "PLAY THE DEMO" : i == SF_SONG ? "THE OVERFALL SONG" : i == -2 ? "THE LAST GROOVE" : sf_slot(i) ? sf_slot_name(-2 - i, sl) : sb_e[i].name;
    for (const char *q = src; *q && m < 40; q++) nm[m++] = (char)(i >= 0 && *q >= 'a' && *q <= 'z' ? *q - 32 : *q);   /* (a file in capitals; a groove as it was named) */
    nm[m] = 0;
    of_text_fit(nm, 24, y + (sel ? 1 : 4), sel ? VG_BIG : VG_MED, sel ? FOAM : i < 0 ? TEAL : TEXT2, VG_LEFT, 420);
    if (i >= 0 && sb_e[i].kind != 0) vg_text(">", 462, y + 4, VG_MED, sel ? TEAL : DIM, VG_RIGHT);   /* a source or a folder */
    if (sf_slot(i)) { char inf[32]; sf_slot_info(-2 - i, inf); vg_text(inf, 462, y + 8, VG_SMALL, sel ? TEXT2 : DIM, VG_RIGHT); }   /* its key and tempo */
  }
  if (n == 2 + sf_nslots(r, n) && !sb_want && n < 7) vg_text("NO GROOVE FILES HERE", 240, 56 + n * 32 + 12, VG_SMALL, DIM, VG_CENTER);
  static const char *const F[6] = { "LOAD", "DELETE", "", "", "", "" }, *const G[6] = { "LOAD", "", "", "", "", "" };
  fkeys(n && sf_slot(r[sf_sel % n]) ? F : G, 0);
}

static void draw_samples(void)
{
  char buf[96];
  sb_work();
  if (sb_songs) { draw_songfiles(); return; }
  vg_text(sb_imp ? "IMPORT" : "SAMPLES", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  /* the path: the source's label, then the folders */
  buf[0] = 0;
  if (sb_path[0]) {
    sb_cat(buf, sb_label);
    const char *f = sb_path; while (*f && *f != '/') f++;
    for (; *f && strlen(buf) < 60; f++) { if (*f == '/') sb_cat(buf, " / "); else { int n = (int)strlen(buf); buf[n] = (char)(*f >= 'a' && *f <= 'z' ? *f - 32 : *f); buf[n + 1] = 0; } }
  } else sb_cat(buf, "SOURCES");
  while (vg_text_width(buf, VG_SMALL) > 250) { int n = (int)strlen(buf); for (int i = 0; i < n; i++) buf[i] = buf[i + 1]; buf[0] = '.'; }
  int pw = vg_text(buf, 90, 31, VG_SMALL, TEAL, VG_LEFT);
  if (sb_imp) of_text_fit("A .WAV (A TRACK) OR AN .OVERFALL (A GROOVE)", 468, 31, VG_SMALL, FAINT, VG_RIGHT, 468 - 90 - pw - 16);   /* (beside the path) */   /* (what IMPORT does – 26 Nov) */
  else {
    buf[0] = 0; sb_cat(buf, "MEM "); { char b[12]; sb_fmt1(b, sm_top * 2.0f / 1048576.0f); sb_cat(buf, b); } sb_cat(buf, " / 16 MB");
    vg_text(buf, 468, 31, VG_SMALL, DIM, VG_RIGHT);
  }

  /* the list */
  vg_rect(0, 46, 236, 188, PANEL);
  if (sb_sel < sb_top) sb_top = sb_sel;
  if (sb_sel >= sb_top + 8) sb_top = sb_sel - 7;
  if (!sb_n) vg_text(sb_want ? "READING..." : sb_path[0] ? "NO WAV FILES HERE" : "NO MEDIA: A CARD OR A STICK", 118, 130, VG_SMALL, DIM, VG_CENTER);
  for (int r = 0; r < 8 && sb_top + r < sb_n; r++) {
    int i = sb_top + r, y = 50 + r * 23, sel = i == sb_sel;
    if (sel) { vg_rect(4, y, 228, 21, PANEL2); vg_rect(4, y, 3, 21, TEAL); }
    const sb_entry *en = &sb_e[i];
    vg_rect(14, y + 7, 8, 8, en->kind == 3 ? WARN : en->kind ? DIM : FAINT);
    if (en->kind == 0 && sb_path[0]) { char fp[VIBE_MEDIA_PATH]; sb_full(fp, i); if (sb_fav_mode() || fv_find(fp) >= 0) vg_circle(224, y + 10, 3, WARN); }
    char nm[40]; int n = 0;
    for (const char *p = en->name; *p && n < 30; p++) nm[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    nm[n] = 0;
    while (n > 3 && vg_text_width(nm, VG_MED) > 200) { nm[--n] = 0; nm[n - 1] = '.'; }
    vg_text(nm, 28, y + 2, OF_SEL(VG_MED, sel), sel ? FOAM : (en->kind ? TEXT2 : TEXT2), VG_LEFT);
  }
  if (sb_n > 8) { vg_rect(233, 50, 2, 182, LINE); vg_rect(233, 50 + 182 * sb_top / sb_n, 2, 182 * 8 / sb_n, FAINT); }

  /* the selected file */
  vg_rect(240, 46, 240, 188, PANEL);
  int file = sb_n && sb_path[0] && sb_e[sb_sel].kind == 0;
  if (file && xi_is_song(sb_e[sb_sel].name)) {             /* a song file: IMPORT */
    char nm[40]; int n = 0;
    for (const char *p = sb_e[sb_sel].name; *p && n < 30; p++) nm[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    nm[n] = 0;
    of_text_fit(nm, 250, 52, VG_BOLD, FOAM, VG_LEFT, 224);
    vg_text("AN OVERFALL GROOVE FILE", 250, 74, VG_SMALL, TEAL, VG_LEFT);
    vg_text("PUSH: IMPORT IT", 360, 120, VG_MED, FOAM, VG_CENTER);
    of_text_fit("YOUR GROOVE IS SAVED FIRST", 360, 146, VG_SMALL, DIM, VG_CENTER, 224);
  } else if (file) {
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
      sb_fmt1(b, (float)sb_info.data_len / 1048576.0f); sb_cat(buf, b); sb_cat(buf, " MB");
      vg_text(buf, 250, 70, VG_SMALL, DIM, VG_LEFT);
    } else vg_text(sb_info.state < 0 ? "A WAV OVERFALL CAN'T READ" : "...", 250, 70, VG_SMALL, DIM, VG_LEFT);
    /* the outline once loaded */
    char p[VIBE_MEDIA_PATH]; sb_full(p, sb_sel);
    int idx = sm_find(p);
    vg_rect(250, 90, 220, 72, WELL);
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
    } else vg_text(sb_imp ? "PUSH: A SAMPLE TRACK" : "PUSH: HEAR IT", 360, 120, sb_imp ? VG_MED : VG_SMALL, sb_imp ? FOAM : FAINT, VG_CENTER);
    if (sb_imp) goto keys;                               /* (IMPORT: no LOAD AS, no preview) */
    /* how it would load */
    buf[0] = 0;
    if (sb_as == AS_LOOP || sb_as == AS_SLICED) {
      char b[12]; vg_itoa(1 << sb_loop_bars, b); sb_cat(buf, sb_as == AS_SLICED ? "SLICED  " : "LOOP  "); sb_cat(buf, b); sb_cat(buf, sb_loop_bars ? " BARS  " : " BAR  ");
      vg_itoa((int)(sb_loop_bpm + 0.5f), b); sb_cat(buf, b); sb_cat(buf, " BPM  > ");
      vg_itoa((int)(PUB.bpm + 0.5f), b); sb_cat(buf, b);
    } else if (sb_as == AS_HIT) { char b[12]; sb_cat(buf, "HIT  "); sb_fmt1(b, dur); sb_cat(buf, b); sb_cat(buf, " s"); }
    else {
      sb_cat(buf, "PLAY AS "); sb_cat(buf, AS_NAME[sb_as]);
      if (idx >= 0 && sm_root[idx] > 0.0f) { char b[8]; note_name((int)(sm_root[idx] + 0.5f), b); sb_cat(buf, "  ROOT "); sb_cat(buf, b); }
    }
    vg_text(buf, 250, 172, VG_SMALL, TEAL, VG_LEFT);
    vg_text("PREVIEW", 250, 194, VG_SMALL, DIM, VG_LEFT);
    vg_text(sb_pv == 0 ? "OFF" : sb_pv == 1 ? "AS IT IS" : "IN TEMPO", 310, 194, VG_SMALL, TEAL, VG_LEFT);
  } else {
    vg_text(sb_path[0] ? "A FOLDER: PUSH OPENS IT" : "A SOURCE: PUSH OPENS IT", 360, 112, VG_SMALL, FAINT, VG_CENTER);
    of_text_fit(sb_imp ? "A .WAV BECOMES A NEW TRACK," : "ONLY .WAV FILES ARE SHOWN", 360, 130, VG_SMALL, FAINT, VG_CENTER, 228);   /* (it ran off the screen) */
    if (sb_imp) vg_text("AN .OVERFALL LOADS A GROOVE", 360, 148, VG_SMALL, FAINT, VG_CENTER);
  }

keys:
  if (sb_imp) { static const char *const FI[6] = { "IMPORT", "SOURCE", "", "", "", "" }; c_softkeys(FI, 0); return; }
  /* encoders, soft keys */
  char k2[16]; { char b[12]; sb_fmt1(b, sb_pv_db < 0 ? -sb_pv_db : sb_pv_db); k2[0] = 0; if (sb_pv_db < 0) sb_cat(k2, "-"); sb_cat(k2, b); sb_cat(k2, " dB"); }
  const char *K[4] = { "PREVIEW", "LEVEL", "SORT", "LOAD AS" };
  const char *Vv[4] = { sb_pv == 0 ? "OFF" : sb_pv == 1 ? "AS IT IS" : "IN TEMPO", k2, sb_sort ? "SIZE" : "NAME", AS_NAME[sb_as] };
  c_encoders(K, Vv);
  static const char *const F[6] = { "LOAD", "KIT", "FAV", "SOURCE", "GRAB", "RESAMPLE" };
  c_softkeys(F, 0);
}

#endif
