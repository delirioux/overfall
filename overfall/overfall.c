/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * OVERFALL – a live mixing groovebox for VIBE FM, churned where the currents meet. Built with the VIBE FM SDK.
 *
 * This file: the four callbacks. The audio flow runs the sequencer, the voices and the mix; the control flow takes the
 * controls and draws (of_ui.h). See of_core.h for how the two flows hand over.
 */
#include "vibe.h"
#include "vibe_gfx.h"
#include "of_text.h"
#include "vibe_dsp.h"
#include "of_core.h"
#include "of_synth.h"
#include "of_comp.h"
#include "of_song.h"
#include "of_style.h"
#include "of_catch.h"
#include "of_audio.h"
#include "of_grain.h"
#include "of_fx.h"
#include "of_live.h"
#include "of_midi.h"
#include "of_tape.h"
#include "of_sampling.h"
#include "of_sessfile.h"
static int tr_note(int li, int note);                    /* (the ARP takes the part TRANSPOSEd, of_arp.h) */
#include "of_arp.h"
#include "of_pattern.h"
#include "of_lfo.h"

VIBE_PARALLEL_AUDIO

/* ================================================================================================================
 * the audio flow
 * ================================================================================================================ */
typedef struct { uint8_t layer, note, vel; int32_t delay, gate; } of_pending;
#define PEND_PUMP 254                     /* (layer) not a note: a muted kick's pump */
#define PEND_N 512
static of_pending pend[PEND_N];
static int8_t a_mon_lane = -1; static uint8_t a_mon_in;   /* a SAMPLE lane picked: its input heard through it, before and during REC (26 Nov) */
/* FEEDBACK (26 Nov): a howl is one pure tone that holds its pitch; a voice, a guitar, a chord have overtones or several
   notes. Every 20 ms a spectrum of the open line (a quarter of the rate, 1024 points: 12 Hz apart, up to 6 kHz): when almost all of it (90 %) sits in one peak, loud
   enough (above -30 dBFS) and on the same pitch for 0.5 s, the line goes down 20 dB in 50 ms and comes back over 2 s
   once it is gone. A howl's pitch also holds dead still – a whistle, a voice wobble by a few Hz – so the pitch is
   followed finely (by the phase from one look to the next, to a tenth of a Hz) and must not move more than 1.5 Hz
   for those 0.5 s (26 Nov: a whistle was taken for a howl). An electronic sine held as still still is.
   The recording is never touched – only what you hear. */
#define FB_N 1024
#define FB_D 4                          /* (the line averaged 4 by 4: notes a few Hz apart are told apart) */
#define FB_H 240                        /* a look every 240 of those (20 ms at 48 kHz) */
/* one guard per line (26 Nov: the INPUT lanes too): what each keeps of its own */
typedef struct { float buf[FB_N], pr[FB_N / 2], pi[FB_N / 2], fmin, fmax, g, acc; int w, d, hc, hold, calm, bin, prev; } of_fbst;
static of_fbst FBS[3];                  /* 0 the SAMPLE lane's open line, 1 INPUT (LIVE), 2 INPUT 2 */
static of_fbst *fbs = &FBS[0];
static float fb_ang(float y, float x)                    /* atan2, to about 0.005 rad */
{
  float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a;
  if (ax < 1e-20f && ay < 1e-20f) return 0.0f;
  if (ax >= ay) { float z = ay / ax; a = z * (0.9998660f + z * z * (-0.3302995f + z * z * (0.1801410f + z * z * (-0.0851330f + z * z * 0.0208351f)))); }
  else { float z = ax / ay; a = 1.5707963f - z * (0.9998660f + z * z * (-0.3302995f + z * z * (0.1801410f + z * z * (-0.0851330f + z * z * 0.0208351f)))); }
  if (x < 0) a = 3.1415927f - a;
  return y < 0 ? -a : a;
}
static float fb_re[FB_N], fb_im[FB_N], fb_cs[FB_N / 2], fb_sn[FB_N / 2], fb_win[FB_N];
static int fb_ok;
static void fb_init(void)
{
  for (int i = 0; i < FB_N / 2; i++) { fb_cs[i] = vd_sin((float)i / FB_N + 0.25f); fb_sn[i] = -vd_sin((float)i / FB_N); }
  for (int i = 0; i < FB_N; i++) fb_win[i] = 0.5f - 0.5f * vd_sin((float)i / FB_N + 0.25f);
  for (int i = 0; i < 3; i++) { FBS[i].g = 1.0f; FBS[i].bin = -1; }
  fb_ok = 1;
}
static void fb_look(void)
{
  if (!fb_ok) fb_init();
  double tot = 0.0;
  for (int i = 0; i < FB_N; i++) { float x = fbs->buf[(fbs->w + i) % FB_N]; fb_re[i] = x * fb_win[i]; fb_im[i] = 0.0f; tot += (double)x * x; }
  int pure = 0, pk = -1;
  if (tot / FB_N > 0.001) {                              /* (-30 dBFS RMS) */
    for (int i = 1, j = 0; i < FB_N; i++) { int bit = FB_N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { float t = fb_re[i]; fb_re[i] = fb_re[j]; fb_re[j] = t; } }
    for (int len = 2; len <= FB_N; len <<= 1) for (int i = 0; i < FB_N; i += len) for (int k = 0; k < len / 2; k++) {
      int t = k * (FB_N / len); float wr = fb_cs[t], wi = fb_sn[t];
      float xr = fb_re[i + k + len / 2] * wr - fb_im[i + k + len / 2] * wi, xi = fb_re[i + k + len / 2] * wi + fb_im[i + k + len / 2] * wr;
      fb_re[i + k + len / 2] = fb_re[i + k] - xr; fb_im[i + k + len / 2] = fb_im[i + k] - xi; fb_re[i + k] += xr; fb_im[i + k] += xi;
    }
    double all = 0.0, best = 0.0;
    for (int b = 2; b < FB_N / 2; b++) { double p = (double)fb_re[b] * fb_re[b] + (double)fb_im[b] * fb_im[b]; all += p; if (p > best) { best = p; pk = b; } }
    double near = 0.0;
    for (int b = pk - 2; b <= pk + 2; b++) if (b >= 2 && b < FB_N / 2) near += (double)fb_re[b] * fb_re[b] + (double)fb_im[b] * fb_im[b];
    pure = all > 0.0 && near > all * 0.9;
  }
  float fr = (float)pk;                                  /* the peak's pitch, in bins, from the phase it moved by */
  if (pure && fbs->prev) {
    float zr = fb_re[pk] * fbs->pr[pk] + fb_im[pk] * fbs->pi[pk], zi = fb_im[pk] * fbs->pr[pk] - fb_re[pk] * fbs->pi[pk];
    float d = fb_ang(zi, zr) - 6.2831853f * (float)((pk * FB_H) % FB_N) / FB_N;
    while (d > 3.1415927f) d -= 6.2831853f; while (d < -3.1415927f) d += 6.2831853f;
    fr = pk + d * FB_N / (6.2831853f * FB_H);
  }
  const float still = 1.5f * FB_N * FB_D / SR;           /* (1.5 Hz, in bins) */
  if (pure && fbs->bin >= 0 && (pk - fbs->bin <= 1 && fbs->bin - pk <= 1)) {
    fbs->hold++; if (fr < fbs->fmin) fbs->fmin = fr; if (fr > fbs->fmax) fbs->fmax = fr;
    if (fbs->fmax - fbs->fmin > still) { fbs->hold = 1; fbs->fmin = fbs->fmax = fr; }   /* (it moved: a player, not a howl) */
  } else { fbs->hold = pure ? 1 : 0; fbs->fmin = fbs->fmax = fr; }
  fbs->bin = pure ? pk : -1;
  if (pure) for (int b = 0; b < FB_N / 2; b++) { fbs->pr[b] = fb_re[b]; fbs->pi[b] = fb_im[b]; }
  fbs->prev = pure;
  if (fbs->hold >= 25) { PUB.fb_cut++; fbs->calm = 100; fbs->hold = 0; }   /* (0.5 s on one pitch: a howl; down for at least 2 s) */
  else if (fbs->calm > 0) fbs->calm--;
}
static inline float fb_tick(of_fbst *st, float x)       /* the line's next sample in; the gain for it out */
{
  of_fbst *keep = fbs; fbs = st;
  if (!fb_ok) fb_init();
  fbs->acc += x;
  if (++fbs->d >= FB_D) { fbs->buf[fbs->w] = fbs->acc * (1.0f / FB_D); fbs->acc = 0.0f; fbs->d = 0; if (++fbs->w >= FB_N) fbs->w = 0; if (++fbs->hc >= FB_H) { fbs->hc = 0; fb_look(); } }
  float tg = fbs->calm > 0 ? 0.1f : 1.0f;
  fbs->g += (tg - fbs->g) * (tg < fbs->g ? 3.0f / (0.05f * SR) : 1.0f / (2.0f * SR));
  fbs = keep;
  return st->g;
}
static int pend_n;

static uint8_t a_playing = 1;          /* the audio flow's own transport state */
static uint8_t a_paused;               /* stopped mid-way: PLAY goes on from there */
static double a_pos;                    /* position in steps within the cycle, 0 .. OF_CYCLE */
static int a_next;                      /* the next step to fire (may run one part ahead of a_pos's wrap) */
static double a_org;                    /* a host's position: steps before the last METER change (its bar 1 counted from there) */
static double a_pos_now(void) { return a_pos; }
/* FREE (28 Nov): no progression – every bar the key's own chord, whatever writes the chords (EVOLVE, a pattern, GENERATE) */
static void free_hold(void)
{
  PUB.free = S.free;
  if (!S.free) return;
  for (int k = 0; k < OF_MAXBARS; k++) { S.h.prog[k] = 0; S.hx[k] = 0; S.hq[k] = 0; }
}
static int a_cn; static double a_pos0; static int a_next0; static uint8_t a_paused0;   /* BEFORE PLAY (a_cin 100): sixteenths still to count; where PLAY began, for PLAY held */
static int a_cin; static double a_cin_s;  /* THE DEMO's count-in (27 Nov): 5..2 the clicks to come, 1 the beat before the band; samples to the next */
/* XFADE (27 Nov): into a loaded groove, as a band changes songs. OUT: from the next bar line, over gx_bars, everything but
 * the drums, the percussion and the bass fades out and the tempo glides to the next groove's; on the bar line after, the
 * groove waiting in SSF takes over without a stop – IN: its drums and bass at once, the rest fading in over as many bars.
 * Its samples and takes load after the switch: those lanes wait (gx_pool) until the control flow says they are in. */
static int gx_state, gx_bars, gx_go; static uint8_t gx_pool; static double gx_t0; static float gx_b0, gx_b1;
static int gx_band(const of_layer *ly) { return ly->role == R_DRUMS || ly->role == R_PERC || ly->role == R_BASS; }
static int gx_needs_pool(const of_layer *ly) { return ly->role == R_AUDIO || ly->engine == E_SAMPLE || ly->engine == E_GRAIN; }
static float gx_p(void) { double p = (a_pos - gx_t0) / (double)(gx_bars * g_bl); return p < 0.0 ? 0.0f : p > 1.0 ? 1.0f : (float)p; }
static float gx_gain(const of_layer *ly)
{
  if (gx_pool && gx_needs_pool(ly)) return 0.0f;
  if (!gx_state || gx_band(ly)) return 1.0f;
  float p = gx_p();
  return gx_state == 1 ? vd_sin(0.25f * (1.0f - p)) : vd_sin(0.25f * p);   /* (equal power, a quarter turn) */
}
static uint8_t a_started;               /* a step has fired since the last (re)start */
static volatile uint8_t a_host_lost;    /* the host that led is gone (a Link session left, a clock unplugged): PLAY is ours again */
static uint8_t a_host_led;              /* 1 once a host clock has played: from then on Overfall follows it */
static float a_bend[OF_LAYERS], a_mod[OF_LAYERS], a_at[OF_LAYERS], a_vib;
static float a_bend_now[OF_LAYERS];     /* the bend as heard: about 6 ms behind the wheel, landing exactly */
static float a_mute_g[OF_LAYERS];       /* muting a layer that is not notes (audio, the input): a short fade */
static uint32_t a_barno;                /* bar lines passed since the start */
static int32_t a_once_at[OF_LAYERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };   /* PLAYS once: the bar it started at */
static uint8_t a_once_pend[OF_LAYERS];
static uint8_t a_pt_new;                 /* another pattern came in on this bar line */   /* FIRE: from the next bar */
static uint32_t a_hand_end[OF_LAYERS];  /* a layer played by hand rests its part until this bar line */
static int a_hand_layer = -1;           /* the layer last taken over by hand (HAND PLAY: MAKE ROOM) */
static uint8_t a_cue_ok;                /* the host plays a headphone signal of its own */
static uint8_t a_host_prev;             /* the host played in the last block */
static uint8_t a_dirty[OF_LAYERS];      /* feel changed: regenerate at the next bar */
static float lbuf[OF_LAYERS][OF_SUB];
static int lq_n[OF_LAYERS];                              /* QUIET (29 Nov): samples a lane has been under -100 dB */
static int fx_q;                                          /* QUIET: samples with nothing sent to the delay and the room */
static int a_idle_n, a_work_n;                           /* IDLE: this block's samples resting / worked (the LOAD bar) */
static float lpeak[OF_LAYERS];
static float m_pl, m_pr, c_lr, c_ll, c_rr;
static uint32_t scope_div;
static int lb_rst;                                      /* (4 Dec) IDLE cleared the SCOPES' bars: start their filters from silence */

static void publish_session(void)
{
  PUB.mt = (uint8_t)g_meter; PUB.bl = (uint8_t)g_bl;
  PUB.paused = a_paused;
  for (int i = 0; i < 14; i++) PUB.gname[i] = S.name[i];
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *ly = &S.L[i];
    PUB.role[i] = ly->role; PUB.engine[i] = ly->engine; PUB.preset[i] = ly->preset; PUB.comp[i] = ly->comp; PUB.rate[i] = ly->rate;
    PUB.smp[i] = (ly->engine == E_SAMPLE && ly->patch.p.sm.mode < SM_KIT) ? ly->patch.p.sm.smp : (ly->role == R_AUDIO && ly->smp_src) ? ly->smp
               : (ly->engine == E_GRAIN && ly->patch.p.gr.src == 3) ? ly->patch.p.gr.smp : 255;
    PUB.kit[i] = (ly->engine == E_SAMPLE && ly->patch.p.sm.mode >= SM_KIT) ? ly->patch.p.sm.smp : 255;
    { int k = ly->role == R_PERC ? pk_of(ly) : 0; PUB.pk[i] = (uint8_t)(ly->role == R_PERC ? (k ? k : PK_SHAKER) : 0); }
    PUB.mute[i] = ly->mute; PUB.solo[i] = ly->solo;
    PUB.spb_az[i] = ly->sp_az; PUB.spb_dist[i] = ly->sp_dist; PUB.spb_h[i] = ly->sp_h; PUB.spb_depth[i] = ly->sp_depth;
    PUB.spb_move[i] = ly->sp_move; PUB.spb_bars[i] = ly->sp_bars; PUB.width[i] = ly->width;
    PUB.level[i] = ly->level; PUB.pan[i] = ly->pan; PUB.pump[i] = ly->pump; PUB.energy[i] = ly->feel[F_ENERGY]; PUB.rev[i] = ly->rev; PUB.dly[i] = ly->dly;
  }
  for (int i = 0; i < OF_LAYERS; i++) for (int f = 0; f < F_COUNT; f++) {
    PUB.feel[i][f] = S.L[i].feel[f];
    PUB.feel_to[i][f] = (S.L[i].feel_pend & (1u << f)) ? S.L[i].feel_t[f] : S.L[i].feel[f];
  }
  for (int i = 0; i < OF_LAYERS; i++) {
    PUB.hum[i] = S.L[i].hum; PUB.once[i] = S.L[i].once;
  }
  PUB.root = S.h.root; PUB.scale = S.h.scale; PUB.seventh = S.h.sevenths; PUB.mvol = S.mvol; PUB.composer = S.composer; PUB.style1 = S.h.style1; PUB.dstyle = S.dstyle; PUB.bstyle = S.bstyle; PUB.style = S.style;
  for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_DRUMS) { PUB.swing = S.L[i].feel[F_SWING]; break; }
  PUB.bpm = S.h.bpm;
  VIBE_RELEASE();
  PUB.gen = PUB.gen + 1;
}

static int layer_bars(const of_layer *ly) { int b = ly->bars ? ly->bars : OF_BARS, m = ly_maxbars(ly); return b > m ? m : b; }

static void publish_song(void)
{
  PUB.form = pt_form_kept ? pt_form.form : S.form; PUB.own_n = (uint8_t)(S.own_n || PUB.form == FORM_CUSTOM);
  PUB.arc_on = S.arc_on; PUB.arc_len = S.arc_len; PUB.arc_peak = S.arc_peak ? S.arc_peak : 50; PUB.keychg = pt_form_kept ? pt_form.keychg : S.keychg;   /* (playing as patterns: the song's own setting) */   /* (the sequence plays the form: the form it came from) */
  PUB.arr = (S.form != FORM_LOOP && S.nsec) ? sect_roles_now(S.sec_type[S.sec % S.nsec]) | (amb() ? RB2(R_PAD) | RB2(R_BASS) : 0) : 0xFFFF;
  if (S.form != FORM_LOOP && S.nsec) {
    PUB.sec_type = S.sec_type[S.sec % S.nsec]; PUB.sec_bar = S.sec_bar; PUB.sec_len = S.sec_len[S.sec % S.nsec];
    int nx = S.sec + 1; if (nx >= S.nsec) nx = S.nsec > 1 && S.sec_type[0] == SC_INTRO ? 1 : 0;
    PUB.sec_next = S.sec_type[nx];
  }
}

static int an_lbar(const of_layer *ly, int i);   /* (of_answer.h) */
static void an_hear_part(int lane, const uint8_t *notes, int n, double at, float len);
/* gbar: the bar within the sequencer's cycle (0 .. OF_MAXBARS-1) */
static void publish_bar(int gbar)
{
  for (int k = 0; k < OF_LAYERS; k++) PUB.once_on[k] = (uint8_t)(a_once_pend[k] ? 2 : a_once_at[k] >= 0 && (int)a_barno - a_once_at[k] < layer_bars(&S.L[k]) ? 1 : 0);   /* PLAYS ONCE: playing, waiting */
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *ly = &S.L[i];
    int bar = gbar % layer_bars(ly);
    uint16_t m = 0;
    if (ly->role && ly->comp == LC_ANSWER) { bar = an_lbar(ly, i); if (bar < 0) { PUB.bar_mask[i] = 0; continue; } }   /* (ANSWERS: its answer's bar, or nothing) */
    int spb = ly_spb(ly);                                /* (another grid: each step on the sixteenth it falls in) */
    int drums = ly->role == R_DRUMS || ly->role == R_PERC;
    uint8_t lo[16], hi[16]; memset(lo, 0, sizeof lo); memset(hi, 0, sizeof hi);
    for (int s = 0; s < spb; s++) {
      const of_step *st = &ly->part[(bar * spb + s) % RT_STEPS_MAX];
      if (!st->n) continue;
      int p = s * OF_STEPS / spb; if (p > 15) p = 15;
      m |= (uint16_t)(1u << p);   /* (16 places, whatever the bar */
      for (int k = 0; k < st->n && k < OF_POLY; k++) {   /* (27 Dec: its notes, for HOME's lanes) */
        int nt = st->note[k];
        if (drums) lo[p] |= (nt == 35 || nt == 36 || nt == 41 || nt == 43 || nt == 45) ? 1 : (nt == 38 || nt == 40 || nt == 39 || nt == 37 || nt == 47 || nt == 48 || nt == 50) ? 2 : 4;
        else { if (!lo[p] || nt < lo[p]) lo[p] = (uint8_t)(nt ? nt : 1); if (nt > hi[p]) hi[p] = (uint8_t)nt; }
      }
    }
    for (int p = 0; p < 16; p++) { PUB.bar_lo[i][p] = lo[p]; PUB.bar_hi[i][p] = hi[p]; }
    PUB.bar_mask[i] = m;
  }
  for (int i = 0; i < OF_LAYERS; i++) for (int f = 0; f < F_COUNT; f++) {
    PUB.feel[i][f] = S.L[i].feel[f];
    if (!(S.L[i].feel_pend & (1u << f))) PUB.feel_to[i][f] = S.L[i].feel[f];
  }
  publish_song();
  { int L = prog_len(&S.h); PUB.chord_deg = S.h.prog[gbar % L]; PUB.next_deg = S.h.prog[(gbar + 1) % L];
    PUB.chord_bar = (uint8_t)(gbar % L); PUB.next_bar = (uint8_t)((gbar + 1) % L); PUB.hcolour = S.hcolour; PUB.style1 = S.h.style1; PUB.style = S.style;
    { uint8_t so = cs_on, se = cs_ext, sk = cs_kind; int8_t ss[7]; memcpy(ss, cs_sc, 7);   /* the bar's scale and chord, for the pedals */
      int b = gbar % L, d = S.h.prog[b] % 7; cs_begin(b);
      for (int k = 0; k < 7; k++) bar_sc[k] = (int8_t)(((sc_note(k, 0) - S.h.root) % 12 + 12) % 12);
      for (int v = 0; v < 4; v++) bar_chord[v] = (uint8_t)sc_note(d + 2 * v, 3);
      cs_on = so; cs_ext = se; cs_kind = sk; memcpy(cs_sc, ss, 7); }
    PUB.free = S.free;
    for (int k = 0; k < OF_MAXBARS; k++) { PUB.prog[k] = S.h.prog[k]; PUB.hx[k] = S.hx[k]; PUB.hq[k] = S.hq[k]; }
    PUB.plen = (uint8_t)L; PUB.puser = S.h.user; }
}

/* TRANSPOSE: a layer's notes moved by its octaves (not drums, kits, slices) */
static int tr_note(int li, int note)
{
  const of_layer *ly = &S.L[li];
  if (!ly->oct || arp_drum(ly)) return note;
  int n = note + 12 * ly->oct;
  return n < 0 ? 0 : n > 127 ? 127 : n;
}

static int arp_active(const of_layer *ly);
static void schedule(int layer, int note, int vel, int32_t delay, int32_t gate)
{
  if (pend_n >= PEND_N) return;
  if (layer < OF_LAYERS && layer == ct_lane && ct_band_muted() && !arp_active(&S.L[layer])) return;   /* CATCH, band off: the lane played sounds, its part does not */
  of_pending *p = &pend[pend_n++];
  p->layer = (uint8_t)layer; p->note = (uint8_t)note; p->vel = (uint8_t)vel; p->delay = delay; p->gate = gate;
}

/* ---- REC: notes played into a layer's part ------------------------------------------------------------------- */
enum { RQ_OFF, RQ_COUNT, RQ_REC };
static int8_t rc_layer = -1;
static uint8_t rc_state, rc_count, rc_pass, rc_bars;
static uint8_t rc_done;                         /* bar lines passed while recording */
static of_step rc_undo[OF_STEPS * OF_MAXBARS];
static uint8_t rc_undo_bars, rc_undo_ok;
/* REC on a lane (CATCH into a lane): the part before, for UNDO; tk_into: the lane C_TAKE_NOTE may write */
static of_step tk_undo[OF_STEPS * OF_MAXBARS];
static uint8_t tk_bars, tk_rate, tk_comp;
static int8_t tk_layer = -1, tk_into = -1;
static uint32_t rc_repl[OF_STEPS * OF_MAXBARS / 32];   /* REPLACE: steps already cleared in this pass */
static uint8_t rc_new[OF_STEPS * OF_MAXBARS];   /* a note written ahead of the playhead: the step's old notes + 1 (heard live already) */
static int16_t rc_held_step[128];               /* a held key: the step its note went to (-1 none) */
static double rc_held_t0[128];

static void rc_publish(void)
{
  PUB.rec_layer = rc_layer; PUB.rec_state = rc_state; PUB.rec_count = rc_count; PUB.rec_pass = rc_pass; PUB.rec_bars = rc_bars;
  PUB.rec_undo = rc_undo_ok;
}

static void rc_snapshot(void)
{
  if (rc_layer < 0) return;
  memcpy(rc_undo, S.L[rc_layer].part, sizeof rc_undo); rc_undo_bars = S.L[rc_layer].bars; rc_undo_ok = 1;
  memset(rc_repl, 0, sizeof rc_repl);
}

static void rc_clear_part(of_layer *ly, int bars)
{
  for (int s = 0; s < bars * ly_spb(ly) && s < RT_STEPS_MAX; s++) { ly->part[s].n = 0; ly->part[s].hand = 1; ly->part[s].roll = 0; }   /* kept empty */
}

/* the band's place in the pattern, in steps */
static double rc_pos(void) { double p = a_pos - pt_off; if (p < 0) p += OF_CYCLE; return p; }
/* where the band was as you HEARD it when you touched the key (3 Dec): the command's heard frame (vibe_event_heard), or,
   when the host doesn't know it, the output's latency. Notes are put where you played them, not where they arrived. */
static int32_t rc_lag;                          /* frames, for the command being applied (apply_cmd) */
static double rc_pos_heard(void)
{
  double p = rc_pos() - (a_step_samples > 1.0f ? rc_lag / (double)a_step_samples : 0.0);
  while (p < 0) p += OF_CYCLE;
  return p;
}
static uint8_t rc_early;                        /* the count-in's last eighth: a key played there started the take (its bar 1) */
static double rc_early_at;                      /* the bar line it belongs on (the pattern's steps) */

static void rc_stop(void)
{
  rc_state = RQ_OFF; rc_layer = -1; rc_early = 0;
  for (int n = 0; n < 128; n++) rc_held_step[n] = -1;
  memset(rc_new, 0, sizeof rc_new);
  rc_publish();
}

static uint8_t rc_began;                        /* REC started the band */
static void rc_start(int li, int flip)                 /* flip: REC held – the other way about the count-in, from its beginning */
{
  of_layer *ly = &S.L[li];
  if (flip) {
    if (rc_layer != li || rc_state == RQ_OFF) return;
    if (rc_undo_ok) { memcpy(ly->part, rc_undo, sizeof rc_undo); ly->bars = rc_undo_bars; }   /* (as it was before: CLEAN had emptied it) */
    rc_stop();
    if (rc_began) { a_playing = 0; all_off(); pend_n = 0; midi_all_off(); }
  }
  int bars_in = flip ? !RCS.count : RCS.count;
  if (!ly->role || ly->role == R_INPUT || (ly->role == R_AUDIO && ly->byhand != 2)) return;   /* (a sample lane ON STEPS: its keys) */
  int have = layer_bars(ly), want = RCS.len ? RCS.len : have;
  if (want != 1 && want != 2 && want != 4 && want != 8 && want != 16) want = have;
  if (want > ly_maxbars(ly)) want = ly_maxbars(ly);
  if (want > have) {                                     /* a longer part: what there is, again */
    int spb = ly_spb(ly);
    for (int s = have * spb; s < want * spb && s < RT_STEPS_MAX; s++) ly->part[s] = ly->part[s % (have * spb)];
    ly->bars = (uint8_t)want;
  } else if (want < have) ly->bars = (uint8_t)want;      /* (the bars after it are kept, unheard) */
  rc_layer = (int8_t)li; rc_bars = (uint8_t)want; rc_pass = 0; rc_done = 0; rc_early = 0;
  for (int n = 0; n < 128; n++) rc_held_step[n] = -1;
  memset(rc_new, 0, sizeof rc_new);
  rc_snapshot();
  int started = 0;
  if (!a_host_led && !a_playing) { a_playing = 1; a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); VIBE_RELEASE(); PUB.rec_startband = (uint8_t)(PUB.rec_startband + 1); started = 1; }
  if (!flip) rc_began = (uint8_t)started;
  if (started) a_cin = 0;
  rc_count = (uint8_t)(bars_in && started ? bars_in + 1 : bars_in);   /* (3 Dec: the band's own first bar line is not the count-in's end) */
  if (started && bars_in && pt_mode != PT_SONG) { a_pos = OF_CYCLE - bars_in * g_bl; a_next = (int)a_pos; }   /* (the count-in lies before bar 1: what you play first is the part's bar 1 – 19 Dec: it was bar 2) */
  rc_state = rc_count ? RQ_COUNT : RQ_REC;
  if (rc_state == RQ_REC && RCS.mode == RM_CLEAN) rc_clear_part(ly, rc_bars);
  rc_publish();
}

/* METRONOME, WHILE IT RUNS: a click on this beat? REC: while notes are recorded, unless a drum track (another one) gives the beat.
 * A sample or a take has its own CLICK (a mic would hear this one) */
static int met_on(int any_solo)
{
  if (ME.run == MR_OFF || CT.state == CT_COUNT || CT.state == CT_REC) return 0;
  if (ME.run == MR_ALWAYS) return 1;
  if (rc_state != RQ_REC) return 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *l = &S.L[i];
    if (l->role != R_DRUMS || i == rc_layer || l->mute || (any_solo && !l->solo) || !((PUB.arr >> R_DRUMS) & 1)) continue;
    for (int s = 0; s < OF_STEPS * OF_MAXBARS; s++) if (l->part[s].n) return 0;
  }
  return 1;
}

/* a bar line (the pattern's bar): the count-in runs out, a pass ends */
static void rc_bar_line(int bar)
{
  if (rc_state == RQ_OFF) return;
  if (rc_layer < 0 || !S.L[rc_layer].role) { rc_stop(); return; }
  if (rc_early) { rc_early = 0; rc_count = 0; rc_done = 0; rc_publish(); return; }   /* (the take began a moment early: this is its bar 1) */
  if (rc_state == RQ_COUNT) {
    if (rc_count) rc_count--;
    if (!rc_count) { rc_state = RQ_REC; rc_done = 0; if (RCS.mode == RM_CLEAN) rc_clear_part(&S.L[rc_layer], rc_bars); }
    rc_publish();
    return;
  }
  rc_done++;
  if (rc_done >= rc_bars) {                              /* a whole pass */
    if (!RCS.loop) { rc_stop(); return; }
    rc_done = 0; if (rc_pass < 255) rc_pass++;   /* (3 Dec: it stops at its top, never back to 0) */
    rc_snapshot();                                       /* UNDO takes back the pass to come */
  }
  (void)bar;
  rc_publish();
}

/* a key went down on the layer being recorded */
static void rc_note_on(int li, int note, int vel)
{
  if (li != rc_layer || note < 0 || note > 127) return;
  if (rc_state == RQ_COUNT && rc_count == 1) {           /* the count-in's last eighth: beat 1 played a hair early (3 Dec) */
    double hp = rc_pos_heard(), inbar = hp - g_bl * (double)(int64_t)(hp / g_bl);
    if (inbar >= g_bl * 0.875) {
      rc_state = RQ_REC; rc_early = 1; rc_early_at = hp - inbar + g_bl;
      if (RCS.mode == RM_CLEAN) rc_clear_part(&S.L[rc_layer], rc_bars);
      rc_publish();
    }
  }
  if (rc_state != RQ_REC) return;
  of_layer *ly = &S.L[li];
  int spb = ly_spb(ly), L = rc_bars * spb;
  double pos = rc_pos_heard() * spb / g_bl;              /* (in the layer's own steps, where it was heard) */
  static const int G[3] = { 1, 2, 4 };
  int g = spb == g_bl ? G[RCS.quant % 3] : 1;            /* (another grid: its own steps) */
  int q = (int)((pos + g * 0.5) / g) * g;
  int now = (int)(rc_pos() * spb / g_bl) % L;            /* the playhead itself */
  if (rc_early) q = (int)(rc_early_at * spb / g_bl + 0.5);   /* (early: on the bar line it was meant for) */
  int idx = ((q % L) + L) % L;
  int ahead = ((idx - now) % L + L) % L;                 /* ahead of the playhead (not behind it, as a heard note may be) */
  of_step *st = &ly->part[idx];
  if (RCS.mode == RM_REPLACE && !(rc_repl[idx >> 5] & (1u << (idx & 31)))) { st->n = 0; rc_repl[idx >> 5] |= 1u << (idx & 31); }
  int old = st->n, have = 0;
  for (int k = 0; k < st->n; k++) if (st->note[k] == note) have = 1;
  if (!have) {
    if (st->n < OF_POLY) st->note[st->n++] = (uint8_t)note; else st->note[OF_POLY - 1] = (uint8_t)note;
    if (!old || vel > st->vel) st->vel = (uint8_t)vel;
    if (!old) st->len = 3;
  }
  st->hand = 1;                                          /* the composer leaves it alone */
  if (ahead > 0 && ahead <= L / 2 && !have) rc_new[idx] = (uint8_t)(old + 1);   /* ahead of the playhead: heard live, not again this pass */
  rc_held_step[note] = (int16_t)idx; rc_held_t0[note] = pos;
}

static void rc_note_off(int li, int note)
{
  if (li != rc_layer || note < 0 || note > 127 || rc_held_step[note] < 0) return;
  of_step *st = &S.L[li].part[rc_held_step[note]];
  double d = rc_pos_heard() * ly_spb(&S.L[li]) / g_bl - rc_held_t0[note]; if (d < 0) d += (double)OF_CYCLE * ly_spb(&S.L[li]) / g_bl;
  int lq = (int)(d * 4.0 + 0.5) - 1; if (lq < 1) lq = 1; if (lq > 255) lq = 255;
  if (lq > st->len || st->n <= 1) st->len = (uint8_t)lq;
  rc_held_step[note] = -1;
}

/* HAND PLAY: does a note played into layer li (from MIDI / the DAW: midi) take the layer's part over? */
static int hand_takes(int li, int midi)
{
  const of_layer *ly = &S.L[li];
  if (!HS.rest) return 0;                                    /* it plays along */
  if (rc_state != RQ_OFF && li == rc_layer) return 0;        /* recording: the part plays on while you add to it */
  if (midi && HS.midi) return 0;
  if (HS.drums && (ly->role == R_DRUMS || ly->role == R_PERC || ly->engine == E_DRUM)) return 0;
  return 1;
}

/* a bar line: a part about to come back waits for the next 4-bar line or section when HAND PLAY says so; PUB.hand */
static void hand_bar_line(int bar)
{
  for (int i = 0; i < OF_LAYERS; i++) {
    if (a_hand_end[i] && a_hand_end[i] == a_barno && HS.back != HB_BAR) {
      int at;
      if (HS.back == HB_SECTION) at = pt_mode != PT_FREE ? pt_bar == 0 : (S.form != FORM_LOOP && S.nsec) ? S.sec_bar == 0 : bar % OF_BARS == 0;
      else at = bar % 4 == 0;
      if (!at) a_hand_end[i]++;
    }
    PUB.hand[i] = (uint8_t)(a_barno < a_hand_end[i] ? (a_hand_end[i] - a_barno > 99 ? 99 : a_hand_end[i] - a_barno) : 0);
  }
}

/* a step of the cycle was reached: schedule the notes of each layer's own step with swing and groove */
#include "of_dropfill.h"
#include "of_spad.h"
#include "of_answer.h"
#include "of_xmas.h"

/* ---- LEAD PHRASES (10 Dec, from Overfall FM): a composed LEAD moves on in 4-bar phrases counted from PLAY, over the CHAIN's
   patterns too. Every fourth phrase plays as written (the theme comes back); in the others the second bar sounds a scale
   step or two away and the third answers upside down, half a beat or a beat later. The first and last bars stay as written:
   the motif is heard and the phrase still lands. Only what plays changes – the part is never touched; a track of yours
   (ON REQUEST), a held composer (HOLDS, OFF) and a track being recorded play as written ---- */
static uint32_t lp_bar0;                                   /* the bar line PLAY started on */
static int lp_deg(int note, int *off)                      /* a note's scale degree in the key (any octave); off: semitones above it */
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT];
  int rel = note - S.h.root, o = rel >= 0 ? rel / 12 : -((11 - rel) / 12), pc = rel - 12 * o, d = 0;
  for (int k = 0; k < 7; k++) if (sc[k] <= pc) d = k;
  *off = pc - sc[d];
  return 7 * o + d;
}
static int lp_note(int deg, int off)
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT];
  int d = deg % 7; if (d < 0) d += 7;
  int n = 12 * ((deg - d) / 7) + S.h.root + sc[d] + off;
  while (n < 36) n += 12;
  while (n > 100) n -= 12;
  return n;
}
/* how bar lbar plays now: 0 as written, 1 moved by *sh scale steps, 2 upside down and *rot sixteenths later */
static int lp_way(const of_layer *ly, int li, int lb, int lbar, int *sh, int *rot)
{
  if (ly->role != R_LEAD || ly->comp != LC_AUTO || ly->once || lb % 4 || li == rc_layer) return 0;
  if (S.composer != CM_EVOLVES && S.composer != CM_SONG) return 0;
  if (sec_loop) return 0;                                 /* LOOP: as written, for editing (14 Dec) */
  int j = lbar & 3;
  int32_t p = (int32_t)(a_barno - lp_bar0) - j;
  if (p < 0 || j == 0 || j == 3) return 0;
  p /= 4;
  if (p % 4 == 0) return 0;
  uint32_t h = (uint32_t)p * 2654435761u ^ S.seed ^ (uint32_t)li * 0x9E37u;
  h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
  if (j == 1) { static const int8_t SH[4] = { 2, -2, 4, 2 }; *sh = SH[h & 3u]; *rot = 0; return 1; }
  *sh = 0; *rot = 2 + 2 * (int)((h >> 4) & 1u);
  return 2;
}

static void step_fire(int gstep, float sps, int any_solo)
{
  float base = 0.012f * SR;                                   /* lets groove push ahead as well as lay back */
  int s16 = gstep % g_bl, gbar = gstep / g_bl;            /* (the METER's bar) */
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    if (!ly->role) continue;
    if ((ly->mute || (any_solo && !ly->solo)) && !(ly->cue && a_cue_ok)) {   /* a cued layer plays on, for the phones */
      if (ly->role == R_DRUMS && !ly->once) {               /* a muted drum lane: its kick still pumps the band (a breakdown breathes) */
        int lb = layer_bars(ly), spb = ly_spb(ly);
        if ((s16 * spb) % g_bl == 0) {
          const of_step *st = &ly->part[((gbar % lb) * spb + s16 * spb / g_bl) % RT_STEPS_MAX];
          for (int k = 0; k < st->n && k < OF_POLY; k++) if (drum_type(st->note[k]) == D_KICK) { schedule(PEND_PUMP, 36, 0, (int32_t)base, 0); break; }
        }
      }
      continue;
    }
    if (ly->comp != LC_ANSWER && a_barno < a_hand_end[i]) continue;   /* played by hand: its part rests for the rest of the bar */
    int lb = layer_bars(ly), spb = ly_spb(ly), lbar = gbar % lb;
    if (ly->comp == LC_ANSWER) { lbar = an_lbar(ly, i); if (lbar < 0) continue; }   /* ANSWERS: its answer, or silent */
    if (ly->once) {                                         /* PLAYS ONCE: its bars from where it started, then silent */
      int rel = a_once_at[i] < 0 ? -1 : (int)a_barno - a_once_at[i];
      if (rel < 0) continue;
      if (rel >= lb) { a_once_at[i] = -1; continue; }
      lbar = rel;
    }
    int thin = 0;                                           /* REPEATS: a composer's pattern going round in a long section */
    { int bs, sb;
      if (ly->comp == LC_AUTO && !ly->once && lb >= 4 && S.composer != CM_OFF && pt_rep_info(&bs, &sb)) {
        int last = bs >= sb - lb, pass = bs / lb;
        if ((ly->role == R_DRUMS || ly->role == R_PERC) && lbar == lb - 1 && !last && (bs + 1) % 8) lbar = lb - 3;   /* no fill mid-phrase */
        if (pass > 0 && !last) thin = 1 + pass;             /* the passes in between: a few notes left out */
      } }
    if (a_barno == tx_gap_bar && s16 >= tx_gap_from && (ly->role == R_DRUMS || ly->role == R_PERC || ly->role == R_BASS)) continue;   /* the gap before a drop */
    if ((ly->role == R_DRUMS || ly->role == R_PERC) && df_fill_step(i, gstep, (int32_t)base, sps)) continue;   /* DROP / FILL: a fill */
    if (ly->role == R_DRUMS) {                              /* the song's fills and the build's roll */
      uint8_t nn[3], vv[3]; int k = song_drums(s16, nn, vv);
      for (int j = 0; j < k; j++) schedule(i, nn[j], vv[j], (int32_t)base, (int32_t)(sps * 0.5f));
    }
    /* the layer's own steps inside this sixteenth (on a grid of sixteenths: just the one) */
    int j0 = (s16 * spb + g_bl - 1) / g_bl, j1 = ((s16 + 1) * spb + g_bl - 1) / g_bl;
    float sx = (float)g_bl / (float)spb;                    /* a step of the layer, in sixteenths */
    for (int jb = j0; jb < j1; jb++) {
      int step = lbar * spb + jb;                           /* the step in the part */
      const of_step *st = &ly->part[step % RT_STEPS_MAX];
      of_step lp_st;                                        /* LEAD PHRASES: the step as it plays now */
      { int sh, rot, way = lp_way(ly, i, lb, lbar, &sh, &rot);
        if (way == 2) {                                     /* (later: the bar's notes come round from its end) */
          int rs = rot * spb / g_bl; if (rs < 1) rs = 1;
          const of_step *src = &ly->part[(lbar * spb + ((jb - rs) % spb + spb) % spb) % RT_STEPS_MAX];
          if (src->hand || st->hand) way = 0; else st = src;
        }
        if (way && st->n && !st->hand) {
          lp_st = *st;
          int pv = 0, po = 0, have = 0;                     /* upside down around the bar's first note */
          if (way == 2) for (int s2 = 0; s2 < spb && !have; s2++) { const of_step *f = &ly->part[(lbar * spb + s2) % RT_STEPS_MAX]; if (f->n) { pv = lp_deg(f->note[0], &po); have = 1; } }
          (void)po;
          for (int k = 0; k < lp_st.n && k < OF_POLY; k++) {
            int off, dg = lp_deg(lp_st.note[k], &off);
            lp_st.note[k] = (uint8_t)lp_note(way == 1 ? dg + sh : 2 * pv - dg, off);
          }
          st = &lp_st;
        } }
      int on16 = (jb * g_bl) % spb == 0, b16 = on16 ? jb * g_bl / spb : -1, p16 = (lbar * 64 + jb) * 4 + (b16 >= 0 && mt_beat(b16) ? 0 : 1);   /* (on a beat of the METER: 0 mod 4) */
      int nplay = st->n;
      if (i == rc_layer && rc_new[step % RT_STEPS_MAX]) { nplay = rc_new[step % RT_STEPS_MAX] - 1; rc_new[step % RT_STEPS_MAX] = 0; }   /* REC: played live already */
      if (!nplay) continue;
      if (thin && !st->hand && p16 % 4) {                   /* REPEATS: off the beat, now and then a note rests (never a kick or snare, never yours) */
        int core = 0; for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] == 36 || st->note[k] == 38 || st->note[k] == 39) core = 1;
        uint32_t x = (uint32_t)thin * 73856093u ^ (uint32_t)step * 19349663u ^ (uint32_t)i * 83492791u ^ S.seed;
        x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15;
        if (!(core && ly->role == R_DRUMS) && x % 100u < 15u) continue;
      }
      float d = base + (ly->feel[F_GROOVE] - 0.5f) * 2.0f * 0.012f * SR + (jb * sx - s16) * sps;   /* (where it falls in this sixteenth) */
      if (spb == g_bl && g_bl % 2 == 0) {                  /* (6 Dec: every METER's sixteenths swing – 6/8, 12/8, 5/8, 7/8 did not;
                                                            the eighths only in a simple one: in the others they are the beat's parts already) */
        int cmp = mt_eighths(g_meter) || g_bl % 4;
        if (step & 1) d += ly->feel[F_SWING] * 0.5f * sps;
        else if (ly->swing8 && !cmp && (step & 3) == 2) d += ly->feel[F_SWING] * 1.33f * sps;   /* SWING: eighths, toward the triplet */
      } else if ((spb == 8 || (spb * 2 == g_bl && !mt_eighths(g_meter))) && (jb & 1)) d +=   /* (6 Dec: eighths in 3/4, 5/4 too) */ ly->feel[F_SWING] * 1.33f * sps;   /* (a grid of eighths: its ands) */
      float vel = st->vel * (0.75f + 0.5f * ly->feel[F_ENERGY]);
      float sg = song_step(i, ly, p16, st->note[0]);
      if (sg <= 0.0f) continue;
      vel *= sg;
      if (HS.fade && a_hand_end[i] && a_barno == a_hand_end[i]) vel *= 0.3f + 0.7f * s16 / (float)g_bl;   /* back softly */
      if (HS.room && i != a_hand_layer && a_hand_layer >= 0 && a_barno < a_hand_end[a_hand_layer] && ly->comp != LC_ANSWER
          && (ly->role == R_LEAD || ly->role == R_PLUCK || ly->role == S.L[a_hand_layer].role)) {   /* room for the hand */
        if (HS.room == HR_REST) continue;
        vel *= 0.5f;
      }
      float hs = 0.0f, hg = 1.0f;                           /* HUMANIZE: the timing off the grid (less on the beat), the touch, the length */
      if (ly->hum) {
        static uint32_t hr = 0x2545F491u;
        float h = ly->hum * 0.01f;
        d += (of_rf(&hr) - 0.5f) * 2.0f * h * (p16 % 4 ? 0.015f : 0.008f) * SR;
        vel *= 1.0f + (of_rf(&hr) - 0.5f) * 2.0f * h * 0.18f;
        hg = 1.0f + (of_rf(&hr) - 0.5f) * 2.0f * h * 0.10f;
        hs = h * 0.004f * SR;                               /* a chord's notes not quite together */
      }
      if (vel > 127.0f) vel = 127.0f;
      if (vel < 1.0f) vel = 1.0f;
      float len16 = st->len * 0.25f * sx;                   /* its length, in sixteenths */
      int32_t gate = (int32_t)(len16 * sps * hg);
      if (ly->comp != LC_ANSWER) an_hear_part(i, st->note, nplay < OF_POLY ? nplay : OF_POLY, (double)a_barno * g_bl + jb * sx, len16);   /* (heard by an ANSWER on this lane) */
      if (arp_active(ly)) { arp_part(i, st, (int)vel, len16 + d / sps); continue; }   /* ARP plays the chord */
      int nr = ROLL_N[st->roll <= 4 ? st->roll : 0];        /* ROLL (4 Dec): the step's hits, evenly inside it, rising into the next */
      float rsp = sx * sps / (float)nr;
      if (nr > 1 && gate > (int32_t)(rsp * 0.8f)) gate = (int32_t)(rsp * 0.8f);
      for (int r = 0; r < nr; r++) {
        int rv = r ? (int)(vel * (0.72f + 0.28f * (float)r / (float)(nr - 1))) : (int)vel;
        if (rv < 1) rv = 1;
        for (int k = 0; k < nplay; k++) {
          if (df_cutmask && (ly->role == R_DRUMS || ly->role == R_PERC) && (df_cutmask & df_part(st->note[k]))) continue;   /* LIVE: a drum part out */
          if (r && ly->role == R_DRUMS && (st->note[k] == 35 || st->note[k] == 36)) continue;   /* (a roll leaves the kick once) */
          schedule(i, tr_note(i, st->note[k]), rv, (int32_t)(d + r * rsp + k * hs), gate);
        }
      }
    }
  }
}

/* the input channel's layer: in `slot`, or the first free slot when slot is out of range; returns the slot or -1 */
static int input_layer(int slot)
{
  if (slot < 0 || slot >= OF_LAYERS || (S.L[slot].role && S.L[slot].role != R_INPUT)) {
    slot = -1;
    for (int i = 0; i < OF_LAYERS; i++) if (!S.L[i].role) { slot = i; break; }
  }
  if (slot < 0) return -1;
  of_layer *ly = &S.L[slot];
  memset(ly, 0, sizeof *ly);
  ly->role = R_INPUT; ly->bars = OF_BARS;
  for (int f = 0; f < F_COUNT; f++) ly->feel[f] = 0.5f;
  ly->level = 0.70f; ly->rev = 0.15f; ly->dly = 0.10f; ly->pump = 0.0f; ly->width = 0.0f; ly->pan = 0.0f;
  return slot;
}

/* METER: the groove's bar; every part (the band's and the patterns') laid out on it, bar by bar */
static void mt_apply(int meter)
{
  meter = ((meter % MT_COUNT) + MT_COUNT) % MT_COUNT;
  int nb = MT_BL[meter];
  if (nb != g_bl) {
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role != R_AUDIO && S.L[i].role != R_INPUT) mt_relayout(&S.L[i], g_bl, nb);
    for (int k = 0; k < PT_N; k++) {                     /* the patterns in this METER go with it; another METER's keep theirs */
      if (!PT[k].used || (PT[k].h.meter1 && (PT[k].h.meter1 - 1) % MT_COUNT != g_meter)) continue;
      for (int i = 0; i < OF_LAYERS; i++) if (PT[k].L[i].role && PT[k].L[i].role != R_AUDIO && PT[k].L[i].role != R_INPUT) mt_relayout(&PT[k].L[i], g_bl, nb);
    }
  }
  for (int k = 0; k < PT_N; k++) if (PT[k].used && (!PT[k].h.meter1 || (PT[k].h.meter1 - 1) % MT_COUNT == g_meter)) PT[k].h.meter1 = (uint8_t)(meter + 1);
  S.meter = (uint8_t)meter; g_meter = meter; g_bl = nb;
  memset(rc_new, 0, sizeof rc_new);
}

static void ud_init(void);                               /* (of_undo.h) */
/* a new groove (NEW, a NEW SONG, an empty one – 24 Nov): nothing of the one before goes on – the live input, the
   notes REC, the arpeggios, the LIVE effects, a take, the patterns and the song, UNDO's steps. (A load does this too, below.) */
static void groove_clean(void)
{
  all_off(); pend_n = 0; midi_all_off();
  LV.on = 0; LV2.on = 0; PV.on = 0;
  if (RS.state == RS_WAIT || RS.state == RS_REC) RS.state = RS_IDLE;
  for (int i = 0; i < OF_LAYERS; i++) {
    a_hand_end[i] = 0; a_mute_g[i] = 0.0f; a_dirty[i] = 0;
    a_bend[i] = a_bend_now[i] = a_mod[i] = a_at[i] = 0.0f;
  }
  pt_reset(1); rc_stop(); rc_undo_ok = 0; df_live_reset();
  memset(ARP, 0, sizeof ARP);
  ct_cancel(); tk_layer = tk_into = -1;
  board_n = 0; board2_n = 0;                             /* (the INPUT lanes' pedals: they go with the lanes) */
}
/* a session saved or loaded (of_sessfile.h): the audio flow's part */
static void ss_audio_op(int op)
{
  if (op == SS_OP_SNAP) {
    SSF.s = S; memcpy(SSF.au, AU, sizeof AU);
    ss_norm(&SSF.s);
    if (pt_form_kept) {                                  /* a pattern plays: the session keeps the groove's own form, not the pattern's one-section stand-in */
      of_session *o = &SSF.s;
      o->form = pt_form.form; o->nsec = pt_form.nsec; o->sec = pt_form.sec; o->sec_bar = pt_form.sec_bar;
      o->root0 = pt_form.root0; o->keychg = pt_form.keychg; o->jump = pt_form.jump;
      memcpy(o->sec_type, pt_form.sec_type, sizeof o->sec_type); memcpy(o->sec_len, pt_form.sec_len, sizeof o->sec_len);
      memcpy(o->progs, pt_form.progs, sizeof o->progs);
    }
    return;
  }
  /* CLEAR, and before APPLY: nothing sounds, nothing reads a sample or a take */
  all_off(); pend_n = 0; midi_all_off();
  a_playing = 0;
  LV.on = 0; LV2.on = 0; PV.on = 0;
  if (RS.state == RS_WAIT || RS.state == RS_REC) RS.state = RS_IDLE;
  for (int i = 0; i < OF_LAYERS; i++) {
    a_hand_end[i] = 0; a_mute_g[i] = 0.0f; a_dirty[i] = 0;
    a_bend[i] = a_bend_now[i] = a_mod[i] = a_at[i] = 0.0f;
  }
  pt_reset(op == SS_OP_CLEAR); rc_stop(); rc_undo_ok = 0; df_live_reset();                          /* (a load fills the patterns between CLEAR and APPLY) */
  if (op == SS_OP_CLEAR) {
    memset(S.L, 0, sizeof S.L);
    memset(AU, 0, sizeof AU);
    memset(ARP, 0, sizeof ARP);
  } else {
    S = SSF.s;
    memcpy(AU, SSF.au, sizeof AU);
    for (int k = 0; k < AU_SLOTS; k++) if (AU[k].used) AU[k].copied = AU[k].len;   /* the sound is there already */
    for (int i = 0; i < OF_LAYERS; i++) {
      of_layer *ly = &S.L[i];
      if (ly->role == R_INPUT) memset(ly, 0, sizeof *ly);  /* the live input is plugged in again by hand (LIVE) */
      ly->pb = 0; ly->sustain = 0; ly->expr_cut = 0.0f; ly->cue = 0;
    }
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_AUDIO || (S.L[i].role && S.L[i].role != R_INPUT && S.L[i].board_n)) S.L[i].pb = (uint8_t)pb_alloc();
    memset(ARP, 0, sizeof ARP);
    g_meter = S.meter % MT_COUNT; g_bl = MT_BL[g_meter];   /* (the session's METER: its parts are laid out on it) */
    if (S.form == FORM_JAM && S.nsec == 1) { S.form = FORM_LOOP; S.nsec = 0; S.sec = 0; }   /* (saved from inside a pattern before 0.4.x: its stand-in form, an endless intro) */
    if (pt_mode == PT_FREE && S.form != FORM_LOOP && !S.arc_on) { S.form = FORM_LOOP; S.nsec = 0; S.sec = 0; S.keychg = 0; }   /* (a groove from before 22 Nov: a loop now) */
    if (S.composer == CM_SONG) S.composer = CM_EVOLVES;   /* (SONG ONLY is gone: EVOLVE) */
    au_gc();
    if (SG.n && sg_next_used(0) >= 0) pt_cmd(PO_SONG, 0, 0.0f, 0);   /* a groove with a sequence comes back as its sequence */
  }
  au_publish();
  a_pos = 0.0; a_next = 0; a_started = 0; a_paused = 0;
  ud_init();                                             /* (a loaded session: the steps before it are another's) */
  publish_session(); publish_bar(0);
}

static void gx_swap(void)
{
  pt_reset(1);                                           /* (the old groove's patterns go: the new one's come after) */
  ss_audio_op(SS_OP_APPLY);
  a_playing = 1; a_pos = 0.0; a_next = 0;
  gx_go = 0; gx_pool = 1; gx_t0 = 0.0; gx_state = 2;
  S.h.bpm = gx_b1 >= 40.0f ? gx_b1 : S.h.bpm;
  PUB.gx_sw = (uint8_t)(PUB.gx_sw + 1); PUB.gx_state = 2;
}

#include "of_export.h"
static uint8_t ud_was_big;                               /* UNDO restored the patterns itself (CARRY ACROSS: not carried) */
#include "of_undo.h"

/* the Leslie (GOSPEL ORGAN): LFO 1 the horn's turn on the pitch, LFO 2 the sound going round – marked, so another
   sound takes them away again (and only them) */
#define LESLIE_MARK 0x4C
/* (3 Dec) an instrument you choose is the track's: into every pattern of this style that has this track too, so no
   pattern – no ARC section – puts the old one back. (THE DEMO's own changes of sound are its patterns': untouched.) */
static void inst_to_patterns(int li)
{
  const of_layer *ly = &S.L[li];
  if (!ly->role || ly->role == R_INPUT || ly->role == R_AUDIO || ly->role == R_TAKE) return;
  for (int k = 0; k < PT_N; k++) {
    if (!PT[k].used || PT[k].h.style1 != S.h.style1) continue;
    of_layer *d = &PT[k].L[li];
    if (d->role != ly->role) continue;
    d->preset = ly->preset; d->patch = ly->patch; d->engine = ly->engine; memcpy(d->lfo, ly->lfo, sizeof d->lfo);
  }
}
static void leslie_set(of_layer *ly, int on)
{
  for (int k = 0; k < 2; k++) {
    of_lfo *o = &ly->lfo[k];
    if (on) { memset(o, 0, sizeof *o); o->on = 1; o->shape = LFS_SINE; o->sync = 0; o->rate = k ? 6.2f : 6.6f; o->dest = k ? LFD_PAN : LFD_PITCH; o->depth = k ? 0.45f : 0.012f; o->_r[0] = LESLIE_MARK; }
    else if (o->_r[0] == LESLIE_MARK) memset(o, 0, sizeof *o);
  }
}

/* ---- CARRY ACROSS (4 Dec): whatever you change in a generated piece – a note, a sound, a setting, the mix, a track added
   or deleted, the key, the chords, the tempo – is written into every pattern the composer made (ARC, STEP BY STEP,
   COMPOSE A SONG: _r 0x80); a pattern you SAVEd yourself stays exactly as you saved it (3 Dec), so the next pattern (the ARC's
   next section, the sequence's next slot) never takes it away. Field by field: only what the command changed goes in,
   each section keeps the rest of its own (its notes, its tracks). A track you add goes in whole (a track of that
   pattern in its slot moves to a free one); one you delete goes from them all. The commands that make a groove or an
   arrangement (NEW, STEP BY STEP, ARC, PATTERNS, STYLE, a load) are not carried: they are the arrangement. The
   pedals' running state, the expression and sustain pedals, PHONES: the moment's, not carried. */
typedef struct { uint16_t off, size, n; } cy_field;
static const cy_field CY_LY[] = {
  { (uint16_t)offsetof(of_layer, role), (uint16_t)sizeof(((const of_layer *)0)->role), 1 },
  { (uint16_t)offsetof(of_layer, engine), (uint16_t)sizeof(((const of_layer *)0)->engine), 1 },
  { (uint16_t)offsetof(of_layer, mute), (uint16_t)sizeof(((const of_layer *)0)->mute), 1 },
  { (uint16_t)offsetof(of_layer, solo), (uint16_t)sizeof(((const of_layer *)0)->solo), 1 },
  { (uint16_t)offsetof(of_layer, level), (uint16_t)sizeof(((const of_layer *)0)->level), 1 },
  { (uint16_t)offsetof(of_layer, pan), (uint16_t)sizeof(((const of_layer *)0)->pan), 1 },
  { (uint16_t)offsetof(of_layer, pump), (uint16_t)sizeof(((const of_layer *)0)->pump), 1 },
  { (uint16_t)offsetof(of_layer, rev), (uint16_t)sizeof(((const of_layer *)0)->rev), 1 },
  { (uint16_t)offsetof(of_layer, width), (uint16_t)sizeof(((const of_layer *)0)->width), 1 },
  { (uint16_t)offsetof(of_layer, dly), (uint16_t)sizeof(((const of_layer *)0)->dly), 1 },
  { (uint16_t)offsetof(of_layer, feel), (uint16_t)sizeof(((const of_layer *)0)->feel[0]), (uint16_t)(sizeof(((const of_layer *)0)->feel) / sizeof(((const of_layer *)0)->feel[0])) },
  { (uint16_t)offsetof(of_layer, preset), (uint16_t)sizeof(((const of_layer *)0)->preset), 1 },
  { (uint16_t)offsetof(of_layer, patch), (uint16_t)sizeof(((const of_layer *)0)->patch), 1 },
  { (uint16_t)offsetof(of_layer, bars), (uint16_t)sizeof(((const of_layer *)0)->bars), 1 },
  { (uint16_t)offsetof(of_layer, part), (uint16_t)sizeof(((const of_layer *)0)->part[0]), (uint16_t)(sizeof(((const of_layer *)0)->part) / sizeof(((const of_layer *)0)->part[0])) },
  { (uint16_t)offsetof(of_layer, seed), (uint16_t)sizeof(((const of_layer *)0)->seed), 1 },
  { (uint16_t)offsetof(of_layer, au), (uint16_t)sizeof(((const of_layer *)0)->au), 1 },
  { (uint16_t)offsetof(of_layer, bar0), (uint16_t)sizeof(((const of_layer *)0)->bar0), 1 },
  { (uint16_t)offsetof(of_layer, smp_src), (uint16_t)sizeof(((const of_layer *)0)->smp_src), 1 },
  { (uint16_t)offsetof(of_layer, smp), (uint16_t)sizeof(((const of_layer *)0)->smp), 1 },
  { (uint16_t)offsetof(of_layer, loop_steps), (uint16_t)sizeof(((const of_layer *)0)->loop_steps), 1 },
  { (uint16_t)offsetof(of_layer, loop_bpm), (uint16_t)sizeof(((const of_layer *)0)->loop_bpm), 1 },
  { (uint16_t)offsetof(of_layer, feel_t), (uint16_t)sizeof(((const of_layer *)0)->feel_t[0]), (uint16_t)(sizeof(((const of_layer *)0)->feel_t) / sizeof(((const of_layer *)0)->feel_t[0])) },
  { (uint16_t)offsetof(of_layer, tp_pitch), (uint16_t)sizeof(((const of_layer *)0)->tp_pitch), 1 },
  { (uint16_t)offsetof(of_layer, tp_keep), (uint16_t)sizeof(((const of_layer *)0)->tp_keep), 1 },
  { (uint16_t)offsetof(of_layer, tp_speed), (uint16_t)sizeof(((const of_layer *)0)->tp_speed), 1 },
  { (uint16_t)offsetof(of_layer, tp_rev), (uint16_t)sizeof(((const of_layer *)0)->tp_rev), 1 },
  { (uint16_t)offsetof(of_layer, tp_chop), (uint16_t)sizeof(((const of_layer *)0)->tp_chop), 1 },
  { (uint16_t)offsetof(of_layer, tp_cut), (uint16_t)sizeof(((const of_layer *)0)->tp_cut), 1 },
  { (uint16_t)offsetof(of_layer, tp_res), (uint16_t)sizeof(((const of_layer *)0)->tp_res), 1 },
  { (uint16_t)offsetof(of_layer, am_bits), (uint16_t)sizeof(((const of_layer *)0)->am_bits), 1 },
  { (uint16_t)offsetof(of_layer, am_rate), (uint16_t)sizeof(((const of_layer *)0)->am_rate), 1 },
  { (uint16_t)offsetof(of_layer, am_arp), (uint16_t)sizeof(((const of_layer *)0)->am_arp), 1 },
  { (uint16_t)offsetof(of_layer, am_slide), (uint16_t)sizeof(((const of_layer *)0)->am_slide), 1 },
  { (uint16_t)offsetof(of_layer, am_pp), (uint16_t)sizeof(((const of_layer *)0)->am_pp), 1 },
  { (uint16_t)offsetof(of_layer, am_retrig), (uint16_t)sizeof(((const of_layer *)0)->am_retrig), 1 },
  { (uint16_t)offsetof(of_layer, sp_az), (uint16_t)sizeof(((const of_layer *)0)->sp_az), 1 },
  { (uint16_t)offsetof(of_layer, sp_dist), (uint16_t)sizeof(((const of_layer *)0)->sp_dist), 1 },
  { (uint16_t)offsetof(of_layer, sp_h), (uint16_t)sizeof(((const of_layer *)0)->sp_h), 1 },
  { (uint16_t)offsetof(of_layer, sp_move), (uint16_t)sizeof(((const of_layer *)0)->sp_move), 1 },
  { (uint16_t)offsetof(of_layer, sp_bars), (uint16_t)sizeof(((const of_layer *)0)->sp_bars), 1 },
  { (uint16_t)offsetof(of_layer, sp_depth), (uint16_t)sizeof(((const of_layer *)0)->sp_depth), 1 },
  { (uint16_t)offsetof(of_layer, board_n), (uint16_t)sizeof(((const of_layer *)0)->board_n), 1 },
  { (uint16_t)offsetof(of_layer, board), (uint16_t)sizeof(((const of_layer *)0)->board[0]), (uint16_t)(sizeof(((const of_layer *)0)->board) / sizeof(((const of_layer *)0)->board[0])) },
  { (uint16_t)offsetof(of_layer, oct), (uint16_t)sizeof(((const of_layer *)0)->oct), 1 },
  { (uint16_t)offsetof(of_layer, var), (uint16_t)sizeof(((const of_layer *)0)->var), 1 },
  { (uint16_t)offsetof(of_layer, arp_on), (uint16_t)sizeof(((const of_layer *)0)->arp_on), 1 },
  { (uint16_t)offsetof(of_layer, arp_mode), (uint16_t)sizeof(((const of_layer *)0)->arp_mode), 1 },
  { (uint16_t)offsetof(of_layer, arp_rate), (uint16_t)sizeof(((const of_layer *)0)->arp_rate), 1 },
  { (uint16_t)offsetof(of_layer, arp_oct), (uint16_t)sizeof(((const of_layer *)0)->arp_oct), 1 },
  { (uint16_t)offsetof(of_layer, arp_len), (uint16_t)sizeof(((const of_layer *)0)->arp_len), 1 },
  { (uint16_t)offsetof(of_layer, gt_on), (uint16_t)sizeof(((const of_layer *)0)->gt_on), 1 },
  { (uint16_t)offsetof(of_layer, gt_rate), (uint16_t)sizeof(((const of_layer *)0)->gt_rate), 1 },
  { (uint16_t)offsetof(of_layer, gt_len), (uint16_t)sizeof(((const of_layer *)0)->gt_len), 1 },
  { (uint16_t)offsetof(of_layer, gt_pat), (uint16_t)sizeof(((const of_layer *)0)->gt_pat), 1 },
  { (uint16_t)offsetof(of_layer, gt_depth), (uint16_t)sizeof(((const of_layer *)0)->gt_depth), 1 },
  { (uint16_t)offsetof(of_layer, gt_smooth), (uint16_t)sizeof(((const of_layer *)0)->gt_smooth), 1 },
  { (uint16_t)offsetof(of_layer, tp_lstart), (uint16_t)sizeof(((const of_layer *)0)->tp_lstart), 1 },
  { (uint16_t)offsetof(of_layer, tp_llen), (uint16_t)sizeof(((const of_layer *)0)->tp_llen), 1 },
  { (uint16_t)offsetof(of_layer, lfo), (uint16_t)sizeof(((const of_layer *)0)->lfo[0]), (uint16_t)(sizeof(((const of_layer *)0)->lfo) / sizeof(((const of_layer *)0)->lfo[0])) },
  { (uint16_t)offsetof(of_layer, swing8), (uint16_t)sizeof(((const of_layer *)0)->swing8), 1 },
  { (uint16_t)offsetof(of_layer, comp), (uint16_t)sizeof(((const of_layer *)0)->comp), 1 },
  { (uint16_t)offsetof(of_layer, hum), (uint16_t)sizeof(((const of_layer *)0)->hum), 1 },
  { (uint16_t)offsetof(of_layer, trim), (uint16_t)sizeof(((const of_layer *)0)->trim), 1 },
  { (uint16_t)offsetof(of_layer, once), (uint16_t)sizeof(((const of_layer *)0)->once), 1 },
  { (uint16_t)offsetof(of_layer, rate), (uint16_t)sizeof(((const of_layer *)0)->rate), 1 },
  { (uint16_t)offsetof(of_layer, xfade), (uint16_t)sizeof(((const of_layer *)0)->xfade), 1 },
  { (uint16_t)offsetof(of_layer, ans_src), (uint16_t)sizeof(((const of_layer *)0)->ans_src), 1 },
  { (uint16_t)offsetof(of_layer, ans_mode), (uint16_t)sizeof(((const of_layer *)0)->ans_mode), 1 },
  { (uint16_t)offsetof(of_layer, ans_when), (uint16_t)sizeof(((const of_layer *)0)->ans_when), 1 },
  { (uint16_t)offsetof(of_layer, ans_len), (uint16_t)sizeof(((const of_layer *)0)->ans_len), 1 },
  { (uint16_t)offsetof(of_layer, ans_shift), (uint16_t)sizeof(((const of_layer *)0)->ans_shift), 1 },
  { (uint16_t)offsetof(of_layer, st_x), (uint16_t)sizeof(((const of_layer *)0)->st_x), 1 },
  { (uint16_t)offsetof(of_layer, st_grain), (uint16_t)sizeof(((const of_layer *)0)->st_grain), 1 },
  { (uint16_t)offsetof(of_layer, st_smooth), (uint16_t)sizeof(((const of_layer *)0)->st_smooth), 1 },
  { (uint16_t)offsetof(of_layer, st_bits), (uint16_t)sizeof(((const of_layer *)0)->st_bits), 1 },
  { (uint16_t)offsetof(of_layer, voices), (uint16_t)sizeof(((const of_layer *)0)->voices), 1 },
  { (uint16_t)offsetof(of_layer, pkind), (uint16_t)sizeof(((const of_layer *)0)->pkind), 1 },
  { (uint16_t)offsetof(of_layer, lglide_b), (uint16_t)sizeof(((const of_layer *)0)->lglide_b), 1 },
  { (uint16_t)offsetof(of_layer, tie), (uint16_t)sizeof(((const of_layer *)0)->tie), 1 },
  { (uint16_t)offsetof(of_layer, tie_set), (uint16_t)sizeof(((const of_layer *)0)->tie_set), 1 },
  { (uint16_t)offsetof(of_layer, byhand), (uint16_t)sizeof(((const of_layer *)0)->byhand), 1 },
  { (uint16_t)offsetof(of_layer, spare), (uint16_t)sizeof(((const of_layer *)0)->spare[0]), (uint16_t)(sizeof(((const of_layer *)0)->spare) / sizeof(((const of_layer *)0)->spare[0])) },
};
static const cy_field CY_H[] = {
  { (uint16_t)offsetof(of_harmony, root), (uint16_t)sizeof(((const of_harmony *)0)->root), 1 },
  { (uint16_t)offsetof(of_harmony, scale), (uint16_t)sizeof(((const of_harmony *)0)->scale), 1 },
  { (uint16_t)offsetof(of_harmony, prog), (uint16_t)sizeof(((const of_harmony *)0)->prog[0]), (uint16_t)(sizeof(((const of_harmony *)0)->prog) / sizeof(((const of_harmony *)0)->prog[0])) },
  { (uint16_t)offsetof(of_harmony, plen), (uint16_t)sizeof(((const of_harmony *)0)->plen), 1 },
  { (uint16_t)offsetof(of_harmony, user), (uint16_t)sizeof(((const of_harmony *)0)->user), 1 },
  { (uint16_t)offsetof(of_harmony, sevenths), (uint16_t)sizeof(((const of_harmony *)0)->sevenths), 1 },
  { (uint16_t)offsetof(of_harmony, meter1), (uint16_t)sizeof(((const of_harmony *)0)->meter1), 1 },
  { (uint16_t)offsetof(of_harmony, bpm), (uint16_t)sizeof(((const of_harmony *)0)->bpm), 1 },
};
static of_layer cy_before[OF_LAYERS]; static of_harmony cy_hbefore;
static int cy_wants(const of_cmdmsg *m)
{
  switch (m->type) {
  case C_NEW: case C_TMPL: case C_ARC: case C_PAT: case C_STYLE: case C_SEED_KEY: case C_SEED_PROG: case C_RESEED:
  case C_SESSION: case C_GX: case C_METER: case C_DEMO_KIT: case C_FORM: case C_NEXTSEC: case C_FREE: case C_COMPOSER:
  case C_EXPORT: case C_PLAY: case C_RATE: case C_CLK_PULSE: case C_MIDI_RAW: case C_BEND: case C_MOD: case C_AT:
  case C_EXPR: case C_SUSTAIN: case C_CUE: case C_PREVIEW: case C_WATCH: case C_ALL_OFF: case C_SOUND_OFF: case C_NOTES_OFF:
  case C_CTL_RESET:
    return 0;
  case C_NOTE_ON: case C_NOTE_OFF: case C_TAKE_NOTE: return rc_state == RQ_REC;   /* (a note into REC: a change) */
  default: return 1;
  }
}
static int cy_differs(const uint8_t *a, const uint8_t *b, const cy_field *f, int k) { a += f->off + k * f->size; b += f->off + k * f->size; for (int j = 0; j < f->size; j++) if (a[j] != b[j]) return 1; return 0; }
static void cy_put(uint8_t *d, const uint8_t *a, const cy_field *f, int k) { memcpy(d + f->off + k * f->size, a + f->off + k * f->size, f->size); }
static void cy_whole(of_layer *d, const of_layer *a) { *d = *a; d->pb = 0; d->expr_cut = 0.0f; d->sustain = 0; d->cue = 0; }
static void cy_carry(int notes)
{
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *b = &cy_before[i], *a = &S.L[i];
    if (a->role == R_INPUT || b->role == R_INPUT) continue;
    int nf = (int)(sizeof CY_LY / sizeof CY_LY[0]), any = 0;
    for (int f = 0; f < nf && !any; f++) for (int k = 0; k < CY_LY[f].n && !any; k++) any = cy_differs((const uint8_t *)a, (const uint8_t *)b, &CY_LY[f], k);
    if (!any) continue;
    for (int p = 0; p < PT_N; p++) {
      of_pat *pt = &PT[p];
      if (!pt->used || !(pt->_r & 0x80) || pt->h.style1 != S.h.style1) continue;   /* (the composer's only: one you SAVEd stays as you saved it; another style's is another band) */
      of_layer *d = &pt->L[i];
      if (d->role == R_INPUT) continue;
      if (!a->role) { if (b->role && d->role == b->role) memset(d, 0, sizeof *d); continue; }   /* deleted: gone from them all */
      if (!b->role || b->role != a->role) {              /* added (or another kind now): whole – a track of this pattern in the slot moves */
        if (d->role && d->role != b->role) {
          int j = -1; for (int q = 0; q < OF_LAYERS; q++) if (!pt->L[q].role && !S.L[q].role) { j = q; break; }
          if (j >= 0) pt->L[j] = *d;
        }
        cy_whole(d, a); continue;
      }
      if (d->role != a->role) continue;                  /* (this pattern hasn't this track: the arrangement's) */
      for (int f = 0; f < nf; f++) for (int k = 0; k < CY_LY[f].n; k++)
        if ((notes || CY_LY[f].off != offsetof(of_layer, part)) && cy_differs((const uint8_t *)a, (const uint8_t *)b, &CY_LY[f], k)) cy_put((uint8_t *)d, (const uint8_t *)a, &CY_LY[f], k);
    }
  }
  int nh = (int)(sizeof CY_H / sizeof CY_H[0]);
  for (int f = 0; f < nh; f++) for (int k = 0; k < CY_H[f].n; k++)
    if (cy_differs((const uint8_t *)&S.h, (const uint8_t *)&cy_hbefore, &CY_H[f], k))
      for (int p = 0; p < PT_N; p++) if (PT[p].used && (PT[p]._r & 0x80) && PT[p].h.style1 == S.h.style1) {
        cy_put((uint8_t *)&PT[p].h, (const uint8_t *)&S.h, &CY_H[f], k);
        if (CY_H[f].off == offsetof(of_harmony, bpm)) PT[p]._r &= (uint8_t)~PT_TEMPO;   /* (your tempo: theirs too) */
      }
}
static void apply_cmd_(const of_cmdmsg *m);
/* what changes notes by a rule – EDIT's steps, GENERATE, VARIATION, KEY, SCALE, CHORDS – is done again in every pattern
   (each section its own notes, the same change); its UNDO keeps the patterns (of_undo.h ud_kind) */
static int cy_replays(int t) { return t == C_STEP || t == C_WRITE || t == C_VAR || t == C_KEY || t == C_SCALE || t == C_PROG; }
static int cy_track_cmd(int t) { return t == C_STEP || t == C_WRITE || t == C_VAR; }
static of_session cy_live;
static void cy_replay(const of_cmdmsg *m)
{
  int li = m->layer % OF_LAYERS, role = cy_before[li].role;
  cy_live = S;
  for (int p = 0; p < PT_N; p++) {
    of_pat *pt = &PT[p];
    if (!pt->used || !(pt->_r & 0x80) || pt->h.style1 != S.h.style1) continue;
    if (cy_track_cmd(m->type) && (!role || pt->L[li].role != role)) continue;   /* (this pattern hasn't the track) */
    memcpy(S.L, pt->L, sizeof S.L); S.h = pt->h;
    apply_cmd_(m);
    memcpy(pt->L, S.L, sizeof pt->L); pt->h = S.h;
    S = cy_live;
  }
}
static void apply_cmd(const of_cmdmsg *m)
{
  int cy = 0; for (int p = 0; p < PT_N && !cy; p++) cy = PT[p].used && (PT[p]._r & 0x80);   /* (none of the composer's: nothing to carry into) */
  cy = cy && cy_wants(m);
  ud_before(m);                                          /* UNDO: the session as it was, before this changes it */
  {                                                      /* REC: how long ago you heard what you played to (3 Dec) */
    int32_t lag = m->hk ? (int32_t)((uint32_t)vibe_frames() - m->heard) : vibe_latency_out();
    rc_lag = lag >= 0 && lag <= (int32_t)(SR * 0.25f) ? lag : (vibe_latency_out() > 0 ? vibe_latency_out() : 0);   /* (a stale or odd one: the output's latency) */
  }
  if (cy) { memcpy(cy_before, S.L, sizeof cy_before); cy_hbefore = S.h; }
  ud_was_big = 0;
  apply_cmd_(m);
  if (!cy) return;
  if (cy_replays(m->type)) { cy_replay(m); publish_session(); return; }
  if (m->type == C_UNDO && ud_was_big) return;           /* (the patterns came back with it) */
  cy_carry(m->type != C_UNDO);                           /* (an UNDO whose patterns are gone: its settings, not its notes) */
}
/* FM MUTATION (27 Dec, from Makohai on the FM-1): GENERATE's new groove nudges each FM sound a little – the modulators'
   levels and decays, the feedback – so two grooves of a style don't sound the same. The carrier and the ratios stay
   (no out-of-tune surprises); a sound you pick later is the sound as it is */
static void fm_mutate(uint32_t seed)
{
  uint32_t r = seed * 2654435761u + 0x9E3779B9u;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    if (!ly->role || ly->engine != E_FM || ly->patch.engine != E_FM) continue;
    fm_patch *p = &ly->patch.p.fm;
    for (int o = 1; o < 4; o++) {
      r = r * 1664525u + 1013904223u; float a = ((float)(r >> 8) / 16777216.0f) * 2.0f - 1.0f;   /* -1 .. 1 */
      r = r * 1664525u + 1013904223u; float b = ((float)(r >> 8) / 16777216.0f) * 2.0f - 1.0f;
      p->level[o] = vd_clamp(p->level[o] * (1.0f + 0.18f * a), 0.0f, 1.0f);
      p->decay[o] = vd_clamp(p->decay[o] * (1.0f + 0.25f * b), 0.01f, 8.0f);   /* (SOUND's range) */
    }
    r = r * 1664525u + 1013904223u;
    p->feedback = vd_clamp(p->feedback + (((float)(r >> 8) / 16777216.0f) - 0.5f) * 0.12f, 0.0f, 1.0f);
  }
}
/* the band d semitones up (down: d < 0) – every note, yours too: KEY's and DRAMA's (27 Dec: one place) */
static void band_key(int d)
{
  S.h.root = (uint8_t)(((int)S.h.root + 120 + d) % 12); S.root0 = S.h.root;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *l2 = &S.L[i];
    if (!l2->role || l2->role >= R_TAKE || l2->role == R_DRUMS || l2->role == R_PERC) continue;
    for (int s2 = 0; s2 < RT_STEPS_MAX; s2++) { of_step *st = &l2->part[s2]; for (int k = 0; k < st->n && k < OF_POLY; k++) { int n2 = st->note[k] + d; st->note[k] = (uint8_t)(n2 < 0 ? 0 : n2 > 127 ? 127 : n2); } }
  }
  all_off(); publish_session(); publish_bar(((int)rc_pos() / g_bl) % OF_MAXBARS);
}
static void apply_cmd_(const of_cmdmsg *m)
{
  int li = m->layer % OF_LAYERS;
  of_layer *ly = &S.L[li];
  switch (m->type) {
  case C_UNDO: ud_cmd(m->a); break;
  case C_NOTE_ON:
    ct_note_on(li, ly->role ? tr_note(li, m->a) : m->a, m->b);   /* CATCH: the keys played during a take */
    if (ly->role && ly->role != R_INPUT && ly->role != R_AUDIO) {
      int nt = tr_note(li, m->a);
      if (arp_active(ly)) arp_hand(li, nt, m->b, 1);         /* ARP: the held keys are its chord */
      else { voice_on(li, nt, m->b / 127.0f, -1, 1); midi_note_on(li, nt, m->b / 127.0f, -1, 0); }
      rc_note_on(li, m->a, m->b);                            /* REC */
      an_hear_on(li, nt, m->b);                              /* COMPOSER ANSWERS: heard */
      if (hand_takes(li, m->f > 0.5f)) {                     /* HAND PLAY: the hand takes over (the rest of this bar + HS.rest) */
        a_hand_end[li] = a_barno + 1 + HS.rest; a_hand_layer = li; PUB.hand[li] = (uint8_t)(1 + HS.rest);
        for (int i = 0; i < pend_n; ) { if (pend[i].layer == li) pend[i] = pend[--pend_n]; else i++; }   /* and what was due goes */
        for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li && !V[i].held && V[i].note != m->a) { vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); V[i].gate = 0; }
      }
    }
    break;
  case C_NOTE_OFF: { int nt = tr_note(li, m->a); ct_note_off(ly->role ? nt : m->a); arp_hand(li, nt, 0, 0); voice_off(li, nt); midi_note_off(li, nt); rc_note_off(li, m->a); an_hear_off(li, nt); break; }
  case C_PARAM: {                                        /* a field of the layer: a | b<<8 = offset | type<<12 */
    int off = m->a | ((m->b & 0x0F) << 8), ty = m->b >> 4;
    if (!ly->role || off < 0 || off + 4 > (int)sizeof(of_layer)) break;
    uint8_t *f = (uint8_t *)ly + off;
    int was_oct = ly->oct, was_arp = ly->arp_on, was_gt = ly->gt_on;
    if (ty == 0) { float v = m->f; memcpy(f, &v, 4); }
    else if (ty == 1) *f = (uint8_t)(int)m->f;
    else if (ty == 2) *(int8_t *)f = (int8_t)(int)m->f;
    else if (ty == 3) { uint16_t v = (uint16_t)(int)m->f; memcpy(f, &v, 2); }
    if ((ly->arp_on && !was_arp) || (ly->gt_on && !was_gt)) arp_layer_defaults(ly);   /* switched on: what was never set gets a start */
    if (ly->oct != was_oct || ly->arp_on != was_arp) {    /* the held notes were the old ones: let them go */
      for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { V[i].held = 0; vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); V[i].gate = 0; }
      ARP[li].hn = 0; ARP[li].pn = 0;
    }
    if (off == (int)offsetof(of_layer, board_n) || off >= (int)offsetof(of_layer, board)) { }
    if (off == (int)offsetof(of_layer, tie)) ly->tie_set = 1;   /* (TIE set by you: GENERATE leaves it) */
    break; }
  case C_WATCH: wl_layer = (int8_t)(m->a < OF_LAYERS ? m->a : -1); break;
  case C_VAR:                                            /* VARIATION: other notes from the same sound, from the next bar */
    if (ly->role && ly->role != R_TAKE && ly->role != R_INPUT && ly->role != R_AUDIO) { ly->var = m->a; a_dirty[li] = 2; }
    break;
  case C_LEVEL: ly->level = vd_clamp(m->f, 0.0f, 1.0f); PUB.level[li] = ly->level; midi_cc(li, 7, ly->level); break;
  case C_PAN:   ly->pan = vd_clamp(m->f, -1.0f, 1.0f); PUB.pan[li] = ly->pan; ly->sp_az = ly->pan * 90.0f; PUB.spb_az[li] = ly->sp_az; midi_cc(li, 10, (ly->pan + 1.0f) * 0.5f); break;
  case C_PUMP:  ly->pump = vd_clamp(m->f, 0.0f, 1.0f); PUB.pump[li] = ly->pump; midi_cc(li, 17, ly->pump); break;
  case C_SUSTAIN:
    ly->sustain = m->a;
    if (!m->a) for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li && V[i].sus) { V[i].sus = 0; vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); }
    midi_play_cc(li, 64, m->a ? 1.0f : 0.0f);
    break;
  case C_EXPR: ly->expr_cut = 1.0f - vd_clamp(m->f, 0.0f, 1.0f); midi_play_cc(li, 11, m->f); break;
  case C_TAPE:                                           /* a TAPE setting: a = which */
    if (ly->role != R_AUDIO) break;
    switch (m->a) {
    case 0: ly->tp_pitch = (int8_t)vd_clamp(m->f, -24.0f, 24.0f); break;
    case 1: ly->tp_keep = m->f > 0.5f; break;
    case 2: ly->tp_speed = (int8_t)vd_clamp(m->f, -1.0f, 1.0f); break;
    case 3: ly->tp_rev = m->f > 0.5f; break;
    case 4: ly->tp_chop = (uint8_t)vd_clamp(m->f, 0.0f, 3.0f); break;
    case 5: ly->tp_cut = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 6: ly->tp_res = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 7: ly->st_x = (int8_t)vd_clamp(m->f, -2.0f, 6.0f); break;
    case 8: ly->st_grain = (uint8_t)vd_clamp(m->f, 5.0f, 80.0f); break;
    case 9: ly->st_smooth = (uint8_t)vd_clamp(m->f, 0.0f, 100.0f); break;
    case 10: ly->st_bits = (uint8_t)vd_clamp(m->f, 0.0f, 2.0f); break;
    default: break;
    }
    break;
  case C_TB_CLEAR: ly->board_n = 0; break;
  case C_TB_PUT:
    if (m->a < OF_PEDALS) { of_pedal_cfg *p = &ly->board[m->a]; p->type = m->b & 0x7F; p->on = (m->b & 0x80) != 0; if (m->a >= ly->board_n) ly->board_n = (uint8_t)(m->a + 1); }
    if (!ly->pb && ly->role != R_INPUT) ly->pb = (uint8_t)pb_alloc();   /* FX: any layer gets a board's state when it gets a pedal */
    break;
  case C_TB_PARAM:
    if (m->a < OF_PEDALS && m->b < 4) ly->board[m->a].p[m->b] = vd_clamp(m->f, 0.0f, 1.0f);
    else if (m->a < OF_PEDALS && m->b == 10) ly->board[m->a].on = m->f > 0.5f;
    else if (m->a < OF_PEDALS && m->b == 11) ly->board[m->a].mode = m->f > 0.5f;
    break;
  case C_TRACKER:
    if (ly->engine != E_SAMPLE) break;
    switch (m->a) {
    case 0: ly->am_bits = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 1: ly->am_rate = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 2: ly->am_arp = (uint8_t)vd_clamp(m->f, 0.0f, 4.0f); break;
    case 3: ly->am_slide = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 4: ly->am_pp = m->f > 0.5f; break;
    case 5: ly->am_retrig = (uint8_t)vd_clamp(m->f, 0.0f, 2.0f); break;
    case 6: ly->tp_rev = m->f > 0.5f; break;           /* REVERSE (a sample's: the same byte as TAPE's) */
    default: break;
    }
    break;
  case C_FORM: {
    if (S.form == FORM_CUSTOM && !S.own_n && S.nsec) { S.own_n = S.nsec; memcpy(S.own_type, S.sec_type, 16); memcpy(S.own_len, S.sec_len, 16); }   /* a session from before: keep its sections */
    if (pt_mode != PT_FREE) pt_free();                   /* a song form is the composer's: the patterns let go */
    uint32_t r = S.seed ^ (S.cycles * 2654435761u) ^ 0xF0F0u;
    if (S.form == FORM_LOOP) { memcpy(S.progs[0], S.h.prog, OF_BARS); memcpy(S.pcx[0], S.hx, OF_BARS); memcpy(S.pcq[0], S.hq, OF_BARS); S.root0 = S.h.root; }
    song_plan(m->a % FORM_COUNT, &r);
    if (S.nsec > 1 && S.sec_type[0] == SC_INTRO) S.sec = 1;   /* a band already playing skips the intro */
    if (S.form == FORM_LOOP) { if (!S.h.user) prog_take(0); S.h.root = S.root0; for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE && S.L[i].role != R_DRUMS && S.L[i].role != R_PERC && S.L[i].comp == LC_AUTO) gen_layer(i); sec_bright = 0.0f; }
    else { song_harmony(); pt_from_form(a_playing); }    /* the form as the composer's patterns in a sequence */
    publish_session(); publish_song();
    break; }
  case C_ARC: {                                          /* ARC (23 Nov): a = 0 the song on with SHAPE f (COMPOSE A SONG), 1 SHAPE, 2 LENGTH, 3 PEAK, 4 KEY CHANGE */
    uint32_t r = S.seed ^ (S.cycles * 2654435761u) ^ 0xA5C3u;
    int v = (int)(m->f + 0.5f);
    if (m->a == 0 || m->a == 1) {
      int form = v % FORM_COUNT;
      if (form == FORM_LOOP || form == FORM_CUSTOM) form = FORM_AUTO;
      if (form == FORM_AUTO) {                           /* (AUTO: by the band's energy and mood, as the composer always picked) */
        float e = 0.5f, mo = 0.5f;
        for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_DRUMS) { e = S.L[i].feel[F_ENERGY]; mo = S.L[i].feel[F_MOOD]; }
        form = e > 0.62f ? FORM_CLUB : e < 0.38f ? FORM_AMBIENT : (mo > 0.5f ? FORM_POP : FORM_HIPHOP);
      }
      if (m->a == 0) { S.arc_on = 1; S.arc_len = 0; S.arc_peak = 50;   /* (LENGTH SHORT, 10 Dec: longer gets boring) */ S.keychg = 1; S.composer = CM_EVOLVES; }
      if (!S.arc_on) break;
      if (pt_mode != PT_FREE) pt_free();
      if (S.form == FORM_LOOP) { memcpy(S.progs[0], S.h.prog, OF_BARS); memcpy(S.pcx[0], S.hx, OF_BARS); memcpy(S.pcq[0], S.hq, OF_BARS); S.root0 = S.h.root; }
      song_plan(form, &r);
      song_harmony(); pt_from_form(a_playing);
    } else if (S.arc_on) {
      if (m->a == 2) {                                   /* LENGTH: the same song, its sections longer or shorter – the chords and where it is kept */
        S.arc_len = (uint8_t)(v < 0 ? 0 : v > 2 ? 2 : v);
        uint8_t pg[2][OF_BARS], px[2][OF_BARS], pq[2][OF_BARS]; memcpy(pg, S.progs[1], sizeof pg); memcpy(px, S.pcx[1], sizeof px); memcpy(pq, S.pcq[1], sizeof pq);
        int ks = pt_form_kept ? pt_form.sec : S.sec, f = pt_form_kept ? pt_form.form : S.form;
        if (pt_mode != PT_FREE) pt_free();
        song_plan(f, &r);
        memcpy(S.progs[1], pg, sizeof pg); memcpy(S.pcx[1], px, sizeof px); memcpy(S.pcq[1], pq, sizeof pq);
        S.sec = (uint8_t)(S.nsec ? ks % S.nsec : 0);
        song_harmony(); pt_from_form(a_playing);
      }
      else if (m->a == 3) S.arc_peak = (uint8_t)(v < 1 ? 1 : v > 100 ? 100 : v);
      else if (m->a == 4) {                              /* KEY CHANGE: the last chorus a tone up – the sequence written again with it */
        int kc = v ? 1 : 0, ks = pt_form_kept ? pt_form.sec : S.sec, f = pt_form_kept ? pt_form.form : S.form;
        uint8_t pg[2][OF_BARS], px[2][OF_BARS], pq[2][OF_BARS];
        if (pt_mode != PT_FREE) pt_free();
        memcpy(pg, S.progs[1], sizeof pg); memcpy(px, S.pcx[1], sizeof px); memcpy(pq, S.pcq[1], sizeof pq);
        S.keychg = (uint8_t)kc; song_plan(f, &r); S.keychg = (uint8_t)kc;
        memcpy(S.progs[1], pg, sizeof pg); memcpy(S.pcx[1], px, sizeof px); memcpy(S.pcq[1], pq, sizeof pq);
        S.sec = (uint8_t)(S.nsec ? ks % S.nsec : 0);
        song_harmony(); pt_from_form(a_playing);
      }
    }
    publish_session(); publish_song();
    break; }
  case C_PATCH: {                                        /* a sound put back as it was (SV_BACK), f = its number */
    if (!ly->role || ly->role >= R_TAKE) break;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { vd_env_gate(&V[i].amp, 0); V[i].gate = 0; }
    VIBE_ACQUIRE();
    ly->patch = SV_BACK; ly->engine = ly->patch.engine; ly->preset = (uint16_t)m->f;
    leslie_set(ly, snd_ok((int)m->f) && (snd_roles((int)m->f) & RB_LESLIE) && ly->engine == snd_patch((int)m->f)->engine);
    inst_to_patterns(li);
    publish_session();
    break; }
  case C_PRESET: {                                       /* another sound for a played layer: f = the sound (snd_*) */
    int c = (int)m->f;
    if (!ly->role || ly->role > R_TAKE || !snd_ok(c)) break;   /* (a take too, 24 Nov; a sampled instrument may go back to a synth) */
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { vd_env_gate(&V[i].amp, 0); V[i].gate = 0; }
    if ((snd_patch(c)->engine == E_DRUM) != (ly->role == R_DRUMS || ly->role == R_PERC)) break;
    VIBE_ACQUIRE();
    ly->preset = (uint16_t)c; ly->patch = *snd_patch(c); ly->engine = ly->patch.engine;   /* (a sound of your own: SAVE wrote it before) */
    leslie_set(ly, (snd_roles(c) & RB_LESLIE) != 0);      /* GOSPEL ORGAN: its Leslie on the LFOs; another sound: gone again */
    for (int k = 0; k < 2; k++) if (ly->lfo[k].dest == LFD_SOUND && (ly->lfo[k].pid >> 8) != ly->engine) ly->lfo[k].dest = LFD_NONE;   /* its setting is gone */
    inst_to_patterns(li);
    publish_session();
    break; }
  case C_SPACE:                                          /* Siren Space: a = which, f = the value */
    switch (m->a) {
    case 0: { float a = m->f; while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; ly->sp_az = a;
              ly->pan = vd_clamp(vd_sin(a / 360.0f), -1.0f, 1.0f); PUB.pan[li] = ly->pan; break; }
    case 1: ly->sp_dist = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 2: ly->sp_h = vd_clamp(m->f, -1.0f, 1.0f); break;
    case 3: ly->sp_move = (uint8_t)((int)m->f % MV_COUNT); break;
    case 4: ly->sp_bars = (uint8_t)vd_clamp(m->f, 0.0f, 7.0f); break;
    case 5: ly->sp_depth = vd_clamp(m->f, 0.0f, 1.0f); break;
    case 6: ly->width = vd_clamp(m->f, 0.0f, 1.0f); break;
    default: break;
    }
    PUB.spb_az[li] = ly->sp_az; PUB.spb_dist[li] = ly->sp_dist; PUB.spb_h[li] = ly->sp_h; PUB.spb_depth[li] = ly->sp_depth;
    PUB.spb_move[li] = ly->sp_move; PUB.spb_bars[li] = ly->sp_bars; PUB.width[li] = ly->width;
    break;
  case C_NEXTSEC:
    if (pt_mode == PT_SONG && SG.n) { int q = sg_next_used((sg_slot + 1) % SG.n); if (q >= 0) { sg_slot = (uint8_t)q; sg_rep = 0; pt_cue = (int8_t)SG.s[q].pat; pt_publish(); } }   /* the sequence: the next pattern from the next bar */
    else if (S.form != FORM_LOOP) S.jump = 1;
    break;
  case C_KEYCHG: S.keychg = m->a; break;
  case C_ONCE: ly->once = m->a; if (!ly->once) a_once_at[li] = -1; PUB.once[li] = ly->once; break;
  case C_METER: {                                        /* METER: a = MT_*; the composer's parts written again on it */
    all_off(); pend_n = 0; midi_all_off(); rc_stop();
    mt_apply(m->a);
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE && S.L[i].comp == LC_AUTO) gen_layer(i);
    { int mode = pt_mode;
      if (mode != PT_FREE) pt_free();                    /* (the groove's own form back, not a pattern's stand-in) */
      if (S.form != FORM_LOOP && S.nsec) { pt_reset(0); song_harmony(); pt_from_form(a_playing); }   /* the composer's sequence, written again on the METER */
      else if (mode == PT_SONG && SG.n) pt_cmd(PO_SONG, 0, 0.0f, a_playing); }
    a_pos = 0.0; a_next = 0; a_started = 0; a_paused = 0; pt_off = 0;
    for (int i = 0; i < OF_LAYERS; i++) a_dirty[i] = 0;
    publish_session(); publish_bar(0);
    break; }
  case C_RATE:                                           /* PLAYS: the part's grid (RT_*), its steps moved onto it */
    if (!ly->role || ly->role >= R_TAKE) break;
    rt_convert(ly, m->a % RT_COUNT);
    for (int k = 0; k < PT_N; k++) if (PT[k].used && PT[k].L[li].role == ly->role) rt_convert(&PT[k].L[li], m->a % RT_COUNT);   /* (the layer's grid in every pattern) */
    memset(rc_new, 0, sizeof rc_new); publish_bar(0);
    break;
  case C_FIRE: if (ly->role && ly->once) { a_once_pend[li] = 1; PUB.once_on[li] = 2; } break;   /* from the next bar */
  case C_TRIM: if (ly->role == R_AUDIO && !ly->smp_src) { uint32_t v = (uint32_t)(m->f > 0.0f ? m->f : 0.0f); memcpy(ly->trim + (m->a ? 4 : 0), &v, 4); } break;
  case C_LCOMP:
    if (!ly->role || ly->role >= R_TAKE) break;
    ly->comp = (uint8_t)(m->a % LC_COUNT);
    if (ly->comp == LC_ANSWER) {                         /* it waits for you: its part empty, set to listen */
      for (int s2 = 0; s2 < RT_STEPS_MAX; s2++) { ly->part[s2].n = 0; ly->part[s2].hand = 0; ly->part[s2].roll = 0; }
      ly->bars = 16; an_from[li] = -1; an_call0[li] = -1;
      if (!ly->ans_len) { ly->ans_len = 2; ly->ans_src = 255; }
    }
    break;
  case C_ANSWER:                                          /* a = which (0 source, 1 mode, 2 when, 3 length, 4 shift), f = the value */
    if (!ly->role) break;
    switch (m->a) {
    case 0: ly->ans_src = (uint8_t)(int)m->f; break;
    case 1: ly->ans_mode = (uint8_t)((int)m->f % AM2_COUNT); break;
    case 2: ly->ans_when = (uint8_t)((int)m->f & 1); break;
    case 3: ly->ans_len = (uint8_t)(int)m->f; break;
    default: ly->ans_shift = (int8_t)(int)m->f; break;
    }
    an_from[li] = -1; an_call0[li] = -1;
    break;
  case C_WRITE: {                                        /* WRITE (SEQ): the layer; a = the bar (255 all), b = 0, f = busy 0..10 (11 as it is) | height+2 << 4 | keep yours << 8 */
    int slc = ly->role == R_TAKE && ly->engine == E_SAMPLE && ly->patch.p.sm.mode == SM_SLICE;   /* (SLICES: chopped anew – 2 Dec) */
    if (!ly->role || (ly->role >= R_TAKE && !slc)) break;
    int pk = (int)m->f, busy = pk & 15, oct = ((pk >> 4) & 7) - 2, keep = (pk >> 8) & 1;
    if (slc) {
      int all = m->a == 255, bar = all ? 0 : m->a % OF_MAXBARS;
      { int kl = rc_layer; rc_layer = (int8_t)li; rc_snapshot(); rc_layer = (int8_t)kl; }   /* UNDO takes it back */
      static of_step sv[RT_STEPS_MAX]; memcpy(sv, ly->part, sizeof sv);
      float d0 = ly->feel[F_DENSITY]; if (busy <= 10) ly->feel[F_DENSITY] = busy * 0.1f;
      { static uint32_t wn; uint32_t t = ly->seed ^ (++wn * 0x9E3779B9u) ^ (uint32_t)a_next; ly->seed = of_rng(&t); }
      slice_gen(li); ly->feel[F_DENSITY] = d0;
      if (!all) for (int s = 0; s < RT_STEPS_MAX; s++) if (s < bar * OF_STEPS || s >= (bar + 1) * OF_STEPS) ly->part[s] = sv[s];
      (void)keep; (void)oct;
      memset(rc_new, 0, sizeof rc_new); rc_publish(); publish_bar(0); publish_session();
      break;
    }
    int drum = ly->role == R_DRUMS || ly->role == R_PERC, all = m->a == 255, bar = all ? 0 : m->a % OF_MAXBARS;
    if (!all && bar >= layer_bars(ly)) break;
    { int kl = rc_layer; rc_layer = (int8_t)li; rc_snapshot(); rc_layer = (int8_t)kl; }   /* UNDO takes it back */
    int spb = ly_spb(ly), s0 = all ? 0 : bar * spb, s1 = all ? RT_STEPS_MAX : s0 + spb;   /* (the layer's own grid, in its METER) */
    if (s1 > RT_STEPS_MAX) s1 = RT_STEPS_MAX;
    for (int s = s0; s < s1; s++) { of_step *st = &ly->part[s]; if (!keep || !st->n) st->hand = 0; if (!st->n) st->roll = 0; }   /* yours stay (KEEP); a cleared step is free again */
    float d0 = ly->feel[F_DENSITY];
    if (busy <= 10) ly->feel[F_DENSITY] = busy * 0.1f;
    { static uint32_t wn; uint32_t t = ly->seed ^ (++wn * 0x9E3779B9u) ^ (uint32_t)a_next; ly->seed = of_rng(&t); }   /* a new take every time */
    uint32_t r = ly->seed * 2654435761u + S.seed;
    if (all) { gen_layer(li); band_fit_all(); }
    else if (ly->role == R_LEAD) {                        /* the lead writes in phrases: the other bars put back */
      static of_step sv[RT_STEPS_MAX];
      memcpy(sv, ly->part, sizeof sv);
      gen_layer(li);
      for (int s = 0; s < RT_STEPS_MAX; s++) if (s < s0 || s >= s1) ly->part[s] = sv[s];
    } else gen_bar(li, bar, &r);
    ly->feel[F_DENSITY] = d0;
    if (oct && !drum) { if (all) s1 = layer_bars(ly) * ly_spb(ly); if (s1 > RT_STEPS_MAX) s1 = RT_STEPS_MAX; for (int s = s0; s < s1; s++) { of_step *st = &ly->part[s]; if (st->hand) continue; for (int k = 0; k < st->n && k < OF_POLY; k++) { int n = st->note[k] + oct * 12; st->note[k] = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n); } } }
    memset(rc_new, 0, sizeof rc_new); rc_publish(); publish_bar(0);
    break; }
  case C_COMPOSER: S.composer = (uint8_t)(m->a % CM_COUNT); PUB.composer = S.composer; break;
  case C_DEMO_KIT: {                                     /* THE DEMO: every pattern of style a gets its style's drum kit b */
    int b = m->b % N_PRESET;
    for (int k = 0; k < PT_N; k++) if (PT[k].used && PT[k].h.style1 == m->a)
      for (int i = 0; i < OF_LAYERS; i++) { of_layer *d = &PT[k].L[i]; if (d->role == R_DRUMS && d->patch.engine == E_DRUM) { d->preset = (uint16_t)b; d->patch = PRESET[b].patch; d->engine = d->patch.engine; } }
    if (S.h.style1 == m->a)
      for (int i = 0; i < OF_LAYERS; i++) { of_layer *d = &S.L[i]; if (d->role == R_DRUMS && d->patch.engine == E_DRUM) { d->preset = (uint16_t)b; d->patch = PRESET[b].patch; d->engine = d->patch.engine; } }
    break; }
  case C_MASTER: S.mvol = (uint8_t)(m->a > 200 ? 200 : m->a); PUB.mvol = S.mvol; break;   /* the GROOVE's volume: the whole mix */
  case C_RESAMPLE:
    if (m->a == 0) { RS.state = RS_IDLE; break; }
    rs_arm(m->a, m->b);
    if (!a_host_led && !a_playing) { a_playing = 1; a_pos = 0.0; a_next = 0; a_started = 0; }
    break;
  case C_CUE: ly->cue = m->a; PUB.cue[li] = m->a; break;
  case C_BEND: a_bend[li] = vd_clamp(m->f, -24.99f, 24.99f);   /* in semitones (the channel's RPN 0 range applied) */
    if (midi_out_on(li)) { int b = (int)(vd_clamp(a_bend[li] / 2.0f, -1.0f, 1.0f) * 8191.0f) + 8192;   /* out at +-2 */ if (b > 16383) b = 16383; if (b < 0) b = 0; vibe_midi_send((uint8_t)(0xE0 | (MS.lay_ch[li] & 15)), (uint8_t)(b & 127), (uint8_t)(b >> 7)); }
    break;
  case C_MOD: a_mod[li] = vd_clamp(m->f, 0.0f, 1.0f); midi_play_cc(li, 1, a_mod[li]); break;
  case C_AT: a_at[li] = vd_clamp(m->f, 0.0f, 1.0f);
    if (midi_out_on(li)) vibe_midi_send((uint8_t)(0xD0 | (MS.lay_ch[li] & 15)), (uint8_t)(a_at[li] * 127.0f), 0);
    break;
  case C_SEND: if (m->a == 0) { ly->rev = vd_clamp(m->f, 0.0f, 1.0f); PUB.rev[li] = ly->rev; } else { ly->dly = vd_clamp(m->f, 0.0f, 1.0f); PUB.dly[li] = ly->dly; } break;
  case C_CTL_RESET:                                      /* CC 121: the controllers back, the bend range kept */
    a_bend[li] = 0.0f; a_mod[li] = 0.0f; a_at[li] = 0.0f; ly->expr_cut = 0.0f;
    if (ly->sustain) { ly->sustain = 0; for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li && V[i].sus) { V[i].sus = 0; vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); } }
    break;
  case C_SOUND_OFF:                                      /* CC 120: silent at once */
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) V[i].active = 0;
    break;
  case C_NOTES_OFF:                                      /* CC 123: every held note let go (the sustain pedal too) */
    ly->sustain = 0;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li && (V[i].held || V[i].sus)) { V[i].held = 0; V[i].sus = 0; vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); midi_note_off(li, V[i].note); }
    break;
  case C_MIDI_RAW: if (MS.thru) vibe_midi_send(m->a, m->b, (uint8_t)m->f); break;
  case C_CLK_PULSE: {
    int leads = MS.clock_src == CK_CLKIN || (MS.clock_src == CK_AUTO && !a_host_prev);
    int fresh = clk_pulse(m->f);
    if (leads && clk_arm) {                              /* START = PLAY: this pulse is bar 1 */
      clk_arm = 0; clk_count = 0; clk_base = 0.0;
      a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play();
      break;
    }
    if (fresh) {
      clk_base = 0.0;
      if (!leads) break;
      if (MC.start == CS_PULSES && MC.first == CF_BAR1) { a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); }
      else clk_base = a_pos;                             /* KEEP: the pulses go on from where the band is */
      break;
    }
    if (!leads || (MC.start == CS_PLAY && !a_playing)) break;
    /* the phase: where the pulses say the band is */
    double want = clk_base + (double)clk_count * 4.0 / clk_ppq() * clk_mul();
    want -= (double)OF_CYCLE * (double)(int64_t)(want / OF_CYCLE);
    double err = want - a_pos;
    if (err > OF_CYCLE / 2) err -= OF_CYCLE;
    if (err < -OF_CYCLE / 2) err += OF_CYCLE;
    if (err > -2.0 && err < 2.0) a_pos += err * 0.5;
    else { a_pos = want; a_next = (int)want + (want > (int)want ? 1 : 0); }
    break; }
  case C_FEEL:
    if (m->a == F_COUNT) { ly->hum = (uint8_t)(vd_clamp(m->f, 0.0f, 1.0f) * 100.0f + 0.5f); PUB.hum[li] = ly->hum; break; }   /* HUMANIZE: at once */
    if (m->a < F_COUNT) {
      /* not at once: shaping controls change at the next bar line, the sound ones glide there */
      float v = vd_clamp(m->f, 0.0f, 1.0f);
      ly->feel_t[m->a] = v; ly->feel_pend |= (uint8_t)(1u << m->a); PUB.feel_to[li][m->a] = v;
      if (m->a == F_ENERGY) { PUB.energy[li] = v; midi_cc(li, 16, v); }
      if (!a_playing) {                                  /* stopped: no bar line to wait for – now (the part written again as a bar line would) */
        int f = m->a; ly->feel[f] = v; ly->feel_pend &= (uint8_t)~(1u << f);
        if (f != F_BRIGHT && f != F_GROOVE && f != F_SWING && ly->comp == LC_AUTO && ly->role && ly->role < R_TAKE) gen_layer(li);   /* (6 Dec: in a pattern too – it shows NOT SAVED) */
        publish_session();
      }
    }
    break;
  case C_MUTE:  ly->mute = m->a; PUB.mute[li] = m->a; break;
  case C_SOLO:  ly->solo = m->a; PUB.solo[li] = m->a; break;
  case C_PLAY:                                           /* a = 0 pause, 1 play (on from a pause, else from the top), 2 back to the top */
    if (m->a == 2) {
      a_paused = 0; a_cin = 0;
      if (pt_mode == PT_FREE && S.form != FORM_LOOP && S.nsec) { S.sec = 0; S.sec_bar = 0; song_harmony(); }   /* (the form from its first section) */
      if (pt_mode == PT_SONG && SG.n) { pt_loc_slot = (int8_t)(sg_next_used(sg_start % SG.n) < 0 ? 0 : sg_next_used(sg_start % SG.n)); pt_loc_off = 0; pt_loc_hold = 0;
        if (!a_playing) { a_pos = 0.0; a_next = 0; pt_locate_at(0, 0); a_paused = 1; publish_session(); } }
      else if (a_playing) { a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); }
      pt_publish();
    } else if (m->a == 3) {                              /* (3: four clicks, then from the top – THE DEMO) */
      if (!a_playing) { a_cin = 5; a_cin_s = 0.0; }
    } else if (m->a == 4 || m->a == 6) {                 /* (4: b bars of clicks, then as PLAY; 6: PLAY held – it runs already: back to where it began, then the same) */
      if (m->a == 6 && a_playing) { a_playing = 0; all_off(); pend_n = 0; midi_all_off(); a_pos = a_pos0; a_next = a_next0; a_paused = a_paused0; }
      if (!a_playing) { a_cin = 100; a_cin_s = 0.0; a_cn = (m->b == 2 ? 2 : 1) * g_bl; clk_arm = 0; }
    } else if (m->a == 5) {                              /* (5: PLAY held during the clicks: at once) */
      if (a_cin == 100) a_cn = 0, a_cin_s = 0.0;
    } else {
      int was = a_playing;
      if (m->a && !was) { a_cin = 0; a_paused0 = a_paused; a_pos0 = a_paused ? a_pos : 0.0; a_next0 = a_paused ? a_next : 0; }
      a_playing = m->a;
      if (!a_playing) a_cin = 0;                           /* (14 Dec: STOP during THE DEMO's four clicks stops them – the band no longer comes in after) */
      if (!a_playing) { all_off(); pend_n = 0; midi_all_off(); clk_arm = 0; if (was) a_paused = 1; }
      else if (a_paused) { a_paused = 0; clk_arm = MC.start == CS_PLAY && clk_alive(); }   /* on from where it stopped */
      else { a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); clk_arm = MC.start == CS_PLAY && clk_alive(); }   /* (START = PLAY: on the next pulse) */
    }
    VIBE_RELEASE(); PUB.paused = a_paused;
    break;
  case C_NEW: {
    groove_clean();                                      /* a new groove: nothing of the old one goes on (its patterns hold its band) */
    uint32_t seed = (uint32_t)m->a << 24 ^ (uint32_t)m->b << 16 ^ (S.seed * 1103515245u + 12345u);
    comp_new(seed);
    fm_mutate(seed);                                     /* (27 Dec: its FM sounds a little its own) */
    band_fit_all();                                      /* (the band listens: of_band.h) */
    song_new(seed);
    pt_from_form(0);                                     /* the form as the composer's patterns in a sequence */
    memset(S.name, 0, sizeof S.name);                    /* (a new groove: no name until it gets one) */
    au_gc();
    a_pos = 0.0; a_next = 0; a_started = 0; a_paused = 0;
    ud_init();                                           /* (UNDO: the steps before were another groove's) */
    publish_session(); publish_bar(0);
    break; }
  case C_KEY: band_key(m->a ? 1 : -1); break;           /* KEY (the TEMPO page): the band a semitone up / down – every note, yours too */
  case C_SCALE: {                                       /* SCALE (the KEY page, 23 Nov): a = S_*; every note moves to the new scale's same step, yours too */
    int o = S.h.scale % S_COUNT, nw = m->a % S_COUNT;
    if (o == nw) break;
    for (int i = 0; i < OF_LAYERS; i++) {
      of_layer *l2 = &S.L[i];
      if (!l2->role || l2->role >= R_TAKE || l2->role == R_DRUMS || l2->role == R_PERC) continue;
      for (int s2 = 0; s2 < RT_STEPS_MAX; s2++) { of_step *st = &l2->part[s2]; for (int k = 0; k < st->n && k < OF_POLY; k++) {
        int r = ((st->note[k] - S.h.root) % 12 + 12) % 12;
        for (int d = 0; d < 7; d++) if (SCALE[o][d] == r) { int n2 = st->note[k] + SCALE[nw][d] - SCALE[o][d]; st->note[k] = (uint8_t)(n2 < 0 ? 0 : n2 > 127 ? 127 : n2); break; }   /* (a note outside the old scale stays) */
      } }
    }
    S.h.scale = (uint8_t)nw;
    all_off(); publish_session(); publish_bar(((int)rc_pos() / g_bl) % OF_MAXBARS);
    break; }
  case C_GNAME: if (m->a < 13) { S.name[m->a] = (char)m->b; S.name[13] = 0; } publish_session(); break;   /* the groove's name, a letter at a time (0 ends it) */
  case C_EXPORT: xp_start(m->a); break;
  case C_DF: df_cmd(m->a, m->b, SR * 60.0f / (S.h.bpm > 20.0f ? S.h.bpm : 120.0f) / 4.0f, li, m->f); break;   /* DROP / FILL (of_dropfill.h) */               /* EXPORT: a pass from the top (of_export.h), 255 = stop */
  case C_TMPL: {                                        /* NEW SONG: the session from the template in TPL (of_style.h) */
    VIBE_ACQUIRE();
    S.free = 0;                                          /* (an empty groove turns FREE on after) */
    if (m->f < 0.5f) groove_clean();                     /* nothing of the old groove (saved first; f 1: the demo's maker) – 24 Nov: a NEW SONG kept its patterns, and
                                                            TIMELINE played the old groove's song */
    uint32_t seed = (uint32_t)m->a << 24 ^ (uint32_t)m->b << 16 ^ (S.seed * 1103515245u + 12345u);
    static uint8_t kc[16][8]; memcpy(kc, S.ptc, sizeof kc);   /* (the patterns kept – the demo's maker – keep their chords' colour too:
                                                            it lives in S, and a new song cleared it; 25 Nov, THE DEMO's jazz) */
    comp_tmpl(seed);
    if (m->f >= 0.5f) memcpy(S.ptc, kc, sizeof kc);
    band_fit_all();                                      /* (the band listens: of_band.h) */
    pt_from_form(0);                                     /* the form as the composer's patterns in a sequence */
    memset(S.name, 0, sizeof S.name);                    /* (a new groove: no name until it gets one) */
    au_gc();
    a_pos = 0.0; a_next = 0; a_started = 0; a_paused = 0;
    ud_init();                                           /* (UNDO: the steps before were another groove's) */
    publish_session(); publish_bar(0);
    break; }
  case C_REC:                                            /* REC on the SEQ page: a = RO_*, the layer */
    if (m->a == RO_START) rc_start(li, m->b);
    else if (m->a == RO_STOP) rc_stop();
    else if (m->a == RO_UNDO && rc_undo_ok && (rc_layer == li || rc_layer < 0)) { memcpy(ly->part, rc_undo, sizeof rc_undo); ly->bars = rc_undo_bars; rc_undo_ok = 0; memset(rc_new, 0, sizeof rc_new); rc_publish(); }
    else if (m->a == RO_CLEAR && ly->role && ly->role != R_INPUT && ly->role != R_AUDIO) { if (rc_layer != li) { int keep = rc_layer; rc_layer = (int8_t)li; rc_snapshot(); rc_layer = (int8_t)keep; } rc_clear_part(ly, layer_bars(ly)); rc_publish(); }
    publish_bar(0);
    break;
  case C_STEP: {                                         /* SEQ: a step set or cleared by hand; a = the step, f = note | vel << 8 | len << 16 */
    if (!ly->role || ly->role == R_INPUT || (ly->role == R_AUDIO && ly->byhand != 2)) break;   /* (a sample lane ON STEPS: its steps) */
    if (ly->comp == LC_AUTO) ly->comp = LC_REQUEST;      /* (edited by hand: yours – EVOLVE leaves it, GENERATE gives it back) */
    if (m->b == SO_COPY || m->b == SO_CLRBAR) {          /* a whole bar: a = the bar, f = where it goes (COPY) */
      int spb = ly_spb(ly), from = m->a * spb, to = (int)m->f * spb;
      for (int k = 0; k < spb; k++) {
        if (from + k >= RT_STEPS_MAX || (m->b == SO_COPY && to + k >= RT_STEPS_MAX)) break;
        if (m->b == SO_COPY) ly->part[to + k] = ly->part[from + k]; else { ly->part[from + k].n = 0; ly->part[from + k].roll = 0; }
        ly->part[(m->b == SO_COPY ? to : from) + k].hand = 1;
      }
      break;
    }
    of_step *st = &ly->part[m->a % (OF_STEPS * OF_MAXBARS)];
    if (m->b == SO_ADD) {                                 /* a note into the step (drums: one more instrument) */
      int v = (int)m->f, nt = v & 127, has = 0;
      for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] == nt) has = 1;
      if (!has && st->n < OF_POLY) { if (!st->n) { st->vel = (uint8_t)((v >> 8) & 127); st->len = (uint8_t)((v >> 16) & 255); if (!st->vel) st->vel = 100; if (!st->len) st->len = 3; } st->note[st->n++] = (uint8_t)nt; }
      st->hand = 1; break;
    }
    if (m->b == SO_DEL) {                                 /* a note out of the step */
      int nt = (int)m->f & 127, j = 0;
      for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] != nt) st->note[j++] = st->note[k];
      st->n = (uint8_t)j; st->hand = 1; break;
    }
    if (m->b == SO_VEL) { st->vel = (uint8_t)vd_clamp(m->f, 1.0f, 127.0f); st->hand = 1; break; }
    if (m->b == SO_ROLL) { int v = (int)m->f; st->roll = (uint8_t)(v < 0 ? 0 : v > 4 ? 4 : v); st->hand = 1; break; }
    if (m->b == SO_LEN) { st->len = (uint8_t)vd_clamp(m->f, 1.0f, 255.0f); st->hand = 1; break; }
    if (m->b == SO_CLEAR) { st->n = 0; st->hand = 1; st->roll = 0; }
    else { int v = (int)m->f; st->n = 1; st->note[0] = (uint8_t)(v & 127); st->vel = (uint8_t)((v >> 8) & 127); st->len = (uint8_t)((v >> 16) & 255); if (!st->vel) st->vel = 100; if (!st->len) st->len = 3; st->hand = 1; }
    break; }
  case C_PAT:                                            /* patterns and the song (of_pattern.h) */
    if (m->a == PO_KEEP) { pt_keep(m->b, (int)m->f, rc_pos(), a_playing); break; }
    if (m->a == PO_LOCATE) {                             /* b = the slot, f = bars into it (+ 4096: hold that pattern) */
      int f = (int)m->f; pt_loc_slot = (int8_t)m->b; pt_loc_off = (uint16_t)(f & 4095); pt_loc_hold = (uint8_t)(f >= 4096);
      if (!a_playing) {                                  /* stopped: from there when PLAY goes on */
        all_off(); pend_n = 0;
        a_pos = 0.0; a_next = 0; a_paused = 1;
        pt_locate_at(0, 0);
        for (int i = 0; i < OF_LAYERS; i++) a_dirty[i] = 0;
        publish_session(); publish_bar(0);
      }
      pt_publish();
      VIBE_RELEASE(); PUB.paused = a_paused;
      break;
    }
    if (pt_cmd(m->a, m->b, m->f, a_playing)) { for (int i = 0; i < OF_LAYERS; i++) a_dirty[i] = 0; publish_session(); publish_bar(0); }
    break;
  case C_ALL_OFF: all_off(); midi_all_off(); break;
  case C_SESSION:                                        /* a = the step (SS_OP_*), b = its number: answered in PUB */
    ss_audio_op(m->a);
    VIBE_RELEASE();
    PUB.sess_ack = (uint32_t)m->b + (uint32_t)m->a * 256u;
    break;
  case C_LIVE:
    if (m->layer == 1) {                                 /* LIVE 2: 255 off, 0 IN 1, 1 IN 2 */
      if (m->a == 255) { if (LV2.on && S.L[LV2.slot].role == R_INPUT) memset(&S.L[LV2.slot], 0, sizeof S.L[0]); LV2.on = 0; }
      else {
        LV2.mode = (uint8_t)(m->a % 2);
        if (!LV2.on) { int sl = input_layer(-1); if (sl >= 0) { LV2.slot = (uint8_t)sl; pb_reset(&pbs[PB_L2]); VIBE_RELEASE(); LV2.on = 1; } }
      }
      publish_session();
      break;
    }
    if (m->a == 255) {
      if (LV.on && S.L[LV.slot].role == R_INPUT) memset(&S.L[LV.slot], 0, sizeof S.L[0]);
      LV.on = 0;
    } else {
      LV.mode = (uint8_t)(m->a % 3);
      if (!LV.on) {
        int sl = input_layer(-1);
        if (sl >= 0) { LV.slot = (uint8_t)sl; live_reset_state(); VIBE_RELEASE(); LV.on = 1; }
      }
    }
    publish_session();
    break;
  case C_MONITOR:
    if (m->b == 2) { a_mon_lane = m->a < OF_LAYERS ? (int8_t)m->a : -1; a_mon_in = (uint8_t)(m->f > 0.5f); break; }   /* (b 2: a sample lane's open line) */
    { of_livepub *lc = m->layer == 1 ? &LV2 : &LV; if (m->b == 1) { lc->tuner = m->a; lc->tune = -1.0f; } else lc->dry = m->a; break; }   /* (b 1: the TUNER) */
  case C_FOLLOW: if (m->layer == 1) { LV2.follow = m->a; if (m->a) LV.follow = 0; } else { LV.follow = m->a; if (m->a) LV2.follow = 0; } fw_reset(); break;   /* (layer: the channel; one follows at most) */
  case C_BOARD_CLEAR: if (m->layer == 1) board2_n = 0; else board_n = 0; break;   /* (layer 1: LIVE 2's board) */
  case C_PEDAL_PUT:
    if (m->a < BOARD_N) {
      of_pedal *pd = m->layer == 1 ? &board2[m->a] : &board[m->a]; int *bn = m->layer == 1 ? &board2_n : &board_n;
      pd->type = (uint8_t)((m->b & 0x7F) % PD_COUNT); pd->on = (uint8_t)(m->b >> 7);
      if (m->a >= *bn) *bn = m->a + 1;
    }
    break;
  case C_PEDAL_PARAM: {
    of_pedal *bd = m->layer == 1 ? board2 : board;
    if (m->a < BOARD_N && m->b < 4) bd[m->a].p[m->b] = vd_clamp(m->f, 0.0f, 1.0f);
    else if (m->a < BOARD_N && m->b == 10) bd[m->a].on = m->f > 0.5f;
    else if (m->a < BOARD_N && m->b == 11) bd[m->a].mode = m->f > 0.5f;
    break; }
  case C_STYLE:                                          /* STYLE on KEY (29 Nov): the style GENERATE follows from now on – nothing written changes.
                                                            The patterns of the groove's style go with it (a part of another style, THE DEMO's, keeps its own);
                                                            an empty groove stays empty (ADD writes no notes): only its style changes */
    if (!st_real(m->a)) break;
    { int old = S.h.style1, nw = m->a + 1;
      S.style = m->a; S.dstyle = STY[m->a].dstyle; S.bstyle = STY[m->a].bstyle; S.htags = ST_HTAGS[m->a];
      if (old >= 1 && old <= ST_COUNT) { for (int k = 0; k < PT_N; k++) if (PT[k].used && PT[k].h.style1 == old) PT[k].h.style1 = (uint8_t)nw;
        S.h.style1 = (uint8_t)nw; } }
    publish_session(); PUB.style = S.style; PUB.style1 = S.h.style1; PUB.dstyle = S.dstyle; PUB.bstyle = S.bstyle; break;
  case C_BEAT:                                           /* BEAT / BASS LINE (2 Dec): how GENERATE writes the drums (a 0) or the bass (a 1) from now on */
    if (m->a == 0) S.dstyle = (uint8_t)(m->b % DS_COUNT); else S.bstyle = (uint8_t)(m->b % BS_COUNT);
    PUB.dstyle = S.dstyle; PUB.bstyle = S.bstyle; break;
  case C_SXP: if (m->a < 22) { SXP[m->a] = (int8_t)m->f; spv_set(m->a); } break;   /* a pad effect's setting (all sample lanes) */
  case C_SPHAND:                                         /* PLAYS: LOOP (0), BY HAND (1), ON STEPS (2, 29 Nov: its SEQ's steps play it once each) */
    ly->byhand = m->a > 2 ? 2 : m->a;
    if (ly->byhand == 2 && ly->role == R_AUDIO) { int pl = pt_cur >= 0 ? pt_bars_of(pt_cur) : OF_BARS; if (pl > ly_maxbars(ly)) pl = ly_maxbars(ly); ly->bars = (uint8_t)pl; }   /* (as long as the pattern) */
    publish_bar(0); break;
  case C_SPAD: if (m->f < 0.0f) spv_off(m->layer, m->a, m->b); else spv_on(m->layer, m->a, m->b, m->f);   /* a: SX_*, b: the key */
    if (m->a == SX_KEY) { if (m->f < 0.0f) rc_note_off(m->layer, m->b); else rc_note_on(m->layer, m->b, (int)(m->f * 127.0f + 0.5f)); }   /* (REC on its SEQ: the keys are notes) */
    break;
  case C_FREE: S.free = (uint8_t)(m->a ? 1 : 0); free_hold(); publish_session(); break;   /* FREE on / off */
  case C_GX:                                             /* XFADE: a 2/4/8 bars into the groove in SSF (f its tempo); 254 the switch now; 255 its samples are in */
    if (m->a == 255) { gx_pool = 0; break; }
    if (m->a == 254 || !a_playing) {                    /* (stopped: a plain switch, still stopped) */
      int was = a_playing; gx_b1 = m->f; gx_swap();
      if (!was) { a_playing = 0; gx_state = 0; PUB.gx_state = 0; }
      break;
    }
    gx_bars = m->a == 2 || m->a == 8 ? m->a : 4; gx_b0 = S.h.bpm; gx_b1 = m->f;
    gx_t0 = (double)((int64_t)((a_pos + g_bl - 0.001) / g_bl) * g_bl);   /* (from the next bar line) */
    gx_state = 1; gx_go = 0; PUB.gx_state = 1;
    break;
  case C_TEMPO: S.h.bpm = (float)(int)(vd_clamp(m->f, 40.0f, 240.0f) + 0.5f); break;
  case C_SWING:
    for (int i = 0; i < OF_LAYERS; i++) {
      of_layer *l2 = &S.L[i];
      if (!l2->role || l2->role == R_TAKE) continue;
      l2->feel[F_SWING] = vd_clamp(m->f, 0.0f, 1.0f) * ((l2->role == R_DRUMS || l2->role == R_PERC) ? 1.0f : 0.6f);
    }
    PUB.swing = vd_clamp(m->f, 0.0f, 1.0f);
    break;
  case C_CT_ARM:
    ct_arm(m->a, m->b & 1, (m->b >> 1) & 1, m->f, a_playing && !((m->b >> 3) & 1)); ct_click = (m->b >> 2) & 1;   /* (bit 3: a count-in bar always – a TAKE, 26 Nov) */
    if (!a_host_led && !a_playing) { a_playing = 1; a_pos = 0.0; a_next = 0; a_started = 0; }   /* a take needs the clock */
    break;
  case C_CT_STOP: ct_stop(); if (!a_playing) ct_stop_now(); break;   /* (nothing playing: no bar line to wait for) */
  case C_CT_CANCEL: ct_cancel(); break;
  case C_TAKE_MAKE: {
    /* a new layer for a take: its part is filled by C_TAKE_NOTE */
    int bars = m->a == 1 || m->a == 2 || m->a == 4 || m->a == 8 || m->a == 16 ? m->a : OF_BARS;
    memset(ly, 0, sizeof *ly);
    ly->role = R_TAKE; ly->bars = (uint8_t)bars;
    int g = (int)m->f, played = g >= 100; g %= 100;      /* (+100: a take from the keys – the lane they played) */
    { ly->rate = (uint8_t)(g >= 0 && g < RT_COUNT && rt_fits(g) && bars * rt_spb(g) <= RT_STEPS_MAX ? g : RT_16); }   /* CATCH's SNAP grid */
    ly->preset = (uint8_t)(m->b % N_PRESET); ly->patch = PRESET[ly->preset].patch; ly->engine = ly->patch.engine;
    for (int f = 0; f < F_COUNT; f++) ly->feel[f] = 0.5f;
    ly->feel[F_SWING] = 0.0f;
    ly->level = 0.62f; ly->rev = 0.25f; ly->pump = 0.10f; ly->pan = 0.0f; ly->width = 0.2f; ly->dly = 0.18f;
    if (played && ct_lane >= 0 && ct_lane < OF_LAYERS && ct_lane != li) {   /* the keys' take sounds as they were played */
      const of_layer *p = &S.L[ct_lane];
      if (p->role && p->role != R_INPUT && p->role != R_AUDIO && p->role != R_DRUMS) {
        ly->engine = p->engine; ly->preset = p->preset; ly->patch = p->patch;
        ly->level = p->level; ly->rev = p->rev; ly->dly = p->dly; ly->width = p->width; ly->pan = p->pan;
        ly->board_n = p->board_n; memcpy(ly->board, p->board, sizeof ly->board); memcpy(ly->lfo, p->lfo, sizeof ly->lfo);
        ly->am_bits = p->am_bits; ly->am_rate = p->am_rate; ly->am_slide = p->am_slide; ly->am_pp = p->am_pp;
      }
    }
    publish_session();
    break; }
  case C_TAKE_INTO: {                                    /* REC on a lane: its part becomes the take (a = bars, b = 1: the first time,
                                                            kept for UNDO; f = SNAP's grid); C_TAKE_NOTE fills it */
    if (!ly->role || ly->role == R_INPUT || ly->role == R_AUDIO) break;
    if (m->b || tk_layer != li) { memcpy(tk_undo, ly->part, sizeof tk_undo); tk_bars = ly->bars; tk_rate = ly->rate; tk_comp = ly->comp; tk_layer = (int8_t)li; }
    int bars = m->a == 1 || m->a == 2 || m->a == 4 || m->a == 8 || m->a == 16 ? m->a : OF_BARS, g = (int)m->f;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { vd_env_gate(&V[i].amp, 0); V[i].gate = 0; }
    memset(ly->part, 0, sizeof ly->part);
    ly->bars = (uint8_t)bars;
    ly->rate = (uint8_t)(g >= 0 && g < RT_COUNT && rt_fits(g) && bars * rt_spb(g) <= RT_STEPS_MAX ? g : RT_16);
    if (ly->comp == LC_AUTO) ly->comp = LC_REQUEST;      /* (your notes: EVOLVE leaves them) */
    tk_into = (int8_t)li;
    publish_session();
    break; }
  case C_PKIND:                                          /* a PERC lane's instrument in the kit (INSTRUMENT, 24 Nov): its part played on it */
    if (ly->role != R_PERC || m->a < 1 || m->a >= PK_COUNT) break;
    ly->pkind = m->a;
    { int any = 0; for (int s2 = 0; s2 < RT_STEPS_MAX && !any; s2++) any = ly->part[s2].n != 0;
      if (any || ly->comp == LC_AUTO) gen_layer(li); }   /* (an empty lane of yours stays empty: WRITE fills it) */
    publish_session();
    break;
  case C_TAKE_UNDO:                                      /* the lane's part as it was before REC */
    if (tk_layer == li) {
      for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { vd_env_gate(&V[i].amp, 0); V[i].gate = 0; }
      memcpy(ly->part, tk_undo, sizeof tk_undo); ly->bars = tk_bars; ly->rate = tk_rate; ly->comp = tk_comp;
      tk_layer = -1; tk_into = -1;
      publish_session();
    }
    break;
  case C_TAKE_NOTE: {
    uint32_t v = (uint32_t)m->f;
    int step = (int)(v >> 8), vel = (int)(v & 0xFF);
    if ((ly->role == R_TAKE || tk_into == li) && step < ly->bars * ly_spb(ly) && step < RT_STEPS_MAX) {
      of_step *st = &ly->part[step];
      int have = 0; for (int k = 0; k < st->n; k++) if (st->note[k] == m->a) have = 1;
      if (!st->n) { st->n = 1; st->note[0] = m->a; st->vel = (uint8_t)(vel ? vel : 90); st->len = m->b; }
      else if (!have && st->n < OF_POLY) {               /* a chord: the notes of one step together */
        st->note[st->n++] = m->a; if (vel > st->vel) st->vel = (uint8_t)vel; if (m->b > st->len) st->len = m->b;
      }
      st->hand = 1;
    }
    break; }
  case C_TAKE_KILL:                                      /* a layer deleted, whatever it is (a = 1: any role; else a take) */
    if (ly->role == R_TAKE || ly->role == R_AUDIO || (m->a == 1 && ly->role)) {
      for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) V[i].active = 0;
      for (int i = 0; i < pend_n; ) { if (pend[i].layer == li) pend[i] = pend[--pend_n]; else i++; }
      for (int i = 0; i < mo_n; ) { if (mo[i].layer == li) midi_off_now(i, 0); else i++; }
      if (ly->role == R_INPUT && LV.on && LV.slot == li) { LV.on = 0; LV.follow = 0; }   /* (FOLLOW goes with its lane) */
      if (ly->role == R_INPUT && LV2.on && LV2.slot == li) { LV2.on = 0; LV2.follow = 0; }
      if (RS.layer == li && (RS.state == RS_WAIT || RS.state == RS_REC)) RS.state = RS_IDLE;
      if (tk_layer == li) tk_layer = -1; if (tk_into == li) tk_into = -1;
      memset(ly, 0, sizeof *ly);
      a_hand_end[li] = 0; a_mute_g[li] = 0.0f;
      au_gc();
      publish_session();
    }
    break;
  case C_SLICE_LAY:                                      /* SLICES re-cut (2 Dec): its steps where the hits are again */
    if (m->layer < OF_LAYERS && m->a < kit_n) { slice_lay(m->layer, m->a, (int)vd_clamp(m->f, 1.0f, 16.0f)); publish_session(); }
    break;
  case C_SAMPLE_MAKE: {
    /* a sample as a new layer: m->b low 4 bits = how (0 LOOP, 1 HIT, 2.. a role to PLAY it as), high = the loop's bars */
    if (ly->role) break;
    int as = m->b & 15;
    if (as == 11) {                                       /* a sample as a GRAIN cloud: a pad of its pieces */
      if (m->a >= sm_n) break;
      float base[F_COUNT]; for (int f = 0; f < F_COUNT; f++) base[f] = 0.5f;
      uint32_t r = S.seed ^ (uint32_t)(li * 7919 + m->a * 104729 + 29);
      layer_setup(li, R_PAD, &r, base);
      ly->patch.engine = E_GRAIN; ly->engine = E_GRAIN;
      ly->patch.p.gr = (gr_patch){ 3, m->a, 0.10f, 28.0f, 0.35f, 0.3f, 0.04f, 10.0f, 0.8f, 2.0f, m->f };
      gen_layer(li);
      publish_session();
      break;
    }
    if (as >= 8) {
      /* a kit (8 drums, 9 multisampled as the role in bits 4-7, 10 a sliced loop): m->a = the kit */
      if (m->a >= kit_n) break;
      static const uint8_t AS_ROLE2[8] = { R_PLUCK, R_PERC, R_BASS, R_CHORDS, R_PAD, R_LEAD, R_PLUCK, R_TEXTURE };
      int kind = KIT[m->a].kind;
      int role = kind == SM_KIT ? R_DRUMS : kind == SM_SLICE ? R_TAKE : AS_ROLE2[(m->b >> 4) & 7];
      float base[F_COUNT]; for (int f = 0; f < F_COUNT; f++) base[f] = 0.5f;
      for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE) { for (int f = 0; f < F_COUNT; f++) base[f] = S.L[i].feel[f]; break; }
      uint32_t r = S.seed ^ (uint32_t)(li * 7919 + m->a * 104729 + 17);
      layer_setup(li, role, &r, base);
      ly->patch.engine = E_SAMPLE; ly->engine = E_SAMPLE;
      ly->patch.p.sm.smp = m->a; ly->patch.p.sm.mode = (uint8_t)kind; ly->patch.p.sm.root = 60.0f;
      if (kind == SM_SLICE) { ly->feel[F_SWING] = 0.0f; slice_lay(li, m->a, (int)vd_clamp(m->f, 1.0f, 16.0f)); }
      else gen_layer(li);
      publish_session();
      break;
    }
    if (m->a >= sm_n) break;
    if (as == 0) {
      memset(ly, 0, sizeof *ly);
      ly->role = R_AUDIO; ly->smp_src = 1; ly->smp = m->a; ly->bars = OF_BARS;
      ly->loop_steps = (uint16_t)((1 << ((m->b >> 4) & 3)) * OF_STEPS); ly->loop_bpm = m->f > 20.0f ? m->f : S.h.bpm;
      for (int f = 0; f < F_COUNT; f++) ly->feel[f] = 0.5f;
      ly->feel[F_SWING] = 0.0f;
      ly->level = 0.66f; ly->rev = 0.12f; ly->pump = 0.10f; ly->pan = 0.0f; ly->width = 0.15f; ly->dly = 0.05f;
      ly->seed = (uint32_t)a_clock * 2654435761u + (uint32_t)li;
      tape_defaults(ly);
    } else {
      static const uint8_t AS_ROLE[8] = { 0, R_PERC, R_BASS, R_CHORDS, R_PAD, R_LEAD, R_PLUCK, R_TEXTURE };
      int role = AS_ROLE[as & 7];
      float base[F_COUNT]; for (int f = 0; f < F_COUNT; f++) base[f] = 0.5f;
      for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE) { for (int f = 0; f < F_COUNT; f++) base[f] = S.L[i].feel[f]; break; }
      uint32_t r = S.seed ^ (uint32_t)(li * 7919 + m->a * 104729);
      layer_setup(li, role, &r, base);
      ly->patch.engine = E_SAMPLE; ly->engine = E_SAMPLE;
      ly->patch.p.sm.smp = m->a; ly->patch.p.sm.mode = role == R_PERC ? SM_HIT : SM_PLAY;
      ly->patch.p.sm.root = m->f > 0.0f ? m->f : 60.0f;
      gen_layer(li);
    }
    publish_session();
    break; }
  case C_KIT_SOUND:                                     /* a loaded kit or multisample (the pack) as this layer's sound: a = the kit */
    if (!ly->role || ly->role >= R_TAKE || m->a >= kit_n) break;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == li) { vd_env_gate(&V[i].amp, 0); V[i].gate = 0; }
    VIBE_ACQUIRE();
    ly->patch.engine = E_SAMPLE; ly->engine = E_SAMPLE;
    ly->patch.p.sm.smp = m->a; ly->patch.p.sm.mode = KIT[m->a].kind; ly->patch.p.sm.root = 60.0f;
    for (int k = 0; k < 2; k++) if (ly->lfo[k].dest == LFD_SOUND) ly->lfo[k].dest = LFD_NONE;
    publish_session();
    break;
  case C_LFO: {                                         /* LFO k (a) of the layer: field b = f */
    of_lfo *o = &ly->lfo[m->a & 1];
    switch (m->b) {
    case LF_ON: o->on = (uint8_t)(m->f > 0.5f); break;
    case LF_SHAPE: o->shape = (uint8_t)((int)m->f % LFS_COUNT); break;
    case LF_SYNC: o->sync = (uint8_t)(m->f > 0.5f); o->rate = o->sync ? 4.0f : 2.0f; break;   /* (a bar; 2 Hz) */
    case LF_RATE: o->rate = o->sync ? vd_clamp((float)(int)m->f, 0.0f, LF_NSYNC - 1.0f) : vd_clamp(m->f, 0.02f, 30.0f); break;
    case LF_DEPTH: o->depth = vd_clamp(m->f, -1.0f, 1.0f); break;
    case LF_DEST: o->dest = (uint8_t)((int)m->f % LFD_COUNT); break;
    case LF_OFF: o->off = (uint16_t)m->f; break;
    case LF_LO: o->lo = m->f; break;
    case LF_HI: o->hi = m->f; break;
    case LF_PID: { int v = (int)m->f; o->pid = (uint16_t)(v & 0xFFFF); o->log = (uint8_t)((v >> 16) & 1); break; }
    default: break;
    }
    break; }
  case C_PROG: {                                        /* CHORDS: the progression by hand (yours from then on) */
    int L = prog_len(&S.h), harm = 1;
    switch (m->a) {
    case PO2_SET: if (m->b < OF_MAXBARS) { S.h.prog[m->b] = (uint8_t)((int)m->f % 7); S.hx[m->b] = 0; S.hq[m->b] = (uint8_t)(S.hq[m->b] & 0xF0); S.h.user = 1; } break;   /* (a degree: the scale's chord, its extension kept) */
    case PO2_COL: if (m->b < OF_MAXBARS) { int v = (int)m->f; S.hx[m->b] = (uint8_t)(v & 255); S.hq[m->b] = (uint8_t)(v >> 8 & 255); if (S.hx[m->b]) S.h.prog[m->b] = (uint8_t)deg_near(S.hx[m->b] - 1); S.h.user = 1; } break;   /* a chord's root and kind (CHORDS) */
    case PO2_COLOUR: S.hcolour = hc_set((int)(m->f + 0.5f)); harm = 0; break;
    case PO2_LEN: {
      int nl = (int)m->f; if (nl != 4 && nl != 8 && nl != 16) break;
      for (int b = L; b < nl; b++) { S.h.prog[b] = S.h.prog[b % L]; S.hx[b] = S.hx[b % L]; S.hq[b] = S.hq[b % L]; }   /* longer: what there is, again */
      S.h.plen = (uint8_t)nl; S.h.user = 1; break; }
    case PO2_SEV: { int v = (int)(m->f + 0.5f); S.h.sevenths = (uint8_t)(v < 0 ? 0 : v >= CH_LV_N ? CH_LV_N - 1 : v); } break;
    case PO2_LOCK: S.h.user = (uint8_t)(m->f > 0.5f); harm = 0; break;
    case PO2_NEW: {                                      /* the composer's idea: a progression per 4 bars */
      uint32_t r = S.seed ^ (uint32_t)a_clock * 2654435761u;
      for (int b0 = 0; b0 < L; b0 += 4) prog_roll(&r, &S.h.prog[b0], b0 ? &S.h.prog[b0 - 4] : 0, &S.hx[b0], &S.hq[b0]);
      S.h.user = 1; break; }
    case PO2_COPY: for (int b = 4; b < L; b++) { S.h.prog[b] = S.h.prog[b % 4]; S.hx[b] = S.hx[b % 4]; S.hq[b] = S.hq[b % 4]; } S.h.user = 1; break;
    default: harm = 0; break;
    }
    PUB.seventh = S.h.sevenths;                          /* (seen at once: SEVENTHS on CHORDS) */
    if (harm) for (int i = 0; i < OF_LAYERS; i++) { int r = S.L[i].role; if (r && r < R_TAKE && r != R_DRUMS && r != R_PERC) a_dirty[i] = 1; }   /* written again at the bar line */
    publish_bar(((int)rc_pos() / g_bl) % OF_MAXBARS);
    break; }
  case C_BYHAND: S.h.style1 = 254; S.composer = CM_OFF; publish_session(); break;   /* MANUAL: what you ADD starts empty, written only when asked; the composer OFF */
  case C_LAYER_ADD: {                                   /* ADD: a played layer in this free slot; a = its role, b = 1: INIT and an empty part */
    int role = m->a;
    if (ly->role || role < R_DRUMS || role > R_TEXTURE) break;
    float base[F_COUNT]; for (int f = 0; f < F_COUNT; f++) base[f] = 0.5f;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE) { for (int f = 0; f < F_COUNT; f++) base[f] = S.L[i].feel[f]; break; }
    uint32_t r = S.seed ^ (uint32_t)(li * 7919) ^ (uint32_t)a_clock * 2654435761u;
    layer_setup(li, role, &r, base);
    if (m->b == 1) {                                     /* to design: a plain sound, nothing written */
      ly->voices = 1;                                    /* (YOUR OWN SYNTH: chords – wide instruments of your own) */
      for (int i = 0; i < N_PRESET; i++) if ((PRESET[i].roles & RB_INIT) && (PRESET[i].roles & RB(role))) { ly->preset = (uint8_t)i; ly->patch = PRESET[i].patch; ly->engine = ly->patch.engine; break; }
      for (int s2 = 0; s2 < OF_STEPS * OF_MAXBARS; s2++) { ly->part[s2].n = 0; ly->part[s2].hand = 1; ly->part[s2].roll = 0; }
    } else {
      /* a ready-made kind (ADD's PLAYS ALONG): f = its sound + 1, b = how it plays (AS_*) */
      int pr = (int)m->f - 1;
      if (pr >= 0 && pr < N_PRESET && ((PRESET[pr].patch.engine == E_DRUM) == (role == R_DRUMS || role == R_PERC))) { ly->preset = (uint8_t)pr; ly->patch = PRESET[pr].patch; ly->engine = ly->patch.engine; }
      switch (m->b) {
      case AS_ARP: {                                     /* (10 Dec) its mode, rate, range and length by its ENERGY and DENSITY */
        static const uint8_t MODE[6] = { AM_UP, AM_UPDOWN, AM_DOWN, AM_CONVERGE, AM_RANDOM, AM_PINKY };
        float e = ly->feel[F_ENERGY];
        ly->arp_on = 1; ly->arp_mode = MODE[of_ri(&r, 6)];
        ly->arp_rate = (uint8_t)(e > 0.7f ? AR_16 : e < 0.3f ? AR_8 : of_ri(&r, 3) ? AR_16 : AR_8T);
        ly->arp_oct = (uint8_t)(1 + of_ri(&r, 2) + (e > 0.6f));
        ly->arp_len = 0.4f + 0.1f * (float)of_ri(&r, 4) + (ly->feel[F_DENSITY] < 0.4f ? 0.1f : 0.0f);
        break; }
      case AS_GATE: ly->gt_on = 1; ly->gt_rate = GR_16; ly->gt_len = 16; ly->gt_pat = 0xB6DB; ly->gt_depth = 0.9f; ly->gt_smooth = 0.25f; break;
      case AS_SPARSE: ly->feel[F_DENSITY] = 0.18f; ly->feel[F_COMPLEX] = 0.2f; break;
      case AS_BUSY: ly->feel[F_DENSITY] = 0.85f; ly->feel[F_COMPLEX] = 0.7f; if (role == R_PERC) ly->pkind = PK_SHAKER; break;
      case AS_CONGAS: case AS_CLAVES: case AS_COWBELL: case AS_TAMB: case AS_TOMS: ly->pkind = (uint8_t)(PK_CONGAS + m->b - AS_CONGAS); break;   /* (the percussion's own) */
      case AS_AUTO: if (role == R_PERC) { static uint32_t pk_r = 0x5EED; ly->pkind = (uint8_t)(PK_CONGAS + of_ri(&pk_r, PK_COUNT - 1)); } break;   /* (PERCUSSION: an instrument of the kit, 24 Nov) */
      case AS_ANSWER: ly->comp = LC_ANSWER; ly->ans_src = 255; ly->ans_mode = AM2_ECHO; ly->ans_when = 0; ly->ans_len = 2; ly->ans_shift = 0; an_from[li] = -1; an_call0[li] = -1; break;
      default: break;
      }
      if (S.h.style1 == 254 || ly->comp == LC_ANSWER) {  /* MANUAL (and ANSWERS): its sound and its way of playing, no notes; WRITE when you want them */
        for (int s2 = 0; s2 < OF_STEPS * OF_MAXBARS; s2++) { ly->part[s2].n = 0; ly->part[s2].hand = 1; ly->part[s2].roll = 0; }
        if (ly->comp != LC_ANSWER) ly->comp = LC_REQUEST;
        if (ly->comp == LC_ANSWER) ly->bars = 16;
      } else gen_layer(li);                              /* the composer writes its part, to the chords there are */
    }
    publish_session();
    break; }
  case C_PREVIEW: if (m->a == 255) PV.on = 0; else pv_start(m->a, m->f, m->b / 255.0f); break;
  case C_AUDIO_MAKE: {
    /* the last take, kept as sound */
    if (ly->role) break;
    int s = au_take();
    if (s < 0) break;
    int bars = m->a == 4 || m->a == 8 || m->a == 16 ? m->a : OF_BARS;
    memset(ly, 0, sizeof *ly);
    ly->role = R_AUDIO; ly->au = (uint8_t)s; ly->bars = (uint8_t)bars; ly->bar0 = (uint8_t)(CT.bar0 % OF_MAXBARS);
    for (int f = 0; f < F_COUNT; f++) ly->feel[f] = 0.5f;
    ly->feel[F_SWING] = 0.0f;
    ly->level = 0.66f; ly->rev = 0.18f; ly->pump = 0.10f; ly->pan = 0.0f; ly->width = 0.15f; ly->dly = 0.10f;
    ly->seed = (uint32_t)a_clock * 2654435761u + (uint32_t)li;
    tape_defaults(ly);
    publish_session();
    break; }
  case C_SEED_KEY: S.h.root = (uint8_t)(m->a % 12); S.h.scale = (uint8_t)(m->b % S_COUNT); break;
  case C_SEED_PROG:                                      /* a < OF_MAXBARS: a bar's chord (b); FIT BAND (26 Nov), all one UNDO step:
                                                            200 the key (b root, f scale, the progression f's bars long), 201 the band again */
    if (m->a < OF_MAXBARS && (m->a < OF_BARS || m->layer == 1)) { S.h.prog[m->a] = (uint8_t)(m->b % 7); S.hx[m->a] = S.hq[m->a] = 0; if (m->layer == 1) S.h.user = 1; }
    else if (m->a == 200) { S.h.root = (uint8_t)(m->b % 12); S.root0 = S.h.root; S.h.scale = (uint8_t)((int)m->f % S_COUNT); }
    else if (m->a == 201) {
      int L = (int)m->f; if (L == 4 || L == 8 || L == 16) S.h.plen = (uint8_t)L;
      for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE && S.L[i].comp == LC_AUTO && i != m->b) gen_layer(i);
      band_fit_all();
      publish_session();
    }
    break;
  case C_RESEED:                                         /* (the composer's lanes: yours – written, REC'd – stay) */
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE && S.L[i].comp == LC_AUTO) gen_layer(i);
    band_fit_all();
    publish_session();
    break;
  }
}

void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames)
{
  /* commands from the control flow */
  uint32_t w = cmd_w;
  VIBE_ACQUIRE();
  for (uint32_t k = cmd_r; k != w; k++) apply_cmd(&cmd_q[k % CMD_N]);
  VIBE_RELEASE(); cmd_r = w;
  song_glide(frames);                                    /* (the sections' colour: gliding) */
  pd_heavy_ok(board, board_n, LV.on && S.L[LV.slot].role == R_INPUT, S.L);                /* (two VOCODERs, two HARMONYs at most: the rest play dry) */
  au_copy();
  if (wl_layer >= 0 && wl_layer < OF_LAYERS) {           /* the layer page's layer, as it is now */
    wl_seq++; VIBE_RELEASE();
    memcpy(&WL, &S.L[wl_layer], sizeof WL);
    VIBE_RELEASE(); wl_seq++;
  }

  /* tempo and position: who leads – the host (a DAW, a MIDI clock), CLK IN, or Overfall itself (the MIDI page) */
  const vibe_transport_info *tp = vibe_transport();
  int src = MS.clock_src;
  int host = tp->has && tp->playing && tp->bpm > 0.0f && (src == CK_AUTO || src == CK_MIDI || src == CK_LINK);
  int ltempo = !host && src == CK_LINK && tp->has && tp->bpm > 0.0f;   /* (Live without Start Stop Sync shares its tempo only. Not on AUTO: a DAW that stands still looks the same) */
  int use_clk = !host && (src == CK_AUTO || src == CK_CLKIN) && clk_alive() && clk_bpm > 0.0f;
  if (src == CK_INTERNAL || src == CK_CLKIN) a_host_led = 0;
  if (host) a_host_led = 1;
  else if (a_host_led && !tp->has) { a_host_led = 0; a_playing = 0; a_host_lost = 1; }   /* (stopped, as with its STOP) */
  float seg_p = pt_progress();                           /* SEGUE: how far into the pattern – its fades, its tempo's glide */
  if (pt_mode == PT_SONG && pt_cur >= 0 && (PT[pt_cur]._r & PT_GLIDE) && SG.n && a_playing) {
    float b0 = pt_glide_from, b1 = PT[SG.s[(sg_slot + 1) % SG.n].pat % PT_N].h.bpm;
    if (b0 >= 40.0f && b1 >= 40.0f) S.h.bpm = b0 + (b1 - b0) * seg_p;
  }
  if (gx_state == 1 && a_playing && gx_b0 >= 40.0f && gx_b1 >= 40.0f) S.h.bpm = gx_b0 + (gx_b1 - gx_b0) * gx_p();   /* XFADE: the tempo glides */
  if (gx_state == 2 && gx_p() >= 1.0f) { gx_state = 0; PUB.gx_state = 0; }   /* (in: done) */
  S.h.bpm = (float)(int)(S.h.bpm + 0.5f);                /* the band's tempo: whole BPM only (a file, a pattern, a glide) */
  float bpm = host || ltempo ? tp->bpm : use_clk ? clk_bpm : S.h.bpm;
  xp_block(frames);                                      /* EXPORT: the silence before it, then from the top */
  int running = use_clk ? (MC.start == CS_PLAY ? (a_playing && !clk_arm) : 1) : src == CK_CLKIN ? 0 : a_host_led ? host : a_playing;
  PUB.lead = (uint8_t)(host ? 1 : use_clk ? 2 : 0);
  /* the clock out: the SDK makes it, silent while a host leads */
  {
    static uint8_t ck_prev_on, ck_prev_run;
    uint8_t on = MS.clock_out;
    if (on != ck_prev_on) { vibe_clock_out(on); ck_prev_on = on; if (on) ck_prev_run = 255; }
    if (on) {
      vibe_tempo_set(bpm);
      if (running != ck_prev_run) { vibe_transport_out(running); ck_prev_run = (uint8_t)running; }
    }
  }
  float sps = SR * 60.0f / bpm / 4.0f;                        /* samples per 16th step */
  a_step_samples = sps;
  if (host) {
    if (!a_host_prev) a_org = 0.0;                                                           /* (the host started: from its own bar 1) */
    double p = tp->beat * 4.0 - a_org;
    if (p < 0.0) { a_org = 0.0; p = tp->beat * 4.0; }                                         /* (located back before the change) */
    p -= (double)OF_CYCLE * (double)(int64_t)(p / OF_CYCLE);
    double jump = p - a_pos;
    int ceil_p = (int)p + (p > (int)p ? 1 : 0);
    if (!a_host_prev) a_next = ceil_p;                                                       /* the host started */
    else if ((jump < -0.5 && jump > -(OF_CYCLE - 0.5)) || (jump > 0.5 && jump < OF_CYCLE - 0.5)) a_next = ceil_p;   /* loop, locate */
    a_pos = p;
  }
  a_host_prev = (uint8_t)host;
  float pump_c = 1.0f / (0.45f * 60.0f / bpm * SR);       /* PUMP: back up over 0.45 of a beat (a sidechain's release, in time) */
  const float *in2 = vibe_input(1);
  PUB.cue_host = (uint8_t)(vibe_cue_host() == 1);
  a_cue_ok = (uint8_t)(PUB.cue_host && PH_PRIVATE);
  float *cue_l = a_cue_ok ? vibe_cue(0) : 0, *cue_r = a_cue_ok ? vibe_cue(1) : 0;
  if (!cue_l || !cue_r) { a_cue_ok = 0; cue_l = cue_r = 0; }
  int any_solo = 0;
  for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].solo) any_solo = 1;

  for (int s0 = 0; s0 < frames; s0 += OF_SUB) {
    int m = frames - s0 < OF_SUB ? frames - s0 : OF_SUB;

    if (gx_go) { gx_swap(); running = a_playing; }      /* XFADE: the new groove from here, bar 1 */
    if (a_cin == 100 && !a_playing) {                     /* BEFORE PLAY: the bar's own beats, then on from the pause, or from the top */
      a_cin_s -= m;
      while (a_cin == 100 && a_cin_s <= 0.0) {
        if (a_cn <= 0) {
          a_cin = 0; a_playing = 1; running = 1;
          if (a_paused) a_paused = 0; else { a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); }
          VIBE_RELEASE(); PUB.paused = 0;
        } else {
          int at = (g_bl - a_cn % g_bl) % g_bl;
          if (mt_beat(at)) { clk_env = 1.0f; clk_f = at == 0 ? 1568.0f : 1047.0f; clk_ph = 0.0f; }
          a_cn--; a_cin_s += 15.0 / (S.h.bpm >= 40.0f ? S.h.bpm : 100.0f) * SR;
        }
      }
    } else if (a_cin && !a_playing) {                     /* the count-in: a click a beat (a_cin 5..2), a beat after the 4th the band from the top */
      a_cin_s -= m;
      if (a_cin_s <= 0.0) {
        if (a_cin > 1) { clk_env = 1.0f; clk_f = a_cin == 5 ? 1568.0f : 1047.0f; clk_ph = 0.0f; a_cin_s += 60.0 / (S.h.bpm >= 40.0f ? S.h.bpm : 100.0f) * SR; a_cin--; }
        else { a_cin = 0; a_playing = 1; a_pos = 0.0; a_next = 0; a_started = 0; pt_on_play(); running = 1; }
      }
    }
    /* IDLE (29 Nov): stopped, nothing sounding, nothing listening, the tails out – silence, and nothing worked out for it */
    if (!running && !a_cin && !gx_go && fx_q >= (int)(6.0f * SR) && !pend_n && clk_env <= 0.0005f && !PV.on
        && !LV.on && !LV2.on && RS.state != RS_REC && CT.state == CT_IDLE && XP.state != XP_REC && !xm_run && xm_wait < 0 && !XM_REQ) {
      int quiet = 1;
      for (int i = 0; i < OF_LAYERS && quiet; i++) if (S.L[i].role && lq_n[i] < 4800) quiet = 0;
      for (int i = 0; i < SPV_N && quiet; i++) if (SPV[i].on) quiet = 0;
      for (int i = 0; i < OF_LAYERS && quiet; i++) if (ARP[i].hn || ARP[i].pn) quiet = 0;   /* (a key held for the ARP: no voice yet – it never came, the band stopped, 19 Dec) */
      for (int i = 0; i < OF_VOICES && quiet; i++) if (V[i].active) quiet = 0;   /* (a key played just now: this block, not the next) */
      for (int i = 0; i < OF_DVOICES && quiet; i++) if (DV[i].active) quiet = 0;
      if (quiet) {
        for (int k = 0; k < m; k++) { out_l[s0 + k] = out_r[s0 + k] = 0.0f; if (a_cue_ok) cue_l[s0 + k] = cue_r[s0 + k] = 0.0f; }
        { const float *gsrc = (LV.on && LV.mode == 1) ? in2 : in; if (gsrc) for (int k = 0; k < m; k++) gr_tick(gsrc[s0 + k]); }   /* (the tuner still listens) */
        if (lb_live > 0) { lb_live--; for (int i = 0; i < OF_LAYERS; i++) for (int b = 0; b < LB_N; b++) lband[i][b] = 0; lb_rst = 1; }   /* (4 Dec: the SCOPES' bars fall, not hang) */
        a_idle_n += m; continue;
      }
    }
    double sub_pos = a_pos; int sub_run = running;
    int xp_on = XP.state == XP_REC;
    /* the sequencer: every step boundary inside this sub-block */
    if (running) {
      double end = a_pos + m / (double)sps;
      while (a_next < end) {
        int step = ((a_next % OF_CYCLE) + OF_CYCLE) % OF_CYCLE;
        if (step % g_bl == 0 && gx_state == 1 && (double)a_next >= gx_t0 + gx_bars * g_bl - 0.001) { gx_go = 1; break; }   /* XFADE: out done – the switch, before this bar */
        if (step % g_bl == 0 && S.free) free_hold();      /* (FREE: the one chord, every bar) */
        if (step % g_bl == 0) {                              /* patterns: the song moves on at the bar line */
          if (pt_bar_line(step)) {
            a_pt_new = 1; for (int i = 0; i < OF_LAYERS; i++) a_dirty[i] = 0; if (rc_state == RQ_REC && a_started) rc_stop(); publish_session();   /* (another pattern: REC ends) */
            if (pt_mt_new) {                                   /* another METER: its bar 1 here, the cycle counted from here */
              double sh = (double)a_next; a_pos -= sh; end -= sh; a_org += sh; a_next = 0; gx_t0 -= sh; pt_off = 0; step = 0; pt_mt_new = 0;
            }
          }
          if (pt_stop_now) {                                  /* the song's end: the band stops here */
            pt_stop_now = 0; a_playing = 0; a_paused = 0; all_off(); pend_n = 0; midi_all_off();
            VIBE_RELEASE(); PUB.pt_ended = (uint8_t)(PUB.pt_ended + 1);
            break;
          }
          step = ((step - pt_off) % OF_CYCLE + OF_CYCLE) % OF_CYCLE;   /* from here on: the pattern's own step */
        } else step = ((step - pt_off) % OF_CYCLE + OF_CYCLE) % OF_CYCLE;
        if (mt_beat(step % g_bl)) { ct_beat(step % g_bl == 0); if (rc_state == RQ_COUNT || met_on(any_solo)) { clk_env = 1.0f; clk_f = step % g_bl == 0 ? 1568.0f : 1047.0f; clk_ph = 0.0f; } }
        if (step % g_bl == 0) {
          int bar = step / g_bl;
          a_barno++;
          if (!a_started) lp_bar0 = a_barno;               /* (LEAD PHRASES count from PLAY) */
          xp_bar_line();
          an_bar_line();                                     /* COMPOSER ANSWERS: a call over? its answer */
          /* a key still held: the hand keeps the layer for this bar too */
          for (int v = 0; v < OF_VOICES; v++) if (V[v].active && V[v].held && HS.rest && a_hand_end[V[v].layer] >= a_barno && a_hand_end[V[v].layer] < a_barno + 1 + HS.rest) a_hand_end[V[v].layer] = a_barno + 1 + HS.rest;   /* a key still held: the hand keeps it */
          ct_bar_line(bpm, bar);
          rs_bar_line(bpm);
          int sec_new = !a_started || a_pt_new;              /* (the first bar: the first section starts; another pattern: its section) */
          a_pt_new = 0;
          if (a_started && pt_mode == PT_FREE && S.composer < CM_HOLDS && song_bar(bar)) { publish_session(); sec_new = 1; }   /* HOLDS: the section stays */
          tx_bar_line(sec_new, sps);                         /* the way into a drop or a chorus: riser, gap, impact */
          for (int i = 0; i < OF_LAYERS; i++) {               /* PLAYS ONCE: a section of its kind starts, or FIRE */
            const of_layer *lo = &S.L[i];
            if (!lo->once || !lo->role) continue;
            int go = a_once_pend[i];
            if (sec_new && S.form != FORM_LOOP && S.nsec) { int t = sec_type(); if (lo->once == 1 || lo->once == 2 + t) go = 1; }   /* (a pattern: the section it is) */
            if (go) { a_once_at[i] = (int32_t)a_barno; a_once_pend[i] = 0; }
          }
          if (bar % OF_BARS == 0 && a_started && rc_state != RQ_COUNT && pt_mode == PT_FREE && S.composer == CM_EVOLVES && !sec_loop) {   /* a pattern holds, and SONG / HOLDS: nothing varies; LOOP: nothing either (14 Dec) */
            comp_evolve();
            if (fw_cycle()) { for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role != R_TAKE && S.L[i].role != R_INPUT && S.L[i].comp == LC_AUTO) gen_layer(i); publish_session(); }
          }
          fw_cur = bar;
          for (int i = 0; i < OF_LAYERS; i++) {
            of_layer *l2 = &S.L[i];
            for (int f = 0; f < F_COUNT; f++) {
              if (!(l2->feel_pend & (1u << f)) || f == F_BRIGHT || f == F_GROOVE || f == F_SWING) continue;
              l2->feel[f] = l2->feel_t[f]; l2->feel_pend &= (uint8_t)~(1u << f); a_dirty[i] = 1;
            }
          }
          for (int i = 0; i < OF_LAYERS; i++) if (a_dirty[i]) { if (pt_mode == PT_FREE && (a_dirty[i] == 2 || S.L[i].comp == LC_AUTO)) gen_layer(i); a_dirty[i] = 0; }   /* (ON REQUEST: VARIATION only) */   /* a pattern's notes stay */
          rc_bar_line(bar);
          hand_bar_line(bar);
          publish_bar(bar);
        }
        step_fire(step, sps, any_solo);
        gate_step(step, sps, s0);
        a_started = 1;
        a_next++;
      }
      a_pos = end;
      if (a_pos >= OF_CYCLE) { a_pos -= OF_CYCLE; a_next -= OF_CYCLE; gx_t0 -= OF_CYCLE; }   /* (XFADE's start moves with it) */
      { double rp = a_pos - pt_off; if (rp < 0) rp += OF_CYCLE; PUB.step = (int32_t)rp; }   /* the pattern's own step */
    } else PUB.step = -1;

    /* pending notes whose time has come */
    for (int i = 0; i < pend_n; ) {
      if (pend[i].delay < m && pend[i].layer == PEND_PUMP) { pump_env = 1.0f; pend[i] = pend[--pend_n]; continue; }   /* a muted kick: the pump alone */
      if (pend[i].delay < m && S.L[pend[i].layer % OF_LAYERS].byhand == 1) { pend[i] = pend[--pend_n]; continue; }   /* (BY HAND: not its steps) */
      if (pend[i].delay < m && S.L[pend[i].layer % OF_LAYERS].role == R_AUDIO) {   /* ON STEPS: a step plays the sample once, to its end (its note: the pitch, C4 as it is) */
        if (S.L[pend[i].layer % OF_LAYERS].byhand == 2) spv_on(pend[i].layer, SX_KEY, pend[i].note, pend[i].vel / 127.0f);
        pend[i] = pend[--pend_n]; continue; }
      if (pend[i].delay < m) {
        voice_on(pend[i].layer, pend[i].note, pend[i].vel / 127.0f, pend[i].gate, 0);
        if (!S.L[pend[i].layer].mute) midi_note_on(pend[i].layer, pend[i].note, pend[i].vel / 127.0f, pend[i].gate, s0 + (int)pend[i].delay);
        pend[i] = pend[--pend_n];
      } else { pend[i].delay -= m; i++; }
    }

    midi_offs(s0, m); gate_tick(m);
    /* bend, vibrato (mod wheel, a little from aftertouch), aftertouch as brightness */
    a_vib += m * 5.5f / SR; if (a_vib >= 1.0f) a_vib -= 1.0f;
    {
      float sv = vd_sin(a_vib);
      for (int i = 0; i < OF_LAYERS; i++) {
        /* drums don't bend or wobble (as on the FM-1) */
        int drum = S.L[i].role == R_DRUMS || S.L[i].role == R_PERC || S.L[i].engine == E_DRUM;
        float d = a_bend[i] - a_bend_now[i];
        a_bend_now[i] = (d > -0.002f && d < 0.002f) ? a_bend[i] : a_bend_now[i] + d * (1.0f - vd_exp2(-m / (0.006f * SR) * 1.4427f));
        float semi = drum ? 0.0f : a_bend_now[i] + sv * (a_mod[i] * 0.6f + a_at[i] * 0.15f);
        lay_pmul[i] = semi == 0.0f ? 1.0f : vd_exp2(semi / 12.0f);
        lay_at[i] = a_at[i];
      }
    }
    { double rp = sub_pos - pt_off; if (rp < 0) rp += OF_CYCLE; lfo_apply(rp, m); }   /* the LFOs (K3), put back after the mix */
    df_block(m);                                           /* DROP / FILL: the drop, the break */
    /* the gliding feel: across a bar at most */
    {
      float stp = m / (4.0f * sps);                        /* FEEL: a short move, the whole way in a beat (not at the bar line) */
      for (int i = 0; i < OF_LAYERS; i++) {
        of_layer *l2 = &S.L[i];
        if (!l2->feel_pend) continue;
        int regen = 0;
        for (int f = 0; f < F_COUNT; f++) {
          if (!(l2->feel_pend & (1u << f))) continue;
          float d = l2->feel_t[f] - l2->feel[f];
          if (d > stp) l2->feel[f] += stp; else if (d < -stp) l2->feel[f] -= stp;
          else { l2->feel[f] = l2->feel_t[f]; l2->feel_pend &= (uint8_t)~(1u << f); if (f != F_BRIGHT && f != F_GROOVE && f != F_SWING) regen = 1; }
          PUB.feel[i][f] = l2->feel[f];                    /* (the levers follow as it moves) */
        }
        if (regen && l2->comp == LC_AUTO && l2->role && l2->role < R_TAKE) gen_layer(i);   /* arrived: its part written on it */
      }
    }
    /* the voices, into their layers */
    for (int i = 0; i < OF_LAYERS; i++) for (int k = 0; k < m; k++) lbuf[i][k] = 0.0f;
    int lv_on = LV.on && S.L[LV.slot].role == R_INPUT, lv_slot = LV.slot, lv_st = LV.mode == 2;
    spv_mix(lbuf, m);                                     /* a sample by hand: the pads' effects, the keys (of_spad.h) */
    if (lv_on) {
      live_tick(in, in2, s0, m, lbuf[lv_slot]);
      const float *src = LV.mode == 1 ? in2 : in;           /* FEEDBACK on the INPUT too (26 Nov): heard on the jack, the lane turned down */
      if (src) for (int k = 0; k < m; k++) lbuf[lv_slot][k] *= fb_tick(&FBS[1], src[s0 + k]);
    }
    if (LV2.on && S.L[LV2.slot].role == R_INPUT && !(lv_on && LV2.slot == lv_slot)) {   /* LIVE 2 */
      live2_tick(in, in2, s0, m, lbuf[LV2.slot]);
      const float *src = LV2.mode == 1 ? in2 : in;
      if (src) for (int k = 0; k < m; k++) lbuf[LV2.slot][k] *= fb_tick(&FBS[2], src[s0 + k]);
    }
    if (a_mon_lane >= 0 && S.L[a_mon_lane].role && !lv_on && !(LV2.on && S.L[LV2.slot].role == R_INPUT)) {   /* the open line (an input lane
                                                            already lets you hear the input: not twice) – through the lane: its level, mute, place */
      const float *src = a_mon_in ? in2 : in;
      if (src) for (int k = 0; k < m; k++) lbuf[a_mon_lane][k] += src[s0 + k] * fb_tick(&FBS[0], src[s0 + k]);   /* (the FEEDBACK guard on it) */
    }
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_AUDIO) {
      of_layer *al = &S.L[i];
      static float au_b[OF_SUB], sp_b[OF_SUB];             /* the loop and the pads apart: each its own pitch (29 Nov) */
      for (int k = 0; k < m; k++) au_b[k] = sp_b[k] = 0.0f;
      if (sub_run) { double rp = sub_pos - pt_off; if (rp < 0) rp += OF_CYCLE; au_render(al, au_b, m, rp, sps); }
      float src_bpm = al->smp_src ? al->loop_bpm : AU[al->au % AU_SLOTS].bpm;
      float r = tape_ratio(al, bpm, src_bpm), tn = al->tp_keep ? vd_exp2(al->tp_pitch / 12.0f) : 1.0f;   /* (TUNE PITCH ONLY) */
      tape_shift(i * 2, au_b, m, tn / (r > 0.0f ? r : 1.0f));   /* the loop: its pitch at any tempo */
      spv_lane(i, sp_b, m); tape_shift(i * 2 + 1, sp_b, m, tn);
      for (int k = 0; k < m; k++) lbuf[i][k] += au_b[k] + sp_b[k];
      tape_fx(al, lbuf[i], m, bpm, src_bpm);
    }
    int nv = 0, nfm = 0, nd = 0;
    for (int i = 0; i < OF_VOICES; i++) {
      of_voice *v = &V[i];
      if (!v->active) continue;
      of_layer *ly = &S.L[v->layer];
      if (v->gate >= 0 && !v->held) {
        v->gate -= m;
        if (v->gate <= 0 && v->amp.stage && v->amp.stage != 3) { vd_env_gate(&v->amp, 0); vd_env_gate(&v->fenv, 0); }
      }
      if (ly->patch.engine == E_ANALOG) { an_render(v, &ly->patch.p.an, ly->feel, lbuf[v->layer], m); nv++; }
      else if (ly->patch.engine == E_FM) { fm_render(v, &ly->patch.p.fm, ly->feel, lbuf[v->layer], m); nfm++; }
      else if (ly->patch.engine == E_SAMPLE) { sm_render(v, &ly->patch.p.sm, ly, lbuf[v->layer], m); nv++; }
      else if (ly->patch.engine == E_PHYS) { pm_render(v, i, &ly->patch.p.pm, ly->feel, lbuf[v->layer], m); nv++; }
      else if (ly->patch.engine == E_WAVE) { wt_render(v, &ly->patch.p.wt, ly->feel, lbuf[v->layer], m); nfm++; }
      else if (ly->patch.engine == E_GRAIN) { gr_render(v, &ly->patch.p.gr, lbuf[v->layer], m); nfm += 2; }
      else if (ly->patch.engine == E_REEL) { me_render(v, &ly->patch.p.me, ly->feel, lbuf[v->layer], m); nfm++; }
      else v->active = 0;
    }
    me_clock += m;                                       /* REELTAPE's motor */
    for (int l = 0; l < OF_LAYERS; l++) {                /* its wow, each track's phases (3 Dec) */
      float *w = me_wow[l];
      w[0] += m * 0.55f / SR; if (w[0] >= 1.0f) w[0] -= 1.0f;
      w[1] += m * 0.23f / SR; if (w[1] >= 1.0f) w[1] -= 1.0f;
    }
    for (int i = 0; i < OF_DVOICES; i++) {
      of_dvoice *d = &DV[i];
      if (!d->active) continue;
      const dr_patch *p = &S.L[d->layer].patch.p.dr;
      float *b = lbuf[d->layer];
      for (int k = 0; k < m && d->active; k++) b[k] += drum_tick(d, p);
      nd++;
    }
    for (int i = 0; i < OF_LAYERS; i++) {                 /* each sound about as loud as the next (of_levels.h) */
      const of_layer *ly = &S.L[i];
      if (!ly->role || ly->role == R_AUDIO || ly->role == R_INPUT) continue;
      float tg = lvl_gain(ly);
      if (tg != 1.0f) for (int k = 0; k < m; k++) lbuf[i][k] *= tg;
    }

    /* ARP: the grid's ticks in this sub-block (the band's position, or its own clock when stopped) */
    {
      static double a_free;
      double st0 = sub_run ? sub_pos : a_free, en0 = st0 + m / (double)sps;
      a_free = sub_run ? en0 : a_free + m / (double)sps;
      if (a_free > 65536.0) a_free -= 65536.0;           /* (a whole number of every grid) */
      float base = 0.012f * SR;
      for (int i = 0; i < OF_LAYERS; i++) {
        of_layer *ly = &S.L[i];
        of_arpst *a = &ARP[i];
        if (!arp_active(ly)) { a->hn = 0; a->pn = 0; continue; }
        double iv = AR_STEPS[ly->arp_rate % AR_COUNT];
        double t0 = (double)(int64_t)(st0 / iv) * iv; if (t0 < st0 - 1e-9) t0 += iv;
        for (double t = t0; t < en0; t += iv) {
          float into = (float)(t - st0);
          if (!a->hn && a->prem <= into) break;
          uint8_t nn[OF_POLY]; int vel = 100;
          int k = arp_next(ly, a, nn, &vel);
          float v = vel * (0.75f + 0.5f * ly->feel[F_ENERGY]); if (v > 127.0f) v = 127.0f;
          int32_t gate = (int32_t)(iv * sps * vd_clamp(ly->arp_len, 0.05f, 1.0f));
          int strum = ly->arp_mode == AM_STRUM;          /* (STRUM: low to high, 12 ms apart, each a little softer) */
          for (int j = 0; j < k; j++) schedule(i, nn[j], strum ? (int)(v - 3 * j) : (int)v, (int32_t)(into * sps + (sub_run ? base : 0.0f) + (strum ? j * 0.012f * SR : 0.0f)), gate);
        }
        if (a->prem > 0.0f) a->prem -= m / sps;
      }
      /* FX: a played layer's own pedalboard (the audio layers have theirs in tape_fx) */
      for (int i = 0; i < OF_LAYERS; i++) {
        of_layer *ly = &S.L[i];
        if (ly->role && ly->role != R_AUDIO && ly->role != R_INPUT && ly->pb && ly->pb < PB_N && ly->board_n) pb_mono(&pbs[ly->pb], ly->board, ly->board_n, lbuf[i], m, pd_ok_lane[i]);
      }
      /* GATE */
      for (int i = 0; i < OF_LAYERS; i++) {
        of_layer *ly = &S.L[i];
        of_arpst *a = &ARP[i];
        if (!ly->role || !ly->gt_on) { a->gt_g = 1.0f; continue; }
        double iv = GR_STEPS[ly->gt_rate % GR_COUNT];
        int len = ly->gt_len < 4 ? 16 : ly->gt_len > 16 ? 16 : ly->gt_len;
        float lo = 1.0f - vd_clamp(ly->gt_depth, 0.0f, 1.0f);
        float c = 1.0f - of_pole(-1.0f / ((0.0008f + ly->gt_smooth * ly->gt_smooth * 0.03f) * SR));
        float g = a->gt_g;
        int stereo = i == lv_slot && lv_on && lv_st;
        for (int k = 0; k < m; k++) {
          double p = st0 + k / (double)sps;
          int stp = (int)(p / iv) % len;
          float want = (ly->gt_pat >> stp) & 1 ? 1.0f : lo;
          g += (want - g) * c;
          lbuf[i][k] *= g;
          if (stereo) lv_r[k] *= g;
        }
        a->gt_g = g;
      }
    }
    /* the taps: the watched layer whole, every layer small (HOME) */
    {
      int w = wl_layer;
      if (w >= 0 && w < OF_LAYERS) { uint32_t p = wsc_w; for (int k = 0; k < m; k++) wsc[(p + k) % WSC_N] = lbuf[w][k] * (S.L[w].level * S.L[w].level * 1.4f); VIBE_RELEASE(); wsc_w = p + m; }
      static int lsc_d;
      for (int k = 0; k < m; k++) if (++lsc_d >= LSC_DIV) {
        lsc_d = 0;
        uint32_t p = lsc_w % LSC_N;
        for (int i = 0; i < OF_LAYERS; i++) { float x = lbuf[i][k] * 90.0f; lsc[i][p] = (int8_t)(x > 127.0f ? 127 : x < -127.0f ? -127 : x); }
        lsc_w++;
      }
      if (lb_live > 0) {                                  /* the SCOPES' bars: 7 one-pole splits a track, the 8 bands' peaks */
        lb_live--;
        static float lz[OF_LAYERS][LB_N - 1], le[OF_LAYERS][LB_N], lc[LB_N - 1]; static float lsr;
        if (lsr != SR) { static const float F[LB_N - 1] = { 90, 220, 500, 1100, 2400, 5000, 10000 };
          for (int b = 0; b < LB_N - 1; b++) lc[b] = 1.0f - vd_exp2(-6.2832f * F[b] / SR * 1.4427f); lsr = SR; }
        float dec = vd_exp2(-(float)m / (SR * 0.08f) * 1.4427f);
        if (lb_rst) { lb_rst = 0; for (int i = 0; i < OF_LAYERS; i++) { for (int b = 0; b < LB_N; b++) le[i][b] = 0.0f; for (int b = 0; b < LB_N - 1; b++) lz[i][b] = 0.0f; } }
        for (int i = 0; i < OF_LAYERS; i++) {
          if (!S.L[i].role) continue;
          float *z = lz[i], pk[LB_N] = { 0 };
          for (int k = 0; k < m; k++) {
            float x = lbuf[i][k], lo = 0.0f;
            for (int b = 0; b < LB_N - 1; b++) { z[b] += lc[b] * (x - z[b]); float v = z[b] - lo; lo = z[b]; v = v < 0 ? -v : v; if (v > pk[b]) pk[b] = v; }
            { float v = x - lo; v = v < 0 ? -v : v; if (v > pk[LB_N - 1]) pk[LB_N - 1] = v; }
          }
          for (int b = 0; b < LB_N; b++) {
            le[i][b] = pk[b] > le[i][b] ? pk[b] : le[i][b] * dec;
            float db = le[i][b] > 1e-5f ? 6.0206f * vd_log2(le[i][b]) : -100.0f;
            int v = (int)((db + 72.0f) / 72.0f * 255.0f); lband[i][b] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
          }
        }
      }
    }

    /* the mix */
    int band_off = ct_band_muted();
    float gs[OF_LAYERS];
    float gl[OF_LAYERS], gr[OF_LAYERS], rs[OF_LAYERS], pm[OF_LAYERS], gw[OF_LAYERS], gd[OF_LAYERS], cg[OF_LAYERS], grs[OF_LAYERS];
    int gated = S.style == ST_80S || S.style == ST_SYNTHWAVE;   /* (27 Dec) the drums' reverb: the GATED ROOM, of_synth.h) */
    int any_cue = 0;
    uint8_t lq[OF_LAYERS];
    for (int i = 0; i < OF_LAYERS; i++) {
      const of_layer *ly = &S.L[i];
      float ex = 1.0f - ly->expr_cut;
      float g = ly->role ? ly->level * ly->level * 1.4f * ex * ex * lf_gain[i] * df_gain[i] * df_lf[i] * pt_xfade_gain(ly, seg_p) * gx_gain(ly) : 0.0f;   /* (an LFO on LEVEL; a DROP; LIVE's fade; a SEGUE) */
      cg[i] = (a_cue_ok && ly->cue) ? g : 0.0f;
      if (cg[i] > 0.0f) any_cue = 1;
      if (any_solo && !ly->solo) g = 0.0f;
      if (cg[i] > 0.0f && ly->mute) g = 0.0f;                 /* cued while muted: the phones only */
      /* notes stop at a mute by themselves (the sequencer skips the layer); sound that is played straight –
         an audio layer, a sample loop, the input – is faded out here */
      if (ly->role == R_AUDIO || ly->role == R_INPUT) {
        float want = ly->mute ? 0.0f : 1.0f;
        a_mute_g[i] += (want - a_mute_g[i]) * 0.25f;
        if (a_mute_g[i] < 0.0005f && ly->mute) a_mute_g[i] = 0.0f;
        if (a_mute_g[i] > 0.9995f && !ly->mute) a_mute_g[i] = 1.0f;
        g *= a_mute_g[i];
      } else a_mute_g[i] = 1.0f;
      if (band_off && i != ct_lane) g = 0.0f;
      float a = (ly->pan + 1.0f) * 0.125f;                    /* 0 .. 0.25 turn: equal power (the stereo input) */
      gl[i] = g * vd_sin(a + 0.25f); gr[i] = g * vd_sin(a);
      gs[i] = g;                                              /* the mono layers go through Siren Space */
      if (ly->role && (lq_n[i] < 4800 || (sp_w & 255) < m)) sp_prepare(i, ly, sub_pos);   /* (QUIET: every 256 samples – the SPACE page still follows) */
      rs[i] = g * (ly->rev + SPC[i].rs); grs[i] = 0.0f;
      if (gated && (ly->role == R_DRUMS || ly->role == R_PERC)) { grs[i] = rs[i] + g * 0.25f; rs[i] = 0.0f; }   /* (into the gated room, a little even at REV 0) */
      pm[i] = ly->pump * 0.85f; gw[i] = ly->role ? g * ly->width * 0.75f : 0.0f; gd[i] = g * ly->dly;
      /* QUIET (29 Nov): a lane under -100 dB for 100 ms is silence – not placed, widened or sent, sample by sample, for
         nothing (stopped, the band was nearly as busy as playing). Its tails are long gone by then. */
      { float pk = 0.0f; for (int k = 0; k < m; k++) { float v = vd_absf(lbuf[i][k]); if (v > pk) pk = v; }
        if (pk < 1e-5f) { if (lq_n[i] < 4800) lq_n[i] += m; } else lq_n[i] = 0;
        lq[i] = lq_n[i] >= 4800; if (lq[i]) for (int k = 0; k < m; k++) lbuf[i][k] = 0.0f; }
    }
    lfo_restore();
    for (int i = 0; i < OF_LAYERS; i++) { PUB.lfo_v[i][0] = lf_out[i][0]; PUB.lfo_v[i][1] = lf_out[i][1]; }
    float dl_len = vd_clamp(SR * 60.0f / bpm * 0.75f, 64.0f, (float)(DL_N - 4));
    float xml[OF_SUB], xmr[OF_SUB], xms[OF_SUB];
    xm_render(xml, xmr, xms, m);                          /* CHRISTMAS: the jingle, beside the band */
    for (int k = 0; k < m; k++) {
      float L = xml[k], R = xmr[k], send = xms[k], sendr = xms[k], dsend = 0.0f, gsend = 0.0f;   /* (the reverb's send: stereo, as Siren Space places the lane – 26 Nov) */
      float pe = pump_env * pump_env;
      /* the ensemble's two slowly moving taps, shared by all layers */
      en_ph += 0.31f / SR; if (en_ph >= 1.0f) en_ph -= 1.0f;
      float d1 = (0.0085f + 0.0030f * vd_sin(en_ph)) * SR, d2 = (0.0125f + 0.0030f * vd_sin(en_ph + 0.37f)) * SR;
      d1 = vd_minf(d1, (float)(en_n - 2)); d2 = vd_minf(d2, (float)(en_n - 2));
      float cu = 0.0f;
      for (int i = 0; i < OF_LAYERS; i++) {
        if (lq[i]) continue;                                   /* (QUIET) */
        float x = lbuf[i][k];
        if (!(x - x == 0.0f)) x = lbuf[i][k] = 0.0f;              /* a layer gone wild (NaN, infinite): silent, not the room too */
        else if (vd_absf(x) > 8.0f) x = x > 0.0f ? 8.0f : -8.0f;     /* (and nothing past +18 dB into the sends) */
        if (any_cue && cg[i] > 0.0f) cu += x * cg[i] * 0.707f;
        if (gw[i] > 0.0f) {
          float ax = vd_absf(x); if (ax > lpeak[i]) lpeak[i] = ax;
          x *= 1.0f - pm[i] * pe;
          float wl, wr;
          ensemble_tick(i, x, &wl, &wr, d1, d2);
          float sl, sr; sp_tick(i, x, &sl, &sr);
          L += sl * gs[i] + wl * gw[i]; R += sr * gs[i] + wr * gw[i];
          if (xp_on) xp_layer(i, sl * gs[i] + wl * gw[i], sr * gs[i] + wr * gw[i]);
          send += x * rs[i] * SPC[i].gl * 1.414f; sendr += x * rs[i] * SPC[i].gr * 1.414f; dsend += x * gd[i]; gsend += x * grs[i];
          continue;
        }
        if (lv_on && i == lv_slot && lv_st) {                 /* the stereo input: left and right through the balance */
          float xr = lv_r[k];
          float ax = vd_maxf(vd_absf(x), vd_absf(xr)); if (ax > lpeak[i]) lpeak[i] = ax;
          float duck = 1.0f - pm[i] * pe;
          x *= duck; xr *= duck;
          L += x * gl[i] * 1.414f; R += xr * gr[i] * 1.414f;
          if (xp_on) xp_layer(i, x * gl[i] * 1.414f, xr * gr[i] * 1.414f);
          send += x * rs[i]; sendr += xr * rs[i]; dsend += (x + xr) * 0.5f * gd[i];
          continue;
        }
        if (x == 0.0f) continue;
        float ax = vd_absf(x); if (ax > lpeak[i]) lpeak[i] = ax;
        x *= 1.0f - pm[i] * pe;
        float sl, sr; sp_tick(i, x, &sl, &sr);
        L += sl * gs[i]; R += sr * gs[i]; send += x * rs[i] * SPC[i].gl * 1.414f; sendr += x * rs[i] * SPC[i].gr * 1.414f; dsend += x * gd[i]; gsend += x * grs[i];
        if (xp_on) xp_layer(i, sl * gs[i], sr * gs[i]);
      }
      if (++en_pos >= en_n) en_pos = 0;
      if (++sp_w >= SP_D) sp_w = 0;
      pump_env = pump_env > pump_c ? pump_env - pump_c : 0.0f;
      float dlo_l, dlo_r;
      /* QUIET (29 Nov): nothing into the delay and the room for 6 s – their tails long under -100 dB – they rest, and the
         master with them while it is silent (a stopped band cost nearly what a playing one did) */
      if (vd_absf(send) + vd_absf(sendr) + vd_absf(dsend) + vd_absf(gsend) > 1e-6f) fx_q = 0; else if (fx_q < 6 * 48000) fx_q++;
      int fx_rest = fx_q >= (int)(6.0f * SR);
      float rl = 0.0f, rr = 0.0f;
      if (fx_rest) dlo_l = dlo_r = 0.0f;
      else {
        delay_tick(dsend, dl_len, 0.38f, &dlo_l, &dlo_r);
        reverb_tick(send * 0.5f + dlo_l * 0.08f, sendr * 0.5f + dlo_r * 0.08f, &rl, &rr);
      }
      if (gated && !fx_rest) { float gl2, gr2; gated_tick(gsend, &gl2, &gr2); rl += gl2 * 2.0f; rr += gr2 * 2.0f; }   /* (the gated room: with the hall's return) */
      L += rl * 0.38f + dlo_l * 0.55f; R += rr * 0.38f + dlo_r * 0.55f;
      float xfl = rl * 0.38f + dlo_l * 0.55f, xfr = rr * 0.38f + dlo_r * 0.55f;
      float pv = PV.on ? pv_tick() : 0.0f;
      if (!a_cue_ok) { L += pv; R += pv; }
      float click = ct_tick(in, in2, s0 + k);
      df_frame(&L, &R);                                   /* DROP / FILL: riser, sweep, beat repeat, tape stop */
      if (!(fx_rest && L == 0.0f && R == 0.0f)) master_tick(&L, &R);
      { static float mg = 1.0f; float t = S.mvol >= 200 ? 0.0f : vd_exp2(S.mvol * -0.5f * 0.16609640f); mg += (t - mg) * 0.002f; L *= mg; R *= mg; }   /* the master volume, after the bus (glides: no zipper) */
      if (xp_on) xp_frame(xfl, xfr, L, R);
      if (RS.state == RS_REC) rs_tick(RS.layer < OF_LAYERS ? lbuf[RS.layer][k] : (L + R) * 0.5f);
      { const float *gsrc = (LV.on && LV.mode == 1) ? in2 : in; if (gsrc) gr_tick(gsrc[s0 + k]); }
      if (a_cue_ok) {
        /* the headphones: the mix, and on top what only the player hears – cued layers, the preview, the click */
        float h = cu + pv + click;
        cue_l[s0 + k] = vd_clamp(L + h, -1.0f, 1.0f); cue_r[s0 + k] = vd_clamp(R + h, -1.0f, 1.0f);
      } else { L = vd_clamp(L + click, -1.0f, 1.0f); R = vd_clamp(R + click, -1.0f, 1.0f); }
      out_l[s0 + k] = L; out_r[s0 + k] = R;
      /* meters */
      float al = vd_absf(L), ar = vd_absf(R);
      if (al > m_pl) m_pl = al;
      if (ar > m_pr) m_pr = ar;
      c_lr = c_lr * 0.9995f + L * R; c_ll = c_ll * 0.9995f + L * L; c_rr = c_rr * 0.9995f + R * R;
      if (++scope_div >= 3) {
        scope_div = 0;
        uint32_t sw = scope_w;
        scope_l[sw % SCOPE_N] = (int8_t)(vd_clamp(L, -1.0f, 1.0f) * 127.0f);
        scope_r[sw % SCOPE_N] = (int8_t)(vd_clamp(R, -1.0f, 1.0f) * 127.0f);
        VIBE_RELEASE();
        scope_w = sw + 1;
      }
    }
    PUB.voices = (uint8_t)(nv + nfm);
    PUB.load = (0.0035f * nv + 0.0050f * nfm + 0.0012f * nd + 0.015f) / 0.25f;
    a_work_n += m;
  }
  if (a_idle_n && !a_work_n) PUB.load = 0.0f;            /* (IDLE: resting – the LOAD bar says so) */
  a_idle_n = a_work_n = 0;
  PUB.playing = (uint8_t)running;
  PUB.bpm = bpm;
  a_clock += (uint64_t)frames;
  for (int i = 0; i < OF_LAYERS; i++) { PUB.sp_az[i] = sp_az_now[i]; PUB.sp_dist[i] = sp_dist_now[i]; PUB.sp_h[i] = sp_h_now[i]; }
  rv_room(ROOM_SIZE, ROOM_TONE);
  /* meters, once a block */
  float dec = vd_coef(0.30f, SR / (float)(frames > 0 ? frames : 1));
  for (int i = 0; i < OF_LAYERS; i++) { PUB.meter[i] = lpeak[i]; lpeak[i] *= dec; }
  PUB.peak_l = m_pl; PUB.peak_r = m_pr; m_pl *= dec; m_pr *= dec;
  CT.peak *= dec;
  LV.in_l *= dec; LV.in_r *= dec; LV.out_l *= dec; LV.out_r *= dec;
  LV2.in_l *= dec; LV2.in_r *= dec; LV2.out_l *= dec; LV2.out_r *= dec;
  float den = vd_sqrt(c_ll * c_rr);
  PUB.corr = den > 1e-9f ? c_lr / den : 1.0f;
}

/* ================================================================================================================
 * init
 * ================================================================================================================ */
static void ui_init(void);

static void ms_load(void);
static void ml_load(void);
static void pd_load(void);
static void ss_resume(void);
static void st_init(void);                                /* (of_stage.h) */
static void theme_load(void);                             /* (of_ui.h) */
static void sxp_load(void);                               /* (of_ui.h: SAMPLE PADS) */
static void xmas_init(void);                              /* (of_xmasui.h) */
void vibe_on_init(float sample_rate)
{
  SR = sample_rate;
  vibe_notes(VIBE_NOTES);
  theme_load(); sxp_load(); vf_mode(VF_ON_HOLD);                                   /* FOCUS: DATA stays Overfall's; held 0.6 s, the frame */
  vibe_play_keys(0);                                     /* PLAY KEYS: Overfall's own – the groove's key and scale, all thirteen (of_ui.h) */
  vibe_extras_own(1);   /* knob pushes come to us, not as pads 1-4 */
  /* (10 Dec) SHIFT + DATA no longer walks FOCUS: it is UNDO / REDO now; FOCUS stays on DATA held */
  vf_clicks(1);                                          /* the plugin and the browser: a click on a key or a knob */
  st_init();                                             /* the stage (SDK 23): a bigger picture in the plugin and the browser */
  reverb_init();
  fx_init(); ch_n = SR > 100000.0f ? CH_N : 2048;
  board_default(board, &board_n);
  board_default(board2, &board2_n);
  au_publish();
  wt_init();
  lib_init();                                            /* the library's made sounds (read-only from here) */
  lvl_init();                                            /* their trims (of_levels.h) */
  gr_init();
  sp_init();
  { char p[VIBE_MEDIA_PATH]; int a, b, c; vibe_media_dropped(p, sizeof p, &a, &b, &c); }   /* drops are welcome */
  vibe_outputs(VIBE_OUT_CUE);
  ms_load();
  ml_load();
  { uint8_t v = 0; if (vibe_store_read("phones", &v, 1) == 1) PH_PRIVATE = v & 1; }
  pd_load();
  /* a fresh session at every start: a counter kept on the device makes each start different */
  uint32_t starts = 0;
  if (vibe_store_read("starts", &starts, sizeof starts) != (int)sizeof starts) starts = 0;
  starts++;
  vibe_store_write("starts", &starts, sizeof starts);
  of_settings st;
  int sr_ = vibe_store_read("settings", &st, sizeof st);
  if (sr_ == (int)sizeof st) SET = st;
  else if (sr_ >= 16) {                                    /* from an older version: what it had */
    SET.tempo_min = st.tempo_min; SET.tempo_max = st.tempo_max; SET.key = st.key; SET.mood = st.mood;
    if (sr_ >= 28) { SET.form = st.form; SET.keychg = st.keychg; SET.all_scales = st.all_scales; }
  }
  if (SET.tempo_min < 40 || SET.tempo_min > 240) SET.tempo_min = 40;   /* (a damaged file: back in range) */
  if (SET.tempo_max < SET.tempo_min || SET.tempo_max > 240) SET.tempo_max = 240;
  if (SET.key < -1 || SET.key > 11) SET.key = -1;
  if (SET.mood < -1 || SET.mood > 1) SET.mood = -1;
  if (SET.form < 0 || SET.form >= FORM_COUNT) SET.form = 0;
  SET.keychg = SET.keychg != 0; SET.all_scales = SET.all_scales != 0;
  a_playing = (uint8_t)(SET.autostart != 0);                 /* the band waits for PLAY, unless asked to start */
  comp_new(starts * 2654435761u ^ 0x0F4E7A11u);
  song_new(starts * 2654435761u ^ 0x0F4E7A11u);
  ss_resume();                                             /* the last session, when there is one and it is asked for */
  publish_session();
  publish_bar(0);
  ud_init();
  xmas_init();
  ui_init();
}

#include "of_boot.h"
#include "of_ui.h"
/* the 1.0 session format, frozen: these sizes must not change (a new setting takes bytes from a spare[]) */
_Static_assert(sizeof(of_patch) == 128, "of_patch: frozen at 128 bytes");
_Static_assert(sizeof(of_layer) == 2708, "of_layer: frozen");
_Static_assert(sizeof(of_session) == 43676, "of_session: frozen");
_Static_assert(sizeof(of_tmpl) == 168, "of_tmpl (templates): frozen");
_Static_assert(sizeof(of_kit) == 668, "of_kit: frozen");
_Static_assert(sizeof(of_usound) == 148, "of_usound (your sounds): frozen");
_Static_assert(sizeof(of_pat) == 43360, "of_pat (patterns): frozen");
_Static_assert(sizeof(of_ssfile) == 64072, "of_ssfile (a session slot, a song file): frozen");
