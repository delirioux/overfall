/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – LIVE, the audio flow's part: the audio input as a channel in the mixer (a layer slot with the role INPUT),
 * through a pedalboard. IN 1, IN 2, or IN 1 + 2 as one stereo channel. Each pedal type is on the board at most once;
 * its state is kept per side (left, right).
 */
#ifndef OF_LIVE_H
#define OF_LIVE_H
#include "of_core.h"

enum { PD_FILTER, PD_DRIVE, PD_FUZZ, PD_CHORUS, PD_FLANGER, PD_TAPE, PD_AUTOTUNE, PD_HARMONY, PD_VOCODER, PD_CRUSH, PD_COUNT };
static const char *const PEDAL_NAME[PD_COUNT] = { "FILTER", "DRIVE", "FUZZ", "CHORUS", "FLANGER", "TAPE", "AUTOTUNE", "HARMONY", "VOCODER", "CRUSH" };
static const char *const PEDAL_KNOB[PD_COUNT][4] = {
  { "FREQ", "RES", "MODE", "MIX" }, { "GAIN", "TONE", "LEVEL", "MIX" }, { "GAIN", "TONE", "LEVEL", "MIX" },
  { "RATE", "DEPTH", "SPREAD", "MIX" }, { "RATE", "FDBK", "DEPTH", "MIX" }, { "WOW", "SAT", "FLUTTER", "MIX" },
  { "SPEED", "AMT", "OCTAVE", "MIX" }, { "VOICES", "LEVEL", "LOWER", "MIX" }, { "TONE", "REL", "OCTAVE", "MIX" },
  { "BITS", "RATE", "DRIVE", "MIX" },
};
static const float PEDAL_DEF[PD_COUNT][4] = {
  { 0.62f, 0.30f, 0.0f, 1.0f }, { 0.48f, 0.55f, 0.6f, 1.0f }, { 0.55f, 0.45f, 0.5f, 1.0f },
  { 0.25f, 0.60f, 0.7f, 0.5f }, { 0.18f, 0.70f, 0.6f, 0.5f }, { 0.20f, 0.45f, 0.3f, 1.0f },
  { 0.80f, 1.00f, 0.5f, 1.0f }, { 0.30f, 0.70f, 0.5f, 0.6f }, { 0.55f, 0.35f, 0.5f, 1.0f },
  { 0.45f, 0.40f, 0.2f, 1.0f },
};
/* the pedals' body colours (the board on the LIVE page) */
static const uint32_t PEDAL_COLOUR[PD_COUNT] = { 0x1C3B44, 0x5A2E1E, 0x4A1E2E, 0x23405A, 0x3E2D5A, 0x4A4230, 0x1E4A3A, 0x2E3A5A, 0x3A3A3A, 0x2E4A22 };

#define BOARD_N PD_COUNT
_Static_assert(PD_COUNT == OF_PEDALS, "OF_PEDALS must count the pedals");
typedef of_pedal_cfg of_pedal;

typedef struct {
  volatile uint8_t on;                  /* the input channel exists */
  volatile uint8_t slot;                /* its layer slot */
  volatile uint8_t mode;                /* 0 IN 1, 1 IN 2, 2 IN 1 + 2 stereo */
  volatile uint8_t dry;                 /* 1 = the pedals skipped */
  volatile uint8_t follow;              /* 1 = the band listens: key and chords follow the input */
  volatile int8_t heard;                /* the note heard now (FOLLOW / voice pedals), -1 = none */
  volatile uint8_t followed;            /* counts the times the band changed to follow */
  volatile float in_l, in_r, out_l, out_r;   /* meters */
} of_livepub;
static of_livepub LV;
static of_livepub LV2;                  /* LIVE 2: a second input channel – mono, IN 1 or IN 2, its own board (a guitar on one,
                                           a mic on the other); FOLLOW listens to one of the two (follow set on one at most) */

/* the audio flow's own */
static of_pedal board[BOARD_N];
static int board_n;
static of_pedal board2[BOARD_N];        /* LIVE 2's board */
static int board2_n;
static float lv_r[OF_SUB];              /* the right side of a stereo input, beside lbuf[slot] */

/* pedal state, per side */
#define CH_N 2048
#define FL_N 1024
#define TP_N 4096

#define VY_W 256
#define VY_T 240
#define VY_RING 1024
#define PS_N 4096
typedef struct { float buf[PS_N]; int w; float d; } of_shift;
#define VC_B 14

/* ---- a pedalboard's state: one for LIVE (pbs[0]), one per audio layer. P points at the board being worked; the names
   below stay as they were, they read P's fields ------------------------------------------------------------------ */
typedef struct {
  vd_svf pf_svf_[2]; float pd_lp_[2][3];
  float ch_buf_[2][CH_N]; int ch_pos_; float ch_ph_;
  float fl_buf_[2][FL_N]; int fl_pos_; float fl_ph_, fl_fb_[2];
  float tp_buf_[2][TP_N]; int tp_pos_; float tp_ph_, tp_ph2_; vd_noise tp_nz_;
  float vy_ring_[VY_RING]; int vy_pos_, vy_d_, vy_dc_, vy_hop_; float vy_acc_;
  float vy_x_[VY_W + VY_T], vy_dd_[VY_T + 2];
  float vy_midi_, vy_target_, vy_ratio_;
  of_shift ps_[2][4];                   /* (0 AUTOTUNE, 1-3 HARMONY's voices) */
  vd_svf vc_m_[VC_B], vc_c_[VC_B][2];
  float vc_env_[VC_B], vc_ph_[4];
  float cr_hold_[2], cr_ph_[2];
  float st_hold_; int st_n_;            /* STRETCH's BITS (an audio layer's board) */
  float hm_mid_, hm_r1_, hm_r2_, hm_r3_; uint8_t hm_up_;   /* HARMONY: its intervals (a third, a fifth, the octave), worked out once per pitch heard */
  float vc_dt_[4], vc_rel_;             /* VOCODER: the carrier's four notes and its release, once a block (pb_scan) */
  float pk_[BOARD_N][4]; vd_svf_c pkc_[BOARD_N];   /* each pedal's numbers that follow its knobs only: once a block (pb_scan) */
} of_pbs;
#define PB_N 12                         /* LIVE, and the layers with pedals (FX): eleven at once */
#define PB_L2 PB_N                      /* LIVE 2's board state: beside them, never handed to a layer */
static of_pbs pbs[PB_N + 1];
static of_pbs *P = &pbs[0];
#define pf_svf (P->pf_svf_)
#define pd_lp (P->pd_lp_)
#define ch_buf (P->ch_buf_)
#define ch_pos (P->ch_pos_)
#define ch_ph (P->ch_ph_)
#define fl_buf (P->fl_buf_)
#define fl_pos (P->fl_pos_)
#define fl_ph (P->fl_ph_)
#define fl_fb (P->fl_fb_)
#define tp_buf (P->tp_buf_)
#define tp_pos (P->tp_pos_)
#define tp_ph (P->tp_ph_)
#define tp_ph2 (P->tp_ph2_)
#define tp_nz (P->tp_nz_)
#define vy_ring (P->vy_ring_)
#define vy_pos (P->vy_pos_)
#define vy_d (P->vy_d_)
#define vy_dc (P->vy_dc_)
#define vy_hop (P->vy_hop_)
#define vy_acc (P->vy_acc_)
#define vy_x (P->vy_x_)
#define vy_dd (P->vy_dd_)
#define vy_midi (P->vy_midi_)
#define vy_target (P->vy_target_)
#define vy_ratio (P->vy_ratio_)
#define ps (P->ps_)
#define vc_m (P->vc_m_)
#define vc_c (P->vc_c_)
#define vc_env (P->vc_env_)
#define vc_ph (P->vc_ph_)
#define hm_mid (P->hm_mid_)
#define hm_r1 (P->hm_r1_)
#define hm_r2 (P->hm_r2_)
#define hm_r3 (P->hm_r3_)
#define hm_up (P->hm_up_)
#define vc_dt (P->vc_dt_)
#define vc_rl (P->vc_rel_)
#define pd_k (P->pk_)
#define pd_kc (P->pkc_)
#define cr_hold (P->cr_hold_)
#define cr_ph (P->cr_ph_)

static inline float rd_frac(const float *b, int n, int pos, float d)
{
  float p = pos - d; while (p < 0.0f) p += n;
  int i = (int)p; float f = p - i; int j = i + 1; if (j >= n) j = 0;
  return b[i] + (b[j] - b[i]) * f;
}

/* ---- FOLLOW: the band listens. What the input sings or plays over 4 bars becomes the key and the chords of the
   next 4 bars. Audio flow only: the tracker hears, the sequencer asks fw_cycle() at every 4-bar boundary. ---- */
static float fw_bar[OF_BARS][12], fw_key[12], fw_tot;
static int fw_cur;                      /* the bar being heard, set by the sequencer */

static void fw_hear(float midi, float energy)
{
  int pc = (((int)(midi + 0.5f)) % 12 + 12) % 12;
  float w = energy > 0.01f ? 1.0f : 0.4f + 60.0f * energy;   /* soft notes count less */
  fw_bar[fw_cur % OF_BARS][pc] += w; fw_key[pc] += w; fw_tot += w;
}

static void fw_reset(void) { memset(fw_bar, 0, sizeof fw_bar); memset(fw_key, 0, sizeof fw_key); fw_tot = 0.0f; }

/* at a 4-bar boundary: 1 when the harmony changed (the caller regenerates the band) */
static int fw_cycle(void)
{
  if (!(LV.on && LV.follow) && !(LV2.on && LV2.follow)) return 0;   /* (INPUT 1 or INPUT 2: the one FOLLOW is on) */
  int changed = 0;
  if (fw_tot > 90.0f) {                                  /* ~0.75 s of pitched sound in 4 bars */
    /* the key: Krumhansl-Kessler, with the current key favoured so it doesn't flip on one stray note */
    float best = -1e9f; int br = S.h.root, bs = S.h.scale;
    for (int r = 0; r < 12; r++) for (int m = 0; m < 2; m++) {
      const float *p = m ? KRUM_MIN : KRUM_MAJ;
      float s = 0.0f;
      for (int k = 0; k < 12; k++) s += fw_key[(r + k) % 12] * p[k];
      int sc = m ? S_AEOLIAN : S_IONIAN;
      if (r == S.h.root && sc == S.h.scale) s *= 1.08f;
      if (s > best) { best = s; br = r; bs = sc; }
    }
    if (br != S.h.root || bs != S.h.scale) { S.h.root = (uint8_t)br; S.h.scale = (uint8_t)bs; changed = 1; }
    /* the chords: per bar, the triad of the scale that holds most of what was heard there */
    const int8_t *sc = SCALE[S.h.scale % S_COUNT];
    for (int b = 0; b < OF_BARS; b++) {
      float t = 0.0f; for (int k = 0; k < 12; k++) t += fw_bar[b][k];
      if (t < 15.0f) continue;                           /* silent bar: keep its chord */
      float bs2 = -1.0f; int bd = S.h.prog[b];
      for (int d = 0; d < 7; d++) {
        int r = (S.h.root + sc[d]) % 12, th = (S.h.root + sc[(d + 2) % 7]) % 12, fi = (S.h.root + sc[(d + 4) % 7]) % 12;
        float s = fw_bar[b][r] * 1.3f + fw_bar[b][th] + fw_bar[b][fi] * 0.8f;
        if (d == S.h.prog[b]) s *= 1.05f;
        if (s > bs2) { bs2 = s; bd = d; }
      }
      if (bd != S.h.prog[b]) { S.h.prog[b] = (uint8_t)bd; S.hx[b] = S.hq[b] = 0; changed = 1; }
    }
  }
  memset(fw_bar, 0, sizeof fw_bar); fw_tot = 0.0f;
  for (int k = 0; k < 12; k++) fw_key[k] *= 0.5f;          /* the key remembers a little longer */
  if (changed) LV.followed++;
  return changed;
}

/* ---- the voice tools: a real-time pitch tracker, pitch shifters and a vocoder (audio flow) ------------------- */

static void vy_init(void) { vy_d = (int)(SR / 16000.0f + 0.5f); if (vy_d < 1) vy_d = 1; vy_pos = 0; vy_dc = 0; vy_acc = 0.0f;
  vy_hop = (int)((P - pbs) * 41 % 128);                  /* (each board listens at its own moment: never all in one block) */
  vy_midi = -1.0f; vy_target = -1.0f; vy_ratio = 1.0f; }

static void vy_detect(void)
{
  float fs = SR / vy_d;
  int n = VY_W + VY_T;
  for (int i = 0; i < n; i++) vy_x[i] = vy_ring[(vy_pos - n + i + VY_RING) % VY_RING];
  float e = 0.0f;
  for (int i = 0; i < VY_W; i++) e += vy_x[i] * vy_x[i];
  of_livepub *hc = P == &pbs[0] ? &LV : P == &pbs[PB_L2] ? &LV2 : 0;   /* (the channel this board is: what it hears is shown, and followed) */
  if (e / VY_W < 0.00004f) { vy_midi = -1.0f; if (hc) hc->heard = -1; return; }
  int tmin = (int)(fs / 1000.0f), tmax = (int)(fs / 70.0f); if (tmax > VY_T) tmax = VY_T;
  float run = 0.0f; int best = -1;
  vy_dd[0] = 1.0f;
  for (int t = 1; t <= tmax; t++) {
    float sm = 0.0f;
    for (int i = 0; i < VY_W; i += 2) { float df = vy_x[i] - vy_x[i + t]; sm += df * df; }   /* (every other sample: half the work, the same pitch) */
    run += sm; vy_dd[t] = run > 0.0f ? sm * t / run : 1.0f;
    if (t > tmin + 1 && best < 0 && vy_dd[t - 1] < 0.18f && vy_dd[t] > vy_dd[t - 1]) { best = t - 1; break; }
  }
  if (best < 0) { vy_midi = -1.0f; if (hc) hc->heard = -1; return; }
  float tau = (float)best;
  if (best > 1) { float a = vy_dd[best - 1], b = vy_dd[best], c = vy_dd[best + 1], den = a - 2.0f * b + c; if (den > 1e-9f) tau += 0.5f * (a - c) / den; }
  vy_midi = 69.0f + 12.0f * vd_log2(fs / tau / 440.0f);
  if (hc) { hc->heard = (int8_t)(vy_midi + 0.5f); if (hc->follow) fw_hear(vy_midi, e / VY_W); }
}

/* feed one input sample; runs the tracker every 128 decimated samples (~8 ms) */
static inline void vy_feed(float x)
{
  vy_acc += x;
  if (++vy_dc < vy_d) return;
  vy_ring[vy_pos] = vy_acc / vy_d; vy_acc = 0.0f; vy_dc = 0;
  if (++vy_pos >= VY_RING) vy_pos = 0;
  if (++vy_hop >= 128) { vy_hop = 0; vy_detect(); }
}

/* the bar's own scale (the chord's, when it comes from outside the key) and its chord, kept by the publish (overfall.c):
 * the pedals that follow the band (AUTOTUNE's snap, HARMONY, the VOCODER's carrier) follow a borrowed chord too */
static int8_t bar_sc[7] = { 0, 2, 4, 5, 7, 9, 11 };    /* pitch classes above the key, by degree */
static uint8_t bar_chord[4] = { 48, 52, 55, 59 };

/* the nearest note of the band's scale */
static float scale_snap(float midi)
{
  int n = (int)(midi + 0.5f), best = n; int bd = 99;
  for (int c = n - 2; c <= n + 2; c++) {
    int pc = ((c - S.h.root) % 12 + 12) % 12, in = 0;
    for (int k = 0; k < 7; k++) if (bar_sc[k] == pc) in = 1;
    int d = c > n ? c - n : n - c;
    if (in && d < bd) { bd = d; best = c; }
  }
  return (float)best;
}

/* a pitch shifter: two crossfaded taps in a delay line, the window sized to the voice */

static inline float shift_tick(of_shift *s, float x, float ratio, float win)
{
  s->buf[s->w] = x;
  s->d += 1.0f - ratio;
  if (s->d < 0.0f) s->d += win;
  if (s->d >= win) s->d -= win;
  float d2 = s->d + win * 0.5f; if (d2 >= win) d2 -= win;
  float g1 = 1.0f - vd_absf(2.0f * s->d / win - 1.0f), g2 = 1.0f - g1;
  float y = rd_frac(s->buf, PS_N, s->w, s->d + 2.0f) * g1 + rd_frac(s->buf, PS_N, s->w, d2 + 2.0f) * g2;
  if (++s->w >= PS_N) s->w = 0;
  return y;
}

/* the vocoder: 14 bands on the voice, shaping a carrier made of the band's current chord */
static vd_svf_c vc_k[VC_B];
static float vc_att, vc_rel;
static void vc_init(void)
{
  for (int b = 0; b < VC_B; b++) vd_svf_set(&vc_k[b], 120.0f * vd_exp2(b * 0.42f), 6.0f, SR);
  vc_att = vd_coef(0.004f, SR);
}

static void pb_reset(of_pbs *st)
{
  P = st;
  memset(st, 0, sizeof *st);
  vy_init(); vc_init();
  P = &pbs[0];
}

static void live_reset_state(void)
{
  P = &pbs[0];
  memset(ps, 0, sizeof ps); memset(vc_m, 0, sizeof vc_m); memset(vc_c, 0, sizeof vc_c); memset(vc_env, 0, sizeof vc_env);
  vy_init(); vc_init();
  memset(pf_svf, 0, sizeof pf_svf); memset(pd_lp, 0, sizeof pd_lp);
  memset(ch_buf, 0, sizeof ch_buf); memset(fl_buf, 0, sizeof fl_buf); memset(tp_buf, 0, sizeof tp_buf);
  fl_fb[0] = fl_fb[1] = 0.0f;
}

/* the board a new input channel starts with (both flows fill their own copy with it) */
/* a LIVE board at its start: empty – only the pedals you ADD */
static void board_default(of_pedal *b, int *n) { (void)b; *n = 0; }


/* one pedal, one sample, one side; the time-based pedals advance their shared positions once per sample (live_tick) */
static inline float pedal_tick(const of_pedal *pd, int i, float x, int s)
{
  const float *p = pd->p;
  const float *k = pd_k[i];                                /* (pb_scan's: what only the knobs change) */
  float y = x;
  switch (pd->type) {
  case PD_FILTER: {
    vd_svf_out o = vd_svf_tick(&pf_svf[s], &pd_kc[i], x);
    y = p[2] < 0.33f ? o.lp : p[2] < 0.66f ? o.bp : o.hp;
    break; }
  case PD_DRIVE: {
    float d = vd_tanh(x * k[0]) * k[1];
    float a = 0.05f + p[1] * 0.9f;                       /* tone: a one-pole low-pass */
    pd_lp[s][0] += (d - pd_lp[s][0]) * a;
    y = pd_lp[s][0] * (0.2f + p[2] * 1.6f);
    break; }
  case PD_FUZZ: {
    float g = 2.0f + p[0] * 60.0f;
    float d = vd_clamp(x * g, -1.0f, 1.0f);
    d = d * 0.7f + vd_absf(d) * 0.3f;                      /* a little rectified octave */
    float a = 0.04f + p[1] * 0.7f;
    pd_lp[s][1] += (d - pd_lp[s][1]) * a;
    y = pd_lp[s][1] * (0.1f + p[2] * 0.9f);
    break; }
  case PD_CHORUS: {
    ch_buf[s][ch_pos] = x;
    float ph = ch_ph + (s ? p[2] * 0.25f : 0.0f);
    float d = (0.007f + 0.008f * p[1] * (0.5f + 0.5f * vd_sin(ph))) * SR;
    y = rd_frac(ch_buf[s], CH_N, ch_pos, d);
    break; }
  case PD_FLANGER: {
    float ph = fl_ph + (s ? 0.25f : 0.0f);
    float d = (0.0005f + 0.004f * p[2] * (0.5f + 0.5f * vd_sin(ph))) * SR;
    float w = rd_frac(fl_buf[s], FL_N, fl_pos, d);
    fl_buf[s][fl_pos] = x + w * p[1] * 0.92f + 1e-20f;
    y = w;
    break; }
  case PD_CRUSH: {
    /* the old samplers' grit: fewer bits (16 .. 2), a lower rate held between samples, a push into the converter */
    float xi = vd_tanh(x * k[0]) * k[1];
    float hold = k[2];                                   /* 1 .. 32 samples */
    cr_ph[s] += 1.0f;
    if (cr_ph[s] >= hold) { cr_ph[s] -= hold; cr_hold[s] = xi; }
    float q = k[3];
    float c = (float)(int)(cr_hold[s] * q + (cr_hold[s] >= 0.0f ? 0.5f : -0.5f)) / q;
    y = x + (c - x) * p[3];
    break; }
  case PD_TAPE: {
    float xs = vd_tanh(x * k[0]) * k[1];
    tp_buf[s][tp_pos] = xs;
    float d = (0.012f + 0.0035f * p[0] * vd_sin(tp_ph) + 0.0006f * p[2] * vd_sin(tp_ph2)) * SR;
    y = rd_frac(tp_buf[s], TP_N, tp_pos, d);
    pd_lp[s][2] += (y - pd_lp[s][2]) * 0.55f;            /* tape's soft top end */
    y = pd_lp[s][2];
    break; }
  case PD_AUTOTUNE: {
    float win = vy_midi > 0.0f ? vd_clamp(2.0f * SR / vd_mtof(vy_midi), 256.0f, 2400.0f) : 1200.0f;
    y = shift_tick(&ps[s][0], x, vy_ratio, win);
    break; }
  case PD_HARMONY: {
    float win = vy_midi > 0.0f ? vd_clamp(2.0f * SR / vd_mtof(vy_midi), 256.0f, 2400.0f) : 1200.0f;
    float h = 0.0f;
    if (vy_midi > 0.0f) {
      /* a third above in the band's scale, and with two voices a fifth too (spread: one below instead) – worked out when
         the pitch heard (or SPREAD) changes, not every sample */
      uint8_t up = p[2] > 0.5f;
      if (vy_midi != hm_mid || up != hm_up) {
        float base = scale_snap(vy_midi);
        int pc = (((int)base - S.h.root) % 12 + 12) % 12, deg = 0;
        for (int k = 0; k < 7; k++) if (bar_sc[k] == pc) deg = k;
        const int8_t *sc = bar_sc;
        int third = (sc[(deg + 2) % 7] - sc[deg] + 12) % 12, fifth = (sc[(deg + 4) % 7] - sc[deg] + 12) % 12;
        hm_r1 = vd_exp2((base + third - vy_midi) / 12.0f);
        hm_r2 = vd_exp2((base + fifth - (up ? 12.0f : 0.0f) - vy_midi) / 12.0f);
        hm_r3 = vd_exp2((base + (up ? -12.0f : 12.0f) - vy_midi) / 12.0f);   /* (the third voice: the octave – below with LOWER) */
        hm_mid = vy_midi; hm_up = up;
      }
      int nv = p[0] < 0.33f ? 1 : p[0] < 0.66f ? 2 : 3;   /* VOICES: 1, 2 or 3 (25 Nov) */
      h = shift_tick(&ps[s][1], x, hm_r1, win);
      if (nv >= 2) h += shift_tick(&ps[s][2], x, hm_r2, win) * 0.8f; else shift_tick(&ps[s][2], x, 1.0f, win);
      if (nv >= 3) h += shift_tick(&ps[s][3], x, hm_r3, win) * 0.7f; else shift_tick(&ps[s][3], x, 1.0f, win);
    } else { shift_tick(&ps[s][1], x, 1.0f, win); shift_tick(&ps[s][2], x, 1.0f, win); shift_tick(&ps[s][3], x, 1.0f, win); }
    y = x + h * p[1];
    break; }
  case PD_VOCODER: {
    if (s == 1) { y = x; break; }                        /* the vocoder is mono: the right side copies the left */
    /* the carrier: the band's current chord as saws */
    float car = 0.0f;
    for (int v = 0; v < 4; v++) {                         /* (the notes: the bar's chord, borrowed or not – set in pb_scan) */
      float dt = vc_dt[v];
      car += vd_saw(vc_ph[v], dt);
      vc_ph[v] += dt; if (vc_ph[v] >= 1.0f) vc_ph[v] -= 1.0f;
    }
    car *= 0.3f;
    float rel = vc_rl;
    float out = 0.0f;
    for (int b = 0; b < VC_B; b++) {
      vd_svf_out mo = vd_svf_tick(&vc_m[b], &vc_k[b], x);
      float a = vd_absf(mo.bp);
      vc_env[b] = a + (vc_env[b] - a) * (a > vc_env[b] ? vc_att : rel);
      vd_svf_out co = vd_svf_tick(&vc_c[b][0], &vc_k[b], car);
      float tilt = 0.6f + p[0] * 0.8f * b / (float)VC_B;
      out += co.bp * vc_env[b] * tilt;
    }
    y = out * 6.0f;
    break; }
  }
  return x + (y - x) * p[3];                               /* the mix knob */
}

/* fills lbuf[slot] (left or mono) and lv_r for one sub-block */
/* what a board needs this block: the voice tools, autotune's settings, the time pedals' rates */
typedef struct { int voice, at_chrom; float at_c, at_amt, at_oct, rate_ch, rate_fl; } of_pbscan;
static void pb_scan(const of_pedal *bd, int bn, of_pbscan *c)
{
  c->voice = 0; c->at_chrom = 0; c->at_c = 0.0f; c->at_amt = 1.0f; c->at_oct = 0.0f; c->rate_ch = 0.1f; c->rate_fl = 0.05f;
  for (int i = 0; i < bn; i++) {
    const float *p = bd[i].p;
    switch (bd[i].type) {                                  /* the numbers that only the knobs change: here, once a block */
    case PD_FILTER: vd_svf_set(&pd_kc[i], 40.0f * vd_exp2(p[0] * 9.0f), 0.5f + p[1] * 8.0f, SR); break;
    case PD_DRIVE: { float g = 1.0f + p[0] * 20.0f; pd_k[i][0] = g; pd_k[i][1] = 1.0f / vd_tanh(g); break; }
    case PD_CRUSH: { float drv = 1.0f + p[2] * 6.0f; pd_k[i][0] = drv; pd_k[i][1] = p[2] > 0.01f ? 1.0f / vd_tanh(drv) : 1.0f;
                     pd_k[i][2] = vd_exp2(p[1] * 5.0f); pd_k[i][3] = vd_exp2(15.0f - p[0] * 14.0f); break; }
    case PD_TAPE: { float sat = 1.0f + p[1] * 4.0f; pd_k[i][0] = sat; pd_k[i][1] = 1.0f / vd_tanh(sat); break; }
    default: break;
    }
    if (bd[i].type == PD_CHORUS) c->rate_ch = 0.1f + bd[i].p[0] * 3.0f;
    if (bd[i].type == PD_FLANGER) c->rate_fl = 0.03f + bd[i].p[0] * 1.5f;
    if (!bd[i].on) continue;
    int t = bd[i].type;
    if (t == PD_AUTOTUNE || t == PD_HARMONY || t == PD_VOCODER) c->voice = 1;
    if (t == PD_VOCODER) {                                 /* its carrier's notes and release: once a block, here */
      for (int v = 0; v < 4; v++) vc_dt[v] = vd_mtof((float)(bar_chord[v] + 12 * (bd[i].p[2] < 0.33f ? -1 : bd[i].p[2] > 0.66f ? 1 : 0))) / SR;
      vc_rl = vd_coef(0.02f + bd[i].p[1] * 0.3f, SR);
    }
    if (t == PD_AUTOTUNE) {
      c->at_c = vd_coef(0.002f + (1.0f - bd[i].p[0]) * 0.25f, SR);
      c->at_amt = bd[i].p[1];
      c->at_oct = bd[i].p[2] < 0.33f ? -12.0f : bd[i].p[2] > 0.66f ? 12.0f : 0.0f;
      c->at_chrom = bd[i].mode == 1;                      /* CHROMATIC: the nearest of all twelve, not the scale's */
    }
  }
}

static inline void pb_voice(const of_pbscan *c, float a)
{
  vy_feed(a);
  if (vy_midi > 0.0f) {
    float t = (c->at_chrom ? (float)(int)(vy_midi + 0.5f) : scale_snap(vy_midi)) + c->at_oct;
    vy_target = vy_target < 0.0f ? t : vy_target + (t - vy_target) * c->at_c;
    vy_ratio = vd_exp2((vy_midi + (vy_target - vy_midi) * c->at_amt - vy_midi) / 12.0f);
  } else { vy_ratio = 1.0f; vy_target = -1.0f; }
}

static inline void pb_advance(const of_pbscan *c)
{
  if (++ch_pos >= CH_N) ch_pos = 0;
  if (++fl_pos >= FL_N) fl_pos = 0;
  if (++tp_pos >= TP_N) tp_pos = 0;
  ch_ph += c->rate_ch / SR; if (ch_ph >= 1.0f) ch_ph -= 1.0f;
  fl_ph += c->rate_fl / SR; if (fl_ph >= 1.0f) fl_ph -= 1.0f;
  tp_ph += 0.6f / SR; if (tp_ph >= 1.0f) tp_ph -= 1.0f;
  tp_ph2 += 7.5f / SR; if (tp_ph2 >= 1.0f) tp_ph2 -= 1.0f;
}

/* the heavy voice pedals: two VOCODERs and two HARMONYs in the whole session at most (LIVE's board first, then the lanes
   in order) – more would crackle on the device; the ones beyond play dry. pd_heavy_ok: once a block, the slots allowed */
#define PD_HEAVY_MAX 2
static uint16_t pd_ok_live = 0xFFFF, pd_ok_live2 = 0xFFFF, pd_ok_lane[OF_LAYERS];
static void pd_heavy_ok(const of_pedal *live, int live_n, int live_on, const of_layer *L)
{
  int nv = 0, nh = 0;
  pd_ok_live = 0xFFFF; pd_ok_live2 = 0xFFFF;
  if (live_on) for (int i = 0; i < live_n; i++) {
    if (!live[i].on) continue;
    if (live[i].type == PD_VOCODER && ++nv > PD_HEAVY_MAX) pd_ok_live &= (uint16_t)~(1u << i);
    if (live[i].type == PD_HARMONY && ++nh > PD_HEAVY_MAX) pd_ok_live &= (uint16_t)~(1u << i);
  }
  if (LV2.on) for (int i = 0; i < board2_n; i++) {
    if (!board2[i].on) continue;
    if (board2[i].type == PD_VOCODER && ++nv > PD_HEAVY_MAX) pd_ok_live2 &= (uint16_t)~(1u << i);
    if (board2[i].type == PD_HARMONY && ++nh > PD_HEAVY_MAX) pd_ok_live2 &= (uint16_t)~(1u << i);
  }
  for (int l = 0; l < OF_LAYERS; l++) {
    pd_ok_lane[l] = 0xFFFF;
    const of_layer *ly = &L[l];
    if (!ly->role || ly->role == R_INPUT) continue;
    for (int i = 0; i < ly->board_n && i < OF_PEDALS; i++) {
      if (!ly->board[i].on) continue;
      if (ly->board[i].type == PD_VOCODER && ++nv > PD_HEAVY_MAX) pd_ok_lane[l] &= (uint16_t)~(1u << i);
      if (ly->board[i].type == PD_HARMONY && ++nh > PD_HEAVY_MAX) pd_ok_lane[l] &= (uint16_t)~(1u << i);
    }
  }
}

/* an audio layer's own pedalboard, mono, in place (ok: the slots allowed to play, pd_heavy_ok) */
static void pb_mono(of_pbs *st, const of_pedal *bd, int bn, float *buf, int m, uint16_t ok)
{
  if (!bn) return;
  P = st;
  of_pbscan c; pb_scan(bd, bn, &c);
  for (int k = 0; k < m; k++) {
    float a = buf[k];
    if (c.voice) pb_voice(&c, a);
    for (int i = 0; i < bn; i++) if (bd[i].on && (ok >> i & 1)) a = pedal_tick(&bd[i], i, a, 0);
    pb_advance(&c);
    buf[k] = vd_clamp(a, -2.0f, 2.0f);
  }
  P = &pbs[0];
}

static void live_tick(const float *in1, const float *in2, int s0, int m, float *outl)
{
  P = &pbs[0];
  int st = LV.mode == 2;
  of_pbscan c; pb_scan(board, board_n, &c);
  int lv_voice = c.voice || LV.follow;
  float pkl = LV.in_l, pkr = LV.in_r, pol = LV.out_l, por = LV.out_r;
  for (int k = 0; k < m; k++) {
    float a = 0.0f, b = 0.0f;
    if (LV.mode == 0) a = in1 ? in1[s0 + k] : 0.0f;
    else if (LV.mode == 1) a = in2 ? in2[s0 + k] : 0.0f;
    else { a = in1 ? in1[s0 + k] : 0.0f; b = in2 ? in2[s0 + k] : 0.0f; }
    if (vd_absf(a) > pkl) pkl = vd_absf(a);
    if (st && vd_absf(b) > pkr) pkr = vd_absf(b);
    if (lv_voice) pb_voice(&c, a);
    if (!LV.dry) {
      for (int i = 0; i < board_n; i++) {
        if (!board[i].on || !(pd_ok_live >> i & 1)) continue;
        a = pedal_tick(&board[i], i, a, 0);
        if (st) b = pedal_tick(&board[i], i, b, 1);
      }
    }
    pb_advance(&c);
    if (!st) b = a;
    a = vd_clamp(a, -2.0f, 2.0f); b = vd_clamp(b, -2.0f, 2.0f);
    outl[k] = a; lv_r[k] = b;
    if (vd_absf(a) > pol) pol = vd_absf(a);
    if (vd_absf(b) > por) por = vd_absf(b);
  }
  if (!st) pkr = pkl;
  LV.in_l = pkl; LV.in_r = pkr; LV.out_l = pol; LV.out_r = por;
}

/* LIVE 2: mono, IN 1 or IN 2, its own board (pbs[PB_L2]) */
static void live2_tick(const float *in1, const float *in2, int s0, int m, float *out)
{
  P = &pbs[PB_L2];
  of_pbscan c; pb_scan(board2, board2_n, &c);
  float pk = LV2.in_l, po = LV2.out_l;
  int voice = c.voice || LV2.follow;                     /* (FOLLOW on INPUT 2: its tracker runs) */
  for (int k = 0; k < m; k++) {
    float a = LV2.mode == 1 ? (in2 ? in2[s0 + k] : 0.0f) : (in1 ? in1[s0 + k] : 0.0f);
    if (vd_absf(a) > pk) pk = vd_absf(a);
    if (voice) pb_voice(&c, a);
    if (!LV2.dry) for (int i = 0; i < board2_n; i++) if (board2[i].on && (pd_ok_live2 >> i & 1)) a = pedal_tick(&board2[i], i, a, 0);
    pb_advance(&c);
    a = vd_clamp(a, -2.0f, 2.0f);
    out[k] = a;
    if (vd_absf(a) > po) po = vd_absf(a);
  }
  LV2.in_l = LV2.in_r = pk; LV2.out_l = LV2.out_r = po;
  P = &pbs[0];
}

#endif