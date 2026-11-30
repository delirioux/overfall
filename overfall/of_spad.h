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

/* each effect's one setting (29 Nov): one set for every sample lane, the device's (MENU › SAMPLE PADS) – steps from
   its default, 0 the default. SXP the audio flow's, sent by C_SXP; the control flow keeps u_sxp and the file "sxpads" */
static int8_t SXP[22];
static float sx_ratio(int st) { return vd_exp2(st / 48.0f); }    /* (a step: 1/48 octave, 1.45 %) */
static const uint8_t SX_BARS[4] = { 1, 2, 4, 8 }, SX_STUT[4] = { 32, 16, 8, 4 }, SX_PIECES[3] = { 4, 8, 16 };
static int sx_ix(int def, int st, int n) { int i = def + st; return i < 0 ? 0 : i >= n ? n - 1 : i; }
static float sx_val(int fx, int st)
{
  switch (fx) {
  case SX_X05: return 0.5f * sx_ratio(st);  case SX_X075: return 0.75f * sx_ratio(st);
  case SX_X15: return 1.5f * sx_ratio(st);  case SX_X2: return 2.0f * sx_ratio(st);
  case SX_HALF: return 2.0f * sx_ratio(st); case SX_DOUBLE: return 0.5f * sx_ratio(st);   /* (how fast it goes through: ½ long = 2) */
  case SX_FREEZE: { int p = 12 + st; return (p < 0 ? 0 : p > 95 ? 95 : p) / 100.0f; }      /* where it holds: % of the sample */
  case SX_BAR: return st == 0 ? 0.0f : SX_BARS[sx_ix(0, st > 0 ? st - 1 : 0, 4)];          /* 0: as long as it is, rounded */
  case SX_REV: case SX_PINGPONG: return sx_ratio(st);
  case SX_REVCRUSH: { int b = 5 + st; return (float)(b < 2 ? 2 : b > 12 ? 12 : b); }       /* bits */
  case SX_REVSTRETCH: return 0.5f * sx_ratio(st);
  case SX_STUTTER: return 1.0f / SX_STUT[sx_ix(1, st, 4)];                                 /* of a bar */
  case SX_TAPESTOP: return 1.0f * sx_ratio(st * 2);                                        /* seconds to the stop */
  case SX_SCRATCH: return 2.6f * sx_ratio(st * 2);                                         /* back and forth, a second */
  case SX_CLOUD: return 2048.0f * sx_ratio(st * 2);                                        /* a grain's samples */
  case SX_ROBOT: return 120.0f * sx_ratio(st * 2);                                         /* Hz */
  case SX_RADIO: return 3.0f * sx_ratio(st * 2);                                           /* drive */
  case SX_OCTAVE: { int t = 12 + st; return (float)(t < -24 ? -24 : t > 24 ? 24 : t); }    /* semitones */
  case SX_CHOP: return SX_PIECES[sx_ix(1, st, 3)];
  default: return sx_ratio(st * 2);                                                        /* FORMANT: how much */
  }
}
static void sx_cpy(char *o, const char *a) { while (*a) *o++ = *a++; *o = 0; }
static void sx_text(int fx, int st, char *o)
{
  float v = sx_val(fx, st); char b[16]; const char *u = "";
  switch (fx) {
  case SX_X05: case SX_X075: case SX_X15: case SX_X2: case SX_REV: case SX_PINGPONG: o[0] = 'x'; vg_ftoa(v, 2, o + 1); return;
  case SX_HALF: case SX_DOUBLE: case SX_REVSTRETCH: vg_ftoa(1.0f / v, 2, o); u = "x AS LONG"; break;
  case SX_FREEZE: vg_itoa((int)(v * 100.0f + 0.5f), o); u = "% IN"; break;
  case SX_BAR: if (v < 1.0f) { sx_cpy(o, "AS LONG AS IT IS"); return; } vg_itoa((int)v, o); u = v > 1.0f ? " BARS" : " BAR"; break;
  case SX_REVCRUSH: vg_itoa((int)v, o); u = " BITS"; break;
  case SX_STUTTER: sx_cpy(o, "1/"); vg_itoa((int)(1.0f / v + 0.5f), o + 2); return;
  case SX_TAPESTOP: vg_ftoa(v, 2, o); u = " S"; break;
  case SX_SCRATCH: vg_ftoa(v, 1, o); u = " A SECOND"; break;
  case SX_CLOUD: vg_itoa((int)(v / 48.0f + 0.5f), o); u = " MS GRAINS"; break;
  case SX_ROBOT: vg_itoa((int)(v + 0.5f), o); u = " HZ"; break;
  case SX_OCTAVE: vg_itoa((int)v, b); o[0] = v >= 0 ? '+' : 0; sx_cpy(o + (v >= 0), b); u = " SEMITONES"; break;
  case SX_CHOP: vg_itoa((int)v, o); u = " PIECES"; break;
  default: vg_itoa((int)(v * 100.0f + 0.5f), o); u = "%"; break;
  }
  { char *e = o; while (*e) e++; sx_cpy(e, u); }
}

#define SPV_N 4
#define SPG_G 2048                       /* a grain: 2048 samples, two overlapping (GRAIN CLOUD: its setting) */
typedef struct {
  uint8_t on, held, fx, lane, note, smp;
  float vel, env, rel;                   /* rel: released, fading out */
  double pos, rate;                      /* where it reads (samples into the sample), how fast */
  uint32_t t;                            /* samples since the press */
  double gp[2]; uint32_t gt[2];          /* the grains: where each reads from, how far in it is */
  float f1, f2, f3, f4;                  /* filters' states */
  uint32_t rng; uint8_t ord[8]; int slice;
  float hold; int hc;                    /* the crush's sample-and-hold */
  float p;                               /* its setting (sx_val) */
  uint32_t gl;                           /* a grain's length */
  float tn;                              /* TUNE WITH SPEED: the rate's factor (29 Nov) */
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
  const of_layer *ly = &S.L[lane % OF_LAYERS];
  v->tn = ly->role == R_AUDIO && !ly->tp_keep && ly->tp_pitch ? vd_exp2(ly->tp_pitch / 12.0f) : 1.0f;   /* TUNE WITH SPEED */
  uint32_t len = SMP[smp].len; float base = SMP[smp].rate / SR * v->tn;
  v->p = fx < SX_N ? sx_val(fx, SXP[fx]) : 1.0f;
  v->gl = fx == SX_CLOUD ? (uint32_t)vd_clamp(v->p, 256.0f, 16384.0f) : SPG_G;
  v->rate = base;
  switch (fx) {
  case SX_KEY: v->rate = base * vd_exp2((note - 60) / 12.0f); break;
  case SX_X05: case SX_X075: case SX_X15: case SX_X2: v->rate = base * v->p; break;
  case SX_PINGPONG: v->rate = base * v->p; break;
  case SX_REV: case SX_REVCRUSH: case SX_REVSTRETCH: v->pos = len - 2.0; break;
  case SX_SCRATCH: v->pos = len * 0.2; break;
  case SX_CHOP: for (int i = 0; i < 8; i++) v->ord[i] = (uint8_t)i;
    for (int i = 7; i > 0; i--) { int j = (int)(spv_rnd(&v->rng) * (i + 1)); if (j > i) j = i; uint8_t t = v->ord[i]; v->ord[i] = v->ord[j]; v->ord[j] = t; } break;
  default: break;
  }
  if (fx == SX_FREEZE) v->pos = 0.0;
  v->gt[1] = v->gl / 2; v->gp[0] = v->gp[1] = v->pos;
}
static void spv_set(int fx)                              /* its setting changed: heard at once on what is sounding */
{
  for (int i = 0; i < SPV_N; i++) { of_spv *v = &SPV[i]; if (!v->on || v->fx != fx) continue;
    v->p = sx_val(fx, SXP[fx]); float base = SMP[v->smp % SM_MAX].rate / SR;
    if (fx <= SX_X2) v->rate = base * v->p;
    else if (fx == SX_PINGPONG) v->rate = (v->rate < 0 ? -base : base) * v->p;
    if (fx == SX_CLOUD) v->gl = (uint32_t)vd_clamp(v->p, 256.0f, 16384.0f); }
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
    if (v->gt[g] >= v->gl) {                              /* a new grain */
      v->gt[g] = 0;
      if (cloud) { v->gp[g] = spv_rnd(&v->rng) * (len > v->gl * 2 ? len - v->gl * 2 : 1); }
      else v->gp[g] = v->pos;
    }
    float w = vd_sin(0.5f * (float)v->gt[g] / v->gl); w *= w;   /* (a raised sine: the two add up to one) */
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
  const int16_t *d = &sm_pool[s->off]; uint32_t len = s->len; float base = s->rate / SR * v->tn;
  double barlen = 60.0 / (S.h.bpm > 40.0f ? S.h.bpm : 100.0f) * SR * (g_bl > 0 ? g_bl / 4.0 : 4.0);
  for (int k = 0; k < m; k++) {
    float x = 0.0f; int end = 0;
    switch (v->fx) {
    case SX_HALF: case SX_DOUBLE: case SX_FREEZE: case SX_BAR: case SX_REVSTRETCH: {
      double bars = v->p >= 1.0f ? v->p : (len > barlen * 3.0 ? 4.0 : len > barlen * 1.5 ? 2.0 : 1.0);
      double pr = v->fx == SX_HALF || v->fx == SX_DOUBLE ? v->p : v->fx == SX_REVSTRETCH ? -v->p
                : v->fx == SX_FREEZE ? (v->pos < len * v->p ? 8.0 : 0.0)   /* (to its moment quickly, then held) */
                : (double)len / (barlen * bars);
      x = spv_grain(v, d, len, base, 0);
      v->pos += pr * base;
      if (v->fx == SX_REVSTRETCH) x *= 1.2f;
      end = v->pos < 0.0 || v->pos >= len;
      break; }
    case SX_CLOUD:
      x = spv_grain(v, d, len, base * (1.0 + (spv_rnd(&v->rng) - 0.5) * 0.0), 1) * 0.9f; break;
    case SX_OCTAVE:
      x = spv_rd(d, len, v->pos) * 0.7f + spv_grain(v, d, len, base * vd_exp2(v->p / 12.0f), 0) * 0.5f;
      v->pos += base; end = v->pos >= len; break;
    case SX_PINGPONG:
      x = spv_rd(d, len, v->pos); v->pos += v->rate;
      if (v->pos >= len - 2) { v->pos = len - 2; v->rate = -base; } else if (v->pos <= 0) { v->pos = 0; v->rate = base; }
      break;
    case SX_STUTTER: {
      double sl = barlen * v->p * base; if (sl > len - 2) sl = len - 2;
      x = spv_rd(d, len, v->pos); v->pos += base; if (v->pos >= sl) v->pos -= sl;
      float e = (float)(v->pos / sl); x *= e < 0.02f ? e / 0.02f : e > 0.95f ? (1.0f - e) / 0.05f : 1.0f;   /* (no clicks at the seams) */
      break; }
    case SX_TAPESTOP:
      x = spv_rd(d, len, v->pos); v->pos += v->rate; v->rate *= 1.0 - 4.0 / (SR * v->p);   /* (to a stop in its seconds) */
      end = v->rate < base * 0.01 || v->pos >= len; break;
    case SX_SCRATCH: {
      double t = v->t / (double)SR, p0 = len * 0.2 + t * base * SR * 0.15;
      double p = p0 + 0.09 * SR * base * vd_sin((float)(t * v->p));   /* (back and forth, its rate a second) */
      x = spv_rd(d, len, p); end = p0 >= len; break; }
    case SX_CHOP: {
      int pcs = (int)v->p; uint32_t sl = len / (uint32_t)pcs; if (sl < 64) sl = 64;
      double inp = v->pos - (double)v->slice * 0.0;
      x = spv_rd(d, len, (double)(pcs == 8 ? v->ord[v->slice % 8] : (v->ord[v->slice % 8] * pcs / 8 + v->slice / 8) % pcs) * sl + inp);
      float e = (float)(inp / sl); x *= e < 0.02f ? e / 0.02f : e > 0.96f ? (1.0f - e) / 0.04f : 1.0f;
      v->pos += base; if (v->pos >= sl) { v->pos -= sl; v->slice = (v->slice + 1) % (pcs > 8 ? 16 : 8); }
      break; }
    default:                                              /* the keys, SPEED, REVERSE, the colours */
      x = spv_rd(d, len, v->pos); v->pos += v->fx == SX_REV ? -base * v->p : v->fx == SX_REVCRUSH ? -base : v->rate;
      end = v->pos < 0.0 || v->pos >= len;
      break;
    }
    /* the colours */
    switch (v->fx) {
    case SX_REVCRUSH: { float q = (float)(1 << ((int)v->p - 1)); if (v->hc-- <= 0) { v->hold = (float)(int)(x * q) / q; v->hc = 3; } x = v->hold; break; }
    case SX_ROBOT: x *= vd_sin(v->t * (v->p / SR)) * 1.6f; break;
    case SX_RADIO: {
      v->f1 += (x - v->f1) * 0.06f;                       /* (the lows away) */
      float h = x - v->f1; v->f2 += (h - v->f2) * 0.35f;   /* (the highs away) */
      x = vd_tanh(v->f2 * v->p) * (0.6f * 3.0f / (2.0f + v->p));
      if (spv_rnd(&v->rng) < 0.0006f) x += (spv_rnd(&v->rng) - 0.5f) * 0.5f;   /* (crackle) */
      break; }
    case SX_FBIG: {                                       /* a bigger body: the lows up, the top down */
      v->f1 += (x - v->f1) * 0.03f; v->f2 += (x - v->f2) * 0.25f;
      x = (v->f2 + v->f1 * 0.9f * v->p) * (0.7f * 1.9f / (1.0f + 0.9f * v->p)); break; }   /* (measured: as loud as the rest) */
    case SX_FSMALL: {                                     /* smaller: the body away, the presence up */
      v->f1 += (x - v->f1) * 0.05f; float h = x - v->f1; v->f2 += (h - v->f2) * 0.5f;
      x = h + (h - v->f2) * 1.4f * v->p; break; }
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
static void spv_mix(float (*lb)[OF_SUB], int m)          /* (an audio lane's: spv_lane, its pitch apart) */
{
  for (int i = 0; i < SPV_N; i++) if (SPV[i].on && S.L[SPV[i].lane % OF_LAYERS].role != R_AUDIO) spv_render(&SPV[i], lb[SPV[i].lane % OF_LAYERS], m);
}
static void spv_lane(int lane, float *o, int m)
{
  for (int i = 0; i < SPV_N; i++) if (SPV[i].on && SPV[i].lane == lane) spv_render(&SPV[i], o, m);
}

#endif
