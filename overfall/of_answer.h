/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – COMPOSER ANSWERS, the audio flow's part: a layer that listens and plays back, as a partner in call and
 * response (a jazz chorus, a folk song's echo, a canon). It listens to a lane – what it plays itself and what you play on
 * it (23 Nov: made on a lane, it answers that lane; CONTINUE, BEHIND) – or to WHAT YOU PLAY (keys, pads, MIDI, any lane;
 * then IN TURN) – and answers with it:
 *   ECHO      your phrase again, moved within the key if asked (a third, a fifth, an octave)
 *   REVERSE   your phrase backwards: the last note first, its rhythm turned round
 *   CONTINUE  it goes on with your idea: your rhythm, a walk on your own intervals (what follows what in your
 *             phrase), in the key, ending on a tone of the chord under it
 *   CANON     your phrase behind you while you play on, a round
 * IN TURN it waits until you stop (a bar without you) and answers in the gap, up to LENGTH bars of what you played;
 * BEHIND it plays every LENGTH bars what you played the LENGTH bars before (CANON always does). Its notes are written
 * into its own part (seen on SEQ, kept in patterns), on the band's clock: with the band stopped it waits.
 */
#ifndef OF_ANSWER_H
#define OF_ANSWER_H

#define AN_N 256
static struct { double at; float len; uint8_t note, vel, lane, open, hand; } AN[AN_N];   /* what was heard, in steps (hand: played by you; 0: the lane played it) */
static int an_w;
static int32_t an_from[OF_LAYERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };   /* IN TURN: the bar its answer began */
static int32_t an_call0[OF_LAYERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; /* the bar the call began, -1 none */
static uint32_t an_seed = 0x2545F491u;

static double an_now(void)                               /* the band's place, in steps since its start (a_barno's bars) */
{
  double p = a_pos - pt_off; if (p < 0) p += OF_CYCLE;
  double in = p - (double)((int)(p / g_bl)) * g_bl;
  return (double)a_barno * g_bl + in;
}
static int an_hears(const of_layer *ly, int me, int lane) { return ly->ans_src == 255 ? lane != me : lane == ly->ans_src; }
/* a note heard, by what it listens to: WHAT YOU PLAY – your hands only; a lane – its hand notes and what it plays itself (23 Nov) */
static int an_hears_k(const of_layer *ly, int me, int k) { return ly->ans_src == 255 ? AN[k].hand && AN[k].lane != me : AN[k].lane == ly->ans_src; }
/* the notes a lane plays itself (step_fire): heard by the ANSWER lanes listening to that lane */
static void an_hear_part(int lane, const uint8_t *notes, int n, double at, float len)
{
  if (!a_playing) return;
  int any = 0;
  for (int i = 0; i < OF_LAYERS; i++) if (i != lane && S.L[i].role && S.L[i].comp == LC_ANSWER && S.L[i].ans_src == lane) { any = 1; if (an_call0[i] < 0) an_call0[i] = (int32_t)a_barno; }
  if (!any) return;
  for (int j = 0; j < n; j++) { int k = an_w % AN_N; an_w++;
    AN[k].at = at; AN[k].len = len < 0.5f ? 0.5f : len; AN[k].note = notes[j]; AN[k].vel = 90; AN[k].lane = (uint8_t)lane; AN[k].open = 0; AN[k].hand = 0; }
}

/* a hand note on layer `lane` (keys, pads, MIDI) */
static void an_hear_on(int lane, int note, int vel)
{
  int any = 0;
  for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].comp == LC_ANSWER && an_hears(&S.L[i], i, lane)) {
    any = 1;
    if (an_call0[i] < 0) an_call0[i] = (int32_t)a_barno;
    if (S.L[i].ans_src == i && an_from[i] >= 0) an_from[i] = -1;   /* the same layer: you play, it listens again */
  }
  if (any && !a_playing) PUB.an_idle++;                 /* (said on the screen: PRESS PLAY) */
  if (!any || !a_playing) return;
  int k = an_w % AN_N; an_w++;
  AN[k].at = an_now(); AN[k].len = 1.0f; AN[k].note = (uint8_t)note; AN[k].vel = (uint8_t)(vel ? vel : 90); AN[k].lane = (uint8_t)lane; AN[k].open = 1; AN[k].hand = 1;
}
static void an_hear_off(int lane, int note)
{
  double t = an_now();
  for (int j = 1; j <= AN_N && j <= an_w; j++) {
    int k = (an_w - j) % AN_N;
    if (AN[k].open && AN[k].lane == lane && AN[k].note == note) { AN[k].open = 0; float l = (float)(t - AN[k].at); AN[k].len = l < 0.5f ? 0.5f : l; break; }
  }
}
static int an_held(const of_layer *ly, int me)
{
  for (int j = 1; j <= AN_N && j <= an_w; j++) { int k = (an_w - j) % AN_N; if (AN[k].open && an_hears_k(ly, me, k)) return 1; }
  return 0;
}

/* the notes heard in bars [b0, b1): positions in steps from b0 */
typedef struct { float at, len; int note, vel; } an_note;
static int an_take(const of_layer *ly, int me, int32_t b0, int32_t b1, an_note *o, int max)
{
  int n = 0; double lo = (double)b0 * g_bl, hi = (double)b1 * g_bl;
  for (int j = (an_w < AN_N ? an_w : AN_N); j >= 1 && n < max; j--) {
    int k = (an_w - j) % AN_N;
    if (!an_hears_k(ly, me, k) || AN[k].at < lo - 0.25 || AN[k].at >= hi - 0.25) continue;
    float at = (float)(AN[k].at - lo); if (at < 0.0f) at = 0.0f;
    o[n].at = at; o[n].len = AN[k].open ? 2.0f : AN[k].len; o[n].note = AN[k].note; o[n].vel = AN[k].vel; n++;
  }
  return n;
}

/* within the key: a note as a scale step (7 to an octave) and back */
static int an_step_of(int note)
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT];
  int rel = note - S.h.root, oct = rel >= 0 ? rel / 12 : -((11 - rel) / 12), pc = rel - oct * 12, d = 0;
  for (int k = 0; k < 7; k++) if (sc[k] <= pc) d = k;
  return oct * 7 + d;
}
static int an_note_of(int step)
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT];
  int oct = step >= 0 ? step / 7 : -((6 - step) / 7), d = step - oct * 7;
  return S.h.root + oct * 12 + sc[d];
}
static int an_shift(int note, int sh)                    /* moved by sh scale steps, its sharp or flat kept */
{
  if (!sh) return note;
  int st = an_step_of(note), off = note - an_note_of(st);
  int r = an_note_of(st + sh) + off;
  return r < 24 ? r + 12 : r > 108 ? r - 12 : r;
}

/* the answer to a phrase `len` steps long, into o (n notes) */
static int an_make(const of_layer *ly, int bar0, an_note *in, int n, float len, an_note *o)
{
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && in[j].at < in[j - 1].at; j--) { an_note q = in[j]; in[j] = in[j - 1]; in[j - 1] = q; }
  int sh = ly->ans_shift;
  switch (ly->ans_mode % AM2_COUNT) {
  case AM2_REVERSE:
    for (int i = 0; i < n; i++) { const an_note *s = &in[n - 1 - i]; o[i] = *s; o[i].at = len - (s->at + s->len); if (o[i].at < 0.0f) o[i].at = 0.0f; o[i].note = an_shift(s->note, sh); }
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && o[j].at < o[j - 1].at; j--) { an_note q = o[j]; o[j] = o[j - 1]; o[j - 1] = q; }
    return n;
  case AM2_CONTINUE: {                                   /* your rhythm, a walk on your own intervals */
    if (n < 2) { for (int i = 0; i < n; i++) { o[i] = in[i]; o[i].note = an_shift(in[i].note, sh); } return n; }
    int iv[64], m = n - 1 < 64 ? n - 1 : 64, lo = 999, hi = -999;
    for (int i = 0; i < n; i++) { int s = an_step_of(in[i].note); if (s < lo) lo = s; if (s > hi) hi = s; }
    for (int i = 0; i < m; i++) iv[i] = an_step_of(in[i + 1].note) - an_step_of(in[i].note);
    uint32_t r = an_seed ^ (uint32_t)bar0 * 2654435761u; an_seed = of_rng(&r);
    int cur = an_step_of(in[n - 1].note), last = m - 1;
    for (int i = 0; i < n; i++) {
      int nx[64], c = 0;                                 /* what followed the last interval in your phrase */
      for (int k = 0; k + 1 < m; k++) if (iv[k] == iv[last]) nx[c++] = k + 1;
      int pick = c ? nx[of_ri(&r, c)] : of_ri(&r, m);
      cur += iv[pick]; last = pick;
      if (cur < lo - 2) cur += 7; if (cur > hi + 2) cur -= 7;
      o[i] = in[i]; o[i].vel = in[i].vel * 9 / 10; o[i].note = an_note_of(cur + sh);
    }
    { int b = (bar0 + (int)(o[n - 1].at / g_bl)) % prog_len(&S.h), deg = S.h.prog[b % OF_MAXBARS], best = 0, bd = 99;   /* it ends on the chord */
      for (int k = -1; k <= 1; k++) for (int t = 0; t < 3; t++) { int s = (deg + t * 2) + 7 * (k + (cur + sh) / 7); int d = s - (cur + sh); if (d < 0) d = -d; if (d < bd) { bd = d; best = s; } }
      o[n - 1].note = an_note_of(best); o[n - 1].len = len - o[n - 1].at > o[n - 1].len ? len - o[n - 1].at : o[n - 1].len; }
    return n; }
  default:                                               /* ECHO, CANON: as you played it */
    for (int i = 0; i < n; i++) { o[i] = in[i]; o[i].note = an_shift(in[i].note, sh); }
    return n;
  }
}

/* the answer into the layer's part, bars [pb, pb + bars) of it (of 16, round) */
static void an_write(of_layer *ly, int pb, int bars, const an_note *o, int n)
{
  int spb = ly_spb(ly);
  for (int b = 0; b < bars; b++) for (int s = 0; s < spb; s++) { int q = ((pb + b) % 16) * spb + s; if (q < RT_STEPS_MAX) { ly->part[q].n = 0; ly->part[q].hand = 0; ly->part[q].roll = 0; } }
  for (int i = 0; i < n; i++) {
    int st = (int)(o[i].at * spb / g_bl + 0.5f); if (st >= bars * spb) continue;
    int q = (((pb + st / spb) % 16) * spb + st % spb); if (q >= RT_STEPS_MAX) continue;
    of_step *x = &ly->part[q];
    if (x->n >= OF_POLY) continue;
    for (int k = 0; k < x->n; k++) if (x->note[k] == o[i].note) goto next;
    x->note[x->n++] = (uint8_t)o[i].note; if (o[i].vel > x->vel) x->vel = (uint8_t)o[i].vel;
    { int l = (int)(o[i].len * spb / g_bl * 4.0f + 0.5f); x->len = (uint8_t)(l < 1 ? 1 : l > 255 ? 255 : l); }
    next:;
  }
  ly->bars = 16;
}

/* a bar line (a_barno: the bar that starts now) */
static void an_bar_line(void)
{
  static an_note in[64], out[64];
  int32_t B = (int32_t)a_barno;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    if (!ly->role || ly->comp != LC_ANSWER) continue;
    int len = ly->ans_len == 1 || ly->ans_len == 2 || ly->ans_len == 4 ? ly->ans_len : 2;
    int behind = ly->ans_when || ly->ans_mode == AM2_CANON;
    if (behind) {                                        /* every LENGTH bars: what you played the LENGTH bars before */
      if (B % len) continue;
      int n = an_take(ly, i, B - len, B, in, 64);
      int m = an_make(ly, B - len, in, n, (float)(len * g_bl), out);
      an_write(ly, B % 16, len, out, m);
      continue;
    }
    if (an_from[i] >= 0 && B - an_from[i] >= len) an_from[i] = -1;   /* its answer is over */
    if (an_call0[i] < 0 || an_held(ly, i)) continue;
    int quiet = 1;                                       /* the bar before: without you? */
    { an_note t[1]; if (an_take(ly, i, B - 1, B, t, 1)) quiet = 0; }
    if (!quiet) continue;
    int32_t c1 = B - 1, c0 = an_call0[i]; if (c1 - c0 > len) c0 = c1 - len;   /* (the last LENGTH bars of what you played) */
    an_call0[i] = -1;
    int n = an_take(ly, i, c0, c1, in, 64);
    if (!n) continue;
    int bars = c1 - c0; if (bars < 1) bars = 1; if (bars > len) bars = len;
    int m = an_make(ly, c0, in, n, (float)(bars * g_bl), out);
    an_write(ly, 0, bars, out, m);
    an_from[i] = B; ly->ans_len = (uint8_t)len;
    an_call0[i] = -1;
    PUB.an_bars[i] = (uint8_t)bars;
  }
}
/* the bar of its part a layer plays now: IN TURN its answer's (or -1: silent), BEHIND the round of 16 */
static int an_lbar(const of_layer *ly, int i)
{
  if (ly->ans_when || ly->ans_mode == AM2_CANON) return (int)(a_barno % 16);
  if (an_from[i] < 0) return -1;
  int rel = (int)a_barno - an_from[i];
  return rel >= 0 && rel < (PUB.an_bars[i] ? PUB.an_bars[i] : 1) ? rel : -1;
}

#endif
