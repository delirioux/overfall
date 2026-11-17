/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – samples, the part both flows share. Overfall carries no samples: they come from the player's media.
 * The control flow reads a WAV (of_sampleui.h), turns it into 16-bit mono in the pool and only then publishes it
 * (SMP[i] written, VIBE_RELEASE, sm_n bumped). The audio flow plays only what is published: as voices (HIT, PLAY),
 * as a bar-locked loop (an R_AUDIO layer, varispeed like a take) and as the browser's preview.
 */
#ifndef OF_SAMPLES_H
#define OF_SAMPLES_H
#include "of_core.h"

#define SM_POOL (8u * 1024u * 1024u)    /* 16 MB of 16-bit samples */
#define SM_MAX 192
static int16_t sm_pool[SM_POOL];

typedef struct { uint32_t off, len; float rate; uint32_t ls, le; } of_smp;   /* ls < le: a loop (the WAV's smpl chunk), a held note holds */
static of_smp SMP[SM_MAX];
static volatile uint32_t sm_n;          /* published samples (one writer: the control flow) */
static uint32_t sm_top;                 /* the control flow's: the pool's next free sample */

/* ---- kits: several samples (or pieces of one) under the notes – a drum kit by drum type, a multisampled instrument by
   its roots, a sliced loop by slice. Built by the control flow, published like the samples (kit_n after the kit). --- */
#define KIT_MAX 16
#define KIT_E 32
typedef struct { uint8_t smp, step; uint32_t off, len; float root; } of_kitent;
typedef struct { uint8_t kind, n; of_kitent e[KIT_E]; uint8_t map[128]; float att, rel, spare[4]; } of_kit;   /* kind: SM_KIT, SM_MULTI, SM_SLICE; att / rel: a multisample's envelope (s, 0 = the usual) */
static of_kit KIT[KIT_MAX];
static volatile uint32_t kit_n;

/* ---- a bar-locked loop: a CATCH take or a sample, read at the sequencer's position (varispeed) ------------------ */
static inline uint32_t tp_hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }

/* L = the source's length in steps; the layer's TAPE settings (speed, reverse, chop) change where it reads */
static void loop_render(const int16_t *p, uint32_t avail, float rate, float bpm, int32_t lat, double L, int bar0,
                        float *b, int m, double pos, float sps, const of_layer *ly)
{
  if (!avail || bpm <= 0.0f) return;
  uint32_t ts = 0, te = 0;                                /* TRIM (a CATCH take): the cut start on the downbeat, silence after the end */
  if (ly->role == R_AUDIO && !ly->smp_src) { memcpy(&ts, ly->trim, 4); memcpy(&te, ly->trim + 4, 4); }
  double L0 = 0.0;                                        /* the loop points (TAPE's wheel): a part of the loop */
  if (ly->tp_llen && ly->tp_llen < L) { L0 = ly->tp_lstart; if (L0 + ly->tp_llen > L) L0 = L - ly->tp_llen; L = ly->tp_llen; }
  float rsps = rate * 60.0f / bpm / 4.0f;                 /* the source's samples per step */
  float fade = rate * 0.003f;                             /* 3 ms at the loop's edges */
  double spd = ly->tp_speed < 0 ? 0.5 : ly->tp_speed > 0 ? 2.0 : 1.0;
  if (L / spd > OF_CYCLE) spd = 1.0;
  double Lp = L / spd;                                    /* the loop's length in the band's steps */
  for (int k = 0; k < m; k++) {
    double q = pos + k / sps - bar0 * OF_STEPS;
    q -= Lp * (double)(int64_t)(q / Lp); if (q < 0.0) q += Lp;
    q *= spd;                                             /* now in the source's steps, 0 .. L */
    double edge = q;                                      /* for the fades: where in a piece we are */
    double piece = L;
    if (ly->tp_chop) {                                    /* slices of an eighth (2 steps) */
      int n = (int)(q / 2.0), ns = (int)(L / 2.0); if (ns < 1) ns = 1;
      double in = q - n * 2.0;
      uint32_t h = tp_hash((uint32_t)n * 2654435761u + ly->seed);
      int src = n;
      if (ly->tp_chop == 1) src = (int)(h % (uint32_t)ns);
      else if (ly->tp_chop == 2) { if ((h & 3) == 0 && n > 0) src = n - 1; if ((h & 7) == 1) { in *= 2.0; if (in >= 2.0) in -= 2.0; } }
      else if (ly->tp_chop == 3) { if (h & 1) in = 2.0 - in; }
      q = src * 2.0 + in; edge = in; piece = 2.0;
    }
    if (ly->tp_rev) q = L - q;
    if (q < 0.0) q = 0.0;
    q += L0;
    float fi = lat + (float)ts + (float)q * rsps;
    uint32_t i = (uint32_t)fi;
    if (i + 1 >= avail) continue;
    float tail = 1.0f;
    if (te) { float left = (float)(lat + (int32_t)te) - fi; if (left <= 0.0f) continue; tail = left / fade; if (tail > 1.0f) tail = 1.0f; }
    float fr = fi - (float)i;
    float y = (p[i] + (p[i + 1] - p[i]) * fr) * (1.0f / 32768.0f);
    float e1 = (float)edge * rsps / fade, e2 = (float)(piece - edge) * rsps / fade;
    float g = e1 < e2 ? e1 : e2; if (g > 1.0f) g = 1.0f;
    b[k] += y * g * tail;
  }
}

static void smp_loop_render(const of_layer *ly, float *b, int m, double pos, float sps)
{
  if (ly->smp >= sm_n) return;
  VIBE_ACQUIRE();
  const of_smp *s = &SMP[ly->smp];
  loop_render(&sm_pool[s->off], s->len, s->rate, ly->loop_bpm, 0, (double)(ly->loop_steps ? ly->loop_steps : 64), 0, b, m, pos, sps, ly);
}

/* a multisample's own envelope (the pack sets it), where it has one */
static void sm_kit_env(int kit, float *att, float *rel)
{
  if (kit < 0 || (uint32_t)kit >= kit_n) return;
  VIBE_ACQUIRE();
  if (KIT[kit].att > 0.0f) *att = KIT[kit].att;
  if (KIT[kit].rel > 0.0f) *rel = KIT[kit].rel;
}

/* ---- a sample voice ------------------------------------------------------------------------------------------- */
static void sm_render(of_voice *v, const sm_patch *p, const of_layer *ly, float *b, int m)
{
  const int16_t *d; uint32_t len; double step;
  uint32_t lps = 0, lpe = 0;                              /* the loop, if the sample has one */
  VIBE_ACQUIRE();
  if (p->mode >= SM_KIT) {
    if (p->smp >= kit_n) { v->active = 0; return; }
    const of_kit *kt = &KIT[p->smp];
    int e = kt->map[v->note & 127];
    if (e >= kt->n) { v->active = 0; return; }
    const of_kitent *en = &kt->e[e];
    if (en->smp >= sm_n) { v->active = 0; return; }
    const of_smp *s = &SMP[en->smp];
    d = &sm_pool[s->off + en->off]; len = en->len;
    if (en->off == 0 && s->le > s->ls && s->le <= len) { lps = s->ls; lpe = s->le; }
    step = s->rate / SR * (p->mode == SM_MULTI ? vd_exp2(((float)v->note - en->root) / 12.0f) * lay_pmul[v->layer] : 1.0f);
  } else {
    if (p->smp >= sm_n) { v->active = 0; return; }
    const of_smp *s = &SMP[p->smp];
    d = &sm_pool[s->off]; len = s->len;
    if (s->le > s->ls && s->le <= len) { lps = s->ls; lpe = s->le; }
    step = s->rate / SR * (p->mode == SM_PLAY ? vd_exp2(((float)v->note - p->root) / 12.0f) * lay_pmul[v->layer] : 1.0f);
  }
  /* TRACKER: arpeggio and slide move the pitch once a sub-block */
  float semi = v->am_sl;
  if (ly->am_arp) {
    static const int8_t ARP[5][3] = { { 0, 0, 0 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 7, 12 }, { 0, 12, 12 } };
    int at = (int)(v->am_t * 50.0f);                      /* 50 ticks a second, as a tracker */
    semi += ARP[ly->am_arp % 5][ly->am_arp == 4 ? at % 2 : at % 3];
  }
  v->am_t += m / SR;
  if (v->am_sl != 0.0f) v->am_sl *= vd_coef(0.02f + ly->am_slide * 0.5f, SR / m);
  if (semi != 0.0f) step *= vd_exp2(semi / 12.0f);
  int pp = ly->am_pp && (p->mode == SM_PLAY || p->mode == SM_MULTI);
  int rv = ly->tp_rev;                                   /* REVERSE: from its end to its start */
  if (pp || rv || p->mode == SM_KIT || p->mode == SM_SLICE) lpe = 0;
  if (v->am_dir == -2) { v->spos = len > 2 ? (double)len - 2.0 : 0.0; v->am_dir = -1; }   /* (a reversed note starts at the end) */
  float hold = ly->am_rate > 0.01f ? vd_exp2(ly->am_rate * 5.0f) : 0.0f;
  float q = ly->am_bits > 0.01f ? vd_exp2(15.0f - ly->am_bits * 14.0f) : 0.0f;
  int32_t rt = ly->am_retrig ? (int32_t)(a_step_samples * (ly->am_retrig == 1 ? 1.0f : 0.5f)) : 0;
  float g = v->vel * (1.0f / 32768.0f);
  float fo = (float)len - 64.0f;                          /* a short fade at the end of a piece */
  for (int k = 0; k < m; k++) {
    if (rt > 0 && ++v->am_rt >= rt) {                    /* retrigger: a held note, or a hit for a beat */
      v->am_rt = 0;
      if (v->amp.stage && v->amp.stage != 3 && (v->gate != -1 || v->am_rtn < (ly->am_retrig == 1 ? 3 : 7))) { v->spos = rv && len > 2 ? (double)len - 2.0 : 0.0; v->am_dir = rv ? -1 : 1; v->am_rtn++; }
    }
    if (pp && v->amp.stage && v->amp.stage != 3) {        /* ping-pong while held */
      if (v->am_dir > 0 && v->spos >= (double)len - 2.0) v->am_dir = -1;
      else if (v->am_dir < 0 && v->spos <= 1.0) v->am_dir = 1;
    }
    if (lpe && v->spos >= (double)lpe - 1.0) v->spos -= (double)(lpe - lps);   /* round the loop */
    if (v->spos < 0.0) { v->active = 0; return; }        /* (reversed: past its start) */
    uint32_t i = (uint32_t)v->spos;
    if (i + 1 >= len) { v->active = 0; return; }
    float fr = (float)(v->spos - i);
    float e = vd_env_next(&v->amp);
    if (v->amp.stage == 0) { v->active = 0; return; }
    float ef = (!pp && !lpe && !rv && (float)v->spos > fo) ? vd_clamp((float)len - (float)v->spos, 0.0f, 64.0f) / 64.0f
             : (rv && !pp && v->spos < 64.0) ? (float)v->spos / 64.0f : 1.0f;   /* a short fade where it ends */
    float y = (d[i] + (d[i + 1] - d[i]) * fr);
    if (hold > 0.0f) { v->am_hph += 1.0f; if (v->am_hph >= hold) { v->am_hph -= hold; v->am_hold = y; } y = v->am_hold; }
    if (q > 0.0f) { float t = y * (1.0f / 32768.0f) * q; y = (float)(int)(t + (t >= 0.0f ? 0.5f : -0.5f)) / q * 32768.0f; }
    b[k] += y * g * e * ef;
    v->spos += v->am_dir < 0 ? -step : step;
  }
}

/* ---- the browser's preview: straight to the mix ---------------------------------------------------------------- */
static struct { uint8_t on, smp; double pos, step; float gain; } PV;

static void pv_start(int smp, float ratio, float gain)
{
  if (smp >= (int)sm_n || smp < 0) { PV.on = 0; return; }
  VIBE_ACQUIRE();
  PV.smp = (uint8_t)smp; PV.pos = 0.0; PV.step = SMP[smp].rate / SR * ratio; PV.gain = gain; PV.on = 1;
}

static inline float pv_tick(void)
{
  if (!PV.on) return 0.0f;
  const of_smp *s = &SMP[PV.smp];
  uint32_t i = (uint32_t)PV.pos;
  if (i + 1 >= s->len) { PV.on = 0; return 0.0f; }
  const int16_t *d = &sm_pool[s->off];
  float fr = (float)(PV.pos - i);
  PV.pos += PV.step;
  return (d[i] + (d[i + 1] - d[i]) * fr) * (1.0f / 32768.0f) * PV.gain;
}

#endif
