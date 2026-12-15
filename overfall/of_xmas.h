/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – CHRISTMAS: the first phrase of Jingle Bells (James Lord Pierpont, 1857 – public domain) at power-on, alone
 * and slow: a celesta with its echo, a soft pad on borrowed chords that do not resolve, a church bell and a sleigh far
 * off. NEW YEAR (15 Dec): the first phrase of Auld Lang Syne (traditional, public domain) the same way, after three
 * strokes of the church bell. Its own voices, beside the band: the session is not touched. It fades when the band
 * starts, THE DEMO's count-in included.
 * Audio flow; the control flow asks with XM_REQ (MENU > SYSTEM > HOLIDAY).
 */
#ifndef OF_XMAS_H
#define OF_XMAS_H

static volatile uint8_t XM_REQ;         /* control flow: 1 play it, 2 stop it, 3 play it after a breath (power-on) */
static volatile uint8_t XM_TUNE = 1;    /* control flow: the tune asked for – 0 Jingle Bells, 1 Auld Lang Syne */
static volatile uint8_t XM_PLAYING;     /* audio flow: it is playing (the decorations dance) */

enum { XK_HB, XK_CEL, XK_SLEIGH, XK_CHURCH, XK_BASS, XK_BRASS, XK_BLOCK, XK_PAD };
typedef struct { uint32_t at, len; uint8_t kind, note; float vel; } xm_ev;
#define XM_EV 128
static xm_ev xm_e2[2][XM_EV];           /* a score a tune: both made at power-on, only read after */
static int xm_n2[2], xm_cur, xm_k;      /* (xm_k: the tune being written, then the one that plays) */
static uint32_t xm_end2[2], xm_t;       /* where it is over; samples since it began */
#define xm_e xm_e2[xm_k]
#define xm_n xm_n2[xm_k]
#define xm_end xm_end2[xm_k]
static float xm_fade = 1.0f, xm_fstep;
static uint8_t xm_run, xm_again;        /* (again: asked while one plays – that one fades out first) */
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

/* the score: the first phrase only – "jingle bells, jingle bells, jingle all the way" – alone and slow, as if remembered:
 * a celesta, each note answered by a faint echo, under it a soft pad on borrowed chords (Em9, Cmaj7, Am7, Cmaj7 – the last
 * note the major seventh, left hanging); a church bell far off, a sleigh passing in the distance, gone before the tune
 * and once more at the very end. It slows as it goes (ritardando) and does not resolve. */
static float xm_at(float beat) { return beat * 0.85f + beat * beat * 0.016f; }   /* seconds: about 70 to the quarter, slowing */
static void xm_ev_s(float sec, float len, int kind, int note, float vel)
{
  if (xm_n >= XM_EV) return;
  xm_e[xm_n++] = (xm_ev){ (uint32_t)(sec * SR), (uint32_t)(len * SR), (uint8_t)kind, (uint8_t)note, vel };
}
static void xm_sort(void)
{
  for (int i = 1; i < xm_n; i++) { xm_ev e = xm_e[i]; int j = i - 1; while (j >= 0 && xm_e[j].at > e.at) { xm_e[j + 1] = xm_e[j]; j--; } xm_e[j + 1] = e; }
}
/* Auld Lang Syne, "should auld acquaintance ... brought to mind": three strokes of the bell, then the celesta and its
 * echo over Gmaj7, D7, Em7, Cmaj7 – the end left open here too */
static void xm_score_ny(void)
{
  xm_n = 0;
  float in = 4.6f;                                       /* seconds before the tune */
  for (int k = 0; k < 3; k++) xm_ev_s(0.2f + k * 1.4f, 6.0f, XK_CHURCH, 43, 0.28f - k * 0.04f);
  static const float MB[14] = { 0, 1, 2.5f, 3, 4, 5, 6.5f, 7, 8, 9, 10.5f, 11, 12, 13 };
  static const float ML[14] = { 1, 1.5f, 0.5f, 1, 1, 1.5f, 0.5f, 1, 1, 1.5f, 0.5f, 1, 1, 5 };
  static const uint8_t MN[14] = { 74, 79, 79, 79, 83, 81, 79, 81, 83, 79, 79, 83, 86, 88 };
  for (int i = 0; i < 14; i++) {
    float t = in + xm_at(MB[i]), len = xm_at(MB[i] + ML[i]) - xm_at(MB[i]);
    float v = i == 13 ? 0.75f : 0.62f - 0.03f * (i % 3);
    xm_ev_s(t, len, XK_CEL, MN[i], v);
    xm_ev_s(t + 0.45f + 0.08f * (i & 1), len, XK_CEL, MN[i], v * 0.28f);   /* its echo */
  }
  static const uint8_t CH[4][4] = { { 43, 55, 59, 66 }, { 38, 57, 60, 66 }, { 40, 55, 59, 62 }, { 36, 55, 59, 64 } };
  for (int b = 0; b < 4; b++) {                          /* (after the upbeat) */
    float b0 = 1.0f + b * 4.0f, t = in + xm_at(b0), len = xm_at(b == 3 ? 18.0f : b0 + 4.0f) - xm_at(b0);
    xm_ev_s(t, len, XK_BASS, CH[b][0], 0.30f);
    for (int n = 1; n < 4; n++) xm_ev_s(t + 0.04f * n, len, XK_PAD, CH[b][n], 0.5f);
  }
  xm_ev_s(in + xm_at(15.0f), 6.0f, XK_CHURCH, 43, 0.16f);   /* the bell once more, further off */
  xm_end = (uint32_t)((in + xm_at(18.0f) + 3.0f) * SR);
  xm_sort();
}
static void xm_score(void)
{
  xm_k = 1; xm_score_ny();
  xm_k = 0; xm_n = 0;
  float in = 2.0f;                                       /* seconds before the tune */
  xm_ev_s(0.2f, 6.0f, XK_CHURCH, 40, 0.25f);             /* a bell, far off */
  for (int k = 0; k < 5; k++) xm_ev_s(0.4f + k * 0.36f, 0.3f, XK_SLEIGH, 84 + (k & 1), 0.30f - k * 0.05f);   /* a sleigh, passing away */
  /* the melody: beats from the start of the phrase */
  static const float MB[11] = { 0, 1, 2, 4, 5, 6, 8, 9, 10, 11.5f, 12 };
  static const float ML[11] = { 1, 1, 2, 1, 1, 2, 1, 1, 1.5f, 0.5f, 5 };
  static const uint8_t MN[11] = { 83, 83, 83, 83, 83, 83, 83, 86, 79, 81, 83 };
  for (int i = 0; i < 11; i++) {
    float t = in + xm_at(MB[i]), len = xm_at(MB[i] + ML[i]) - xm_at(MB[i]);
    float v = i == 10 ? 0.75f : 0.62f - 0.03f * (i % 3);
    xm_ev_s(t, len, XK_CEL, MN[i], v);
    xm_ev_s(t + 0.45f + 0.08f * (i & 1), len, XK_CEL, MN[i], v * 0.28f);   /* its echo */
  }
  /* the pad: four chords, one a bar; the bass under it */
  static const uint8_t CH[4][4] = { { 40, 55, 59, 66 }, { 36, 55, 59, 64 }, { 33, 55, 60, 64 }, { 36, 55, 59, 64 } };
  for (int b = 0; b < 4; b++) {
    float t = in + xm_at(b * 4.0f), len = (b == 3 ? xm_at(17.0f) : xm_at(b * 4.0f + 4.0f)) - xm_at(b * 4.0f);
    xm_ev_s(t, len, XK_BASS, CH[b][0], 0.30f);
    for (int n = 1; n < 4; n++) xm_ev_s(t + 0.04f * n, len, XK_PAD, CH[b][n], 0.5f);
  }
  /* the end: the sleigh once more, further still */
  float end = in + xm_at(14.5f);
  for (int k = 0; k < 4; k++) xm_ev_s(end + 0.4f + k * 0.4f, 0.3f, XK_SLEIGH, 85, 0.13f - k * 0.025f);
  xm_end = (uint32_t)((in + xm_at(17.0f) + 3.0f) * SR);
  xm_sort();
}

static void xm_start(void)
{
  memset(xm_pv, 0, sizeof xm_pv); memset(xm_s, 0, sizeof xm_s);
  for (int i = 0; i < XM_PV; i++) xm_pv[i].nz.s = 0x2545F491u + (uint32_t)i * 7919u;
  xm_k = XM_TUNE & 1; xm_again = 0;                      /* (the scores: made once at power-on: vibe_on_init, not here in the audio) */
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
    vo_sounding = 0; pm_on(v, 0, &XM_PP[e->kind]);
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
  else if (q) { XM_REQ = 0; xm_wait = -1; xm_again = q == 1 && xm_run; if (q == 1 && !xm_run) xm_start(); else if (xm_run) xm_fstep = 1.0f / (SR * (q == 1 ? 0.2f : 0.6f)); }
  if (xm_wait >= 0) { xm_wait -= m; if (xm_wait < 0) { if (!a_playing && !a_cin) xm_start(); } }   /* (a_cin: THE DEMO's four clicks are the band too) */
  if (!xm_run) return;
  if (a_playing || a_cin) xm_again = 0;
  if ((a_playing || a_cin) && xm_fstep == 0.0f) xm_fstep = 1.0f / (SR * (a_cin ? 0.4f : 1.5f));   /* the band starts: it bows out */
  while (xm_cur < xm_n && xm_e[xm_cur].at < xm_t + (uint32_t)m) xm_note(&xm_e[xm_cur++]);
  float feel[F_COUNT]; for (int f = 0; f < F_COUNT; f++) feel[f] = 0.5f;
  static const float PAN[4] = { 0.0f, 0.1f, -0.7f, 0.2f };      /* handbells, celesta, sleigh, church */
  static const float SEND[4] = { 0.30f, 0.55f, 0.60f, 0.70f };   /* (far away: much room) */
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
      } else if (s->kind == XK_PAD) {                    /* a soft pad: two saws a little apart, dark, a slow breath in and out */
        float a = t < 1.6f * SR ? t / (1.6f * SR) : (t < s->len ? 1.0f : vd_exp2(-(t - s->len) / (SR * 0.9f)));
        s->ph += s->f / SR; if (s->ph >= 1.0f) s->ph -= 1.0f;
        s->ph2 += s->f * 1.006f / SR; if (s->ph2 >= 1.0f) s->ph2 -= 1.0f;
        float x = (s->ph * 2.0f - 1.0f) + (s->ph2 * 2.0f - 1.0f);
        s->lp += (x - s->lp) * 0.035f;
        y = s->lp * a * 0.07f; s->env = a;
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
      float pan = s->kind == XK_BRASS || s->kind == XK_PAD ? (s->f > 330.0f ? 0.3f : -0.3f) : s->kind == XK_BLOCK ? -0.45f : 0.0f;
      l[k] += y * (1.0f - pan) * 0.7f; r[k] += y * (1.0f + pan) * 0.7f; send[k] += y * (s->kind == XK_BLOCK ? 0.12f : s->kind == XK_PAD ? 0.35f : 0.18f);
      s->t += 1.0f;
    }
    if (s->env < 0.0005f && s->t > s->len) s->on = 0;
  }
  for (int k = 0; k < m; k++) {                          /* the fade, when it bows out */
    if (xm_fstep > 0.0f) { xm_fade -= xm_fstep; if (xm_fade < 0.0f) xm_fade = 0.0f; }
    float g = xm_fade * 1.1f;                            /* (the whole: about -24 dB RMS, quiet on purpose) */
    l[k] *= g; r[k] *= g; send[k] *= g;
  }
  xm_t += (uint32_t)m;
  if (xm_t > xm_end || xm_fade <= 0.0f) { xm_run = 0; XM_PLAYING = 0; if (xm_again) xm_start(); }
}

#endif
