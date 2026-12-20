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
typedef struct { uint8_t smp, step; int8_t lvl; uint8_t fl; uint32_t off, len; float root; } of_kitent;   /* (2 Dec, SLICES: lvl a slice's dB, fl 1 reversed, root 60 + its PITCH –
                                                         in the bytes that were padding: the size stays 16) */
/* a SLICES kit's settings (2 Dec), in its spare[]: CHOKE on, SENSITIVITY 0..1, CUT (0 hits, 1 8, 2 16, 3 32 equal), CHOP (the slice the keys
   play at pitch, + 1; 0 off). The keys in CHOP send notes from CHOP_N up: CHOP_C plays it as recorded */
enum { KS_CHOKE, KS_SENS, KS_CUT, KS_CHOP };
#define CHOP_N 68
#define CHOP_C 80
typedef struct { uint8_t kind, n; of_kitent e[KIT_E]; uint8_t map[128]; float att, rel, spare[4]; } of_kit;   /* kind: SM_KIT, SM_MULTI, SM_SLICE; att / rel: a multisample's envelope (s, 0 = the usual) */
static of_kit KIT[KIT_MAX];
static volatile uint32_t kit_n;
static int sl_choke(uint32_t k) { return k < kit_n && KIT[k].kind == SM_SLICE && KIT[k].spare[KS_CHOKE] >= 0.5f; }
static int kit_slice(int k) { return k >= 0 && k < (int)kit_n && KIT[k].kind == SM_SLICE; }

/* ---- a bar-locked loop: a CATCH take or a sample, read at the sequencer's position (varispeed) ------------------ */
static inline uint32_t tp_hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }

/* STRETCH's factors (of_layer st_x + 2) */
static const float ST_X[9] = { 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f };
static float st_factor(const of_layer *ly) { int i = ly->st_x + 2; return i < 0 || i > 8 ? 1.0f : ST_X[i]; }

/* one read of the source at q (its steps, 0 .. L): chop, reverse, the fades at the pieces' edges, TRIM */
typedef struct { const int16_t *p; uint32_t avail; double L, L0; float rsps, fade; int32_t lat; uint32_t ts, te; double sp; } of_lread;
static inline float lr_tap(const of_lread *r, const of_layer *ly, double q)
{
  double L = r->L;
  q -= L * (double)(int64_t)(q / L); if (q < 0.0) q += L;
  double edge = q;                                        /* for the fades: where in a piece we are */
  double piece = L;
  if (ly->tp_chop) {                                      /* slices of an eighth (2 steps) */
    int n = (int)(q / 2.0), ns = (int)(L / 2.0); if (ns < 1) ns = 1;
    double in = q - n * 2.0;
    uint32_t h = tp_hash((uint32_t)n * 2654435761u + ly->seed);
    int src = n;
    if (ly->tp_chop == 1) src = (int)(h % (uint32_t)ns);
    else if (ly->tp_chop == 2) { if ((h & 3) == 0 && n > 0) src = n - 1; if ((h & 7) == 1) { in *= 2.0; if (in >= 2.0) in -= 2.0; } }
    else if (ly->tp_chop == 3) { if (h & 1) in = 2.0 - in; }
    q = src * 2.0 + in; edge = in; piece = 2.0;
  }
  if (r->sp != 1.0) { q *= r->sp; edge *= r->sp; piece *= r->sp; }   /* TUNE WITH SPEED (29 Nov): read faster / slower – shorter or cut off */
  if (ly->tp_rev) {                                       /* a sample: its own length turned round, from the downbeat (26 Nov) */
    double Ls = ly->smp_src && !ly->tp_chop ? (double)r->avail / r->rsps : L; if (Ls > L) Ls = L;
    q = Ls - q; if (q < 0.0) return 0.0f;
  }
  if (q < 0.0) q = 0.0;
  q += r->L0;
  float fi = r->lat + (float)r->ts + (float)q * r->rsps;
  if (fi < 0.0f) return 0.0f;
  uint32_t i = (uint32_t)fi;
  if (i + 1 >= r->avail) return 0.0f;
  float tail = 1.0f;
  if (r->te) { float left = (float)(r->lat + (int32_t)r->te) - fi; if (left <= 0.0f) return 0.0f; tail = left / r->fade; if (tail > 1.0f) tail = 1.0f; }
  float fr = fi - (float)i;
  float y = (r->p[i] + (r->p[i + 1] - r->p[i]) * fr) * (1.0f / 32768.0f);
  float e1 = (float)edge * r->rsps / r->fade, e2 = (float)(piece - edge) * r->rsps / r->fade;
  float g = e1 < e2 ? e1 : e2; if (g > 1.0f) g = 1.0f;
  return y * g * tail;
}

/* L = the source's length in steps; the layer's TAPE settings (speed, reverse, chop, stretch) change where it reads */
static void loop_render(const int16_t *p, uint32_t avail, float rate, float bpm, int32_t lat, double L, int bar0,
                        float *b, int m, double pos, float sps, const of_layer *ly)
{
  if (!avail || bpm <= 0.0f) return;
  of_lread r = { p, avail, L, 0.0, rate * 60.0f / bpm / 4.0f, rate * 0.003f, lat, 0, 0, 1.0 };   /* rsps: the source's samples per step; 3 ms fades */
  if (ly->role == R_AUDIO && !ly->tp_keep && ly->tp_pitch) r.sp = vd_exp2(ly->tp_pitch / 12.0f);   /* TUNE WITH SPEED */
  if (ly->role == R_AUDIO && !ly->smp_src) { memcpy(&r.ts, ly->trim, 4); memcpy(&r.te, ly->trim + 4, 4); }   /* TRIM: the cut start on the downbeat */
  if (ly->tp_llen && ly->tp_llen < L) { r.L0 = ly->tp_lstart; if (r.L0 + ly->tp_llen > L) r.L0 = L - ly->tp_llen; L = r.L = ly->tp_llen; }   /* the loop points */
  double spd = ly->tp_speed < 0 ? 0.5 : ly->tp_speed > 0 ? 2.0 : 1.0;
  if (L / spd > OF_CYCLE) spd = 1.0;
  double S = st_factor(ly);                               /* STRETCH: the loop S times longer, its pitch where it was */
  double Lp = L * S / spd;                                /* the loop's length in the band's steps */
  if (Lp > OF_CYCLE) Lp = OF_CYCLE;                       /* (longer than the cycle: its start, over the cycle) */
  if (S == 1.0) {
    for (int k = 0; k < m; k++) {
      double q = pos + k / sps - bar0 * g_bl;
      q -= Lp * (double)(int64_t)(q / Lp); if (q < 0.0) q += Lp;
      b[k] += lr_tap(&r, ly, q * spd);
    }
    return;
  }
  /* the slices: each G samples long, read at the tape's own speed from where the stretched loop is when it starts – the
     cut between them is the 90s buzz; SMOOTH crossfades a second row of slices, half a slice behind */
  double G = (ly->st_grain ? ly->st_grain : 30) * 0.001 * SR;
  float sm = ly->st_smooth * 0.01f;
  double perS = spd / sps;                                /* source steps per output sample, at the tape's speed */
  for (int k = 0; k < m; k++) {
    double qb = pos + k / sps - bar0 * g_bl;
    qb -= Lp * (double)(int64_t)(qb / Lp); if (qb < 0.0) qb += Lp;
    double t = qb * sps;                                  /* output samples into the loop */
    double n = (double)(int64_t)(t / G), t0 = n * G;
    float ph = (float)((t - t0) / G);
    double qa = t0 * perS / S + (t - t0) * perS;
    if (sm < 0.01f) { b[k] += lr_tap(&r, ly, qa); continue; }
    float w = (0.5f - vd_absf(ph - 0.5f)) / (0.5f * sm); if (w > 1.0f) w = 1.0f;
    double t1 = t0 + (ph < 0.5f ? -0.5 : 0.5) * G;       /* the other row's slice start */
    double qo = t1 * perS / S + (t - t1) * perS;
    b[k] += lr_tap(&r, ly, qa) * w + lr_tap(&r, ly, qo) * (1.0f - w);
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
  float sl_gain = 1.0f; int sl_rev = 0;                  /* (a slice's LEVEL and REVERSE) */
  VIBE_ACQUIRE();
  if (p->mode >= SM_KIT) {
    if (p->smp >= kit_n) { v->active = 0; return; }
    const of_kit *kt = &KIT[p->smp];
    int e = kt->map[v->note & 127], chop = 0;
    if (p->mode == SM_SLICE && v->note >= CHOP_N && kt->spare[KS_CHOP] >= 1.0f) { e = (int)kt->spare[KS_CHOP] - 1; chop = 1; }   /* CHOP: the keys play one slice at pitch */
    if (e >= kt->n) { v->active = 0; return; }
    const of_kitent *en = &kt->e[e];
    if (en->smp >= sm_n) { v->active = 0; return; }
    const of_smp *s = &SMP[en->smp];
    uint32_t sl = s->len;                                 /* (its sample may have been trimmed shorter since the kit was cut) */
    if (en->off >= sl) { v->active = 0; return; }
    d = &sm_pool[s->off + en->off]; len = en->len > sl - en->off ? sl - en->off : en->len;
    if (en->off == 0 && s->le > s->ls && s->le <= len) { lps = s->ls; lpe = s->le; }
    step = s->rate / SR * (p->mode == SM_MULTI ? vd_exp2(((float)v->note - en->root) / 12.0f) * lay_pmul[v->layer] : 1.0f);
    if (p->mode == SM_SLICE) {                            /* a slice's own: PITCH, LEVEL, REVERSE (and CHOP's note) */
      float semi0 = en->root - 60.0f + (chop ? (float)v->note - CHOP_C : 0.0f);
      if (semi0 != 0.0f) step *= vd_exp2(semi0 / 12.0f);
      if (en->lvl) sl_gain = vd_exp2((float)en->lvl / 6.0206f);
      sl_rev = en->fl & 1;
    }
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
  v->am_t += m / SR; if (v->am_t >= 1.2f) v->am_t -= 1.2f;   /* (60 ticks: the arp's 2 and 3 steps come round the same – no growing seconds, 3 Dec) */
  if (v->am_sl != 0.0f) v->am_sl *= vd_coef(0.02f + ly->am_slide * 0.5f, SR / m);
  if (semi != 0.0f) step *= vd_exp2(semi / 12.0f);
  int pp = ly->am_pp && (p->mode == SM_PLAY || p->mode == SM_MULTI);
  int rv = ly->tp_rev ^ sl_rev;                          /* REVERSE: from its end to its start (a slice: its own too) */
  if (v->am_dir == 2) v->am_dir = rv ? -2 : 1;           /* (a slice: its way chosen here, where it is known) */
  if (pp || rv || p->mode == SM_KIT || p->mode == SM_SLICE) lpe = 0;
  if (v->am_dir == -2) { v->spos = len > 2 ? (double)len - 2.0 : 0.0; v->am_dir = -1; }   /* (a reversed note starts at the end) */
  float hold = ly->am_rate > 0.01f ? vd_exp2(ly->am_rate * 5.0f) : 0.0f;
  float q = ly->am_bits > 0.01f ? vd_exp2(15.0f - ly->am_bits * 14.0f) : 0.0f;
  int32_t rt = ly->am_retrig ? (int32_t)(a_step_samples * (ly->am_retrig == 1 ? 1.0f : 0.5f)) : 0;
  float g = v->vel * (1.0f / 32768.0f) * sl_gain;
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
  PV.smp = (uint8_t)smp; PV.step = SMP[smp].rate / SR * ratio; PV.gain = gain;
  PV.pos = ratio < 0.0f && SMP[smp].len > 2 ? SMP[smp].len - 2 : 0.0;   /* (a ratio below 0: backwards, from its end) */
  PV.on = 1;
}

static inline float pv_tick(void)
{
  if (!PV.on) return 0.0f;
  const of_smp *s = &SMP[PV.smp];
  if (PV.pos < 0.0) { PV.on = 0; return 0.0f; }
  uint32_t i = (uint32_t)PV.pos;
  if (i + 1 >= s->len) { PV.on = 0; return 0.0f; }
  const int16_t *d = &sm_pool[s->off];
  float fr = (float)(PV.pos - i);
  PV.pos += PV.step;
  return (d[i] + (d[i + 1] - d[i]) * fr) * (1.0f / 32768.0f) * PV.gain;
}

#endif
