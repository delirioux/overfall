/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – DROP / FILL (SHIFT + pad 3, then the pads), the audio flow's part. The pads:
 *   FILL 1   a snare run on the last beat (this bar, or the next one if it is too late)   FILL 2   toms and snare, the
 *   last half bar   RISER   a noise riser over 4 bars   SWEEP   the band's filter closes over a bar, open again at the line
 *   DROP 1 / 2 / 4   from the next bar the band drops out (pads and textures stay) for 1, 2 or 4 bars, back on the line
 *   BREAK    to the bass alone from the next bar, again: everyone back on the next one
 *   1/4, 1/8, 1/16   held: the beat repeats (the slice that comes when pressed, round and round)   TAPE   held: a tape stop
 *   the bottom row: one-shots (the control flow plays them on the layers: kick, snare, clap, a stab of the band)
 */
#ifndef OF_DROPFILL_H
#define OF_DROPFILL_H

enum { DF_FILL1, DF_FILL2, DF_RISER, DF_SWEEP, DF_DROP1, DF_DROP2, DF_DROP4, DF_BREAK, DF_REP4, DF_REP8, DF_REP16, DF_TAPE };

static int df_fill, df_fill_from; static uint32_t df_fill_bar;
static uint32_t df_drop_from, df_drop_to;          /* bars [from, to): the band out */
static int df_break; static uint32_t df_break_from, df_break_to;   /* to the bass; to: back (0 = not yet asked) */
static float df_gain[OF_LAYERS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
static uint32_t df_ris_t, df_ris_len; static float df_bp1, df_bp2; static uint32_t df_nz = 22222u;
static int df_swp; static uint32_t df_swp_t, df_swp_len, df_swp_bar; static float df_lp[4], df_cut = 1.0f;
#define DF_RING 131072                           /* frames: about 2.7 s at 48 kHz (the beat repeat, the tape stop) */
static float df_ring[DF_RING * 2]; static uint32_t df_w;
static int df_rep; static uint32_t df_rep_len, df_rep_start, df_rep_pos;
static int df_tape; static double df_tp_read; static float df_tp_speed = 1.0f;

/* C_DF: a = the action, b = down (1) / up (0); sps: the step's frames now */
static void df_cmd(int act, int down, float sps)
{
  int step = ((int)a_pos) % OF_STEPS;                    /* (the step in the bar) */
  switch (act) {
  case DF_FILL1: case DF_FILL2:
    if (!down) break;
    df_fill = act == DF_FILL1 ? 1 : 2; df_fill_from = act == DF_FILL1 ? 12 : 8;
    df_fill_bar = a_barno + (step >= df_fill_from - 1 ? 1 : 0);
    break;
  case DF_RISER: if (down) { df_ris_t = 0; df_ris_len = (uint32_t)(sps * OF_STEPS * 4); } break;
  case DF_SWEEP: if (down) { df_swp = 1; df_swp_t = 0; df_swp_len = (uint32_t)(sps * OF_STEPS); df_swp_bar = a_barno + 1; } break;
  case DF_DROP1: case DF_DROP2: case DF_DROP4:
    if (!down) break;
    df_drop_from = a_barno + 1; df_drop_to = df_drop_from + (act == DF_DROP1 ? 1 : act == DF_DROP2 ? 2 : 4);
    break;
  case DF_BREAK:
    if (!down) break;
    if (!df_break) { df_break = 1; df_break_from = a_barno + 1; df_break_to = 0; }
    else df_break_to = a_barno + 1;
    break;
  case DF_REP4: case DF_REP8: case DF_REP16:
    if (down) { df_rep = 1; df_rep_len = (uint32_t)(sps * (act == DF_REP4 ? 4 : act == DF_REP8 ? 2 : 1)); if (df_rep_len >= DF_RING / 2) df_rep_len = DF_RING / 2; if (df_rep_len < 64) df_rep_len = 64; df_rep_start = df_w; df_rep_pos = 0; }
    else df_rep = 0;
    break;
  case DF_TAPE:
    if (down) { df_tape = 1; df_tp_read = (double)df_w; df_tp_speed = 1.0f; } else df_tape = 0;
    break;
  default: break;
  }
}

/* a drum layer's step while a fill plays: 1 = the fill took it */
static int df_fill_step(int li, int gstep, int32_t base, float sps)
{
  if (!df_fill) return 0;
  int s = gstep % OF_STEPS;
  if (a_barno > df_fill_bar) { df_fill = 0; return 0; }
  if (a_barno != df_fill_bar || s < df_fill_from) return 0;
  float r = (float)(s - df_fill_from) / (float)(OF_STEPS - df_fill_from);
  int vel = (int)(70 + 55 * r);
  if (df_fill == 1) schedule(li, 38, vel, base, (int32_t)(sps * 0.5f));
  else {
    static const uint8_t T[8] = { 48, 48, 47, 47, 45, 45, 43, 38 };
    schedule(li, T[s - 8], vel, base, (int32_t)(sps * 0.6f));
    if (s >= 14) schedule(li, 38, vel, base, (int32_t)(sps * 0.5f));
    if (s == 15) schedule(li, 36, 120, base, (int32_t)(sps * 0.5f));
  }
  return 1;
}

/* once a sub-block: where each layer's gain is going (the drop, the break) */
static void df_block(int m)
{
  int drop = a_playing && a_barno >= df_drop_from && a_barno < df_drop_to;
  if (df_break && df_break_to && a_barno >= df_break_to) df_break = 0;
  int brk = df_break && a_barno >= df_break_from;
  float k = 1.0f - vd_exp2(-m / (0.008f * SR) * 1.4427f);
  for (int i = 0; i < OF_LAYERS; i++) {
    int role = S.L[i].role;
    float to = 1.0f;
    if (drop && role != R_PAD && role != R_TEXTURE && role != R_INPUT) to = 0.0f;
    if (brk && role != R_BASS && role != R_INPUT) to = 0.0f;
    df_gain[i] += (to - df_gain[i]) * k;
  }
  if (df_swp && a_barno >= df_swp_bar) df_swp = 0;    /* open again on the line */
}

/* a frame of the band, before the master: the riser, the sweep, the beat repeat, the tape stop */
static inline void df_frame(float *L, float *R)
{
  float l = *L, r = *R;
  if (df_ris_t < df_ris_len) {                        /* a noise riser, brighter and louder to the line */
    float t = (float)df_ris_t / (float)df_ris_len; df_ris_t++;
    df_nz = df_nz * 1664525u + 1013904223u; float n = (float)(int32_t)df_nz * (1.0f / 2147483648.0f);
    float fc = 400.0f * vd_exp2(t * 4.5f); float g = 2.0f * 3.14159f * fc / SR; if (g > 0.9f) g = 0.9f;
    df_bp1 += g * (n - df_bp1 - 0.5f * df_bp2); df_bp2 += g * df_bp1;   /* (a state-variable band) */
    float a = t * t * 0.35f;
    l += df_bp1 * a; r += df_bp1 * a * 0.9f;
  }
  float cut = 1.0f;
  if (df_swp) { float t = df_swp_len ? (float)df_swp_t / (float)df_swp_len : 1.0f; if (t > 1.0f) t = 1.0f; df_swp_t++; cut = vd_exp2(-t * 6.3f); }
  df_cut += (cut - df_cut) * 0.002f;
  if (df_cut < 0.995f) {                              /* the band's filter, 24 dB, from 20 kHz down to 250 Hz */
    float fc = 20000.0f * df_cut; float g = 1.0f - vd_exp2(-6.2832f * fc / SR * 1.4427f);
    df_lp[0] += g * (l - df_lp[0]); df_lp[1] += g * (df_lp[0] - df_lp[1]); l = df_lp[1];
    df_lp[2] += g * (r - df_lp[2]); df_lp[3] += g * (df_lp[2] - df_lp[3]); r = df_lp[3];
  } else { df_lp[0] = df_lp[1] = l; df_lp[2] = df_lp[3] = r; }
  /* the ring: what played, for the repeat and the tape */
  uint32_t w = df_w & (DF_RING - 1);
  df_ring[w * 2] = l; df_ring[w * 2 + 1] = r; df_w++;
  if (df_rep) {                                       /* the slice that came after the press, round and round */
    if (df_rep_pos >= df_rep_len) { uint32_t at = (df_rep_start + df_rep_pos % df_rep_len) & (DF_RING - 1); l = df_ring[at * 2]; r = df_ring[at * 2 + 1]; }
    uint32_t ph = df_rep_pos % df_rep_len, fade = 64;
    if (df_rep_pos >= df_rep_len && (ph < fade || ph > df_rep_len - fade)) { float f = ph < fade ? (float)ph / fade : (float)(df_rep_len - ph) / fade; l *= f; r *= f; }
    df_rep_pos++;
  }
  if (df_tape) {                                      /* slower and slower, as a tape that stops */
    df_tp_speed -= 1.0f / (0.8f * SR); if (df_tp_speed < 0.0f) df_tp_speed = 0.0f;
    df_tp_read += df_tp_speed;
    if ((double)df_w - df_tp_read > DF_RING - 8) df_tp_read = (double)df_w - (DF_RING - 8);
    uint32_t i0 = (uint32_t)df_tp_read; float fr = (float)(df_tp_read - i0);
    uint32_t a = i0 & (DF_RING - 1), b = (i0 + 1) & (DF_RING - 1);
    float g = df_tp_speed;
    l = (df_ring[a * 2] + (df_ring[b * 2] - df_ring[a * 2]) * fr) * g;
    r = (df_ring[a * 2 + 1] + (df_ring[b * 2 + 1] - df_ring[a * 2 + 1]) * fr) * g;
  }
  *L = l; *R = r;
}

#endif
