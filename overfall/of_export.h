/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – EXPORT, the audio flow's part: the song played once from the top (silence first, the reverb and the
 * delay empty), its mix and its stems caught into rings, frame by frame, that the control flow empties into WAV files
 * (of_exportui.h). A stem is a layer as it sits in the mix – its level, its place, its pump – before the room; the
 * room (reverb and delay) is a stem of its own, FX; the stems are before the master, the mix after it. The media takes
 * at most 8 files open at once, so more than 7 stems are caught in more passes: each pass starts from the session as
 * it was at the first one, so every pass plays the same song.
 */
#ifndef OF_EXPORT_H
#define OF_EXPORT_H

#define XP_SLOTS 7                       /* files in one pass */
#define XP_RING 65536                    /* frames a ring holds (about 1.4 s): the control flow empties them each frame */
#define XP_FX 16                         /* the source "FX": the reverb and the delay */
#define XP_MIX 17                        /* the source "MIX": everything, after the master */
enum { XP_OFF, XP_PRE, XP_REC, XP_DONE };

typedef struct {
  volatile uint32_t state;               /* XP_*: the audio flow's */
  volatile uint32_t w;                   /* frames written (the control flow reads up to here) */
  /* set by the control flow before C_EXPORT */
  uint32_t total;                        /* frames to catch */
  uint32_t bars;                         /* bars to play (then the band stops and the tail rings out) */
  uint8_t n, src[XP_SLOTS];              /* the sources of this pass: a layer 0..15, XP_FX, XP_MIX */
} of_xp;
static of_xp XP;
/* the rings, as Overfall runs (the control flow makes the file's format); IMPORT gathers a part in the same memory
 * (of_exportui.h) – the two never run at once */
static union { float ring[XP_SLOTS][XP_RING * 2]; uint8_t imp[REC_MAX * 2 + 65536]; } xp_mem;
#define xp_ring xp_mem.ring
static int8_t xp_slot_of[OF_LAYERS + 2]; /* a source's slot in this pass, -1 none */
static float xp_acc[XP_SLOTS][2];        /* this frame's sum per slot */
static uint32_t xp_pre, xp_bars_seen;
static of_session xp_snap;               /* the session as the first pass found it */


/* C_EXPORT: a = the pass (0: the first – the session is kept; 255: stop) */
static void xp_start(int pass)
{
  if (pass == 255) { XP.state = XP_OFF; return; }
  if (pass == 0) memcpy(&xp_snap, &S, sizeof S);
  else memcpy(&S, &xp_snap, sizeof S);
  for (int i = 0; i < OF_LAYERS + 2; i++) xp_slot_of[i] = -1;
  for (int k = 0; k < XP.n && k < XP_SLOTS; k++) {
    int s = XP.src[k];
    if (s < OF_LAYERS) xp_slot_of[s] = (int8_t)k; else if (s == XP_FX) xp_slot_of[OF_LAYERS] = (int8_t)k; else xp_slot_of[OF_LAYERS + 1] = (int8_t)k;
  }
  /* silence: the band stopped, every voice gone, the room and the delay empty, then from the top */
  for (int i = 0; i < OF_VOICES; i++) V[i].active = 0;
  pend_n = 0; midi_all_off();
  reverb_init(); memset(dl_l, 0, sizeof dl_l); memset(dl_r, 0, sizeof dl_r);
  a_playing = 0;
  S.sec = 0; S.sec_bar = 0;
  if (S.form != FORM_LOOP && S.nsec) song_harmony();
  publish_session();
  memset(xp_acc, 0, sizeof xp_acc);
  xp_pre = (uint32_t)(SR * 0.25f);
  xp_bars_seen = 0;
  XP.w = 0;
  VIBE_RELEASE();
  XP.state = XP_PRE;
}

/* a bar line while it plays: after the last bar the band stops, the tail rings out */
static void xp_bar_line(void)
{
  if (XP.state != XP_REC) return;
  if (++xp_bars_seen > XP.bars) { a_playing = 0; all_off(); pend_n = 0; }
}

/* a layer's share of this frame */
static inline void xp_layer(int i, float l, float r) { int k = xp_slot_of[i]; if (k >= 0) { xp_acc[k][0] += l; xp_acc[k][1] += r; } }

/* the end of a frame: the room, the mix; into the rings */
static inline void xp_frame(float fxl, float fxr, float L, float R)
{
  if (XP.state != XP_REC) return;
  int k = xp_slot_of[OF_LAYERS]; if (k >= 0) { xp_acc[k][0] += fxl; xp_acc[k][1] += fxr; }
  k = xp_slot_of[OF_LAYERS + 1]; if (k >= 0) { xp_acc[k][0] += L; xp_acc[k][1] += R; }
  uint32_t w = XP.w, at = (w & (XP_RING - 1)) * 2;
  for (int s = 0; s < XP.n; s++) { xp_ring[s][at] = xp_acc[s][0]; xp_ring[s][at + 1] = xp_acc[s][1]; xp_acc[s][0] = xp_acc[s][1] = 0.0f; }
  VIBE_RELEASE();
  XP.w = w + 1;
  if (w + 1 >= XP.total) { a_playing = 0; all_off(); XP.state = XP_DONE; }
}

/* once a block, before the frames: the silence before it begins */
static void xp_block(int frames)
{
  if (XP.state != XP_PRE) return;
  if (xp_pre > (uint32_t)frames) { xp_pre -= (uint32_t)frames; return; }
  a_playing = 1; a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play();
  XP.state = XP_REC;
}

#endif
