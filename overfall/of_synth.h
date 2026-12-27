/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the sound engines (analog-style, FM, drum synthesis), the voice pools and the presets.
 * Everything here runs in the audio flow.
 */
#ifndef OF_SYNTH_H
#define OF_SYNTH_H
#include "of_core.h"

/* ================================================================================================================
 * presets
 * ================================================================================================================ */
typedef struct { const char *name; uint16_t roles; of_patch patch; } of_preset;
#define RB(r) (1u << (r))
#define RB_INIT (1u << 15)                /* a plain start for SOUND design: the composer never picks it */
#define RB_STYLE (1u << 14)               /* a style's own (a marching kit): a rolled groove never picks it, NEW SONG and you do */
#define RB_MELODY (RB(R_BASS) | RB(R_CHORDS) | RB(R_PAD) | RB(R_LEAD) | RB(R_PLUCK) | RB(R_TEXTURE))

#define AN(w1, w2, t2, dt, m2, nz, cut, res, ea, fa, fd, fs, fr, aa, ad, as, ar, drv, gl) \
  { .engine = E_ANALOG, .p.an = { w1, w2, t2, dt, m2, nz, cut, res, ea, fa, fd, fs, fr, aa, ad, as, ar, drv, gl } }
#define FM(al, r1, r2, r3, r4, l1, l2, l3, l4, d1, d2, d3, d4, s1, s2, s3, s4, fb, at, rl, vb) \
  { .engine = E_FM, .p.fm = { al, { r1, r2, r3, r4 }, { l1, l2, l3, l4 }, { d1, d2, d3, d4 }, { s1, s2, s3, s4 }, fb, at, rl, vb } }
#define PM(ty, dc, br, bo, hd, dt, rl, vb) { .engine = E_PHYS, .p.pm = { ty, dc, br, bo, hd, dt, rl, vb } }
#define WT(tb, ps, pe, pd, lr, lp, dt, ct, rs, ea, aa, ad, as, ar) \
  { .engine = E_WAVE, .p.wt = { tb, ps, pe, pd, lr, lp, dt, ct, rs, ea, aa, ad, as, ar } }
#define GR(sr, sz, dn, sp, ps, sc, dt, aa, ar) { .engine = E_GRAIN, .p.gr = { sr, 0, sz, dn, sp, ps, sc, dt, aa, ar, 0.0f } }
#define DR(tu, kd, kp, st, ss, hd, ht, drv) { .engine = E_DRUM, .p.dr = { tu, kd, kp, st, ss, hd, ht, drv, 0, 0, 0 } }
#define DRK(tu, kd, kp, st, ss, hd, ht, drv, kk, sk, hk) { .engine = E_DRUM, .p.dr = { tu, kd, kp, st, ss, hd, ht, drv, kk, sk, hk } }
#define ME(tp, tn, wb, ag, at, ln, rl) { .engine = E_REEL, .p.me = { tp, tn, wb, ag, at, ln, rl } }

static const of_preset PRESET[] = {
  /* drums */
  { "TIGHT KIT",  RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.32f, 0.55f, 0.45f, 0.60f, 0.045f, 0.55f, 0.15f, KK_ROUND, SK_CRACK, HK_NOISE) },
  { "BOOM KIT",   RB(R_DRUMS) | RB(R_PERC), DRK(-2.0f, 0.60f, 0.70f, 0.35f, 0.45f, 0.060f, 0.40f, 0.35f, KK_808, SK_808, HK_METAL) },
  { "CLUB KIT",   RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.42f, 0.80f, 0.55f, 0.70f, 0.035f, 0.70f, 0.25f, KK_909, SK_909, HK_METAL) },
  { "SOFT KIT",   RB(R_DRUMS) | RB(R_PERC), DRK(1.0f, 0.28f, 0.35f, 0.30f, 0.35f, 0.050f, 0.30f, 0.05f, KK_ACOUSTIC, SK_BRUSH, HK_DARK) },
  /* AMBIENT: slow air, long tails */
  { "HALO PAD",     RB(R_PAD) | RB(R_TEXTURE), AN(0, 0, 0.0f, 14.0f, 0.5f, 0.02f, 800.0f, 0.10f, 0.6f, 3.0f, 3.0f, 0.70f, 4.0f,
                                2.5f, 2.0f, 0.90f, 4.5f, 0.0f, 0.0f) },
  { "DEEP DRONE",   RB(R_BASS) | RB(R_TEXTURE) | RB(R_PAD), AN(3, 0, -12.0f, 6.0f, 0.30f, 0.05f, 500.0f, 0.15f, 0.4f, 3.0f, 3.0f, 0.80f, 5.0f,
                                3.0f, 2.0f, 1.0f, 6.0f, 0.0f, 0.0f) },
  { "STAR BELLS",   RB(R_PLUCK) | RB(R_TEXTURE) | RB(R_LEAD), PM(PM_BELL, 6.0f, 0.55f, 0.0f, 0.25f, 0.2f, 3.0f, 0.0f) },
  /* COSMIC SYNTH: the 70s and 80s synth records – a brass lead that swells, a string machine, a sequencer, a rhythm box */
  { "CS BRASS",     RB(R_LEAD) | RB(R_CHORDS), AN(0, 0, 0.0f, 10.0f, 0.5f, 0.0f, 700.0f, 0.25f, 2.6f, 0.35f, 1.2f, 0.55f, 1.2f,
                                0.12f, 0.8f, 0.85f, 1.6f, 0.15f, 0.04f) },
  { "STRING MACHINE", RB(R_PAD) | RB(R_CHORDS), AN(0, 0, 12.0f, 15.0f, 0.5f, 0.0f, 2600.0f, 0.05f, 0.3f, 0.3f, 1.0f, 0.80f, 1.5f,
                                0.60f, 1.0f, 0.90f, 1.8f, 0.0f, 0.0f) },
  { "SEQ SQUARE",   RB(R_BASS) | RB(R_PLUCK), AN(1, 0, -12.0f, 5.0f, 0.30f, 0.0f, 600.0f, 0.45f, 2.8f, 0.001f, 0.18f, 0.10f, 0.10f,
                                0.002f, 0.25f, 0.40f, 0.12f, 0.20f, 0.0f) },
  { "RHYTHM BOX",   RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(2.0f, 0.22f, 0.30f, 0.25f, 0.30f, 0.030f, 0.35f, 0.0f, KK_ROUND, SK_CLASSIC, HK_NOISE) },
  /* bass */
  { "SUB BASS",   RB(R_BASS), AN(3, 2, 0.0f, 0.0f, 0.25f, 0.0f, 900.0f, 0.10f, 0.5f, 0.001f, 0.20f, 0.0f, 0.10f,
                                0.003f, 0.30f, 0.85f, 0.08f, 0.10f, 0.0f) },
  { "ROUND BASS", RB(R_BASS), AN(0, 1, -12.0f, 0.0f, 0.45f, 0.0f, 320.0f, 0.25f, 2.6f, 0.001f, 0.25f, 0.15f, 0.10f,
                                0.002f, 0.40f, 0.70f, 0.06f, 0.25f, 0.0f) },
  { "SQUARE BASS",RB(R_BASS), AN(1, 0, 0.0f, 4.0f, 0.30f, 0.0f, 500.0f, 0.35f, 2.0f, 0.001f, 0.18f, 0.10f, 0.08f,
                                0.002f, 0.30f, 0.60f, 0.05f, 0.35f, 0.02f) },
  { "FM BASS",    RB(R_BASS), FM(1, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 0.55f, 0.6f, 0.30f, 1.2f, 0.25f, 1.0f, 0.15f,
                                0.7f, 0.2f, 0.6f, 0.1f, 0.15f, 0.002f, 0.08f, 0.5f) },
  /* chords */
  { "E PIANO",    RB(R_CHORDS) | RB(R_PLUCK), FM(1, 1.0f, 1.0f, 1.0f, 14.0f, 1.0f, 0.32f, 0.5f, 0.10f, 1.6f, 0.9f, 1.4f, 0.12f,
                                0.2f, 0.1f, 0.2f, 0.0f, 0.0f, 0.002f, 0.35f, 0.6f) },
  { "POLY STAB",  RB(R_CHORDS) | RB(R_PLUCK), AN(0, 0, 0.0f, 9.0f, 0.5f, 0.0f, 900.0f, 0.30f, 2.8f, 0.001f, 0.22f, 0.10f, 0.15f,
                                0.002f, 0.35f, 0.25f, 0.18f, 0.10f, 0.0f) },
  { "GLASS STAB", RB(R_CHORDS), FM(2, 1.0f, 2.0f, 1.0f, 3.0f, 1.0f, 0.28f, 0.22f, 0.12f, 0.9f, 0.4f, 0.6f, 0.3f,
                                0.3f, 0.1f, 0.2f, 0.1f, 0.05f, 0.002f, 0.30f, 0.5f) },
  { "WARM KEYS",  RB(R_CHORDS), AN(2, 0, 12.0f, 3.0f, 0.25f, 0.0f, 1400.0f, 0.15f, 1.2f, 0.004f, 0.6f, 0.3f, 0.3f,
                                0.004f, 0.8f, 0.55f, 0.30f, 0.05f, 0.0f) },
  /* pads */
  { "WARM PAD",   RB(R_PAD) | RB(R_TEXTURE), AN(0, 0, 0.0f, 12.0f, 0.5f, 0.0f, 1200.0f, 0.15f, 0.8f, 0.9f, 1.5f, 0.6f, 1.2f,
                                0.70f, 1.0f, 0.85f, 1.4f, 0.0f, 0.0f) },
  { "SOFT PAD",   RB(R_PAD), AN(2, 1, 7.0f, 8.0f, 0.3f, 0.0f, 900.0f, 0.20f, 0.6f, 1.2f, 2.0f, 0.5f, 1.5f,
                                1.10f, 1.0f, 0.90f, 1.8f, 0.0f, 0.0f) },
  { "FM PAD",     RB(R_PAD), FM(1, 1.0f, 2.0f, 1.0f, 1.0f, 1.0f, 0.18f, 0.7f, 0.10f, 3.0f, 3.0f, 3.0f, 3.0f,
                                0.9f, 0.6f, 0.9f, 0.5f, 0.05f, 0.80f, 1.6f, 0.2f) },
  /* leads */
  { "BRIGHT LEAD",RB(R_LEAD), AN(0, 1, 0.0f, 7.0f, 0.45f, 0.0f, 2600.0f, 0.30f, 1.4f, 0.002f, 0.30f, 0.40f, 0.20f,
                                0.004f, 0.30f, 0.80f, 0.18f, 0.25f, 0.04f) },
  { "SOFT LEAD",  RB(R_LEAD), AN(2, 3, 12.0f, 3.0f, 0.30f, 0.0f, 2000.0f, 0.10f, 0.6f, 0.02f, 0.40f, 0.60f, 0.30f,
                                0.02f, 0.40f, 0.85f, 0.25f, 0.05f, 0.06f) },
  { "FM BRASS",   RB(R_LEAD) | RB(R_CHORDS), FM(1, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.45f, 0.8f, 0.30f, 0.6f, 0.30f, 0.6f, 0.30f,
                                0.8f, 0.6f, 0.8f, 0.5f, 0.10f, 0.03f, 0.15f, 0.6f) },
  /* plucks */
  { "PLUCK",      RB(R_PLUCK), AN(0, 1, 12.0f, 5.0f, 0.3f, 0.0f, 700.0f, 0.30f, 3.2f, 0.001f, 0.16f, 0.0f, 0.12f,
                                0.001f, 0.28f, 0.0f, 0.20f, 0.10f, 0.0f) },
  { "FM PLUCK",   RB(R_PLUCK), FM(0, 1.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.30f, 0.35f, 0.20f, 0.45f, 0.12f, 0.20f, 0.10f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.10f, 0.001f, 0.20f, 0.6f) },
  { "MALLET",     RB(R_PLUCK), FM(1, 1.0f, 4.0f, 1.0f, 1.0f, 1.0f, 0.25f, 0.35f, 0.12f, 0.7f, 0.08f, 0.6f, 0.12f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.001f, 0.30f, 0.5f) },
  /* texture */
  { "AIR",        RB(R_TEXTURE), AN(3, 3, 7.0f, 6.0f, 0.4f, 0.55f, 2400.0f, 0.45f, 0.5f, 1.5f, 2.0f, 0.7f, 2.0f,
                                1.80f, 1.0f, 0.90f, 2.5f, 0.0f, 0.0f) },
  { "DRIFT",      RB(R_TEXTURE), AN(0, 0, 0.07f, 25.0f, 0.5f, 0.15f, 700.0f, 0.55f, 1.0f, 2.5f, 3.0f, 0.4f, 2.0f,
                                2.20f, 1.0f, 0.90f, 3.0f, 0.0f, 0.0f) },
  /* physical: modelled strings, bars, bells, pipes */
  { "NYLON",      RB(R_PLUCK) | RB(R_CHORDS), PM(PM_STRING, 2.5f, 0.45f, 0.6f, 0.4f, 0.0f, 0.30f, 0.0f) },
  { "HARP",       RB(R_PLUCK) | RB(R_TEXTURE), PM(PM_STRING, 3.5f, 0.65f, 0.3f, 0.2f, 0.0f, 0.60f, 0.0f) },
  { "PICK BASS",  RB(R_BASS), PM(PM_STRING, 1.6f, 0.35f, 0.8f, 0.7f, 0.0f, 0.12f, 0.0f) },
  { "MARIMBA",    RB(R_PLUCK) | RB(R_CHORDS), PM(PM_MARIMBA, 0.9f, 0.60f, 0.0f, 0.5f, 0.0f, 0.30f, 0.0f) },
  { "VIBES",      RB(R_CHORDS) | RB(R_PAD), PM(PM_VIBES, 2.5f, 0.50f, 0.0f, 0.3f, 0.0f, 0.80f, 0.5f) },
  { "BELLS",      RB(R_TEXTURE) | RB(R_LEAD), PM(PM_BELL, 3.0f, 0.70f, 0.0f, 0.4f, 0.3f, 1.20f, 0.0f) },
  { "KALIMBA",    RB(R_PLUCK), PM(PM_KALIMBA, 1.2f, 0.50f, 0.0f, 0.6f, 0.0f, 0.40f, 0.0f) },
  { "FLUTE",      RB(R_LEAD), PM(PM_BLOWN, 1.0f, 0.55f, 0.0f, 0.30f, 0.0f, 0.15f, 0.5f) },
  { "PAN FLUTE",  RB(R_LEAD) | RB(R_TEXTURE), PM(PM_BLOWN, 1.0f, 0.40f, 0.0f, 0.70f, 0.0f, 0.25f, 0.2f) },
  /* wavetable */
  { "GLASS PAD",  RB(R_PAD), WT(5, 0.2f, 0.3f, 2.0f, 0.15f, 0.3f, 8.0f, 3000.0f, 0.10f, 0.5f, 0.80f, 1.5f, 0.80f, 1.5f) },
  { "VOWEL LEAD", RB(R_LEAD), WT(2, 0.3f, 0.0f, 0.5f, 0.50f, 0.3f, 6.0f, 4000.0f, 0.20f, 0.3f, 0.01f, 0.3f, 0.85f, 0.2f) },
  { "PPG KEYS",   RB(R_CHORDS) | RB(R_PLUCK), WT(3, 0.1f, 0.6f, 0.4f, 0.0f, 0.0f, 0.0f, 3500.0f, 0.15f, 1.0f, 0.002f, 0.5f, 0.40f, 0.3f) },
  { "WOBBLE BASS",RB(R_BASS), WT(7, 0.3f, 0.0f, 0.5f, 2.0f, 0.4f, 0.0f, 900.0f, 0.35f, 0.8f, 0.002f, 0.3f, 0.80f, 0.1f) },
  { "DIGI PLUCK", RB(R_PLUCK), WT(3, 0.7f, -0.5f, 0.2f, 0.0f, 0.0f, 5.0f, 2500.0f, 0.25f, 2.0f, 0.001f, 0.35f, 0.15f, 0.25f) },
  { "ORGAN",      RB(R_CHORDS) | RB(R_PAD), WT(4, 0.6f, 0.0f, 0.5f, 0.0f, 0.0f, 4.0f, 6000.0f, 0.05f, 0.0f, 0.005f, 0.1f, 1.0f, 0.08f) },
  { "SWEEP PAD",  RB(R_PAD) | RB(R_TEXTURE), WT(6, 0.1f, 0.7f, 4.0f, 0.07f, 0.2f, 10.0f, 2200.0f, 0.20f, 0.5f, 1.20f, 2.0f, 0.80f, 2.0f) },
  { "SYNC LEAD",  RB(R_LEAD), WT(6, 0.4f, 0.4f, 0.3f, 0.30f, 0.2f, 5.0f, 5000.0f, 0.20f, 0.4f, 0.005f, 0.2f, 0.80f, 0.2f) },
  /* grain */
  { "CLOUD PAD",  RB(R_PAD) | RB(R_TEXTURE), GR(0, 0.120f, 30.0f, 0.30f, 0.2f, 0.05f, 12.0f, 1.0f, 2.0f) },
  { "CHOIR",      RB(R_PAD) | RB(R_CHORDS), GR(0, 0.080f, 45.0f, 0.10f, 0.5f, 0.02f, 8.0f, 0.4f, 1.2f) },
  { "GLASS DUST", RB(R_TEXTURE), GR(1, 0.035f, 18.0f, 0.80f, 0.3f, 0.10f, 25.0f, 0.5f, 2.5f) },
  { "BREATH",     RB(R_TEXTURE) | RB(R_PAD), GR(2, 0.150f, 20.0f, 0.60f, 0.4f, 0.03f, 5.0f, 1.5f, 2.5f) },
  { "BASIC BASS", RB(R_BASS), WT(0, 0.8f, -0.4f, 0.3f, 0.0f, 0.0f, 0.0f, 700.0f, 0.30f, 1.5f, 0.002f, 0.25f, 0.70f, 0.1f) },
  /* INIT: a plain start for designing a sound of your own (never picked by the composer) – always at the end */
  { "INIT ANALOG", RB_INIT | RB_MELODY, AN(0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 8000.0f, 0.0f, 0.0f, 0.001f, 0.3f, 1.0f, 0.2f,
                                0.002f, 0.3f, 0.80f, 0.20f, 0.0f, 0.0f) },
  { "INIT FM",     RB_INIT | RB_MELODY, FM(0, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.30f, 0.0f, 0.0f, 1.0f, 0.5f, 1.0f, 1.0f,
                                1.0f, 0.8f, 1.0f, 1.0f, 0.0f, 0.002f, 0.20f, 0.0f) },
  { "INIT WAVE",   RB_INIT | RB_MELODY, WT(0, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 8000.0f, 0.0f, 0.0f, 0.002f, 0.3f, 0.80f, 0.2f) },
  { "INIT PHYS",   RB_INIT | RB_MELODY, PM(PM_STRING, 2.0f, 0.50f, 0.3f, 0.5f, 0.0f, 0.30f, 0.0f) },
  { "INIT GRAIN",  RB_INIT | RB_MELODY, GR(0, 0.080f, 20.0f, 0.20f, 0.3f, 0.02f, 5.0f, 0.3f, 1.0f) },
  { "INIT DRUMS",  RB_INIT | RB(R_DRUMS) | RB(R_PERC), DR(0.0f, 0.40f, 0.60f, 0.40f, 0.50f, 0.050f, 0.50f, 0.0f) },
  /* reeltape: tapes of strings, flute, choir, brass (added after the INIT sounds: the numbers before stay) */
  { "REEL STRINGS", RB(R_PAD) | RB(R_CHORDS), ME(ME_STRINGS, 0.45f, 0.35f, 0.25f, 0.12f, 0.0f, 0.15f) },
  { "REEL FLUTE",   RB(R_LEAD) | RB(R_PAD), ME(ME_FLUTE, 0.40f, 0.40f, 0.30f, 0.06f, 0.0f, 0.10f) },
  { "REEL CHOIR",   RB(R_PAD) | RB(R_TEXTURE), ME(ME_CHOIR, 0.40f, 0.30f, 0.30f, 0.18f, 0.0f, 0.20f) },
  { "REEL BRASS",   RB(R_CHORDS) | RB(R_LEAD), ME(ME_BRASS, 0.50f, 0.25f, 0.20f, 0.08f, 0.0f, 0.10f) },
  { "INIT REELTAPE",    RB_INIT | RB_MELODY, ME(ME_STRINGS, 0.50f, 0.30f, 0.20f, 0.08f, 0.0f, 0.12f) },
  /* more kits (1.0: appended – the sound numbers before them stay) */
  { "TECHNO KIT", RB(R_DRUMS) | RB(R_PERC), DRK(-1.0f, 0.50f, 0.85f, 0.50f, 0.80f, 0.030f, 0.80f, 0.45f, KK_HARD, SK_CRACK, HK_METAL) },
  { "LO-FI KIT",  RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.35f, 0.50f, 0.60f, 0.40f, 0.055f, 0.25f, 0.30f, KK_LOFI, SK_909, HK_DARK) },
  { "DISCO KIT",  RB(R_DRUMS) | RB(R_PERC), DRK(1.0f, 0.30f, 0.45f, 0.65f, 0.55f, 0.070f, 0.60f, 0.10f, KK_ACOUSTIC, SK_CLASSIC, HK_NOISE) },
  { "TRAP KIT",   RB(R_DRUMS) | RB(R_PERC), DRK(-3.0f, 1.20f, 0.40f, 0.40f, 0.85f, 0.025f, 0.75f, 0.20f, KK_808, SK_CRACK, HK_METAL) },
  { "SESSION DRUMS", RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.34f, 0.45f, 0.60f, 0.60f, 0.050f, 0.55f, 0.10f, KK_ACOUSTIC, SK_ACOUSTIC, HK_ACOUSTIC) },
  /* the styles' own (RB_STYLE: a rolled groove leaves them be; they come with JAZZ, BIG BAND, FANFARE, LOUNGE) */
  { "JAZZ BRUSHES", RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(1.0f, 0.30f, 0.25f, 0.55f, 0.45f, 0.040f, 0.45f, 0.0f, KK_ACOUSTIC, SK_BRUSH, HK_ACOUSTIC) },
  { "BIG BAND KIT", RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.36f, 0.50f, 0.65f, 0.70f, 0.045f, 0.60f, 0.15f, KK_ACOUSTIC, SK_ACOUSTIC, HK_ACOUSTIC) },
  { "MARCHING KIT", RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(0.0f, 0.60f, 0.40f, 0.55f, 0.80f, 0.050f, 0.65f, 0.10f, KK_CONCERT, SK_MARCH, HK_ACOUSTIC) },
  { "FEATHER KIT",  RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(-1.0f, 0.38f, 0.18f, 0.25f, 0.20f, 0.040f, 0.20f, 0.0f, KK_ROUND, SK_BRUSH, HK_DARK) },   /* DOWNTEMPO's: soft round kick, brushes, dark short hats */
  { "LOUNGE KIT",   RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(1.0f, 0.26f, 0.30f, 0.40f, 0.35f, 0.050f, 0.30f, 0.0f, KK_ACOUSTIC, SK_BRUSH, HK_DARK) },
  /* nature, for the SFX lane (1.0: appended; RB_STYLE: a rolled groove leaves them be – you pick them, or ADD) */
  { "RAIN",            RB_STYLE | RB(R_TEXTURE), PM(PM_RAIN, 1.0f, 0.50f, 0.40f, 0.50f, 0.0f, 2.5f, 0.0f) },
  { "DROPLETS",        RB_STYLE | RB(R_TEXTURE) | RB(R_PLUCK), PM(PM_DROPS, 2.0f, 0.50f, 0.50f, 0.30f, 4.0f, 1.5f, 0.0f) },
  { "WATERFALL",       RB_STYLE | RB(R_TEXTURE), PM(PM_FALLS, 1.0f, 0.50f, 0.60f, 0.50f, 0.0f, 3.0f, 0.0f) },
  { "ROLLING THUNDER", RB_STYLE | RB(R_TEXTURE), PM(PM_THUNDER, 7.0f, 0.40f, 0.60f, 0.40f, 0.0f, 5.0f, 0.0f) },
  /* Christmas (1.0: appended; RB_STYLE: you pick them, or the Christmas jingle does) */
  { "SLEIGH BELLS",    RB_STYLE | RB(R_PERC) | RB(R_TEXTURE), PM(PM_SLEIGH, 0.35f, 0.70f, 0.0f, 0.55f, 0.0f, 0.30f, 0.0f) },
  { "HANDBELLS",       RB_STYLE | RB(R_LEAD) | RB(R_PLUCK), PM(PM_HANDBELL, 3.5f, 0.60f, 0.0f, 0.30f, 0.0f, 2.00f, 0.0f) },
  { "CHURCH BELL",     RB_STYLE | RB(R_TEXTURE), PM(PM_CHURCH, 7.0f, 0.60f, 0.0f, 0.50f, 0.0f, 6.00f, 0.0f) },
  { "CELESTA",         RB_STYLE | RB(R_PLUCK) | RB(R_LEAD) | RB(R_CHORDS), PM(PM_CELESTA, 1.6f, 0.60f, 0.0f, 0.40f, 0.0f, 0.60f, 0.0f) },
  /* NU-METAL (24 Nov, appended: the numbers before stay): drop-tuned guitars through an amp, a clean one, a tight kit, the
     DJ's scratches, a grand for the ballads, a bass that growls. The amp guitars and the kit are the style's own. */
  { "DIST GUITAR",     RB_STYLE | RB(R_CHORDS) | RB(R_LEAD), PM(PM_DGTR, 3.0f, 0.55f, 0.65f, 0.65f, 0.0f, 0.06f, 0.0f) },
  { "LEAD GUITAR",     RB_STYLE | RB(R_LEAD), PM(PM_DGTR, 5.0f, 0.65f, 0.30f, 0.85f, 0.0f, 0.25f, 0.0f) },
  { "CLEAN GUITAR",    RB(R_PLUCK) | RB(R_CHORDS), PM(PM_EGTR, 2.4f, 0.60f, 0.30f, 0.55f, 0.0f, 0.35f, 0.0f) },
  { "METAL KIT",       RB_STYLE | RB(R_DRUMS) | RB(R_PERC), DRK(-1.0f, 0.30f, 0.95f, 0.70f, 0.85f, 0.040f, 0.65f, 0.30f, KK_HARD, SK_ACOUSTIC, HK_ACOUSTIC) },
  { "SCRATCHES",       RB_STYLE | RB(R_TEXTURE), PM(PM_SCRATCH, 1.5f, 0.60f, 0.40f, 0.30f, 0.0f, 0.05f, 0.0f) },
  { "GRAND PIANO",     RB(R_CHORDS) | RB(R_PLUCK) | RB(R_LEAD), FM(1, 1.0f, 1.0f, 1.003f, 7.0f, 1.0f, 0.45f, 0.6f, 0.12f, 3.5f, 1.2f, 2.5f, 0.08f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.05f, 0.001f, 0.40f, 0.7f) },
  { "DIRTY BASS",      RB_STYLE | RB(R_BASS), AN(0, 1, -12.0f, 4.0f, 0.40f, 0.0f, 1100.0f, 0.20f, 1.5f, 0.001f, 0.20f, 0.40f, 0.10f,
                                0.002f, 0.30f, 0.90f, 0.08f, 0.95f, 0.0f) },
  { "808 BASS",        RB(R_BASS), AN(3, 3, 12.0f, 0.0f, 0.08f, 0.0f, 2400.0f, 0.0f, 0.0f, 0.001f, 0.20f, 1.0f, 0.10f,   /* (4 Dec, TRAP) */
                                0.002f, 1.80f, 0.10f, 0.30f, 0.35f, 0.045f) },
};
#define N_PRESET (int)(sizeof PRESET / sizeof PRESET[0])
/* the Christmas joke's own (SLEIGH BELLS, HANDBELLS, CHURCH BELL, CELESTA): only PLAY JINGLE BELLS plays them – never
 * a groove, never offered (an old session that has one keeps it) */
/* the plain bells too (BELLS, STAR BELLS): you may pick them, the composer never does */
static int snd_bell(int i);
static int snd_xmas(int i) { return i >= 0 && i < N_PRESET && PRESET[i].patch.engine == E_PHYS && PRESET[i].patch.p.pm.type >= PM_SLEIGH && PRESET[i].patch.p.pm.type <= PM_CELESTA; }
static int snd_bell(int i) { return snd_xmas(i) || (i >= 0 && i < N_PRESET && (!strcmp(PRESET[i].name, "BELLS") || !strcmp(PRESET[i].name, "STAR BELLS"))); }

/* ---- your own sounds (the SOUND page's SAVE): after the built-in ones, saved on the device ("sounds") --------------- */
/* The control flow writes them (only on SAVE); the audio flow reads one on C_PRESET. A layer keeps its own copy of its
 * sound, so a session plays the same whatever happens to the bank. */
#define N_USOUND 32
typedef struct { uint8_t used, _r; uint16_t roles; char name[14]; uint8_t _p[2]; of_patch patch; } of_usound;
static of_usound US[N_USOUND];
#include "of_lib.h"
/* a sound's number: the built-in ones, then your own (32), then the library's made ones (of_lib.h) */
/* the numbers are fixed for 1.0 (sessions, templates and MIDI program changes keep them): the built-in sounds below
 * SND_USER (room for more), yours from SND_USER, the library's made ones from SND_GEN – new made sounds only at its end */
#define SND_USER 128
#define SND_GEN (SND_USER + N_USOUND)
_Static_assert(N_PRESET <= SND_USER, "the built-in sounds must stay below SND_USER");
#include "of_design.h"
static of_patch SV_BACK;                 /* C_PATCH: a sound as it was (PRESETS' RETURN) – the control flow writes it first */
#define SND_DSN (SND_GEN + N_GEN)          /* the SOUND page's PRESETS (of_design.h): after the library, nothing moves */
#define N_SOUND (SND_DSN + N_DSN)
static int snd_ok(int i)
{
  if (i < 0) return 0;
  if (i >= SND_DSN) return i < N_SOUND;
  if (i < N_PRESET) return 1;
  if (i < SND_USER) return 0;
  if (i < SND_GEN) return US[i - SND_USER].used;
  return i - SND_GEN < gen_n;
}
static const char *snd_name(int i)
{
  if (!snd_ok(i)) return "-";
  return i < N_PRESET ? PRESET[i].name : i < SND_GEN ? US[i - SND_USER].name : i >= SND_DSN ? DSN[i - SND_DSN].name : GEN[i - SND_GEN].name;
}
static uint16_t snd_roles(int i)
{
  if (!snd_ok(i)) return 0;
  return i < N_PRESET ? PRESET[i].roles : i < SND_GEN ? US[i - SND_USER].roles : i >= SND_DSN ? DSN[i - SND_DSN].roles : GEN[i - SND_GEN].roles;
}
static const of_patch *snd_patch(int i)
{
  if (i >= 0 && i < N_PRESET) return &PRESET[i].patch;
  if (i >= SND_DSN && i < N_SOUND) return &DSN[i - SND_DSN].patch;
  if (i >= SND_GEN && i - SND_GEN < N_GEN) return &GEN[i - SND_GEN].patch;
  return &US[((i - SND_USER) % N_USOUND + N_USOUND) % N_USOUND].patch;
}

/* ---- every sound about as loud as the next (of_levels.h, measured by tools/mklevels.sh) ----------------------------- */
#include "of_levels.h"
static float snd_trim[SND_USER + N_GEN + N_DSN];     /* the built-in and the made sounds: a gain each (0: not looked up yet) */
static float lvl_eng[E_COUNT];
static void lvl_init(void)                   /* after lib_init: the made sounds have their names */
{
  for (int e = 0; e < E_COUNT; e++) lvl_eng[e] = vd_exp2(LVL_ENG[e] * 0.5f / 6.0206f);
  for (int i = 0; i < SND_USER + N_GEN + N_DSN; i++) {
    int s = i < SND_USER ? i : SND_GEN + (i - SND_USER);   /* (the library, then the PRESETS right after it) */
    snd_trim[i] = 0.0f;
    if (!snd_ok(s)) continue;
    const char *nm = snd_name(s);
    for (int k = 0; k < LVL_N; k++) if (!strcmp(LVL[k].name, nm)) { snd_trim[i] = vd_exp2(LVL[k].half_db * 0.5f / 6.0206f); break; }
  }
}
/* a layer's trim: its sound's, while it still is that sound's engine; else the engine's (your own sounds too) */
static float lvl_gain(const of_layer *ly)
{
  int e = ly->patch.engine % E_COUNT, s = ly->preset;
  if (e == E_SAMPLE || e == E_NONE) return 1.0f;
  int i = s < SND_USER ? s : s >= SND_GEN ? SND_USER + (s - SND_GEN) : -1;
  if (i >= 0 && i < SND_USER + N_GEN + N_DSN && snd_trim[i] > 0.0f && snd_ok(s) && snd_patch(s)->engine == e) return snd_trim[i];
  return lvl_eng[e] > 0.0f ? lvl_eng[e] : 1.0f;
}

static void sm_kit_env(int kit, float *att, float *rel);   /* (of_samples.h) */

/* ================================================================================================================
 * voices
 * ================================================================================================================ */
typedef struct {
  uint8_t active, layer, note, held;   /* held: a played key, released by a note off */
  float vel, freq, target;
  uint32_t age;
  int32_t gate;                        /* samples until the note is released; <0 = held by hand */
  /* analog */
  float ph1, ph2;
  vd_svf flt; vd_svf_c fc;
  vd_env amp, fenv;
  vd_noise nz;
  /* fm */
  float oph[4], oenv[4], fb_prev;
  /* sample */
  double spos;
  uint8_t sus;                         /* let go while the sustain pedal was down: rings until it comes up */
  float am_hold, am_hph, am_t, am_sl;  /* TRACKER: crush hold and phase, arp time, slide (semitones left) */
  int8_t am_dir; int32_t am_rt; uint8_t am_rtn;   /* ping-pong direction, retrigger clock and count */
  /* physical (the delay line is pm_buf[voice]) */
  int32_t pm_w; float pm_lp, pm_lp2, pm_t, pm_len;
  uint8_t pm_type;                 /* the model it was started as: another model can't take its state over */
  float md[4][2], mc[4][2], mg[4];     /* the four resonators: state, coefficients, gains */
  /* grain */
  float gp[8], gs[8]; int32_t ga[8], gl[8];   /* each grain: its place in the source, its step, its age, its length */
  float gnext, gscan;
} of_voice;

typedef struct {
  uint8_t active, layer, type, kind;   /* kind: the kick's, snare's or hat's KK_ / SK_ / HK_ */
  float vel, t, ph, gain;
  float e1, e2, pe;                    /* main, noise and pitch envelopes */
  float c1, c2, cp;                    /* their per-sample coefficients */
  float f0;                            /* Hz */
  vd_noise nz;
  vd_svf flt; vd_svf_c fc;
} of_dvoice;

enum { D_KICK, D_SNARE, D_CLAP, D_CHH, D_OHH, D_TOMLO, D_TOMHI, D_RIM, D_SHAKER, D_RIDE, D_CRASH,
       D_CONGAHI, D_CONGALO, D_COWBELL, D_TAMB, D_CLAVE, D_TOMMID, D_COUNT };   /* (24 Nov: the percussion's own – a PERC lane's only) */

static of_voice V[OF_VOICES];
static int sl_choke(uint32_t k);                   /* (of_samples.h: a SLICES kit's CHOKE) */
static of_dvoice DV[OF_DVOICES];
static float SR = 48000.0f;
static float lay_pmul[OF_LAYERS], lay_at[OF_LAYERS];
static float sec_bright, sec_bright_t;  /* the song form's colour (a build's sweep, a darker intro…), added to every layer's brightness;
                                           gliding to its target over a few seconds (23 Nov: subtle) */
static float me_wow[OF_LAYERS][2];       /* REELTAPE: the motor's wow, two phases in turns per track (3 Dec: no growing seconds) */
static double me_clock;                 /* REELTAPE: samples played (one motor drives every tape: its wow is shared) */
/* GLIDE (25 Nov) for FM, WAVE, PHYS: the voice's pitch on its way to the note, over m samples (analog: its own) */
static inline void v_glide(of_voice *v, int m)
{
  float g = ly_glide(&S.L[v->layer % OF_LAYERS]);
  if (g > 0.0f) v->freq = v->target + (v->freq - v->target) * vd_coef(g, SR / (float)(m > 0 ? m : 1));
  else v->freq = v->target;
}
#include "of_engines.h"
static uint32_t voice_clock;
/* per layer, set every sub-block: pitch bend and vibrato (MIDI), aftertouch as brightness */
static float a_step_samples = 6000.0f;  /* a 16th, in samples, set every block (TRACKER's retrigger) */
static uint8_t sm_last[OF_LAYERS];      /* the last note a sample layer played (TRACKER's slide) */

static int drum_type(int note)
{
  switch (note) {
  case 35: case 36: return D_KICK;
  case 38: case 40: return D_SNARE;
  case 39: return D_CLAP;
  case 42: case 44: return D_CHH;
  case 46: return D_OHH;
  case 41: case 43: case 45: return D_TOMLO;
  case 47: case 48: case 50: return D_TOMHI;
  case 37: return D_RIM;
  case 51: case 53: case 59: return D_RIDE;
  case 49: case 52: case 55: case 57: return D_CRASH;
  case 69: case 70: case 82: return D_SHAKER;
  default: return D_RIM;
  }
}

/* a PERCUSSION lane's notes (24 Nov): the hand percussion and the mid tom are its own – a DRUMS lane keeps drum_type,
 * so the kits sound as before. 62 a muted high conga, 63 the high one open, 64 the low; 54 tambourine, 56 cowbell,
 * 75 claves, 47 the mid tom */
static int perc_type(int note, int *muted)
{
  *muted = 0;
  switch (note) {
  case 62: *muted = 1; return D_CONGAHI;
  case 63: return D_CONGAHI;
  case 64: return D_CONGALO;
  case 54: return D_TAMB;
  case 56: return D_COWBELL;
  case 75: return D_CLAVE;
  case 47: return D_TOMMID;
  default: return drum_type(note);
  }
}

/* ---- note on / off -------------------------------------------------------------------------------------------- */
static void drum_on(int layer, int note, float vel);
static float pump_env;                 /* PUMP: 1 at a kick, falls straight to 0 over 0.45 of a beat; the duck is its square */

static void voice_on(int layer, int note, float vel, int32_t gate_samples, int held)
{
  of_layer *ly = &S.L[layer];
  if (layer < OF_LAYERS) PUB.hits[layer]++;              /* (a note: its pad flashes) */
  if ((ly->role == R_DRUMS || ly->patch.engine == E_DRUM) && drum_type(note) == D_KICK) pump_env = 1.0f;   /* PUMP: any kick – the drum synth's or a sample kit's */
  if (ly->patch.engine == E_DRUM) { drum_on(layer, note, vel); return; }
  if (ly->patch.engine == E_PHYS && pm_nature(ly->patch.p.pm.type)) {   /* nature: one voice a layer, the next note takes it over */
    for (int i = 0; i < OF_VOICES; i++) {
      of_voice *v = &V[i];
      if (!v->active || v->layer != layer || v->pm_type != ly->patch.p.pm.type) continue;
      v->note = (uint8_t)note; v->vel = vel; v->held = (uint8_t)held; v->sus = 0; v->gate = gate_samples; v->age = ++voice_clock;
      v->freq = v->target = vd_mtof((float)note);
      vd_env_gate(&v->amp, 1); nt_on(v, i, &ly->patch.p.pm, 0);
      return;
    }
  }
  /* mono roles reuse their own voice (legato); else a free voice, else the quietest in release, else the oldest */
  int mono = ly->voices == 2 || (ly->voices != 1 && (ly->role == R_BASS || ly->role == R_LEAD));   /* VOICES (a TAKE plays as it is written: overdubbed notes sound together, 26 Nov) */
  if (ly->tie && !held) for (int i = 0; i < OF_VOICES; i++) {   /* TIE (26 Nov): the next chord shares this note – it sounds on (14 Dec: a bass or lead too – the same note again holds on) */
    of_voice *v = &V[i];
    if (!v->active || v->layer != layer || v->note != note || !v->amp.stage) continue;
    if (v->amp.stage == 3 && v->amp.level < 0.02f) continue;   /* (long gone: struck again) */
    v->gate = gate_samples; v->age = ++voice_clock;
    if (v->amp.stage == 3) { v->amp.stage = 2; if (v->fenv.stage == 3) v->fenv.stage = 2; }   /* (just let go: back to its sustain, no new attack) */
    return;
  }
  int best = -1;
  if (mono) for (int i = 0; i < OF_VOICES; i++) if (V[i].active && V[i].layer == layer) { best = i; break; }
  if (best < 0) for (int i = 0; i < OF_VOICES; i++) if (!V[i].active) { best = i; break; }
  if (best < 0) {
    float q = 2.0f;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].amp.stage == 3 && V[i].amp.level < q) { q = V[i].amp.level; best = i; }
  }
  if (best < 0) {
    uint32_t oldest = 0xFFFFFFFFu;
    for (int i = 0; i < OF_VOICES; i++) if (V[i].age < oldest) { oldest = V[i].age; best = i; }
  }
  of_voice *v = &V[best];
  int legato = mono && v->active && v->layer == layer && v->amp.stage && v->amp.stage != 3;
  int sounding = v->active && v->amp.level > 0.0005f;   /* (still heard: its wave and filter go on – no jump, no click) */
  vo_sounding = sounding;
  float f = vd_mtof((float)note);
  v->layer = (uint8_t)layer; v->note = (uint8_t)note; v->vel = vel; v->held = (uint8_t)held; v->sus = 0;
  v->gate = gate_samples; v->age = ++voice_clock; v->target = f;
  int slide = legato && ly_glide(ly) > 0.0f;             /* GLIDE (25 Nov) on FM, WAVE, PHYS: legato, it slides from the note that sounds */
  if (ly->patch.engine == E_PHYS) { if (!slide) { v->freq = f; pm_on(v, best, &ly->patch.p.pm); } }
  else if (ly->patch.engine == E_WAVE) { if (!slide) { v->freq = f; wt_on(v, &ly->patch.p.wt); } }
  else if (ly->patch.engine == E_GRAIN) { v->freq = f; gr_on(v, &ly->patch.p.gr); }
  else if (ly->patch.engine == E_REEL) { v->freq = f; me_on(v, &ly->patch.p.me); }
  else if (ly->patch.engine == E_SAMPLE) {
    v->freq = f; v->spos = 0.0;
    v->am_hold = 0.0f; v->am_hph = 0.0f; v->am_t = 0.0f; v->am_dir = ly->tp_rev ? -2 : 1; v->am_rt = 0; v->am_rtn = 0;   /* (-2: reversed, set where its length is known) */
    v->am_sl = (ly->am_slide > 0.0f && sm_last[layer]) ? (float)sm_last[layer] - note : 0.0f;
    sm_last[layer] = (uint8_t)note;
    if (ly->patch.p.sm.mode == SM_HIT || ly->patch.p.sm.mode == SM_KIT || ly->patch.p.sm.mode == SM_SLICE) v->gate = -1;   /* plays to its end */
    if (ly->patch.p.sm.mode == SM_SLICE) {                /* SLICES (2 Dec): its way known where it plays; CHOKE – the slice before stops, quickly */
      v->am_dir = 2;
      if (sl_choke(ly->patch.p.sm.smp))
        for (int j = 0; j < OF_VOICES; j++) { of_voice *w = &V[j]; if (w != v && w->active && w->layer == layer && w->amp.stage && w->amp.stage != 3) { w->amp.r_coef = vd_coef(0.006f, SR); vd_env_gate(&w->amp, 0); } }
    }
    float att = 0.001f, rel = 0.12f;
    if (ly->patch.p.sm.mode == SM_MULTI) sm_kit_env(ly->patch.p.sm.smp, &att, &rel);   /* the pack's: their own swell and tail */
    vd_env_set(&v->amp, att, 0.05f, 1.0f, rel, SR);
    vd_env_gate(&v->amp, 1);
  } else if (ly->patch.engine == E_ANALOG) {
    const an_patch *p = &ly->patch.p.an;
    if (!legato || p->glide <= 0.0f) v->freq = f;
    if (!legato) {
      if (!sounding) { v->ph1 = 0.0f; v->ph2 = 0.37f; v->flt.ic1 = v->flt.ic2 = 0.0f; }
      v->nz.s = 0x1234567u + voice_clock * 7919u;
      vd_env_set(&v->amp, p->aa, p->ad, p->as, p->ar, SR); vd_env_set(&v->fenv, p->fa, p->fd, p->fs, p->fr, SR);
      vd_env_gate(&v->amp, 1); vd_env_gate(&v->fenv, 1);
    }
  } else {
    const fm_patch *p = &ly->patch.p.fm;
    if (slide) { v->active = 1; return; }                 /* (GLIDE: the note slides on, nothing struck again) */
    v->freq = f;
    for (int k = 0; k < 4; k++) { if (!sounding) v->oph[k] = 0.0f; v->oenv[k] = 1.0f; }
    if (!sounding) v->fb_prev = 0.0f;
    vd_env_set(&v->amp, p->attack, 0.05f, 1.0f, p->release, SR);
    vd_env_gate(&v->amp, 1);
  }
  v->active = 1;
}

static void voice_off(int layer, int note)
{
  for (int i = 0; i < OF_VOICES; i++) {
    of_voice *v = &V[i];
    if (v->active && v->layer == layer && v->note == note && v->held && v->amp.stage != 3) {
      v->held = 0;
      if (S.L[layer].sustain) { v->sus = 1; continue; }
      vd_env_gate(&v->amp, 0); vd_env_gate(&v->fenv, 0);
    }
  }
}

static void all_off(void)
{
  for (int i = 0; i < OF_VOICES; i++) if (V[i].active) { vd_env_gate(&V[i].amp, 0); vd_env_gate(&V[i].fenv, 0); V[i].held = 0; V[i].gate = 0; }
}

/* ---- drums ---------------------------------------------------------------------------------------------------- */
static void drum_on(int layer, int note, float vel)
{
  const dr_patch *p = &S.L[layer].patch.p.dr;
  int muted = 0, type = S.L[layer].role == R_PERC ? perc_type(note, &muted) : drum_type(note);
  /* a closed hat chokes the open one */
  if (type == D_CHH) for (int i = 0; i < OF_DVOICES; i++) if (DV[i].active && DV[i].layer == layer && DV[i].type == D_OHH) DV[i].c1 = vd_coef(0.01f, SR);
  int best = 0; float lo = 2.0f;
  for (int i = 0; i < OF_DVOICES; i++) {
    if (!DV[i].active) { best = i; lo = -1.0f; break; }
    if (DV[i].e1 < lo) { lo = DV[i].e1; best = i; }
  }
  of_dvoice *d = &DV[best];
  float tune = vd_exp2(p->tune / 12.0f);
  d->active = 1; d->layer = (uint8_t)layer; d->type = (uint8_t)type; d->vel = vel; d->t = 0.0f; d->ph = 0.0f;
  d->e1 = 1.0f; d->e2 = 1.0f; d->pe = 1.0f; d->gain = 1.0f;
  d->nz.s = 0xACE1u + voice_clock * 2654435761u; voice_clock++;
  d->flt.ic1 = d->flt.ic2 = 0.0f;
  switch (type) {
  case D_KICK: {
    int k = d->kind = (uint8_t)(p->kick_kind % KK_N); float pu = 1.0f - p->kick_punch;
    static const float F0[KK_N] = { 48.0f, 54.0f, 44.0f, 62.0f, 50.0f, 52.0f, 40.0f }, DM[KK_N] = { 1.0f, 1.0f, 1.8f, 0.9f, 1.2f, 1.0f, 2.2f },
                       CL[KK_N] = { 0.004f, 0.0025f, 0.004f, 0.025f, 0.003f, 0.004f, 0.04f };
    static const float PA[KK_N] = { 0.035f, 0.018f, 0.05f, 0.02f, 0.012f, 0.03f, 0.05f }, PB[KK_N] = { 0.04f, 0.02f, 0.05f, 0.0f, 0.015f, 0.02f, 0.0f };
    d->f0 = F0[k] * tune; d->c1 = vd_coef(p->kick_decay * DM[k], SR); d->c2 = vd_coef(CL[k], SR); d->cp = vd_coef(PA[k] + PB[k] * pu, SR);
    if (k == KK_ACOUSTIC) vd_svf_set(&d->fc, 2800.0f, 0.7f, SR);   /* the beater */
    if (k == KK_CONCERT) vd_svf_set(&d->fc, 900.0f, 0.6f, SR);     /* a felt beater */
    d->gain = k == KK_HARD ? 1.0f : 1.15f;
    break; }
  case D_SNARE: {
    int k = d->kind = (uint8_t)(p->snare_kind % SK_N); float to = p->snare_tone, sn = p->snare_snap;
    switch (k) {
    case SK_909:   d->f0 = 180.0f * tune; d->c1 = vd_coef(0.12f + 0.08f * to, SR); d->c2 = vd_coef(0.18f + 0.15f * sn, SR); vd_svf_set(&d->fc, 4500.0f + 2000.0f * sn, 0.7f, SR); d->gain = 0.72f; break;
    case SK_808:   d->f0 = 238.0f * tune; d->c1 = vd_coef(0.11f + 0.05f * to, SR); d->c2 = vd_coef(0.09f + 0.06f * sn, SR); vd_svf_set(&d->fc, 6500.0f, 0.8f, SR); d->gain = 0.8f; break;
    case SK_BRUSH: d->f0 = 200.0f * tune; d->c1 = vd_coef(0.28f + 0.20f * sn, SR); d->c2 = d->c1; vd_svf_set(&d->fc, 2600.0f + 1200.0f * to, 0.9f, SR); d->gain = 0.6f; break;
    case SK_MARCH: d->f0 = 330.0f * tune; d->c1 = vd_coef(0.05f + 0.03f * to, SR); d->c2 = vd_coef(0.11f + 0.08f * sn, SR); vd_svf_set(&d->fc, 6000.0f, 1.0f, SR); d->gain = 0.7f; break;
    case SK_ACOUSTIC: d->f0 = 190.0f * tune; d->c1 = vd_coef(0.10f + 0.06f * to, SR); d->c2 = vd_coef(0.20f + 0.15f * sn, SR); vd_svf_set(&d->fc, 5000.0f, 0.8f, SR); d->gain = 0.8f; break;
    case SK_CRACK: d->f0 = 300.0f * tune; d->c1 = vd_coef(0.06f + 0.04f * to, SR); d->c2 = vd_coef(0.07f + 0.05f * sn, SR); vd_svf_set(&d->fc, 5000.0f, 1.2f, SR); d->gain = 0.7f; break;
    default:       d->f0 = 185.0f * tune; d->c1 = vd_coef(0.09f + 0.10f * to, SR); d->c2 = vd_coef(0.12f + 0.12f * sn, SR); vd_svf_set(&d->fc, 3200.0f + 2500.0f * sn, 0.6f, SR); d->gain = 0.75f; break;
    }
    d->cp = vd_coef(0.02f, SR);
    break; }
  case D_CLAP:
    d->c1 = vd_coef(0.18f, SR); d->c2 = vd_coef(0.006f, SR); vd_svf_set(&d->fc, 1300.0f, 1.2f, SR); d->gain = 0.95f;
    break;
  case D_CHH: case D_OHH: {
    int k = d->kind = (uint8_t)(p->hat_kind % HK_N);
    float dec = (type == D_CHH ? p->hat_decay : p->hat_decay * 7.0f) * (k == HK_DARK ? 1.3f : 1.0f);
    d->c1 = vd_coef(dec, SR); d->f0 = tune;
    if (k == HK_METAL) { vd_svf_set(&d->fc, 8500.0f + 3000.0f * p->hat_tone, 1.0f, SR); d->gain = 1.6f; }
    else if (k == HK_ACOUSTIC) { vd_svf_set(&d->fc, 5000.0f + 4000.0f * p->hat_tone, 0.7f, SR); d->gain = 0.31f; }   /* (25 Nov: 9-12 kHz was nearly gone in a mix – 5-9 kHz, a hat's body) */
    else if (k == HK_DARK) { vd_svf_set(&d->fc, 3500.0f + 2500.0f * p->hat_tone, 0.9f, SR); d->gain = 0.26f; }
    else { vd_svf_set(&d->fc, 6500.0f + 4000.0f * p->hat_tone, 0.7f, SR); d->gain = 0.22f; }
    break; }
  case D_TOMLO: case D_TOMHI:
    d->f0 = (type == D_TOMLO ? 98.0f : 147.0f) * tune; d->c1 = vd_coef(0.32f, SR); d->cp = vd_coef(0.08f, SR); d->c2 = vd_coef(0.01f, SR);
    d->gain = 0.75f;
    break;
  case D_RIM:
    d->f0 = 1650.0f * tune; d->c1 = vd_coef(0.025f, SR); d->c2 = vd_coef(0.004f, SR); vd_svf_set(&d->fc, 2500.0f, 2.0f, SR); d->gain = 0.45f;
    break;
  case D_RIDE:                                           /* a ride: the ping, then the wash (the hats' TONE brightens it) */
    d->f0 = tune; d->c1 = vd_coef(1.6f, SR); d->c2 = vd_coef(0.18f, SR); vd_svf_set(&d->fc, 5200.0f + 3000.0f * p->hat_tone, 1.2f, SR); d->gain = 0.26f;
    break;
  case D_CRASH:
    d->f0 = tune; d->c1 = vd_coef(2.2f, SR); d->c2 = vd_coef(0.03f, SR); vd_svf_set(&d->fc, 3800.0f + 2500.0f * p->hat_tone, 0.6f, SR); d->gain = 0.30f;
    break;
  case D_SHAKER:
    d->c1 = vd_coef(0.055f, SR); d->c2 = vd_coef(0.004f, SR); vd_svf_set(&d->fc, 5200.0f, 0.9f, SR); d->gain = 0.16f;
    break;
  case D_CONGAHI: case D_CONGALO:                        /* a skin under the hand: the tone a little high at first, the slap */
    d->kind = (uint8_t)muted;
    d->f0 = (type == D_CONGAHI ? 330.0f : 220.0f) * tune;
    d->c1 = vd_coef(muted ? 0.045f : type == D_CONGAHI ? 0.17f : 0.24f, SR); d->c2 = vd_coef(muted ? 0.012f : 0.006f, SR); d->cp = vd_coef(0.012f, SR);
    vd_svf_set(&d->fc, muted ? 2200.0f : 1500.0f, 1.0f, SR); d->gain = 0.5f;   /* (measured: under the kick, as a tom in a fill; 27 Nov +2 dB) */
    break;
  case D_COWBELL:                                        /* two squares a fifth-ish apart through a band (the drum machine's) */
    d->f0 = tune; d->c1 = vd_coef(0.035f, SR); d->c2 = vd_coef(0.22f, SR); vd_svf_set(&d->fc, 2600.0f, 1.8f, SR); d->gain = 0.65f;   /* (27 Nov: +1.5 dB) */
    break;
  case D_TAMB:                                           /* jingles: bright noise in little shakes, metal over it */
    d->f0 = tune; d->c1 = vd_coef(0.15f, SR); vd_svf_set(&d->fc, 7500.0f, 0.8f, SR); d->gain = 0.75f;   /* (27 Nov: +8 dB – its peaks 8 dB under the other percussion's) */
    break;
  case D_CLAVE:                                          /* two hardwood sticks: one high ring, very short */
    d->f0 = 2500.0f * tune; d->c1 = vd_coef(0.05f, SR); d->c2 = vd_coef(0.002f, SR); vd_svf_set(&d->fc, 2500.0f, 4.0f, SR); d->gain = 0.72f;   /* (27 Nov: +5.5 dB) */
    break;
  case D_TOMMID:
    d->f0 = 122.0f * tune; d->c1 = vd_coef(0.30f, SR); d->cp = vd_coef(0.08f, SR); d->c2 = vd_coef(0.01f, SR);
    d->gain = 0.75f;
    break;
  }
}

static inline float dr_fr(float x) { return x - (float)(int)x; }   /* (x >= 0) */
static float drum_tick(of_dvoice *d, const dr_patch *p)
{
  float out = 0.0f, n;
  float dt = 1.0f / SR;
  switch (d->type) {
  case D_KICK: {
    float pk = p->kick_punch, sw;
    switch (d->kind) {
    case KK_909: sw = 2.0f + 8.0f * pk; break;
    case KK_808: sw = 1.5f * pk; break;
    case KK_ACOUSTIC: sw = 0.5f; break;
    case KK_HARD: sw = 3.0f + 10.0f * pk; break;
    case KK_LOFI: sw = 4.0f * pk; break;
    case KK_CONCERT: sw = 0.3f; break;
    default: sw = 6.0f * pk; break;
    }
    float f = d->f0 * (1.0f + sw * d->pe);
    d->ph += f * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    float body = vd_sin(d->ph) * d->e1, dr = p->drive;
    switch (d->kind) {
    case KK_909: out = vd_tanh((body + n * d->e2 * (0.35f + 0.4f * pk)) * (1.3f + 2.5f * dr)); break;   /* a click on top */
    case KK_808: out = vd_tanh(body * (1.2f + 1.5f * dr)); break;                                       /* long and round */
    case KK_ACOUSTIC: {                                                                                  /* a skin: a second mode, the beater */
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
      out = vd_tanh((body * 0.9f + vd_sin(dr_fr(d->t * d->f0 * 1.62f)) * d->e2 * 0.35f + o.lp * d->e2 * 0.6f) * (1.1f + 1.5f * dr));
      break; }
    case KK_HARD: out = vd_tanh((body + n * d->e2 * 0.5f) * (3.0f + 5.0f * dr)) * 0.8f; break;          /* driven, for techno */
    case KK_CONCERT: {                                                                                   /* a big bass drum: deep, long, felt */
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
      out = vd_tanh((body + vd_sin(dr_fr(d->t * d->f0 * 1.5f)) * d->e1 * 0.2f + o.lp * d->e2 * 0.4f) * (1.1f + dr));
      break; }
    case KK_LOFI: out = vd_tanh((body + n * d->e2 * 0.3f) * (1.5f + 2.0f * dr)); out = (float)(int)(out * 12.0f) / 12.0f; break;
    default: out = vd_tanh((body + n * d->e2 * 0.25f * pk) * (1.0f + 2.5f * dr)); break;
    }
    d->e1 *= d->c1; d->e2 *= d->c2; d->pe *= d->cp;
    break; }
  case D_SNARE: {
    float f = d->f0 * (1.0f + 0.5f * d->pe);
    d->ph += f * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    float to = 0.4f + 0.6f * p->snare_tone, sn = p->snare_snap;
    switch (d->kind) {
    case SK_909: out = (vd_sin(d->ph) * 0.55f + vd_sin(dr_fr(d->t * d->f0 * 1.83f)) * 0.35f) * d->e1 * to + (o.hp * 0.85f + o.bp * 0.3f) * d->e2 * (0.6f + 0.5f * sn); break;
    case SK_808: out = (vd_sin(d->ph) * 0.5f + vd_sin(dr_fr(d->t * d->f0 * 2.0f)) * 0.35f) * d->e1 * to + o.hp * d->e2 * (0.4f + 0.6f * sn); break;
    case SK_BRUSH: { float att = d->t < 0.008f ? d->t / 0.008f : 1.0f; out = o.bp * d->e1 * att * 0.9f; break; }
    case SK_MARCH: out = vd_tanh((vd_sin(d->ph) * d->e1 * 0.35f * to + (o.hp * 0.9f + o.bp * 0.4f) * d->e2 * (0.7f + 0.4f * sn)) * 2.0f); break;   /* tight, high */
    case SK_ACOUSTIC: {                                  /* the shell, the wires under it, the stick's tick */
      float stick = d->t < 0.002f ? n * (1.0f - d->t * 500.0f) * 0.6f : 0.0f;
      out = vd_tanh(((vd_sin(d->ph) * 0.6f + vd_sin(dr_fr(d->t * d->f0 * 1.59f)) * 0.25f) * d->e1 * to + (o.bp * 0.6f + o.hp * 0.5f) * d->e2 * (0.5f + 0.6f * sn) + stick) * 1.3f);
      break; }
    case SK_CRACK: out = vd_tanh((vd_sin(d->ph) * d->e1 * 0.4f * to + (o.hp + o.bp * 0.5f) * d->e2 * (0.8f + 0.4f * sn)) * 1.8f); break;
    default: out = (vd_sin(d->ph) * 0.6f + vd_sin(d->ph * 1.78f) * 0.3f) * d->e1 * to + (o.hp * 0.7f + o.bp * 0.5f) * d->e2 * (0.5f + 0.5f * sn); break;
    }
    d->e1 *= d->c1; d->e2 *= d->c2; d->pe *= d->cp;
    break; }
  case D_CLAP: {
    /* three short bursts, then the tail */
    float ms = d->t * 1000.0f;
    float burst = (ms < 30.0f) ? ((int)(ms / 10.0f) < 3 ? vd_exp2(-(ms - 10.0f * (int)(ms / 10.0f)) * 0.5f) : 0.0f) : 0.0f;
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    float env = ms < 30.0f ? burst : d->e1;
    out = o.bp * env * 1.6f;
    if (ms >= 30.0f) d->e1 *= d->c1;
    break; }
  case D_CHH: case D_OHH: {
    if (d->kind == HK_METAL) {                           /* six square waves, not tuned to each other (the 808's way) */
      static const float MF[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
      static const float PH[6] = { 0.13f, 0.41f, 0.77f, 0.29f, 0.58f, 0.91f };   /* (spread starts: six edges at once at the hit were a click 26 dB over the hat) */
      float x = 0.0f; for (int i = 0; i < 6; i++) x += dr_fr(d->t * MF[i] * d->f0 + PH[i]) < 0.5f ? 1.0f : -1.0f;
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, x * (1.0f / 6.0f));
      out = (o.bp * 0.7f + o.hp * 0.6f) * d->e1;
    } else if (d->kind == HK_ACOUSTIC) {                 /* cymbal bronze: noise and a shimmer of high partials */
      static const float MF[6] = { 554.3f, 821.9f, 997.9f, 1411.3f, 1458.0f, 2160.0f };
      float x = 0.0f; for (int i = 0; i < 6; i++) x += dr_fr(d->t * MF[i] * d->f0) < 0.5f ? 1.0f : -1.0f;
      n = vd_noise_next(&d->nz);
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n * 0.8f + x * (0.35f / 6.0f));
      out = (o.hp * 0.8f + o.bp * 0.5f) * d->e1;
    } else {
      n = vd_noise_next(&d->nz);
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
      out = (d->kind == HK_DARK ? o.bp : o.hp) * d->e1;
    }
    d->e1 *= d->c1;
    break; }
  case D_TOMLO: case D_TOMHI: case D_TOMMID: {
    float f = d->f0 * (1.0f + 0.6f * d->pe);
    d->ph += f * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    out = vd_sin(d->ph) * d->e1 + n * d->e2 * 0.15f;
    d->e1 *= d->c1; d->e2 *= d->c2; d->pe *= d->cp;
    break; }
  case D_RIM: {
    d->ph += d->f0 * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    out = vd_sin(d->ph) * d->e1 * 0.6f + o.bp * d->e2 * 0.8f;
    d->e1 *= d->c1; d->e2 *= d->c2;
    break; }
  case D_RIDE: case D_CRASH: {                           /* bronze: inharmonic square partials and noise */
    static const float RF[6] = { 587.0f, 845.0f, 1023.0f, 1447.0f, 1683.0f, 2291.0f }, CF[6] = { 1123.0f, 1597.0f, 2011.0f, 2689.0f, 3301.0f, 4127.0f };
    const float *F = d->type == D_RIDE ? RF : CF;
    float x = 0.0f; for (int i = 0; i < 6; i++) x += dr_fr(d->t * F[i] * d->f0) < 0.5f ? 1.0f : -1.0f;
    n = vd_noise_next(&d->nz);
    if (d->type == D_RIDE) {
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, x * (1.0f / 6.0f) + n * 0.25f);
      float ping = (vd_sin(dr_fr(d->t * 3150.0f * d->f0)) + 0.6f * vd_sin(dr_fr(d->t * 4730.0f * d->f0))) * d->e2;
      out = (o.bp * 0.8f + o.hp * 0.35f) * d->e1 + ping * 0.18f;
    } else {
      vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, x * (0.5f / 6.0f) + n * (0.8f + d->e2));
      out = o.hp * d->e1;
    }
    d->e1 *= d->c1; d->e2 *= d->c2;
    break; }
  case D_SHAKER: {
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    float att = d->t < 0.006f ? d->t / 0.006f : 1.0f;
    out = o.bp * d->e1 * att;
    if (d->t >= 0.006f) d->e1 *= d->c1;
    break; }
  case D_CONGAHI: case D_CONGALO: {
    float f = d->f0 * (1.0f + 0.12f * d->pe);
    d->ph += f * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    out = (vd_sin(d->ph) + 0.25f * vd_sin(dr_fr(d->t * f * 1.52f))) * d->e1 + o.bp * d->e2 * (d->kind ? 1.4f : 0.8f);
    d->e1 *= d->c1; d->e2 *= d->c2; d->pe *= d->cp;
    break; }
  case D_COWBELL: {
    float x = (dr_fr(d->t * 540.0f * d->f0) < 0.5f ? 1.0f : -1.0f) + (dr_fr(d->t * 800.0f * d->f0 + 0.3f) < 0.5f ? 1.0f : -1.0f);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, x * 0.5f);
    out = (o.bp + o.lp * 0.25f) * (0.65f * d->e1 + 0.35f * d->e2);
    d->e1 *= d->c1; d->e2 *= d->c2;
    break; }
  case D_TAMB: {
    float ms = d->t * 1000.0f;
    float shake = ms < 45.0f ? (0.55f + 0.45f * vd_sin(dr_fr(d->t * 55.0f))) : 1.0f;   /* (the jingles settle) */
    float x = (dr_fr(d->t * 5130.0f * d->f0) < 0.5f ? 1.0f : -1.0f) + (dr_fr(d->t * 7270.0f * d->f0) < 0.5f ? 1.0f : -1.0f) + (dr_fr(d->t * 8810.0f * d->f0) < 0.5f ? 1.0f : -1.0f);
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n + x * 0.12f);
    float att = d->t < 0.002f ? d->t / 0.002f : 1.0f;
    out = o.hp * d->e1 * shake * att;
    d->e1 *= d->c1;
    break; }
  case D_CLAVE: {
    d->ph += d->f0 * dt; if (d->ph >= 1.0f) d->ph -= 1.0f;
    n = vd_noise_next(&d->nz);
    vd_svf_out o = vd_svf_tick(&d->flt, &d->fc, n);
    out = vd_sin(d->ph) * d->e1 + o.bp * d->e2 * 0.4f;
    d->e1 *= d->c1; d->e2 *= d->c2;
    break; }
  }
  d->t += dt;
  if (d->e1 < 0.0005f && d->t > 0.03f) d->active = 0;
  return out * d->gain * d->vel;
}

/* ---- analog --------------------------------------------------------------------------------------------------- */
static inline float an_wave(int w, float ph, float dt)
{
  switch (w) {
  case 0: return vd_saw(ph, dt);
  case 1: return vd_square(ph, dt);
  case 2: { float t = ph < 0.5f ? ph : 1.0f - ph; return 4.0f * t - 1.0f; }
  default: return vd_sin(ph);
  }
}

static void an_render(of_voice *v, const an_patch *p, const float *feel, float *out, int n)
{
  float bright = vd_exp2((feel[F_BRIGHT] + sec_bright - 0.5f) * 2.5f);
  float glide_c = p->glide > 0.0f ? vd_coef(p->glide, SR / OF_SUB) : 0.0f;
  float d2 = vd_exp2((p->tune2 + p->detune * 0.01f) / 12.0f);
  float keytrk = vd_exp2((v->note - 60) * 0.5f / 12.0f);
  float m1 = 1.0f - 0.5f * p->mix2, m2 = p->mix2;
  float drive = 1.0f + 3.0f * p->drive;
  for (int s0 = 0; s0 < n; s0 += OF_SUB) {
    int m = n - s0 < OF_SUB ? n - s0 : OF_SUB;
    if (glide_c > 0.0f) v->freq = v->target + (v->freq - v->target) * glide_c; else v->freq = v->target;
    float fe = v->fenv.level;
    float cut = p->cutoff * keytrk * bright * vd_exp2(p->env_amt * fe * (0.6f + 0.4f * v->vel)) * (1.0f + 2.0f * lay_at[v->layer]);
    cut = vd_clamp(cut, 30.0f, SR * 0.45f);
    vd_svf_set(&v->fc, cut, 0.5f + p->res * 6.0f, SR);
    float pf = v->freq * lay_pmul[v->layer];
    float dt1 = pf / SR, dt2 = pf * d2 / SR;
    for (int i = 0; i < m; i++) {
      float x = an_wave(p->wave1, v->ph1, dt1) * m1 + an_wave(p->wave2, v->ph2, dt2) * m2;
      if (p->noise > 0.0f) x += vd_noise_next(&v->nz) * p->noise;
      v->ph1 += dt1; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
      v->ph2 += dt2; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
      vd_svf_out o = vd_svf_tick(&v->flt, &v->fc, x);
      float a = vd_env_next(&v->amp);
      vd_env_next(&v->fenv);
      float y = o.lp;
      if (p->drive > 0.0f) y = vd_tanh(y * drive) / drive * 1.4f;
      out[s0 + i] += y * a * v->vel * 0.42f;
    }
  }
  if (!v->amp.stage) v->active = 0;
}

/* ---- FM ------------------------------------------------------------------------------------------------------- */
static void fm_render(of_voice *v, const fm_patch *p, const float *feel, float *out, int n)
{
  v_glide(v, n);
  float bright = 0.4f + 1.2f * vd_clamp(feel[F_BRIGHT] + sec_bright, 0.0f, 1.2f);
  float depth = bright * (1.0f - p->vel_bright + p->vel_bright * v->vel) * (1.0f + 0.8f * lay_at[v->layer]);
  float dts[4], dc[4];
  for (int k = 0; k < 4; k++) { dts[k] = v->freq * lay_pmul[v->layer] * p->ratio[k] / SR; dc[k] = vd_coef(p->decay[k], SR / OF_SUB); }
  for (int s0 = 0; s0 < n; s0 += OF_SUB) {
    int m = n - s0 < OF_SUB ? n - s0 : OF_SUB;
    float l[4];
    for (int k = 0; k < 4; k++) {
      v->oenv[k] = p->sustain[k] + (v->oenv[k] - p->sustain[k]) * dc[k];
      l[k] = p->level[k] * v->oenv[k] * (k ? depth : 1.0f);
    }
    for (int i = 0; i < m; i++) {
      float o4 = vd_sin(v->oph[3] + v->fb_prev * p->feedback) * l[3];
      v->fb_prev = o4;
      float o1, o2, o3, y;
      switch (p->algo) {
      case 0:  o3 = vd_sin(v->oph[2] + o4) * l[2]; o2 = vd_sin(v->oph[1] + o3) * l[1]; o1 = vd_sin(v->oph[0] + o2) * l[0]; y = o1; break;
      case 1:  o2 = vd_sin(v->oph[1]) * l[1]; o1 = vd_sin(v->oph[0] + o2) * l[0]; o3 = vd_sin(v->oph[2] + o4); y = (o1 + o3 * l[2]) * 0.7f; break;
      case 2:  o2 = vd_sin(v->oph[1]) * l[1]; o3 = vd_sin(v->oph[2]) * l[2]; o1 = vd_sin(v->oph[0] + o2 + o3 + o4) * l[0]; y = o1; break;
      default: o1 = vd_sin(v->oph[0] + o4) * l[0]; o2 = vd_sin(v->oph[1] + o4); o3 = vd_sin(v->oph[2] + o4); y = (o1 + o2 * l[1] + o3 * l[2]) * 0.6f; break;
      }
      /* (7 Dec) OP 1 – the one heard – by its LEVEL and its own envelope (DECAY, SUSTAIN) as the presets meant: it was left out */
      for (int k = 0; k < 4; k++) { v->oph[k] += dts[k]; if (v->oph[k] >= 1.0f) v->oph[k] -= 1.0f; }
      float a = vd_env_next(&v->amp);
      out[s0 + i] += y * a * v->vel * 0.36f;
    }
  }
  if (!v->amp.stage) v->active = 0;
}

/* ================================================================================================================
 * reverb (26 Nov: a hall): stereo in, a short pre-delay, four diffusers a side, then eight delay lines (30 .. 90 ms) mixed
 * by a Hadamard matrix. Each line loses just enough per trip for one decay time (RT60) whatever its length; the highs
 * die sooner (TONE); four lines move slowly (a lush tail, no ringing). Before: four lines of 40 .. 46 ms, mono in – a
 * grainy, slightly metallic tail.
 * ================================================================================================================ */
#define RV_N 8
#define RV_MAX 4608                     /* the longest line at 48 kHz, and its movement */
#define RV_PRE 3072                     /* the pre-delay: up to 64 ms */
#define RV_AP 4
static const float RV_MS[RV_N] = { 29.7f, 37.1f, 43.9f, 51.3f, 59.9f, 67.1f, 76.3f, 89.9f };
static const float RV_APMS[2][RV_AP] = { { 4.77f, 3.59f, 12.73f, 9.31f }, { 5.13f, 3.21f, 11.87f, 9.93f } };
static float rv_buf[RV_N][RV_MAX], rv_pre[2][RV_PRE], rv_ap[2][RV_AP][768];
static int rv_len[RV_N], rv_pos, rv_pre_pos, rv_pre_len, rv_apl[2][RV_AP], rv_app[2][RV_AP];
static float rv_lp[RV_N], rv_g[RV_N], rv_hp[2], rv_s1, rv_c1 = 1.0f, rv_s2, rv_c2 = 1.0f, rv_w1, rv_w2, rv_mod;

static void reverb_init(void)
{
  float k = SR / 1000.0f;
  rv_mod = 0.0011f * SR; if (rv_mod > 120.0f) rv_mod = 120.0f;   /* (the movement: ±1.1 ms, slow) */
  int lim = RV_MAX - 4 - (int)(2.0f * rv_mod);            /* (a line and its movement fit the buffer, at any rate) */
  for (int i = 0; i < RV_N; i++) { int l = (int)(RV_MS[i] * k); rv_len[i] = l < lim ? l : lim; rv_lp[i] = 0.0f; rv_g[i] = 0.8f; }
  for (int c = 0; c < 2; c++) for (int a = 0; a < RV_AP; a++) { int l = (int)(RV_APMS[c][a] * k); rv_apl[c][a] = l < 768 ? l : 767; rv_app[c][a] = 0; }
  rv_pos = 0; rv_pre_pos = 0; rv_pre_len = 1; rv_hp[0] = rv_hp[1] = 0.0f;
  rv_s1 = rv_s2 = 0.0f; rv_c1 = 1.0f; rv_c2 = 0.0f; rv_s2 = 1.0f;
  rv_w1 = 6.2832f * 0.47f / SR; rv_w2 = 6.2832f * 0.71f / SR;
  memset(rv_buf, 0, sizeof rv_buf); memset(rv_pre, 0, sizeof rv_pre); memset(rv_ap, 0, sizeof rv_ap);
}

static float rv_damp = 0.55f;           /* set from Siren Space's ROOM once a block (rv_room) */
/* ROOM SIZE: the decay (0.35 .. 5.6 s) and the pre-delay (0 .. 40 ms); TONE: how bright the tail stays */
static void rv_room(float size, float tone)
{
  float rt = 0.35f * vd_exp2(size * 4.0f);
  for (int i = 0; i < RV_N; i++) rv_g[i] = vd_exp2(-3.0f * 3.3219f * (float)rv_len[i] / (rt * SR));   /* -60 dB in rt, each line by its length */
  int pl = (int)(size * size * 0.04f * SR); rv_pre_len = pl < 1 ? 1 : pl > RV_PRE - 1 ? RV_PRE - 1 : pl;
  rv_damp = 0.25f + 0.6f * tone;
}
static inline float rv_line(int i, float d)
{
  float p = (float)rv_pos - d; if (p < 0.0f) p += RV_MAX;
  int a = (int)p; float f = p - a; if (a >= RV_MAX) a = 0; int b = a + 1; if (b >= RV_MAX) b = 0;   /* (a hair below 0 rounds up to RV_MAX: place 0) */
  return rv_buf[i][a] + (rv_buf[i][b] - rv_buf[i][a]) * f;
}
/* GATED ROOM (27 Dec, from Snapper on the FM-1): the 80s drum sound – a dense room, cut short by a gate the drums open.
   80S POP and SYNTHWAVE send their drum tracks' reverb here instead of the hall. Four combs, two allpasses, the gate held
   0.28 s after each hit, closed in 15 ms */
#define GRM_N 8704                                         /* (a comb's longest: 44 ms at 192 kHz) */
static float gr_c[4][GRM_N], gr_lp[4], gr_ap[2][1024], gr_env, gr_gate, gr_hold;
static int gr_w, gr_aw;
static const float GR_MS[4] = { 29.7f, 37.1f, 41.1f, 43.7f };
static inline void gated_tick(float in, float *ol, float *or_)
{
  float a = vd_absf(in);                                  /* the gate: opened by the loud hits only (kick, snare, toms –
                                                            the hats are well under the last seconds' peak), held, then shut */
  gr_env = a > gr_env ? a : gr_env * (1.0f - 1.0f / (2.0f * SR));
  if (a > 0.02f && a > gr_env * 0.55f && gr_hold < 0.2f * SR) gr_hold = 0.28f * SR;
  if (gr_hold > 0.0f) { gr_hold -= 1.0f; gr_gate += (1.0f - gr_gate) * 0.05f; }
  else gr_gate -= gr_gate * (1.0f / (0.015f * SR)) * 4.0f;
  float y[4];
  for (int j = 0; j < 4; j++) {
    int len = (int)(GR_MS[j] * 0.001f * SR); if (len >= GRM_N) len = GRM_N - 1; if (len < 1) len = 1;
    int r = gr_w - len; if (r < 0) r += GRM_N;
    float v = gr_c[j][r];
    gr_lp[j] += (v - gr_lp[j]) * 0.45f;                  /* (darker each time round) */
    gr_c[j][gr_w] = in + gr_lp[j] * 0.86f + 1e-20f;
    y[j] = v;
  }
  if (++gr_w >= GRM_N) gr_w = 0;
  float l = y[0] + y[2] - y[1] * 0.5f, r = y[1] + y[3] - y[2] * 0.5f;
  for (int q = 0; q < 2; q++) {                           /* two allpasses: denser */
    int len = (int)((q ? 1.7f : 5.0f) * 0.001f * SR); if (len >= 1024) len = 1023; if (len < 1) len = 1;
    int rd = gr_aw - len; if (rd < 0) rd += 1024;
    float *b = gr_ap[q], z = b[rd], x = (q ? r : l);
    float o = -x * 0.6f + z; b[gr_aw] = x + o * 0.6f;
    if (q) r = o; else l = o;
  }
  if (++gr_aw >= 1024) gr_aw = 0;
  *ol = l * gr_gate * 0.35f; *or_ = r * gr_gate * 0.35f;
}
static inline void reverb_tick(float inl, float inr, float *ol, float *or_)
{
  /* the pre-delay, and the lows out of what goes in (a clear room, not a boomy one) */
  rv_pre[0][rv_pre_pos] = inl; rv_pre[1][rv_pre_pos] = inr;
  int rp = rv_pre_pos - rv_pre_len; if (rp < 0) rp += RV_PRE;
  if (++rv_pre_pos >= RV_PRE) rv_pre_pos = 0;
  float in[2] = { rv_pre[0][rp], rv_pre[1][rp] };
  for (int c = 0; c < 2; c++) {
    rv_hp[c] += (in[c] - rv_hp[c]) * 0.016f; float x = in[c] - rv_hp[c];   /* (~120 Hz) */
    for (int a = 0; a < RV_AP; a++) {                    /* diffusion: the onset smeared into a wash */
      float *b = rv_ap[c][a]; int p = rv_app[c][a]; float g = a < 2 ? 0.72f : 0.62f;
      float d = b[p], v = x + d * g;
      b[p] = v; x = d - v * g;
      if (++rv_app[c][a] >= rv_apl[c][a]) rv_app[c][a] = 0;
    }
    in[c] = x;
  }
  /* the slow movement: two quadrature oscillators, four phases each – four lines move */
  rv_s1 += rv_w1 * rv_c1; rv_c1 -= rv_w1 * rv_s1; rv_s2 += rv_w2 * rv_c2; rv_c2 -= rv_w2 * rv_s2;
  float y[RV_N];
  for (int i = 0; i < RV_N; i++) {
    float m = 0.0f;
    if (i == 1) m = rv_s1; else if (i == 3) m = rv_c2; else if (i == 5) m = -rv_c1; else if (i == 7) m = -rv_s2;
    y[i] = m != 0.0f ? rv_line(i, (float)rv_len[i] + rv_mod * (1.0f + m)) : rv_buf[i][(rv_pos - rv_len[i] + RV_MAX) % RV_MAX];
  }
  /* Hadamard 8 (fast), 1/sqrt(8): every line feeds every line */
  float h[RV_N];
  for (int i = 0; i < RV_N; i += 2) { h[i] = y[i] + y[i + 1]; h[i + 1] = y[i] - y[i + 1]; }
  for (int i = 0; i < RV_N; i += 4) { float a0 = h[i], a1 = h[i + 1], a2 = h[i + 2], a3 = h[i + 3]; h[i] = a0 + a2; h[i + 1] = a1 + a3; h[i + 2] = a0 - a2; h[i + 3] = a1 - a3; }
  for (int i = 0; i < 4; i++) { float a = h[i], b = h[i + 4]; h[i] = (a + b) * 0.35355f; h[i + 4] = (a - b) * 0.35355f; }
  for (int i = 0; i < RV_N; i++) {
    rv_lp[i] += (h[i] - rv_lp[i]) * rv_damp;             /* the highs die sooner: the room's tone */
    rv_buf[i][rv_pos] = in[i & 1] * 0.5f + rv_lp[i] * rv_g[i] + 1e-20f;   /* (left in the even lines, right in the odd) */
  }
  if (++rv_pos >= RV_MAX) rv_pos = 0;
  *ol = (y[0] - y[2] + y[4] - y[6] + y[1] * 0.3f) * 1.7f;   /* (as loud as the old one: measured, 26 Nov) */
  *or_ = (y[1] - y[3] + y[5] - y[7] + y[0] * 0.3f) * 1.7f;
}

#endif
