/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – CHRISTMAS: Jingle Bells (James Lord Pierpont, 1857 – public domain) at power-on, arranged for the Christmas
 * instruments (of_engines.h: SLEIGH BELLS, HANDBELLS, CHURCH BELL, CELESTA) with an oom-pah bass, warm brass on the
 * off-beats and a horse's hooves on wood blocks. A church bell tolls it in, the sleigh comes closer, the chorus twice,
 * a HEY! at the end. Its own voices, beside the band: the session is not touched. It fades when the band starts.
 * Audio flow; the control flow asks with XM_REQ (MENU > SYSTEM > CHRISTMAS).
 */
#ifndef OF_XMAS_H
#define OF_XMAS_H

static volatile uint8_t XM_REQ;         /* control flow: 1 play it, 2 stop it, 3 play it after a breath (power-on) */
static volatile uint8_t XM_PLAYING;     /* audio flow: it is playing (the decorations dance) */

enum { XK_HB, XK_CEL, XK_SLEIGH, XK_CHURCH, XK_BASS, XK_BRASS, XK_BLOCK };
typedef struct { uint32_t at, len; uint8_t kind, note; float vel; } xm_ev;
#define XM_EV 900
static xm_ev xm_e[XM_EV];
static int xm_n, xm_cur;
static uint32_t xm_t, xm_end;           /* samples since it began; where it is over */
static float xm_fade = 1.0f, xm_fstep;
static uint8_t xm_run;
static int32_t xm_wait = -1;            /* power-on: samples before it begins (the device settles first) */

/* the bells: modelled (PHYS), each with its own patch */
#define XM_PV 28
static of_voice xm_pv[XM_PV];
static uint8_t xm_pk[XM_PV];            /* XK_* of the voice */
static const pm_patch XM_PP[4] = {
  { PM_HANDBELL, 3.2f, 0.60f, 0.0f, 0.30f, 0.0f, 2.0f, 0.0f },
  { PM_CELESTA,  1.4f, 0.60f, 0.0f, 0.40f, 0.0f, 0.6f, 0.0f },
  { PM_SLEIGH,   0.30f, 0.75f, 0.0f, 0.55f, 0.0f, 0.3f, 0.0f },
  { PM_CHURCH,   8.0f, 0.60f, 0.0f, 0.55f, 0.0f, 7.0f, 0.0f },
};
/* the band behind them: a few voices of their own (bass, brass, wood blocks) */
#define XM_SV 12
typedef struct { uint8_t on, kind; float f, ph, ph2, env, t, len, lp, vel; } xm_sv;
static xm_sv xm_s[XM_SV];

static void xm_add(float beat8, float len8, int kind, int note, float vel, float spe)
{
  if (xm_n >= XM_EV) return;
  xm_e[xm_n++] = (xm_ev){ (uint32_t)(beat8 * spe), (uint32_t)(len8 * spe), (uint8_t)kind, (uint8_t)note, vel };
}

/* the score: 2 bars in, the chorus twice (16 bars), HEY! – in G, 168 to the quarter */
static void xm_score(void)
{
  float spe = SR * 60.0f / 168.0f / 2.0f;               /* samples per eighth */
  xm_n = 0;
  /* the melody, in eighths from the chorus's start: { at, length, note } */
  static const uint8_t MEL[][3] = {
    { 0, 2, 71 }, { 2, 2, 71 }, { 4, 4, 71 }, { 8, 2, 71 }, { 10, 2, 71 }, { 12, 4, 71 },
    { 16, 2, 71 }, { 18, 2, 74 }, { 20, 3, 67 }, { 23, 1, 69 }, { 24, 8, 71 },
    { 32, 2, 72 }, { 34, 2, 72 }, { 36, 3, 72 }, { 39, 1, 72 }, { 40, 2, 72 }, { 42, 2, 71 }, { 44, 2, 71 }, { 46, 1, 71 }, { 47, 1, 71 },
    { 48, 2, 71 }, { 50, 2, 69 }, { 52, 2, 69 }, { 54, 2, 71 }, { 56, 4, 69 }, { 60, 4, 74 },
    { 64, 2, 71 }, { 66, 2, 71 }, { 68, 4, 71 }, { 72, 2, 71 }, { 74, 2, 71 }, { 76, 4, 71 },
    { 80, 2, 71 }, { 82, 2, 74 }, { 84, 3, 67 }, { 87, 1, 69 }, { 88, 8, 71 },
    { 96, 2, 72 }, { 98, 2, 72 }, { 100, 3, 72 }, { 103, 1, 72 }, { 104, 2, 72 }, { 106, 2, 71 }, { 108, 2, 71 }, { 110, 1, 71 }, { 111, 1, 71 },
    { 112, 2, 74 }, { 114, 2, 74 }, { 116, 2, 72 }, { 118, 2, 69 }, { 120, 8, 67 },
  };
  /* the chords a bar: root, then the chord's notes (G, C, A7, D7) */
  static const uint8_t CH[4][4] = { { 43, 55, 59, 62 }, { 36, 55, 60, 64 }, { 45, 57, 61, 67 }, { 38, 54, 57, 60 } };
  static const uint8_t BAR[16] = { 0, 0, 0, 0, 1, 0, 2, 3, 0, 0, 0, 0, 1, 0, 3, 0 };
  float in = 16.0f;                                      /* two bars in */
  /* in: the church bell tolls twice, the sleigh comes closer (sixteenths, louder), the celesta climbs */
  xm_add(0.0f, 16.0f, XK_CHURCH, 43, 1.0f, spe);
  xm_add(8.0f, 8.0f, XK_CHURCH, 55, 0.7f, spe);
  for (int k = 0; k < 32; k++) xm_add(k * 0.5f, 0.5f, XK_SLEIGH, 84, 0.12f + 0.5f * k / 32.0f * (k & 1 ? 0.6f : 1.0f), spe);
  { static const uint8_t UP[8] = { 67, 71, 74, 79, 83, 86, 91, 95 }; for (int k = 0; k < 8; k++) xm_add(8.0f + k, 2.0f, XK_CEL, UP[k], 0.5f + 0.05f * k, spe); }
  for (int k = 0; k < 4; k++) xm_add(8.0f + k * 2.0f, 1.0f, XK_BLOCK, k & 1 ? 1 : 0, 0.35f + 0.1f * k, spe);   /* the horse arrives */
  /* the chorus */
  for (size_t i = 0; i < sizeof MEL / sizeof MEL[0]; i++) {
    float at = in + MEL[i][0], len = MEL[i][1];
    xm_add(at, len, XK_HB, MEL[i][2], 0.9f, spe);
    xm_add(at, len, XK_CEL, MEL[i][2] + 12, 0.38f, spe);
  }
  for (int b = 0; b < 16; b++) {
    float at = in + b * 8.0f;
    const uint8_t *c = CH[BAR[b]];
    /* oom: the root, the fifth on three; pah: brass on two and four */
    xm_add(at, 2.0f, XK_BASS, c[0], 0.9f, spe);
    xm_add(at + 4.0f, 2.0f, XK_BASS, b == 15 ? c[0] : c[0] + 7 - (c[0] + 7 > 50 ? 12 : 0), 0.8f, spe);
    for (int h = 0; h < 2; h++) for (int n = 1; n < 4; n++) xm_add(at + 2.0f + h * 4.0f, 1.5f, XK_BRASS, c[n], 0.5f, spe);
    /* the sleigh bells: every eighth, on two and four the strongest; the hooves on the beats */
    for (int e = 0; e < 8; e++) xm_add(at + e, 1.0f, XK_SLEIGH, 84 + (e & 1) * 2, e == 2 || e == 6 ? 0.95f : e & 1 ? 0.35f : 0.6f, spe);
    for (int q = 0; q < 4; q++) xm_add(at + q * 2.0f, 1.0f, XK_BLOCK, q & 1, 0.45f, spe);
    if (b == 7 || b == 15) for (int k = 0; k < 4; k++) xm_add(at + 4.0f + k, 1.0f, XK_CEL, 86 + (k & 1 ? 5 : 0) + k * 2, 0.35f, spe);   /* a twinkle */
  }
  /* HEY! – the whole band on G, the church bell, the sleigh shaken hard, the celesta up */
  float hey = in + 128.0f;
  xm_add(hey, 24.0f, XK_CHURCH, 43, 1.0f, spe);
  xm_add(hey, 24.0f, XK_CHURCH, 55, 0.6f, spe);
  xm_add(hey, 6.0f, XK_BASS, 31, 1.0f, spe);
  xm_add(hey, 6.0f, XK_BASS, 43, 0.6f, spe);
  { static const uint8_t G[6] = { 55, 59, 62, 67, 71, 74 }; for (int n = 0; n < 6; n++) xm_add(hey, 6.0f, XK_BRASS, G[n], 0.6f, spe); }
  xm_add(hey, 16.0f, XK_HB, 79, 1.0f, spe); xm_add(hey, 16.0f, XK_HB, 74, 0.8f, spe); xm_add(hey, 16.0f, XK_HB, 71, 0.8f, spe);
  for (int k = 0; k < 12; k++) xm_add(hey + k * 0.5f, 0.5f, XK_SLEIGH, 84 + (k & 1) * 3, 1.0f - k * 0.07f, spe);
  { static const uint8_t UP[8] = { 79, 83, 86, 91, 95, 98, 103, 107 }; for (int k = 0; k < 8; k++) xm_add(hey + 0.25f * k, 6.0f, XK_CEL, UP[k], 0.45f, spe); }
  xm_end = (uint32_t)((hey + 40.0f) * spe);
  /* in time order (once, at the start) */
  for (int i = 1; i < xm_n; i++) { xm_ev e = xm_e[i]; int j = i - 1; while (j >= 0 && xm_e[j].at > e.at) { xm_e[j + 1] = xm_e[j]; j--; } xm_e[j + 1] = e; }
}

static void xm_start(void)
{
  memset(xm_pv, 0, sizeof xm_pv); memset(xm_s, 0, sizeof xm_s);
  for (int i = 0; i < XM_PV; i++) xm_pv[i].nz.s = 0x2545F491u + (uint32_t)i * 7919u;
  if (!xm_n) xm_score();                                 /* (made once at power-on: vibe_on_init, not here in the audio) */
  xm_t = 0; xm_cur = 0; xm_fade = 1.0f; xm_fstep = 0.0f; xm_run = 1; XM_PLAYING = 1;
}

static void xm_note(const xm_ev *e)
{
  if (e->kind <= XK_CHURCH) {
    int best = -1; float q = 1e9f;
    for (int i = 0; i < XM_PV; i++) { if (!xm_pv[i].active) { best = i; break; } if (xm_pv[i].amp.level < q) { q = xm_pv[i].amp.level; best = i; } }
    of_voice *v = &xm_pv[best];
    v->active = 1; v->layer = 0; v->note = e->note; v->vel = e->vel; v->held = 0; v->gate = (int32_t)e->len;
    v->freq = v->target = vd_mtof((float)e->note);
    xm_pk[best] = e->kind;
    pm_on(v, 0, &XM_PP[e->kind]);
    return;
  }
  int best = 0; float q = 1e9f;
  for (int i = 0; i < XM_SV; i++) { if (!xm_s[i].on) { best = i; break; } if (xm_s[i].env < q) { q = xm_s[i].env; best = i; } }
  xm_sv *s = &xm_s[best];
  memset(s, 0, sizeof *s);
  s->on = 1; s->kind = e->kind; s->vel = e->vel; s->len = (float)e->len;
  s->f = e->kind == XK_BLOCK ? (e->note ? 1180.0f : 820.0f) : vd_mtof((float)e->note);
}

/* one block (m samples): into l, r and the room's send; the band's buffers are not touched */
static void xm_render(float *l, float *r, float *send, int m)
{
  for (int k = 0; k < m; k++) l[k] = r[k] = send[k] = 0.0f;
  uint8_t q = XM_REQ;
  if (q == 3) { XM_REQ = 0; xm_wait = (int32_t)(SR * 1.2f); }   /* power-on: a breath first */
  else if (q) { XM_REQ = 0; xm_wait = -1; if (q == 1) xm_start(); else if (xm_run) xm_fstep = 1.0f / (SR * 0.6f); }
  if (xm_wait >= 0) { xm_wait -= m; if (xm_wait < 0) { if (!a_playing) xm_start(); } }
  if (!xm_run) return;
  if (a_playing && xm_fstep == 0.0f) xm_fstep = 1.0f / (SR * 1.5f);   /* the band starts: it bows out */
  while (xm_cur < xm_n && xm_e[xm_cur].at < xm_t + (uint32_t)m) xm_note(&xm_e[xm_cur++]);
  float feel[F_COUNT]; for (int f = 0; f < F_COUNT; f++) feel[f] = 0.5f;
  static const float PAN[4] = { 0.0f, 0.35f, -0.3f, 0.0f };      /* handbells, celesta, sleigh, church */
  static const float SEND[4] = { 0.30f, 0.30f, 0.20f, 0.45f };
  static const float GAIN[4] = { 0.22f, 0.16f, 0.42f, 0.45f };   /* (measured: the melody ~-20 dB RMS, the rest under it) */
  float tmp[OF_SUB];
  for (int i = 0; i < XM_PV; i++) {
    of_voice *v = &xm_pv[i];
    if (!v->active) continue;
    if (v->gate > 0) { v->gate -= m; if (v->gate <= 0) vd_env_gate(&v->amp, 0); }
    for (int k = 0; k < m; k++) tmp[k] = 0.0f;
    int kind = xm_pk[i];
    pm_render(v, 0, &XM_PP[kind], feel, tmp, m);
    float g = GAIN[kind], pl = 0.5f - 0.5f * PAN[kind], pr = 0.5f + 0.5f * PAN[kind];
    for (int k = 0; k < m; k++) { float x = tmp[k] * g; l[k] += x * pl * 1.4f; r[k] += x * pr * 1.4f; send[k] += x * SEND[kind]; }
  }
  for (int i = 0; i < XM_SV; i++) {
    xm_sv *s = &xm_s[i];
    if (!s->on) continue;
    for (int k = 0; k < m; k++) {
      float y = 0.0f, t = s->t;
      if (s->kind == XK_BASS) {                          /* a tuba-ish bass: round, a little reed, a soft start */
        float a = t < 0.012f * SR ? t / (0.012f * SR) : vd_exp2(-(t - 0.012f * SR) / (SR * 0.45f));
        if (t > s->len) a *= vd_exp2(-(t - s->len) / (SR * 0.04f));
        s->ph += s->f / SR; if (s->ph >= 1.0f) s->ph -= 1.0f;
        float p2 = s->ph * 2.0f, p3 = s->ph * 3.0f; p2 -= (float)(int)p2; p3 -= (float)(int)p3;
        float x = vd_sin(s->ph) + 0.35f * vd_sin(p2) + 0.12f * vd_sin(p3);
        y = x * a * 0.21f; s->env = a;
      } else if (s->kind == XK_BRASS) {                  /* warm brass: two saws a little apart, a filter that opens on the blow */
        float a = t < 0.02f * SR ? t / (0.02f * SR) : (t < s->len ? 1.0f : vd_exp2(-(t - s->len) / (SR * 0.05f)));
        s->ph += s->f / SR; if (s->ph >= 1.0f) s->ph -= 1.0f;
        s->ph2 += s->f * 1.004f / SR; if (s->ph2 >= 1.0f) s->ph2 -= 1.0f;
        float x = (s->ph * 2.0f - 1.0f) + (s->ph2 * 2.0f - 1.0f);
        float c = 0.03f + 0.12f * vd_exp2(-t / (SR * 0.08f)); /* the blow: brighter at first */
        s->lp += (x - s->lp) * c;
        y = s->lp * a * 0.085f; s->env = a;
      } else {                                           /* a wood block: a knock of a woody mode */
        float a = vd_exp2(-t / (SR * 0.018f));
        s->ph += s->f / SR; if (s->ph >= 1.0f) s->ph -= 1.0f;
        y = vd_sin(s->ph) * a * 0.25f; s->env = a;
      }
      y *= s->vel;
      float pan = s->kind == XK_BRASS ? (s->f > 330.0f ? 0.25f : -0.25f) : s->kind == XK_BLOCK ? -0.45f : 0.0f;
      l[k] += y * (1.0f - pan) * 0.7f; r[k] += y * (1.0f + pan) * 0.7f; send[k] += y * (s->kind == XK_BLOCK ? 0.12f : 0.18f);
      s->t += 1.0f;
    }
    if (s->env < 0.0005f && s->t > s->len) s->on = 0;
  }
  for (int k = 0; k < m; k++) {                          /* the fade, when it bows out */
    if (xm_fstep > 0.0f) { xm_fade -= xm_fstep; if (xm_fade < 0.0f) xm_fade = 0.0f; }
    float g = xm_fade * 0.6f;                            /* (the whole: about -18 dB RMS, the peaks clear of the limiter) */
    l[k] *= g; r[k] *= g; send[k] *= g;
  }
  xm_t += (uint32_t)m;
  if (xm_t > xm_end || xm_fade <= 0.0f) { xm_run = 0; XM_PLAYING = 0; }
}

#endif
