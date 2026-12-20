/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – Siren Space: every layer has a place around the listener – an angle (0 in front, +90 right, 180 behind),
 * a distance and a height – and may move: still, an orbit, a sway, a fly-by, in time with the bars.
 * Made to be safe on speakers as on headphones: the time difference between the ears is given to the low band only
 * (below about 700 Hz, so a mono sum stays clean), the head's shadow and the back's darkness are gentle filters, height
 * is a soft lift or dip of the top end, distance is level, air (the top end going) and more of the room. AMOUNT scales
 * all the cues; at 0 it is plain equal-power panning. Audio flow; the coefficients once a sub-block, a few dozen
 * operations a sample per layer.
 */
#ifndef OF_SPACE_H
#define OF_SPACE_H
#include "of_core.h"

enum { MV_STILL, MV_ORBIT, MV_SWAY, MV_FLYBY, MV_COUNT };
static const char *const MOVE_NAME[MV_COUNT] = { "STILL", "ORBIT", "SWAY", "FLY-BY" };
/* a movement's speed: a turn in so many bars. The numbers are saved: 0-4 as they were, 26 Nov added 5-7 (1/2, 1/4, 1/8:
   fast enough for a rotating speaker); the knob goes through them slow to fast (SP_ORDER) */
static const float SP_BARS[8] = { 1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 0.5f, 0.25f, 0.125f };
static const char *const SP_BNAME[8] = { "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS", "1/2 BAR", "1/4 BAR", "1/8 BAR" };
static const uint8_t SP_ORDER[8] = { 4, 3, 2, 1, 0, 5, 6, 7 };   /* 16 bars .. 1/8 bar */

#define SP_D 48                         /* the low band's delay line: 0.3 ms at up to 96 kHz with room */
static float sp_db[OF_LAYERS][SP_D];
static int sp_w;
typedef struct {
  float gl, gr, dl, dr;                 /* ear gains, the low band's delay per ear (samples) */
  float shl, shr;                       /* the head's shadow per ear: low-pass coefficients (1 = open) */
  float air, dg, rs;                    /* air low-pass, the distance's gain, extra reverb */
  /* HEIGHT (26 Nov; it was a 2 dB lift of the highs, barely heard): the outer ear's dip, from ~6 kHz below to ~10 kHz
     above; a shelf of the highs, up to ±6 dB; from below a little of the floor (250 Hz), from above more room */
  vd_svf_c hn, hs, hf; float hnG1, hsG1, hfG1; uint8_t hon;
} of_spc;
static vd_svf sp_hz[OF_LAYERS][3];
static of_spc SPC[OF_LAYERS];
static float sp_lo[OF_LAYERS], sp_sl[OF_LAYERS], sp_sr[OF_LAYERS], sp_air[OF_LAYERS];
static float sp_az_now[OF_LAYERS], sp_dist_now[OF_LAYERS], sp_h_now[OF_LAYERS];   /* where it is (moved), published */
static volatile float SP_AMT = 0.8f, ROOM_SIZE = 0.64f, ROOM_TONE = 0.5f;          /* the control flow's */
static float sp_c700;

static void sp_init(void) { sp_c700 = 1.0f - vd_exp2(-6.2831853f * 700.0f / SR * 1.4427f); }

/* the place of a layer now: its settings, moved; pos = the sequencer's position in steps */
static void sp_where(int i, const of_layer *ly, double pos, float *az, float *dist, float *h)
{
  *az = ly->sp_az; *dist = ly->sp_dist; *h = ly->sp_h;
  if (ly->sp_move == MV_STILL) return;
  double per = SP_BARS[ly->sp_bars % 8] * (double)g_bl;
  double ph = pos / per + i * 0.137;
  ph -= (double)(int64_t)ph;
  float p = (float)ph, dep = 0.2f + 0.8f * ly->sp_depth;
  if (ly->sp_move == MV_ORBIT) *az += 360.0f * p;
  else if (ly->sp_move == MV_SWAY) *az += 70.0f * dep * vd_sin(p);
  else {                                                /* fly-by: in from the far left, past close, out to the right */
    *az = -90.0f * dep + 180.0f * dep * p;
    float c = 2.0f * p - 1.0f; c = c < 0 ? -c : c;
    *dist = ly->sp_dist * (1.0f - c) + vd_clamp(ly->sp_dist + 0.6f, 0.0f, 1.0f) * c;
  }
  while (*az > 180.0f) *az -= 360.0f;
  while (*az < -180.0f) *az += 360.0f;
}

/* the coefficients of a layer for this sub-block */
static void sp_prepare(int i, const of_layer *ly, double pos)
{
  float az, dist, h;
  sp_where(i, ly, pos, &az, &dist, &h);
  sp_az_now[i] = az; sp_dist_now[i] = dist; sp_h_now[i] = h;
  float amt = SP_AMT;
  float s = vd_sin(az / 360.0f);                        /* -1 left .. +1 right */
  float c = vd_sin(az / 360.0f + 0.25f);                /* +1 front .. -1 behind */
  float pan = (s + 1.0f) * 0.125f;
  of_spc *k = &SPC[i];
  k->gl = vd_sin(pan + 0.25f); k->gr = vd_sin(pan);
  float itd = 0.00026f * SR * amt;                      /* up to ~0.26 ms */
  if (itd > SP_D - 2) itd = SP_D - 2;                   /* (192 kHz: the line's length) */
  k->dl = s > 0.0f ? s * itd : 0.0f; k->dr = s < 0.0f ? -s * itd : 0.0f;
  float back = c < 0.0f ? -c : 0.0f;
  float shadow = vd_absf(s) * amt;
  float fFar = 18000.0f - 12000.0f * shadow, fNear = 18000.0f;
  float fb = 1.0f - 0.45f * back * amt;                 /* behind: both ears a little darker */
  float cf = 1.0f - vd_exp2(-6.2831853f * vd_clamp(fFar * fb, 500.0f, SR * 0.45f) / SR * 1.4427f);
  float cn = 1.0f - vd_exp2(-6.2831853f * vd_clamp(fNear * fb, 500.0f, SR * 0.45f) / SR * 1.4427f);
  k->shl = s > 0.0f ? cf : cn; k->shr = s < 0.0f ? cf : cn;
  float fa = 18000.0f - 13000.0f * dist * amt;
  k->air = 1.0f - vd_exp2(-6.2831853f * vd_clamp(fa, 500.0f, SR * 0.45f) / SR * 1.4427f);
  {
    float hh = vd_clamp(h, -1.0f, 1.0f) * amt, ah = vd_absf(hh);
    k->hon = ah > 0.01f;
    vd_svf_set(&k->hn, 6000.0f * vd_exp2((vd_clamp(h, -1.0f, 1.0f) + 1.0f) * 0.5f * 0.737f), 4.0f, SR);   /* 6 .. 10 kHz */
    k->hnG1 = -0.75f * ah;                                /* the dip: down to about -12 dB */
    vd_svf_set(&k->hs, 4000.0f, 0.707f, SR); k->hsG1 = vd_exp2(hh) - 1.0f;   /* the highs: ±6 dB at full */
    vd_svf_set(&k->hf, 250.0f, 1.0f, SR); k->hfG1 = hh < 0.0f ? 0.45f * ah : 0.0f;   /* below: the floor */
  }
  k->dg = 1.0f / (1.0f + 1.2f * dist * (0.4f + 0.6f * amt)) * (1.0f - 0.12f * back * amt);
  k->rs = 0.5f * dist + (h > 0.0f ? 0.3f * vd_clamp(h, 0.0f, 1.0f) * amt : 0.0f);   /* (above: more of the room) */
}

/* one sample of a layer, placed */
static inline void sp_tick(int i, float x, float *l, float *r)
{
  const of_spc *k = &SPC[i];
  sp_air[i] += (x - sp_air[i]) * k->air; x = sp_air[i];
  if (k->hon) {                                          /* HEIGHT */
    vd_svf_out o = vd_svf_tick(&sp_hz[i][0], &k->hn, x); x += k->hnG1 * k->hn.k * o.bp;
    o = vd_svf_tick(&sp_hz[i][1], &k->hs, x); x += k->hsG1 * o.hp;
    if (k->hfG1 != 0.0f) { o = vd_svf_tick(&sp_hz[i][2], &k->hf, x); x += k->hfG1 * k->hf.k * o.bp; }
  }
  sp_lo[i] += (x - sp_lo[i]) * sp_c700;
  float lo = sp_lo[i], hi = x - lo;
  float *b = sp_db[i];
  b[sp_w] = lo;
  float rl = (float)sp_w - k->dl; if (rl < 0.0f) rl += SP_D;
  float rr = (float)sp_w - k->dr; if (rr < 0.0f) rr += SP_D;
  int il = (int)rl, ir = (int)rr; float fl = rl - il, fr = rr - ir;
  if (il >= SP_D) il = 0; if (ir >= SP_D) ir = 0;         /* (a hair below 0 rounds up to SP_D itself: that is place 0; compared as whole numbers – -ffast-math may drop the same test on the float) */
  float lol = b[il] + (b[(il + 1) % SP_D] - b[il]) * fl, lor = b[ir] + (b[(ir + 1) % SP_D] - b[ir]) * fr;
  sp_sl[i] += (hi - sp_sl[i]) * k->shl; sp_sr[i] += (hi - sp_sr[i]) * k->shr;
  *l = (lol + sp_sl[i]) * k->gl * k->dg;
  *r = (lor + sp_sr[i]) * k->gr * k->dg;
}

#endif
