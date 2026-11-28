/*
 * Overfall – a sample on the pads and the keys (28 Nov).
 *
 * A sample lane's sample, played by hand: the keys in semitones from middle C (its pitch unknown – middle C is as it
 * was recorded); the pads with an effect each, held as long as the pad; SHIFT + the white keys C D E F G A five more.
 *   pads  1 ×0.5      2 ×0.75      3 ×1.5          4 ×2                      SPEED: the pitch moves along
 *         5 ½ LONG    6 2× LONG    7 FREEZE        8 TO THE BAR              STRETCH: the pitch stays
 *         9 REVERSE  10 + CRUSH   11 + 2× STRETCH 12 PING-PONG              REVERSE
 *        13 STUTTER  14 TAPE STOP 15 SCRATCH      16 GRAIN CLOUD            GLITCH
 *   SHIFT + C ROBOT, D RADIO, E OCTAVE, F CHOP, G FORMANT BIG, A FORMANT SMALL
 * The voices play into the lane (its level, its pedals, its place in the room). The audio flow's.
 */
#ifndef OF_SPAD_H
#define OF_SPAD_H

enum { SX_X05, SX_X075, SX_X15, SX_X2, SX_HALF, SX_DOUBLE, SX_FREEZE, SX_BAR, SX_REV, SX_REVCRUSH, SX_REVSTRETCH, SX_PINGPONG,
       SX_STUTTER, SX_TAPESTOP, SX_SCRATCH, SX_CLOUD, SX_ROBOT, SX_RADIO, SX_OCTAVE, SX_CHOP, SX_FBIG, SX_FSMALL, SX_N,
       SX_KEY = 255 };
static const char *const SX_NAME[SX_N] = { "SPEED x0.5", "SPEED x0.75", "SPEED x1.5", "SPEED x2", "STRETCH: HALF AS LONG",
  "STRETCH: TWICE AS LONG", "FREEZE", "STRETCH TO THE BAR", "REVERSE", "REVERSE + CRUSH", "REVERSE + STRETCH", "PING-PONG",
  "STUTTER 1/16", "TAPE STOP", "SCRATCH", "GRAIN CLOUD", "ROBOT", "RADIO", "OCTAVE", "CHOP", "FORMANT: BIGGER", "FORMANT: SMALLER" };

#define SPV_N 4
#define SPG_G 2048                       /* a grain: 2048 samples, two overlapping */
typedef struct {
  uint8_t on, held, fx, lane, note, smp;
  float vel, env, rel;                   /* rel: released, fading out */
  double pos, rate;                      /* where it reads (samples into the sample), how fast */
  uint32_t t;                            /* samples since the press */
  double gp[2]; uint32_t gt[2];          /* the grains: where each reads from, how far in it is */
  float f1, f2, f3, f4;                  /* filters' states */
  uint32_t rng; uint8_t ord[8]; int slice;
  float hold; int hc;                    /* the crush's sample-and-hold */
} of_spv;
static of_spv SPV[SPV_N];

static inline float spv_rd(const int16_t *d, uint32_t len, double p)
{
  if (p < 0.0 || p >= (double)len - 1.0) return 0.0f;
  uint32_t i = (uint32_t)p; float fr = (float)(p - i);
  return (d[i] + (d[i + 1] - d[i]) * fr) * (1.0f / 32768.0f);
}
static inline float spv_rnd(uint32_t *r) { *r = *r * 1664525u + 1013904223u; return (float)(*r >> 8) * (1.0f / 16777216.0f); }

static void spv_on(int lane, int fx, int note, float vel)
{
  int smp = PUB.smp[lane % OF_LAYERS];
  if (smp >= (int)sm_n || SMP[smp].len < 64) return;
  int k = 0; for (int i = 0; i < SPV_N; i++) if (!SPV[i].on) { k = i; break; } else if (SPV[i].t > SPV[k].t) k = i;   /* (a free one, else the oldest) */
  of_spv *v = &SPV[k]; uint32_t seed = v->rng + 0x9E3779B9u * (uint32_t)(k + 1) + (uint32_t)a_next;
  memset(v, 0, sizeof *v);
  v->on = 1; v->held = 1; v->fx = (uint8_t)fx; v->lane = (uint8_t)lane; v->note = (uint8_t)note; v->smp = (uint8_t)smp; v->vel = vel; v->rng = seed | 1u;
  uint32_t len = SMP[smp].len; float base = SMP[smp].rate / SR;
  v->rate = base;
  switch (fx) {
  case SX_KEY: v->rate = base * vd_exp2((note - 60) / 12.0f); break;
  case SX_X05: v->rate = base * 0.5; break; case SX_X075: v->rate = base * 0.75; break;
  case SX_X15: v->rate = base * 1.5; break; case SX_X2: v->rate = base * 2.0; break;
  case SX_REV: case SX_REVCRUSH: case SX_REVSTRETCH: v->pos = len - 2.0; break;
  case SX_SCRATCH: v->pos = len * 0.2; break;
  case SX_CHOP: for (int i = 0; i < 8; i++) v->ord[i] = (uint8_t)i;
    for (int i = 7; i > 0; i--) { int j = (int)(spv_rnd(&v->rng) * (i + 1)); if (j > i) j = i; uint8_t t = v->ord[i]; v->ord[i] = v->ord[j]; v->ord[j] = t; } break;
  default: break;
  }
  v->gt[1] = SPG_G / 2; v->gp[0] = v->gp[1] = v->pos;
}
static void spv_off(int lane, int fx, int note)
{
  for (int i = 0; i < SPV_N; i++) if (SPV[i].on && SPV[i].held && SPV[i].lane == lane && SPV[i].fx == fx && (fx != SX_KEY || SPV[i].note == note)) SPV[i].held = 0;
}

/* the grains: two, half a grain apart, each reading from where the voice is (pitch: how fast inside a grain) */
static float spv_grain(of_spv *v, const int16_t *d, uint32_t len, double pitch, int cloud)
{
  float out = 0.0f;
  for (int g = 0; g < 2; g++) {
    if (v->gt[g] >= SPG_G) {                              /* a new grain */
      v->gt[g] = 0;
      if (cloud) { v->gp[g] = spv_rnd(&v->rng) * (len > SPG_G * 2 ? len - SPG_G * 2 : 1); }
      else v->gp[g] = v->pos;
    }
    float w = vd_sin(0.5f * (float)v->gt[g] / SPG_G); w *= w;   /* (a raised sine: the two add up to one) */
    double p = v->gp[g] + v->gt[g] * pitch * (v->fx == SX_REVSTRETCH ? -1.0 : 1.0);
    if (cloud) p += 0.0;
    out += w * spv_rd(d, len, p);
    v->gt[g]++;
  }
  return out;
}

/* one voice, m samples, into the lane */
static void spv_render(of_spv *v, float *o, int m)
{
  const of_smp *s = &SMP[v->smp % SM_MAX];
  if (v->smp >= sm_n) { v->on = 0; return; }
  const int16_t *d = &sm_pool[s->off]; uint32_t len = s->len; float base = s->rate / SR;
  double barlen = 60.0 / (S.h.bpm > 40.0f ? S.h.bpm : 100.0f) * SR * (g_bl > 0 ? g_bl / 4.0 : 4.0);
  for (int k = 0; k < m; k++) {
    float x = 0.0f; int end = 0;
    switch (v->fx) {
    case SX_HALF: case SX_DOUBLE: case SX_FREEZE: case SX_BAR: case SX_REVSTRETCH: {
      double pr = v->fx == SX_HALF ? 2.0 : v->fx == SX_DOUBLE ? 0.5 : v->fx == SX_REVSTRETCH ? -0.5
                : v->fx == SX_FREEZE ? (v->t < (uint32_t)(SR * 0.12f) ? 1.0 : 0.0)
                : (double)len / (barlen * (len > barlen * 3.0 ? 4.0 : len > barlen * 1.5 ? 2.0 : 1.0));
      x = spv_grain(v, d, len, base, 0);
      v->pos += pr * base;
      if (v->fx == SX_REVSTRETCH) x *= 1.2f;
      end = v->pos < 0.0 || v->pos >= len;
      break; }
    case SX_CLOUD:
      x = spv_grain(v, d, len, base * (1.0 + (spv_rnd(&v->rng) - 0.5) * 0.0), 1) * 0.9f; break;
    case SX_OCTAVE:
      x = spv_rd(d, len, v->pos) * 0.7f + spv_grain(v, d, len, base * 2.0, 0) * 0.5f;
      v->pos += base; end = v->pos >= len; break;
    case SX_PINGPONG:
      x = spv_rd(d, len, v->pos); v->pos += v->rate;
      if (v->pos >= len - 2) { v->pos = len - 2; v->rate = -base; } else if (v->pos <= 0) { v->pos = 0; v->rate = base; }
      break;
    case SX_STUTTER: {
      double sl = barlen / 16.0 * base; if (sl > len - 2) sl = len - 2;
      x = spv_rd(d, len, v->pos); v->pos += base; if (v->pos >= sl) v->pos -= sl;
      float e = (float)(v->pos / sl); x *= e < 0.02f ? e / 0.02f : e > 0.95f ? (1.0f - e) / 0.05f : 1.0f;   /* (no clicks at the seams) */
      break; }
    case SX_TAPESTOP:
      x = spv_rd(d, len, v->pos); v->pos += v->rate; v->rate *= 1.0 - 4.0 / SR;   /* (to a stop in about a second) */
      end = v->rate < base * 0.01 || v->pos >= len; break;
    case SX_SCRATCH: {
      double t = v->t / (double)SR, p0 = len * 0.2 + t * base * SR * 0.15;
      double p = p0 + 0.09 * SR * base * vd_sin((float)(t * 2.6));   /* (back and forth, 2.6 a second) */
      x = spv_rd(d, len, p); end = p0 >= len; break; }
    case SX_CHOP: {
      uint32_t sl = len / 8; if (sl < 64) sl = 64;
      double inp = v->pos - (double)v->slice * 0.0;
      x = spv_rd(d, len, (double)v->ord[v->slice % 8] * sl + inp);
      float e = (float)(inp / sl); x *= e < 0.02f ? e / 0.02f : e > 0.96f ? (1.0f - e) / 0.04f : 1.0f;
      v->pos += base; if (v->pos >= sl) { v->pos -= sl; v->slice = (v->slice + 1) % 8; }
      break; }
    default:                                              /* the keys, SPEED, REVERSE, the colours */
      x = spv_rd(d, len, v->pos); v->pos += (v->fx == SX_REV || v->fx == SX_REVCRUSH) ? -base : v->rate;
      end = v->pos < 0.0 || v->pos >= len;
      break;
    }
    /* the colours */
    switch (v->fx) {
    case SX_REVCRUSH: if (v->hc-- <= 0) { v->hold = (float)(int)(x * 24.0f) / 24.0f; v->hc = 3; } x = v->hold; break;
    case SX_ROBOT: x *= vd_sin(v->t * (120.0f / SR)) * 1.6f; break;
    case SX_RADIO: {
      v->f1 += (x - v->f1) * 0.06f;                       /* (the lows away) */
      float h = x - v->f1; v->f2 += (h - v->f2) * 0.35f;   /* (the highs away) */
      x = vd_tanh(v->f2 * 3.0f) * 0.6f;
      if (spv_rnd(&v->rng) < 0.0006f) x += (spv_rnd(&v->rng) - 0.5f) * 0.5f;   /* (crackle) */
      break; }
    case SX_FBIG: {                                       /* a bigger body: the lows up, the top down */
      v->f1 += (x - v->f1) * 0.03f; v->f2 += (x - v->f2) * 0.25f;
      x = (v->f2 + v->f1 * 0.9f) * 0.7f; break; }   /* (measured: as loud as the rest) */
    case SX_FSMALL: {                                     /* smaller: the body away, the presence up */
      v->f1 += (x - v->f1) * 0.05f; float h = x - v->f1; v->f2 += (h - v->f2) * 0.5f;
      x = h + (h - v->f2) * 1.4f; break; }
    default: break;
    }
    /* the envelope: 3 ms in, 40 ms out when let go (or at its end) */
    if (!v->held || end) v->rel = 1.0f;
    v->env += v->rel ? -v->env * (1.0f / (0.04f * SR)) - 1e-5f : (1.0f - v->env) * (1.0f / (0.003f * SR));
    if (v->rel && v->env <= 0.0f) { v->on = 0; return; }
    o[k] += x * v->env * v->vel;
    v->t++;
  }
}
static void spv_mix(float (*lb)[OF_SUB], int m)
{
  for (int i = 0; i < SPV_N; i++) if (SPV[i].on) spv_render(&SPV[i], lb[SPV[i].lane % OF_LAYERS], m);
}

#endif
