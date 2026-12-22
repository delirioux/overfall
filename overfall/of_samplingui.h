/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – sampling, the control flow's part: RESAMPLE (the mix, or with SHIFT the selected layer, from the next bar
 * line), GRAB (the input's last seconds, silence trimmed), and a CATCH take kept as a sample (SHIFT + SEED). Each
 * becomes a sample named by what Overfall hears (VOX_Am_122, MIX_F#_99, GRAB_A3) and is written as a WAV into the
 * media's "VIBE FM/overfall/" folder, a slice per frame (nothing waits).
 */
#ifndef OF_SAMPLINGUI_H
#define OF_SAMPLINGUI_H

/* ---- the WAV writer: one file at a time, from a sample in the pool ------------------------------------------------ */
static struct { int state, handle, idx; uint32_t pos; char name[40]; } WR;   /* state: 0 idle, 1 create, 2 header, 3 data */
static int wr_queue[8], wr_qn;

static void wr_put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

static void wr_save(int idx) { if (wr_qn < 8) wr_queue[wr_qn++] = idx; }

static void wr_work(void)
{
  if (!WR.state) {
    if (!wr_qn) return;
    WR.idx = wr_queue[0]; for (int i = 1; i < wr_qn; i++) wr_queue[i - 1] = wr_queue[i]; wr_qn--;
    int n = 0; for (const char *p = sm_name[WR.idx]; *p && n < 30; p++) WR.name[n++] = *p;
    const char *e = ".wav"; while (*e) WR.name[n++] = *e++; WR.name[n] = 0;
    WR.state = 1; WR.pos = 0;
  }
  const of_smp *s = &SMP[WR.idx];
  if (WR.state == 1) {
    char path[VIBE_MEDIA_PATH];
    int h = vibe_media_create(WR.name, path, sizeof path);
    if (h == VIBE_MEDIA_PENDING) return;
    if (h < 0) { WR.state = 0; return; }                 /* no writable media: the sample stays in memory only */
    WR.handle = h; WR.state = 2;
  }
  if (WR.state == 2) {
    uint8_t hd[44]; const char *a = "RIFF", *b = "WAVEfmt ", *c = "data";
    for (int i = 0; i < 4; i++) { hd[i] = (uint8_t)a[i]; hd[36 + i] = (uint8_t)c[i]; }
    for (int i = 0; i < 8; i++) hd[8 + i] = (uint8_t)b[i];
    uint32_t bytes = s->len * 2, rate = (uint32_t)s->rate;
    wr_put32(hd + 4, 36 + bytes); wr_put32(hd + 16, 16);
    hd[20] = 1; hd[21] = 0; hd[22] = 1; hd[23] = 0;      /* PCM, mono */
    wr_put32(hd + 24, rate); wr_put32(hd + 28, rate * 2);
    hd[32] = 2; hd[33] = 0; hd[34] = 16; hd[35] = 0;
    wr_put32(hd + 40, bytes);
    int r = vibe_media_append(WR.handle, hd, 44);
    if (r == VIBE_MEDIA_PENDING) return;
    if (r < 0) { vibe_media_close(WR.handle, 0); WR.state = 0; return; }
    WR.state = 3;
  }
  for (int k = 0; k < 4 && WR.state == 3; k++) {
    uint32_t left = s->len - WR.pos, n = left > 16384 ? 16384 : left;
    if (!n) { vibe_media_close(WR.handle, 1); WR.state = 0; break; }
    int r = vibe_media_append(WR.handle, &sm_pool[s->off + WR.pos], (int)(n * 2));   /* 16-bit little-endian, as WASM is */
    if (r == VIBE_MEDIA_PENDING) return;
    if (r < 0) { vibe_media_close(WR.handle, 0); WR.state = 0; break; }
    WR.pos += n;
  }
}

/* a key and tempo for names: "F#m_99" */
static void name_tail(char *o, int root, int minor, float bpm)
{
  int n = (int)strlen(o);
  o[n++] = '_';
  for (const char *p = NOTE_NAME[root % 12]; *p; p++) o[n++] = *p;
  if (minor) o[n++] = 'm';
  o[n++] = '_';
  char b[8]; vg_itoa((int)(bpm + 0.5f), b);
  for (const char *p = b; *p; p++) o[n++] = *p;
  o[n] = 0;
}

static int sm_room(uint32_t len)
{
  if (sm_n >= SM_MAX) { toast("192 SAMPLES ARE LOADED: NO ROOM FOR MORE"); return 0; }
  if (len > SM_POOL - sm_top) { toast("SAMPLE MEMORY FULL"); return 0; }
  return 1;
}

static void new_layer_from(int idx, int as, int lbars, float lbpm)
{
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return; }
  float f = as == AS_LOOP ? lbpm : (sm_root[idx] > 0.0f ? sm_root[idx] : 60.0f);
  cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)idx, (uint8_t)(as_cmd(as) | (lbars << 4)), f);
  sm_pinned[idx] = 1; u_lboard_n[slot] = 0; tape_ui_new(slot); u_sel = slot;
}

/* ---- RESAMPLE ------------------------------------------------------------------------------------------------------ */
static uint32_t rs_seen;
static int rs_bars = 4;

static void resample_start(int layer)
{
  if (RS.state == RS_WAIT || RS.state == RS_REC) { cmd_send(C_RESAMPLE, 0, 0, 0, 0.0f); toast("RESAMPLE CANCELLED"); return; }
  if (layer < OF_LAYERS && !PUB.role[layer]) return;
  cmd_send(C_RESAMPLE, 0, (uint8_t)rs_bars, (uint8_t)layer, 0.0f);
  u_playing = 1;
  toast(layer < OF_LAYERS ? "RESAMPLING THE TRACK: 4 BARS FROM THE NEXT BAR" : "RESAMPLING THE MIX: 4 BARS FROM THE NEXT BAR");
}

static void resample_work(void)
{
  if (RS.state != RS_DONE || RS.take == rs_seen) return;
  rs_seen = RS.take;
  uint32_t len = RS.len;
  if (!len || !sm_room(len)) return;
  VIBE_ACQUIRE();
  memcpy(&sm_pool[sm_top], rs_buf, len * sizeof(int16_t));
  char nm[24] = { 0 };
  const char *k = RS.layer < OF_LAYERS ? lane_rname(RS.layer) : "MIX";
  int n = 0; while (*k && n < 8) nm[n++] = *k++; nm[n] = 0;
  name_tail(nm, PUB.root, PUB.scale == S_AEOLIAN, RS.bpm);
  int idx = sm_publish_new(len, RS.rate, nm, fnv(nm) ^ RS.take);
  int bc = RS.bars >= 8 ? 3 : RS.bars >= 4 ? 2 : RS.bars >= 2 ? 1 : 0;
  new_layer_from(idx, AS_LOOP, bc, RS.bpm);
  wr_save(idx);
  toast("RESAMPLED: A NEW LOOP TRACK");
}

/* ---- GRAB ---------------------------------------------------------------------------------------------------------- */
static int gr_asked;
static void grab(void)
{
  if (!gr_asked) { c_open(); gr_asked = 1; }
  uint32_t filled = gr_filled, pos = gr_pos;
  if (filled < 4800) { toast("LISTENING: PLAY, THEN GRAB AGAIN"); return; }
  /* the last seconds, oldest first, silence trimmed with a little air */
  uint32_t start = (pos + GR_N - filled) % GR_N;
  int th = 180, first = -1, last = -1;                   /* about -45 dBFS */
  for (uint32_t i = 0; i < filled; i++) { int v = gr_ring[(start + i) % GR_N]; if (v > th || v < -th) { if (first < 0) first = (int)i; last = (int)i; } }
  if (first < 0) { toast("NOTHING TO GRAB: THE INPUT IS SILENT"); return; }
  int air = (int)(SR * 0.01f);
  first = first > air ? first - air : 0; last = last + air * 5 < (int)filled ? last + air * 5 : (int)filled - 1;
  uint32_t len = (uint32_t)(last - first + 1);
  if (!sm_room(len)) return;
  for (uint32_t i = 0; i < len; i++) sm_pool[sm_top + i] = gr_ring[(start + (uint32_t)first + i) % GR_N];
  char nm[24] = "GRAB";
  int idx = sm_publish_new(len, SR, nm, fnv(nm) ^ (uint32_t)vibe_frames());
  if (sm_root[idx] > 0.0f) {                              /* named after the note it is */
    int note = (int)(sm_root[idx] + 0.5f), n = 4;
    sm_name[idx][n++] = '_';
    for (const char *p = NOTE_NAME[note % 12]; *p; p++) sm_name[idx][n++] = *p;
    sm_name[idx][n++] = (char)('0' + (note / 12 - 1) % 10); sm_name[idx][n] = 0;
  }
  float dur = len / SR;
  int as = dur < 0.7f ? AS_HIT : (sm_root[idx] > 0.0f ? (sm_root[idx] < 48.0f ? AS_BASS : AS_PLUCK) : AS_HIT);
  new_layer_from(idx, as, 2, PUB.bpm);
  wr_save(idx);
  toast(as == AS_HIT ? "GRABBED: A HIT" : "GRABBED: A SAMPLE TRACK");
}

/* ---- a CATCH take as a sample (SHIFT + SEED on the result) --------------------------------------------------------- */
static void catch_to_sample(void)
{
  uint32_t lat = (uint32_t)(CT.lat > 0 ? CT.lat : 0), len = CT.len > lat ? CT.len - lat : 0;
  if (!len) return;
  if (!sm_room(len)) return;
  memcpy(&sm_pool[sm_top], &rec_buf[lat], len * sizeof(int16_t));
  int idx = sm_publish_new(len, CT.rate, A.name, fnv(A.name) ^ CT.take_no);
  wr_save(idx);
  toast("KEPT AS A SAMPLE, SAVED AS A WAV");
}

/* ---- a SAMPLE lane (25 Nov): ADD > A SAMPLE makes it empty; REC on it records the input, the take its loop -------- */
static void sample_into(int l, int idx, int as, int bc, float bpm)   /* the lane's sample replaced: the lane made anew on it */
{
  if (PUB.role[l]) cmd_send(C_TAKE_KILL, (uint8_t)l, 1, 0, 0.0f);
  cmd_send(C_SAMPLE_MAKE, (uint8_t)l, (uint8_t)idx, (uint8_t)(as_cmd(as) | (bc << 4)), bpm);
  sm_pinned[idx] = 1; u_lboard_n[l] = 0; tape_ui_new(l); u_sel = l; u_song = 0;
}
static int sample_lane_add(void)
{
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return -1; }
  u_slices[slot] = 0;                                    /* (a plain sample lane, unless ADD › SLICES says so) */
  uint32_t len = 480;                                    /* (10 ms of silence: the lane is there before its sound) */
  if (!sm_room(len)) return -1;
  VIBE_ACQUIRE();
  memset(&sm_pool[sm_top], 0, len * sizeof(int16_t));
  char nm[24] = "EMPTY";
  int idx = sm_publish_new(len, SR, nm, fnv(nm) ^ (uint32_t)vibe_frames());
  sample_into(slot, idx, AS_HIT, 2, PUB.bpm);
  u_page = PG_LAYER;
  toast("A SAMPLE TRACK: REC RECORDS, SHIFT + F1 LOADS");
  return slot;
}
static void spg_after_rec(int l);                        /* (of_trimui.h) */
static void lane_sample_done(void)
{
  int l = c_target;
  uint32_t lat = (uint32_t)(CT.lat > 0 ? CT.lat : 0), len = CT.len > lat ? CT.len - lat : 0;
  int bars = CT.bars_done ? CT.bars_done : 1;
  cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f);
  c_lane_mode = 0; c_smp = 0; A.stage = 0;
  if (!len || l < 0) { go_home(); toast("NOTHING RECORDED"); return; }
  int bc = bars <= 1 ? 0 : bars <= 2 ? 1 : bars <= 4 ? 2 : 3, p2 = 1 << bc;   /* (a loop: 1, 2, 4, 8 bars – the rest silent) */
  uint32_t full = (uint32_t)((uint64_t)len * (uint32_t)p2 / (uint32_t)bars);
  if (!sm_room(full)) { go_home(); return; }
  VIBE_ACQUIRE();
  memcpy(&sm_pool[sm_top], &rec_buf[lat], len * sizeof(int16_t));
  if (full > len) memset(&sm_pool[sm_top + len], 0, (full - len) * sizeof(int16_t));
  char nm[24] = "REC";
  name_tail(nm, PUB.root, PUB.scale == S_AEOLIAN, PUB.bpm);
  int idx = sm_publish_new(full, CT.rate, nm, fnv(nm) ^ CT.take_no);
  sample_into(l, idx, AS_LOOP, bc, PUB.bpm);
  wr_save(idx);
  PUB.smp[l] = (uint8_t)idx;                             /* (ahead of the audio flow: TRIM reads it now) */
  spg_after_rec(l);                                      /* (the SAMPLE page: silence cut off, A and B ready) */
  toast("RECORDED: SET A AND B, THEN CUT");
}

/* IMPORT (MENU, 25 Nov): a WAV from the media as a new audio lane – as a REC take: a loop of 1, 2, 4 or 8 bars, then TRIM */
static void import_lane(int idx)
{
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return; }
  float secs = SMP[idx].rate > 0.0f ? (float)SMP[idx].len / SMP[idx].rate : 0.0f;
  float bpm = PUB.bpm > 20.0f ? PUB.bpm : 120.0f, bar = (MT_BL[PUB.mt % MT_COUNT] / 4.0f) * 60.0f / bpm;
  float nb = bar > 0.0f ? secs / bar : 1.0f;
  int bc = nb < 1.5f ? 0 : nb < 3.0f ? 1 : nb < 6.0f ? 2 : 3;   /* (the nearest of 1, 2, 4, 8 bars) */
  float f = secs > 0.0f ? (float)(1 << bc) * (MT_BL[PUB.mt % MT_COUNT] / 4.0f) * 60.0f / secs : bpm;   /* its own tempo: it fits the bars */
  sample_into(slot, idx, AS_LOOP, bc, f);
  PUB.smp[slot] = (uint8_t)idx;                          /* (ahead of the audio flow: TRIM reads it now) */
  u_page = PG_LAYER;
  trim_open(slot);
  toast("IMPORTED: CUT IT HERE (A, B)");
}

static void sampling_work(void) { resample_work(); wr_work(); }

#endif
