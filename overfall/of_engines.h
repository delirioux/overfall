/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – two more engines, for the voices of of_synth.h:
 *   PHYSICAL – modelled, not sampled: a plucked string (Karplus-Strong, its loop filter and loss), struck bars and bells
 *              (four tuned resonators each, their own ratios and decays) and a blown pipe (the jet and bore of a flute).
 *   WAVETABLE – eight tables of eight frames, made at start by adding harmonics (three band limits against aliasing),
 *              read at a position that an envelope and an LFO move, two detuned oscillators, a filter.
 */
#ifndef OF_ENGINES_H
#define OF_ENGINES_H

/* ---- PHYSICAL ---------------------------------------------------------------------------------------------------- */
#define PM_N 2048                       /* delay per voice: the bore 0..1535, the jet 1536.. (blown) */
static float pm_buf[OF_VOICES][PM_N];

#define MODE_ROWS 8
static const float MODE_RATIO[MODE_ROWS][4] = {
  { 1.0f, 3.93f, 9.54f, 16.0f },        /* marimba (bars tuned to near harmonics) */
  { 1.0f, 4.0f, 10.0f, 17.0f },         /* vibraphone */
  { 1.0f, 2.756f, 5.404f, 8.933f },     /* bell (a free bar's inharmonic modes) */
  { 1.0f, 5.95f, 9.8f, 16.4f },         /* kalimba (a tine) */
  { 1.0f, 1.31f, 1.73f, 2.27f },        /* sleigh bells: a strap of small bells, each its own pitch (an octave and a half up) */
  { 1.0f, 3.01f, 4.95f, 7.62f },        /* handbell: tuned for the fundamental and the twelfth above it */
  { 0.5f, 1.0f, 1.19f, 2.0f },          /* church bell: hum, prime, the minor third (tierce), nominal */
  { 1.0f, 2.756f, 5.404f, 8.933f },     /* celesta: a steel bar over a wooden resonator that keeps only the fundamental */
};
static const float MODE_GAIN[MODE_ROWS][4] = { { 1.0f, 0.35f, 0.12f, 0.05f }, { 1.0f, 0.4f, 0.15f, 0.06f }, { 1.0f, 0.7f, 0.5f, 0.35f }, { 1.0f, 0.25f, 0.1f, 0.04f },
  { 1.0f, 0.9f, 0.8f, 0.7f }, { 1.0f, 0.45f, 0.15f, 0.07f }, { 0.55f, 1.0f, 0.75f, 0.6f }, { 1.0f, 0.12f, 0.05f, 0.02f } };
static const float MODE_DECAY[MODE_ROWS][4] = { { 1.0f, 0.35f, 0.15f, 0.08f }, { 1.0f, 0.6f, 0.3f, 0.15f }, { 1.0f, 0.75f, 0.55f, 0.4f }, { 1.0f, 0.2f, 0.1f, 0.05f },
  { 1.0f, 0.85f, 0.75f, 0.6f }, { 1.0f, 0.45f, 0.25f, 0.15f }, { 1.3f, 0.75f, 0.6f, 0.4f }, { 1.0f, 0.22f, 0.08f, 0.04f } };
static inline int pm_row(int t) { return t >= PM_SLEIGH && t <= PM_CELESTA ? 4 + t - PM_SLEIGH : (t >= PM_MARIMBA && t <= PM_KALIMBA ? t - PM_MARIMBA : 0); }

/* ---- NATURE (the SFX models): rain, droplets, a waterfall, rolling thunder ----------------------------------------
 * Modelled as nature makes them: a drop of water is a small bubble ringing as it closes (a sine that rises in pitch and
 * dies within milliseconds, after Minnaert and van den Doel), rain is hundreds of them over the hiss of the spray, a
 * waterfall is noise in three bands that churn on their own and bubbles in it, thunder is the crack of the strike and
 * then the rumble rolling in as the sound arrives from further along the bolt. One voice per layer: a note keeps it
 * going (its pitch moves it), the next note takes it over without a gap. The knobs: BRIGHT the tone, AMOUNT (hard)
 * how much, DEPTH (body) the low end or the cave's echo, SPREAD (detune) the drops' pitches, DROP / ROLL (decay). */
enum { NT_DROPS = 0, NT_ST = 64, NT_ECHO = 160, NT_ECHO_N = 1800 };   /* where the voice's state lives in its pm_buf */
enum { NS_HP1, NS_HP2, NS_LP1, NS_LP2, NS_LP3, NS_B1L, NS_B1B, NS_B2L, NS_B2B, NS_B3L, NS_B3B, NS_M1, NS_M1T, NS_M2, NS_M2T, NS_M3, NS_M3T,
       NS_GUST, NS_GUSTT, NS_ROLLT, NS_ROLLN, NS_WAIT, NS_CRACK, NS_BUMP, NS_EW = NS_BUMP + 16, NS_CLK };
static inline float nt_u(of_voice *v) { return 0.5f + 0.5f * vd_noise_next(&v->nz); }
static void nt_drop(of_voice *v, float *b, float f, float tau, float amp, float rise)
{
  int k = -1; float q = 1e9f;
  for (int i = 0; i < 8; i++) { float *d = b + NT_DROPS + i * 8; if (d[0] == 0.0f) { k = i; break; } if (d[4] < q) { q = d[4]; k = i; } }
  float *d = b + NT_DROPS + k * 8;
  if (f > SR * 0.42f) f = SR * 0.42f;
  if (tau < 0.0008f) tau = 0.0008f;
  d[0] = 1.0f; d[1] = 0.0f; d[2] = f; d[3] = vd_exp2(vd_log2(rise) / (tau * 3.0f * SR)); d[4] = amp; d[5] = of_pole(-1.0f / (tau * SR));
  (void)v;
}
static void nt_roll(of_voice *v, float *s, const pm_patch *p)   /* a roll of thunder: when its rumbles come, how strong */
{
  float len = vd_clamp(p->decay, 1.0f, 12.0f), t = 0.0f, a = 1.0f;
  s[NS_ROLLT] = 0.0f; s[NS_ROLLN] = len;
  s[NS_CRACK] = nt_u(v) < p->hard * 0.8f + 0.15f ? 0.6f + 0.4f * p->hard : 0.0f;   /* close: the crack first */
  for (int k = 0; k < 8; k++) {                         /* the bolt's far parts arrive later: swells, now louder, now softer */
    s[NS_BUMP + k * 2] = t; s[NS_BUMP + k * 2 + 1] = a * (0.5f + 0.5f * nt_u(v));
    t += (0.3f + 1.1f * nt_u(v)) * len / 8.0f; a *= 0.62f + 0.4f * nt_u(v); if (a > 1.0f) a = 1.0f;
  }
}
static void nt_on(of_voice *v, int vi, const pm_patch *p, int fresh)
{
  float *b = pm_buf[vi], *s = b + NT_ST;
  if (fresh) {
    for (int i = 0; i < PM_N; i++) b[i] = 0.0f;
    v->nz.s = 0x2545F491u ^ (v->age * 2654435761u); v->pm_w = 0; v->pm_t = 0.0f;
    s[NS_WAIT] = 1e9f; s[NS_ROLLT] = 1e9f;
    for (int k = NS_M1; k <= NS_M3T; k++) s[k] = 0.5f;
    s[NS_GUST] = s[NS_GUSTT] = 0.5f;
  }
  float kt = vd_sqrt(v->freq / 261.63f);
  if (p->type == PM_THUNDER && (fresh || v->held)) nt_roll(v, s, p);   /* a key: thunder now; the band's notes let it roll on */   /* a key: thunder now */
  if (p->type == PM_DROPS) nt_drop(v, b, v->freq * 4.0f * vd_exp2((nt_u(v) - 0.5f) * p->detune * 0.2f), vd_clamp(p->decay * 0.02f, 0.004f, 0.3f), 0.6f + 0.4f * v->vel, 1.2f + 0.6f * p->bright);
  (void)kt;
}
static void nt_render(of_voice *v, int vi, const pm_patch *p, const float *feel, float *out, int n)
{
  float *b = pm_buf[vi], *s = b + NT_ST;
  float bright = vd_clamp(p->bright + (feel[F_BRIGHT] + sec_bright - 0.5f) * 0.6f, 0.0f, 1.0f);
  float pf = v->freq * lay_pmul[v->layer], kt = vd_sqrt(pf / 261.63f);
  float hard = vd_clamp(p->hard, 0.0f, 1.0f), body = vd_clamp(p->body, 0.0f, 1.0f);
  float inv = 1.0f / SR;
  #define NT_LP(fc) (6.2831853f * (fc) * inv > 0.9f ? 0.9f : 6.2831853f * (fc) * inv)
  #define NT_SVF(fc) vd_clamp(2.0f * vd_sin(vd_clamp((fc) * inv, 0.0f, 0.24f) * 0.5f), 0.0f, 0.55f)   /* (kept where it stays stable) */
  float rate = 0.0f, ctau = 0.004f;
  switch (p->type) {
  case PM_RAIN: rate = 30.0f + 900.0f * hard * vd_sqrt(hard); break;
  case PM_DROPS: rate = 0.4f + 10.0f * hard * hard; ctau = vd_clamp(p->decay * 0.02f, 0.004f, 0.3f); break;
  case PM_FALLS: rate = 60.0f + 400.0f * hard; break;
  default: break;
  }
  float pdrop = rate * inv;
  float c_lp_low = NT_LP(160.0f * kt), c_m = NT_LP(0.8f), c_g = NT_LP(0.3f);
  float f_hiss = NT_SVF((2500.0f + 5000.0f * bright) * kt), f_mid = NT_SVF(700.0f * kt), f_hi = NT_SVF((1800.0f + 3500.0f * bright) * kt);
  float c_th1 = NT_LP(55.0f * kt * (1.0f + 1.5f * bright)), c_th2 = NT_LP(300.0f * (0.4f + bright)), c_cr = NT_LP(1500.0f);
  for (int i = 0; i < n; i++) {
    float a = vd_env_next(&v->amp);
    float w = vd_noise_next(&v->nz), y = 0.0f;
    if (pdrop > 0.0f && a > 0.001f && nt_u(v) < pdrop) {
      float u = nt_u(v);
      if (p->type == PM_RAIN) nt_drop(v, b, (1500.0f + 4500.0f * u * u) * kt * (0.7f + 0.6f * bright), 0.002f + 0.006f * nt_u(v), 0.08f + 0.3f * u * u * u, 1.3f);
      else if (p->type == PM_FALLS) nt_drop(v, b, (300.0f + 1700.0f * u * u) * kt, 0.008f + 0.012f * nt_u(v), 0.05f + 0.1f * nt_u(v), 1.4f);
      else nt_drop(v, b, pf * 4.0f * vd_exp2((u - 0.5f) * p->detune * 0.2f), ctau * (0.7f + 0.6f * nt_u(v)), 0.35f + 0.65f * nt_u(v), 1.2f + 0.6f * bright);
    }
    float dsum = 0.0f;
    for (int k = 0; k < 8; k++) {
      float *d = b + NT_DROPS + k * 8; if (d[0] == 0.0f) continue;
      dsum += d[4] * vd_sin(d[1]);
      d[1] += d[2] * inv; if (d[1] >= 1.0f) d[1] -= 1.0f;
      d[2] *= d[3]; d[4] *= d[5];
      if (d[4] < 1e-4f) d[0] = 0.0f;
    }
    switch (p->type) {
    case PM_RAIN: {
      s[NS_B1L] += f_hiss * s[NS_B1B]; float hp = w - s[NS_B1L] - 1.4f * s[NS_B1B]; s[NS_B1B] += f_hiss * hp;   /* the spray's hiss */
      s[NS_LP1] += (w - s[NS_LP1]) * c_lp_low; s[NS_LP2] += (s[NS_LP1] - s[NS_LP2]) * c_lp_low;   /* the ground, the roof */
      if (nt_u(v) < 0.3f * inv) s[NS_GUSTT] = nt_u(v);                                        /* a gust now and then */
      s[NS_GUST] += (s[NS_GUSTT] - s[NS_GUST]) * c_g;
      float g = 0.75f + 0.5f * s[NS_GUST];
      y = (s[NS_B1B] * (0.12f + 0.3f * hard) + dsum + s[NS_LP2] * body * (0.5f + hard) * 6.0f) * g * 0.8f;
      break; }
    case PM_DROPS: {
      float e = b[NT_ECHO + (v->pm_w + 1) % NT_ECHO_N];                                      /* the cave: one echo, darker each time */
      s[NS_EW] += (e - s[NS_EW]) * 0.35f;
      b[NT_ECHO + v->pm_w] = dsum + s[NS_EW] * body * 0.65f;
      v->pm_w = (v->pm_w + 1) % NT_ECHO_N;
      y = (dsum + s[NS_EW] * body * 0.8f) * 0.7f;
      break; }
    case PM_FALLS: {
      for (int k = 0; k < 3; k++) { if (nt_u(v) < (3.0f + 2.5f * k) * inv) s[NS_M1T + k * 2] = nt_u(v); s[NS_M1 + k * 2] += (s[NS_M1T + k * 2] - s[NS_M1 + k * 2]) * c_m * (1.0f + k); }
      float dp = 0.15f + 0.5f * hard;
      s[NS_LP1] += (w - s[NS_LP1]) * c_lp_low; s[NS_LP2] += (s[NS_LP1] - s[NS_LP2]) * c_lp_low;
      s[NS_B2L] += f_mid * s[NS_B2B]; float h2 = w - s[NS_B2L] - 1.4f * s[NS_B2B]; s[NS_B2B] += f_mid * h2;
      s[NS_B3L] += f_hi * s[NS_B3B]; float h3 = w - s[NS_B3L] - 1.4f * s[NS_B3B]; s[NS_B3B] += f_hi * h3;
      float lo = s[NS_LP2] * 8.0f * (0.2f + body) * (1.0f - dp + dp * 2.0f * s[NS_M1]);
      float mi = s[NS_B2B] * 0.6f * (1.0f - dp + dp * 2.0f * s[NS_M2]);
      float hi = s[NS_B3B] * (0.25f + 0.5f * bright) * (1.0f - dp + dp * 2.0f * s[NS_M3]);
      y = (lo + mi + hi + dsum) * 0.7f;
      break; }
    case PM_THUNDER: {
      if (s[NS_ROLLT] < 1e8f) s[NS_ROLLT] += inv;
      if (v->amp.stage && v->amp.stage != 3 && s[NS_ROLLT] > s[NS_ROLLN] * 0.8f) {        /* held: another roll, now and then */
        if (s[NS_WAIT] > 1e8f) s[NS_WAIT] = (1.5f + (1.0f - hard) * 8.0f) * (0.5f + nt_u(v));
        s[NS_WAIT] -= inv; if (s[NS_WAIT] <= 0.0f) { s[NS_WAIT] = 1e9f; nt_roll(v, s, p); }
      }
      float t = s[NS_ROLLT], env = 0.0f, dk = 0.3f + 0.3f * s[NS_ROLLN] / 7.0f;
      if (t < 1e8f) for (int k = 0; k < 8; k++) {
        float x = t - s[NS_BUMP + k * 2]; if (x < 0.0f) continue;
        env += s[NS_BUMP + k * 2 + 1] * (x < 0.15f ? x * 6.667f : vd_exp2(-(x - 0.15f) / dk * 1.4427f));
      }
      s[NS_LP1] += (w - s[NS_LP1]) * c_th1; s[NS_LP2] += (s[NS_LP1] - s[NS_LP2]) * c_th1;   /* the rumble: deep */
      s[NS_LP3] += (w - s[NS_LP3]) * c_th2;                                                  /* and its growl */
      float rum = s[NS_LP2] * (14.0f + 10.0f * body) + s[NS_LP3] * (1.5f + 2.0f * bright);
      float cr = 0.0f;
      if (s[NS_CRACK] > 0.0f && t < 0.6f) {                                                 /* the crack: bright, ragged */
        s[NS_HP1] += (w - s[NS_HP1]) * c_cr;
        float ce = vd_exp2(-t / 0.09f * 1.4427f) * s[NS_CRACK];
        cr = (w - s[NS_HP1]) * ce * (nt_u(v) < 0.3f ? 1.6f : 0.6f);
      }
      y = (rum * env + cr) * 0.9f;
      break; }
    default: break;
    }
    out[i] += y * a * (0.6f + 0.4f * v->vel);
    if (v->amp.stage == 3 && a < 0.0005f) { v->active = 0; return; }
  }
  if (!v->amp.stage) v->active = 0;
  #undef NT_LP
  #undef NT_SVF
}

static int vo_sounding;                 /* voice_on: the voice taken is still heard – its state goes on (no jump, no click) */
static void pm_on(of_voice *v, int vi, const pm_patch *p)
{
  float f = v->freq;
  if (!vo_sounding || v->pm_type != p->type) { v->pm_w = 0; v->pm_lp = 0.0f; v->pm_lp2 = 0.0f; }
  v->pm_t = 0.0f; v->pm_type = p->type;
  if (pm_nature(p->type)) {                              /* nature: rain and the waterfall fade in, drops and thunder at once */
    vd_env_set(&v->amp, p->type == PM_RAIN || p->type == PM_FALLS ? 0.8f : 0.002f, 0.1f, 1.0f, p->release, SR);
    vd_env_gate(&v->amp, 1); nt_on(v, vi, p, 1); return;
  }
  vd_env_set(&v->amp, p->type == PM_BLOWN ? 0.04f + p->hard * 0.1f : 0.0005f, 0.1f, 1.0f, p->release, SR);
  vd_env_gate(&v->amp, 1);
  if (pm_str(p->type)) {
    for (int k = 0; k < 4; k++) v->md[k][0] = v->md[k][1] = 0.0f;   /* (the amp's filters, AMP GUITAR) */
    /* the string's first shape: a noise burst, softened by brightness and velocity, plucked at a point (a comb) */
    float len = SR / f; if (len > PM_N - 4) len = PM_N - 4; if (len < 4) len = 4;
    int n = (int)len;
    float lp = 0.0f, b = 0.15f + 0.8f * p->bright * (0.5f + 0.5f * v->vel);
    float *buf = pm_buf[vi];
    for (int i = 0; i < PM_N; i++) buf[i] = 0.0f;
    for (int i = 0; i < n; i++) { lp += (vd_noise_next(&v->nz) - lp) * b; buf[i] = lp; }
    int pick = (int)(n * (0.08f + 0.3f * (1.0f - p->hard)));
    for (int i = n - 1; i >= pick; i--) buf[i] -= buf[i - pick] * 0.8f;
    v->pm_w = n;
  } else if (p->type == PM_BLOWN) {
    float *buf = pm_buf[vi];
    for (int i = 0; i < PM_N; i++) buf[i] = 0.0f;
  } else if (p->type == PM_SCRATCH) {                    /* a scratch: the record's phase, the filter, the fader – from rest */
    for (int k = 0; k < 4; k++) v->md[k][0] = v->md[k][1] = 0.0f;
    if (!v->nz.s) v->nz.s = 0x2545F491u;
  } else {
    int t = pm_row(p->type);
    if (p->type == PM_SLEIGH) {                          /* the strap shaken: up an octave and a half; each shake a little apart */
      if (!v->nz.s) v->nz.s = 0x9E3779B9u;
      f = 2960.0f * vd_exp2(((float)v->note - 84.0f) / 48.0f) * (1.0f + vd_noise_next(&v->nz) * 0.03f);   /* (any note: a strap of bells; the pitch only leans) */
      v->pm_lp = 0.0f; v->pm_lp2 = 0.0f;                 /* (the pellets: when the next one hits, how loud the hit is now) */
    } else v->pm_lp = 0.0f;                              /* (the fans' phase: from the strike, as pm_t was) */
    for (int k = 0; k < 4; k++) {
      float fk = f * MODE_RATIO[t][k] * (k ? 1.0f + p->detune * 0.01f * k : 1.0f);
      v->md[k][0] = v->md[k][1] = 0.0f;
      if (fk > SR * 0.45f) { v->mc[k][0] = v->mc[k][1] = 0.0f; v->mg[k] = 0.0f; continue; }
      float hi = 1.4f - 0.4f * f / 2000.0f; if (hi < 0.2f) hi = 0.2f;   /* high notes ring shorter – never longer than forever */
      float dk = p->decay * MODE_DECAY[t][k] * hi; if (dk < 0.001f) dk = 0.001f;
      if (p->type == PM_SLEIGH) dk = p->decay * MODE_DECAY[t][k];
      float r = of_pole(-6.9078f / (dk * SR));            /* DECAY: the time to -60 dB, every model alike */
      float w = 6.2831853f * fk / SR;
      v->mc[k][0] = 2.0f * r * vd_sin(0.25f + fk / SR); v->mc[k][1] = -r * r;   /* 2r cos w, -r^2 */
      v->mg[k] = MODE_GAIN[t][k] * (k ? (0.4f + 0.6f * p->bright * v->vel) : 1.0f) * w * 0.5f;
    }
  }
}

static void pm_render(of_voice *v, int vi, const pm_patch *p, const float *feel, float *out, int n)
{
  if (v->pm_type != p->type) { v->active = 0; return; }   /* the sound became another model (INSTR, a pattern): this voice ends */
  if (pm_nature(p->type)) { nt_render(v, vi, p, feel, out, n); return; }
  v_glide(v, n);
  float *buf = pm_buf[vi];
  float bright = vd_clamp(p->bright + (feel[F_BRIGHT] + sec_bright - 0.5f) * 0.6f, 0.0f, 1.0f);
  float pf = v->freq * lay_pmul[v->layer];
  float g = 0.0f;
  if (pm_str(p->type)) {
    float len = SR / pf - 0.5f; if (len > PM_N - 4) len = PM_N - 4; if (len < 2) len = 2;
    v->pm_len = len;
    g = of_pole(-6.9078f / (p->decay * pf));      /* the loop's loss: -60 dB in `decay` s */
  }
  float lpk = 0.2f + 0.75f * bright;
  float vib = p->vib > 0.0f ? p->vib : 0.0f;
  for (int i = 0; i < n; i++) {
    float a = vd_env_next(&v->amp);
    float y = 0.0f;
    if (pm_str(p->type)) {
      float rp = (float)v->pm_w - v->pm_len; while (rp < 0.0f) rp += PM_N;
      int i0 = (int)rp; float fr = rp - i0; if (i0 >= PM_N) i0 = 0; int i1 = i0 + 1 >= PM_N ? 0 : i0 + 1;
      float x = buf[i0] + (buf[i1] - buf[i0]) * fr;
      v->pm_lp += (x - v->pm_lp) * lpk;
      float fb = v->pm_lp * (v->amp.stage == 3 ? g * 0.985f : g);
      buf[v->pm_w] = fb;
      if (++v->pm_w >= PM_N) v->pm_w = 0;
      /* a little body: the low end of the box */
      v->pm_lp2 += (x - v->pm_lp2) * 0.04f;
      y = (x + v->pm_lp2 * p->body * 1.6f) * 4.0f;
      if (p->type == PM_EGTR) {                          /* E-GUITAR: a pickup near the bridge – the lows thinned, no box */
        v->md[0][0] += (x - v->md[0][0]) * 0.02f;
        y = (x - v->md[0][0] * 0.7f) * 4.0f;
        v->md[0][1] += (y - v->md[0][1]) * (0.25f + 0.5f * bright); y = v->md[0][1];   /* (the tone knob) */
      } else if (p->type == PM_DGTR) {                   /* AMP GUITAR: the lows out before the amp (tight), driven hard, a 4x12 */
        v->md[0][0] += (x - v->md[0][0]) * 0.035f;
        float d = (x - v->md[0][0] * (0.6f + 0.35f * p->body)) * (10.0f + 50.0f * p->hard);
        d = d / (1.0f + vd_absf(d));                     /* (the amp: soft, then flat) */
        v->md[0][1] += (d - v->md[0][1]) * (0.30f + 0.35f * bright);   /* the cabinet: no fizz above 5 kHz … */
        v->md[1][0] += (v->md[0][1] - v->md[1][0]) * (0.30f + 0.35f * bright);
        v->md[1][1] += (v->md[1][0] - v->md[1][1]) * 0.012f;   /* … and its thump */
        y = (v->md[1][0] + v->md[1][1] * 0.8f) * 0.55f;
      }
    } else if (p->type == PM_SCRATCH) {
      /* a scratch: a held "aah" on the record, the hand moving it back and forth (decay: the strokes a second), the fader
         cutting it (body: how often), the needle's dust (hard) */
      float rate = 1.5f + p->decay * 1.5f, ph = v->md[3][1];   /* (its own phase in strokes, 0..64: no growing seconds – 3 Dec) */
      float spd = vd_sin(ph);                            /* the record's speed: forward, back */
      float as = vd_absf(spd);
      float fi = pf * (0.15f + 1.85f * as);              /* faster: higher */
      v->md[0][0] += fi / SR; if (v->md[0][0] >= 1.0f) v->md[0][0] -= 1.0f;
      float src = 2.0f * v->md[0][0] - 1.0f + vd_noise_next(&v->nz) * (0.05f + 0.25f * p->hard);
      float fc = (500.0f + 2600.0f * as * (0.5f + 0.5f * bright)) / SR, q = 0.18f;   /* the "aah": a band that moves with the speed */
      float f1 = 6.2831853f * fc; if (f1 > 0.9f) f1 = 0.9f;
      float hp = src - v->md[1][0] - q * v->md[1][1];
      v->md[1][1] += f1 * hp; v->md[1][0] += f1 * v->md[1][1];
      float cut = 1.0f;
      if (p->body > 0.05f) { float fp = ph * (1.0f + 3.0f * p->body); fp -= (int)fp; cut = fp < 0.5f ? 1.0f : 0.0f; }   /* the fader */
      v->md[2][0] += (cut - v->md[2][0]) * 0.02f;        /* (no click) */
      y = v->md[1][1] * vd_sqrt(as) * v->md[2][0] * 2.2f;
      v->md[3][1] += rate / SR; if (v->md[3][1] >= 64.0f) v->md[3][1] -= 64.0f;
      if (v->amp.stage == 3 && a < 0.0005f) { v->active = 0; return; }
    } else if (p->type == PM_BLOWN) {
      /* a flute: breath into a jet, the jet onto the bore's reflection (STK's model, in short) */
      float len = SR / (pf * 0.66667f) - 0.5f;           /* the bore for 2/3 of the note: it overblows a fifth up (as STK) */
      if (len > 1500.0f) len = 1500.0f; if (len < 4.0f) len = 4.0f;
      float jl = len * 0.32f; if (jl > 500.0f) jl = 500.0f;
      float breath = a * (0.75f + 0.2f * v->vel) * (1.0f + vib * 0.08f * vd_sin(v->pm_t * 5.0f));
      breath *= 1.0f + vd_noise_next(&v->nz) * (0.02f + 0.12f * p->hard);
      v->pm_t += 1.0f / SR; if (v->pm_t >= 2.0f) v->pm_t -= 2.0f;   /* (ten turns of the 5 Hz vibrato: 1/SR steps stay exact – 3 Dec) */
      int bw = v->pm_w % 1536, jw0 = v->pm_w % 512;
      float rb = (float)bw - len; while (rb < 0.0f) rb += 1536.0f;
      int b0 = (int)rb; float bf = rb - b0; if (b0 >= 1536) b0 = 0; int b1 = b0 + 1 >= 1536 ? 0 : b0 + 1;
      float bore = buf[b0] + (buf[b1] - buf[b0]) * bf;
      /* the bore's end reflects inverted and softened (a one-pole, pole 0.7 .. brighter less) */
      float pole = 0.75f - 0.25f * bright;
      v->pm_lp = (1.0f - pole) * bore + pole * v->pm_lp;
      float temp = -v->pm_lp;
      float pd = breath * 1.1f - 0.5f * temp;
      buf[1536 + jw0] = pd;
      float rj = (float)jw0 - jl; while (rj < 0.0f) rj += 512.0f;
      float jet = buf[1536 + ((int)rj % 512)];
      jet = vd_clamp(jet * (jet * jet - 1.0f), -1.0f, 1.0f);
      float o = jet + 0.5f * temp;
      buf[bw] = o;
      v->pm_w = (v->pm_w + 1) % (1536 * 512);   /* both rings from one counter */
      v->pm_lp2 += (bore - v->pm_lp2) * 0.002f;           /* the DC the jet leaves, taken out */
      y = (bore - v->pm_lp2) * 0.45f;
      a = 1.0f;                                          /* the breath is the envelope */
      if (v->amp.stage == 0) { v->active = 0; return; }
    } else {
      float x;
      if (p->type == PM_SLEIGH) {                        /* a shake: the pellets hit the bells' shells, a dozen times in 60 ms */
        if (v->pm_t >= v->pm_lp && v->pm_t < 0.02f + 0.08f * p->hard) {
          v->pm_lp2 = 0.4f + 0.6f * nt_u(v);
          v->pm_lp = v->pm_t + 0.002f + 0.009f * nt_u(v);
        }
        x = vd_noise_next(&v->nz) * v->pm_lp2 * 0.12f;
        v->pm_lp2 *= 0.985f;
        y += x * (0.15f + 0.25f * bright);              /* the rattle itself */
      } else {
        x = v->pm_t == 0.0f ? 1.0f : 0.0f;               /* the strike */
        if (v->pm_t < 0.002f) x += vd_noise_next(&v->nz) * p->hard * 0.3f;
      }
      if (v->pm_t < 1.0f) v->pm_t += 1.0f / SR;          /* (the strike and the shake: only the first 100 ms count – 3 Dec) */
      for (int k = 0; k < 4; k++) {
        float s = v->mc[k][0] * v->md[k][0] + v->mc[k][1] * v->md[k][1] + x;
        v->md[k][1] = v->md[k][0]; v->md[k][0] = s;
        y += s * v->mg[k] * 4.0f;
      }
      if (p->type != PM_SLEIGH) { v->pm_lp += 5.5f / SR; if (v->pm_lp >= 1.0f) v->pm_lp -= 1.0f; }   /* the fans' own phase (3 Dec) */
      if (vib > 0.0f) y *= 1.0f - vib * 0.4f * (0.5f + 0.5f * vd_sin(v->pm_lp));   /* the vibraphone's fans */
      if (v->amp.stage == 3 && a < 0.0005f) { v->active = 0; return; }
    }
    out[i] += y * a * v->vel * 0.5f;
  }
  if (!v->amp.stage) v->active = 0;
  if (pm_str(p->type) && v->pm_t == 0.0f) {
    /* a string stops on its own: when its loop is silent */
    float e = 0.0f; for (int k = 0; k < 64; k++) { float q = buf[(v->pm_w + PM_N - 1 - k) % PM_N]; e += q * q; }
    if (e < 1e-9f) v->active = 0;
  }
}

/* ---- WAVETABLE --------------------------------------------------------------------------------------------------- */
#define WT_T 8
#define WT_F 8
#define WT_L 3
#define WT_N 256
static float wt_tab[WT_T][WT_F][WT_L][WT_N];
static const char *const WT_NAME[WT_T] = { "BASIC", "PULSE", "VOWEL", "DIGITAL", "ORGAN", "GLASS", "SYNC", "GROWL" };

/* the k-th harmonic's amplitude in a table's frame (0..1) */
static float wt_amp(int t, int fr, int h)
{
  float x = fr / (float)(WT_F - 1);
  switch (t) {
  case 0: {                                              /* sine > triangle > saw > square */
    float sine = h == 1 ? 1.0f : 0.0f, tri = (h & 1) ? 1.0f / (h * h) : 0.0f, saw = 1.0f / h, sq = (h & 1) ? 1.0f / h : 0.0f;
    if (x < 0.33f) return of_lerp(sine, tri, x / 0.33f);
    if (x < 0.66f) return of_lerp(tri, saw, (x - 0.33f) / 0.33f);
    return of_lerp(saw, sq, (x - 0.66f) / 0.34f); }
  case 1: { float w = 0.5f - 0.45f * x; return vd_absf(vd_sin(0.5f * h * w) ) * 2.0f / (3.1416f * h); }   /* pulse width 50 .. 5 % */
  case 2: {                                              /* vowels a e i o u: two formants */
    static const float F1[5] = { 730, 530, 270, 570, 300 }, F2[5] = { 1090, 1840, 2290, 840, 870 };
    float p = x * 4.0f; int i = (int)p; if (i > 3) i = 3; float fr2 = p - i;
    float f1 = of_lerp(F1[i], F1[i + 1], fr2), f2 = of_lerp(F2[i], F2[i + 1], fr2), hf = 130.0f * h;
    float a = vd_exp2(-((hf - f1) * (hf - f1)) / (2.0f * 90.0f * 90.0f) * 1.4427f) + 0.6f * vd_exp2(-((hf - f2) * (hf - f2)) / (2.0f * 140.0f * 140.0f) * 1.4427f);
    return a / (1.0f + 0.02f * h); }
  case 3: {                                              /* digital: harmonics switched in steps, a 1980s wave computer */
    uint32_t s = (uint32_t)(h * 2654435761u) ^ (uint32_t)(fr * 40503u);
    s ^= s >> 13; s *= 0x5bd1e995u; s ^= s >> 15;
    return ((s & 7) < 3 + (fr % 4)) ? 1.0f / (0.6f * h + 0.4f) : 0.0f; }
  case 4: {                                              /* organ: drawbars, one more each frame */
    static const int8_t BAR[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
    int on = 2 + fr; float a = 0.0f;
    for (int i = 0; i < 9 && i < on; i++) if (BAR[i] == h) a = 0.8f / (1.0f + i * 0.25f);
    return a; }
  case 5: {                                              /* glass: sparse high partials that move up */
    int c = 4 + fr * 3;
    return h == 1 ? 0.6f : (h == c || h == c + 5 || h == 2 * c + 1) ? 0.8f / (1.0f + fr * 0.1f) : 0.0f; }
  case 6: { float c = 2.0f + x * 22.0f; float d = (h - c) / 2.5f; return (1.0f / h) * (0.3f + 2.0f * vd_exp2(-d * d * 1.4427f)); }   /* sync: a peak sweeping up */
  default: { if (!(h & 1)) return 0.0f; float comb = 0.5f + 0.5f * vd_sin(h * (0.05f + 0.1f * x)); return comb / h; }    /* growl */
  }
}

static void wt_init(void)
{
  static const int HL[WT_L] = { 64, 16, 4 };
  for (int t = 0; t < WT_T; t++) for (int f = 0; f < WT_F; f++) {
    float amp[65];
    for (int h = 1; h <= 64; h++) amp[h] = wt_amp(t, f, h);
    for (int l = 0; l < WT_L; l++) {
      float *w = wt_tab[t][f][l], peak = 0.0f;
      for (int i = 0; i < WT_N; i++) w[i] = 0.0f;
      for (int h = 1; h <= HL[l]; h++) { if (amp[h] == 0.0f) continue; for (int i = 0; i < WT_N; i++) w[i] += amp[h] * vd_sin((float)(h * i % WT_N) / WT_N); }
      for (int i = 0; i < WT_N; i++) if (vd_absf(w[i]) > peak) peak = vd_absf(w[i]);
      if (peak > 0.0f) for (int i = 0; i < WT_N; i++) w[i] /= peak;
    }
  }
}

static inline float wt_read(const float *w, float ph)
{
  float p = ph * WT_N; int i = (int)p; float f = p - i;
  return w[i & (WT_N - 1)] + (w[(i + 1) & (WT_N - 1)] - w[i & (WT_N - 1)]) * f;
}

static void wt_on(of_voice *v, const wt_patch *p)
{
  if (!vo_sounding) { v->ph1 = 0.0f; v->ph2 = 0.5f; v->flt.ic1 = v->flt.ic2 = 0.0f; }
  vd_env_set(&v->amp, p->aa, p->ad, p->as, p->ar, SR);
  vd_env_set(&v->fenv, 0.002f, p->pos_decay, 0.0f, p->pos_decay, SR);
  vd_env_gate(&v->amp, 1); vd_env_gate(&v->fenv, 1);
  v->pm_t = 0.0f;
}

static void wt_render(of_voice *v, const wt_patch *p, const float *feel, float *out, int n)
{
  float bright = vd_exp2((feel[F_BRIGHT] + sec_bright - 0.5f) * 2.5f);
  for (int s0 = 0; s0 < n; s0 += OF_SUB) {
    int m = n - s0 < OF_SUB ? n - s0 : OF_SUB;
    v_glide(v, m);
    float pf = v->freq * lay_pmul[v->layer];
    int lvl = pf * 64.0f < SR * 0.45f ? 0 : pf * 16.0f < SR * 0.45f ? 1 : 2;
    v->pm_t += m * p->lfo_rate / SR; if (v->pm_t >= 1.0f || v->pm_t < 0.0f) { v->pm_t -= (float)(int)v->pm_t; if (v->pm_t < 0.0f) v->pm_t += 1.0f; }   /* the LFO's phase in turns (3 Dec) */
    float lfo = vd_sin(v->pm_t);
    float pos = vd_clamp(p->pos + p->pos_env * v->fenv.level + p->lfo_pos * lfo, 0.0f, 1.0f) * (WT_F - 1);
    int f0 = (int)pos; if (f0 > WT_F - 2) f0 = WT_F - 2; float ff = pos - f0;
    const float *wa = wt_tab[p->table % WT_T][f0][lvl], *wb = wt_tab[p->table % WT_T][f0 + 1][lvl];
    float dt1 = pf / SR, dt2 = pf * vd_exp2(p->detune / 1200.0f) / SR;
    float cut = vd_clamp(p->cutoff * bright * vd_exp2(p->env_amt * v->fenv.level) * (1.0f + 2.0f * lay_at[v->layer]), 40.0f, SR * 0.45f);
    vd_svf_set(&v->fc, cut, 0.5f + p->res * 6.0f, SR);
    for (int i = 0; i < m; i++) {
      float x = of_lerp(wt_read(wa, v->ph1), wt_read(wb, v->ph1), ff);
      if (p->detune > 0.0f) x = 0.6f * (x + of_lerp(wt_read(wa, v->ph2), wt_read(wb, v->ph2), ff));
      v->ph1 += dt1; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
      v->ph2 += dt2; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
      vd_svf_out o = vd_svf_tick(&v->flt, &v->fc, x);
      float a = vd_env_next(&v->amp); vd_env_next(&v->fenv);
      out[s0 + i] += o.lp * a * v->vel * 0.42f;
    }
  }
  if (!v->amp.stage) v->active = 0;
}

/* ---- REELTAPE ----------------------------------------------------------------------------------------------------
   A tape per key: violins (three bowed saws), a flute (a soft wave and breath), a choir (the vowel table) and brass,
   read from the band-limited wavetables. The tape wobbles (wow and flutter), wears (hiss, duller, the level drifting)
   and runs out after LENGTH seconds as a real one does after eight. As on the M400: 35 keys, G2 to F5 – a note below
   or above is played an octave or two in, where a tape for it is; a released key's tape springs back (fast, not at
   once), so a key pressed again before it is home starts where its tape has got to: no attack, less tape left. */
static const char *const ME_NAME[ME_N] = { "STRINGS", "FLUTE", "CHOIR", "BRASS" };
#define ME_LO 43                                 /* G2 */
#define ME_HI 77                                 /* F5 */
#define ME_REWIND 12.0f                          /* the spring: seconds of tape back per second (8 s home in about 0.7 s) */
static float me_pos[OF_LAYERS][ME_HI - ME_LO + 1];      /* where each key's tape was let go, in seconds of tape */
static double me_rel[OF_LAYERS][ME_HI - ME_LO + 1];     /* and when (me_clock) */

static void me_on(of_voice *v, const me_patch *p)
{
  int key = v->note; while (key < ME_LO) key += 12; while (key > ME_HI) key -= 12;   /* the tape it has */
  if (key != v->note) { float f = vd_mtof((float)key); v->freq = v->target = f; }
  v->md[0][1] = (float)(key - ME_LO);                    /* (its key; as it is let go, its tape is noted) */
  float back = (float)((me_clock - me_rel[v->layer % OF_LAYERS][key - ME_LO]) / SR) * ME_REWIND;
  float pos = me_pos[v->layer % OF_LAYERS][key - ME_LO] - back; if (pos < 0.0f) pos = 0.0f;
  if (!vo_sounding) { v->ph1 = 0.0f; v->ph2 = 0.31f; v->oph[0] = 0.67f; v->flt.ic1 = v->flt.ic2 = 0.0f; }
  float att = pos > 0.05f ? 0.004f : p->attack;            /* (mid-tape: the recording's swell is past) */
  vd_env_set(&v->amp, att > 0.004f ? att : 0.004f, 0.2f, 1.0f, p->release > 0.01f ? p->release : 0.01f, SR);
  vd_env_gate(&v->amp, 1);
  v->pm_t = pos;
  v->pm_lp2 = 0.0f;
  /* each key's own tape: a little out of tune, a little louder or softer (more on a worn one) */
  uint32_t h = (uint32_t)v->note * 2654435761u ^ (uint32_t)(v->layer * 40503u);
  h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
  float spread = 0.3f + vd_clamp(p->age, 0.0f, 1.0f);
  float u1 = (float)(h & 1023) / 1023.0f - 0.5f, u2 = (float)((h >> 10) & 1023) / 1023.0f - 0.5f;
  v->mg[0] = vd_exp2(u1 * 8.0f * spread / 1200.0f);      /* up to +-4 cents (+-5 worn) */
  v->mg[1] = vd_exp2(u2 * 0.5f * spread);                /* up to +-1.5 dB */
  { float fp = pos * 7.3f, cp = pos * 0.21f;             /* flutter and choir drift: their own phases in turns, from where the tape is (3 Dec) */
    v->pm_lp = (float)(h >> 20 & 255) / 255.0f + (fp - (float)(int)fp);   /* its flutter's phase */
    if (v->pm_lp >= 1.0f) v->pm_lp -= 1.0f;
    v->md[1][0] = cp - (float)(int)cp; }
  v->md[0][0] = 0.0f;                                    /* the head bump's state */
}

static void me_render(of_voice *v, const me_patch *p, const float *feel, float *out, int n)
{
  int t = p->tape % ME_N;
  static const uint8_t TAB[ME_N] = { 0, 0, 2, 0 };
  static const float FRAME[ME_N] = { 0.66f, 0.18f, 0.12f, 0.82f };   /* saw, near-sine, the "ah", saw-to-square */
  static const float DET[ME_N] = { 7.0f, 0.0f, 5.0f, 3.0f };         /* cents between the three heads */
  float bright = vd_exp2((feel[F_BRIGHT] + sec_bright - 0.5f) * 2.0f);
  float age = vd_clamp(p->age, 0.0f, 1.0f), wobble = vd_clamp(p->wobble, 0.0f, 1.0f);
  float sat = 1.0f + age * 1.5f;                         /* tape saturation: more on a worn tape */
  float bump = 1.0f - vd_exp2(-6.2831853f * 120.0f / SR * 1.4427f);   /* the head bump: a lift around 120 Hz */
  float vel = p->vel ? v->vel : 0.8f;
  for (int s0 = 0; s0 < n; s0 += OF_SUB) {
    int m = n - s0 < OF_SUB ? n - s0 : OF_SUB;
    if (v->pm_t < 4096.0f) v->pm_t += m / SR;           /* (the tape's seconds: past an hour nothing reads them closely – 3 Dec) */
    v->pm_lp += m * 7.3f / SR; if (v->pm_lp >= 1.0f) v->pm_lp -= 1.0f;   /* flutter */
    v->md[1][0] += m * 0.21f / SR; if (v->md[1][0] >= 1.0f) v->md[1][0] -= 1.0f;   /* the choir's drift */
    if (p->length > 0.05f && v->pm_t > p->length && v->amp.stage && v->amp.stage != 3) {   /* the tape ran out */
      vd_env_set(&v->amp, 0.01f, 0.2f, 1.0f, 0.06f, SR); vd_env_gate(&v->amp, 0);
    }
    if (v->amp.stage == 3 && v->md[0][1] >= 0.0f) {      /* let go: where its tape is, from here it springs back */
      int k = (int)v->md[0][1];
      if (k >= 0 && k <= ME_HI - ME_LO) { me_pos[v->layer % OF_LAYERS][k] = p->length > 0.05f && v->pm_t > p->length ? p->length : v->pm_t; me_rel[v->layer % OF_LAYERS][k] = me_clock; }
      v->md[0][1] = -1.0f;
    }
    /* wow: one motor for every tape (shared, slow); flutter: each tape its own (fast); the pinch roller grabbing:
       the note comes in a little flat and settles */
    const float *ww = me_wow[v->layer % OF_LAYERS];      /* (the motor's phases in turns, per track: overfall.c – 3 Dec) */
    float wow = 0.0065f * vd_sin(ww[0] + v->layer * 0.13f) + 0.0025f * vd_sin(ww[1]);
    float flut = 0.0018f * vd_sin(v->pm_lp);
    float grab = -0.010f * (0.4f + age) * vd_exp2(-v->pm_t / 0.035f * 1.4427f);
    float pf = v->freq * lay_pmul[v->layer] * v->mg[0] * (1.0f + wobble * (wow + flut) + grab);
    int lvl = pf * 64.0f < SR * 0.45f ? 0 : pf * 16.0f < SR * 0.45f ? 1 : 2;
    float fx = FRAME[t] * (WT_F - 1);
    if (t == ME_CHOIR) fx += 0.4f * vd_sin(v->md[1][0]);            /* the voices drift between a and o */
    int f0 = (int)fx; if (f0 > WT_F - 2) f0 = WT_F - 2; if (f0 < 0) f0 = 0; float ff = fx - f0;
    const float *wa = wt_tab[TAB[t]][f0][lvl], *wb = wt_tab[TAB[t]][f0 + 1][lvl];
    float d = vd_exp2(DET[t] / 1200.0f);
    float dt0 = pf / SR, dt1 = dt0 * d, dt2 = dt0 / d;
    float cut = (700.0f + vd_clamp(p->tone, 0.0f, 1.0f) * 5200.0f) * (1.0f - 0.45f * age) * bright;
    if (t == ME_BRASS) cut *= 0.45f + 0.75f * v->amp.level;           /* brass opens as it swells */
    vd_svf_set(&v->fc, vd_clamp(cut, 60.0f, SR * 0.45f), 0.6f, SR);
    v->pm_lp2 += (vd_noise_next(&v->nz) * age - v->pm_lp2) * 0.002f * m;   /* a worn tape's level drifts */
    float lvl_g = v->mg[1] * (1.0f + 0.25f * v->pm_lp2);
    for (int i = 0; i < m; i++) {
      float x = of_lerp(wt_read(wa, v->ph1), wt_read(wb, v->ph1), ff);
      if (DET[t] > 0.0f) {
        x += of_lerp(wt_read(wa, v->ph2), wt_read(wb, v->ph2), ff) + of_lerp(wt_read(wa, v->oph[0]), wt_read(wb, v->oph[0]), ff);
        x *= 0.42f;
      }
      v->ph1 += dt0; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
      v->ph2 += dt1; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
      v->oph[0] += dt2; if (v->oph[0] >= 1.0f) v->oph[0] -= 1.0f;
      float nz = vd_noise_next(&v->nz);
      if (t == ME_FLUTE) x += nz * 0.10f;                  /* breath */
      x += nz * age * 0.03f;                               /* hiss on the tape */
      if (v->pm_t < 0.012f) x += nz * 0.12f * (1.0f - v->pm_t / 0.012f);   /* the scrape as the tape meets the head */
      vd_svf_out o = vd_svf_tick(&v->flt, &v->fc, x);
      float y = o.lp;
      v->md[0][0] += (y - v->md[0][0]) * bump;             /* the head bump */
      y += v->md[0][0] * 0.35f;
      y = y * sat; y = y / (1.0f + vd_absf(y)) / sat * 1.25f;  /* tape: the peaks pressed softly (quiet notes as they were) */
      float a = vd_env_next(&v->amp);
      out[s0 + i] += y * a * vel * 0.38f * lvl_g;
    }
  }
  if (!v->amp.stage) v->active = 0;
}

/* ---- GRAIN -------------------------------------------------------------------------------------------------------
   Three sources of its own, made at start from the wavetables and noise (no samples needed): VOICES (the vowel table
   swept), GLASS (the glass table with a slow shimmer), BREATH (noise through moving formants). Or a loaded sample. */
#define GS_N 48000
static float gr_src[3][GS_N];
static float gr_win[512];
static const char *const GRAIN_SRC[4] = { "VOICES", "GLASS", "BREATH", "SAMPLE" };

static void gr_init(void)
{
  for (int i = 0; i < 512; i++) gr_win[i] = 0.5f - 0.5f * vd_sin(i / 512.0f + 0.25f);
  float ph = 0.0f; uint32_t nz = 0x1234567u; float b1 = 0, b2 = 0, b3 = 0, b4 = 0;
  for (int i = 0; i < GS_N; i++) {
    float t = i / (float)GS_N;
    /* voices: 110 Hz through the vowels and back */
    float pos = (0.5f - 0.5f * vd_sin(t + 0.25f)) * (WT_F - 1); int f0 = (int)pos; if (f0 > WT_F - 2) f0 = WT_F - 2;
    float a = wt_read(wt_tab[2][f0][0], ph), b = wt_read(wt_tab[2][f0 + 1][0], ph);
    gr_src[0][i] = a + (b - a) * (pos - f0);
    float g = wt_read(wt_tab[5][(int)(t * 7.99f)][1], ph * 2.0f - (float)(int)(ph * 2.0f));
    gr_src[1][i] = g * (0.7f + 0.3f * vd_sin(t * 6.0f));
    ph += 110.0f / GS_N; if (ph >= 1.0f) ph -= 1.0f;
    /* breath: noise through two moving band-passes (simple two-pole resonators) */
    nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5; float n = (float)(int32_t)nz * (1.0f / 2147483648.0f);
    float fa = (500.0f + 400.0f * vd_sin(t)) / GS_N, fb = (1500.0f + 700.0f * vd_sin(t * 2.0f + 0.3f)) / GS_N;
    float ra = 0.995f, rb = 0.993f;
    float ya = n + 2.0f * ra * vd_sin(fa + 0.25f) * b1 - ra * ra * b2; b2 = b1; b1 = ya;
    float yb = n + 2.0f * rb * vd_sin(fb + 0.25f) * b3 - rb * rb * b4; b4 = b3; b3 = yb;
    gr_src[2][i] = (ya * 0.004f + yb * 0.006f);
  }
}

static void gr_on(of_voice *v, const gr_patch *p)
{
  if (!vo_sounding) for (int g = 0; g < 8; g++) v->gl[g] = 0;   /* (grains still sounding play out) */
  v->gnext = 0.0f; v->gscan = p->pos;
  vd_env_set(&v->amp, p->aa, 0.2f, 1.0f, p->ar, SR);
  vd_env_gate(&v->amp, 1);
}

#endif
