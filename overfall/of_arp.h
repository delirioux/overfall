/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – ARP / GATE (K4), the audio flow's part.
 *
 * ARP: a layer's chord – the part's step, or the keys held by hand – played one note at a time on a grid in time with
 * the band (1/4 .. 1/32, triplets), up, down, up and down, at random, as played, or the whole chord again; over 1..4
 * octaves; each note a part of the grid step long. With the band stopped it keeps time by itself.
 *
 * GATE: a trance gate – a pattern of open and closed steps (4..16) at 1/8, 1/16 or 1/32 that opens and closes the
 * layer's sound in time; how deep a closed step goes, how hard or soft the edges are. It works on every layer, the
 * audio and the input too.
 */
#ifndef OF_ARP_H
#define OF_ARP_H
#include "of_core.h"

/* (10 Dec) DOWN + UP, CONVERGE (outside in), DIVERGE (inside out), THUMB (the lowest between each), PINKY (the highest
   between each), STRUM (the chord, its notes a hair apart, low to high) – after the first six, so a saved mode stays */
enum { AM_UP, AM_DOWN, AM_UPDOWN, AM_RANDOM, AM_PLAYED, AM_CHORD, AM_DOWNUP, AM_CONVERGE, AM_DIVERGE, AM_THUMB, AM_PINKY, AM_STRUM, AM_COUNT };
static const char *const AM_NAME[AM_COUNT] = { "UP", "DOWN", "UP + DOWN", "RANDOM", "AS PLAYED", "CHORD", "DOWN + UP", "CONVERGE", "DIVERGE", "THUMB", "PINKY", "STRUM" };
enum { AR_4, AR_8, AR_8T, AR_16, AR_16T, AR_32, AR_COUNT };
_Static_assert(AM_UPDOWN == 2 && AR_16 == 3, "of_style.h's COSMIC SYNTH sets these by number");
static const char *const AR_NAME[AR_COUNT] = { "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" };
static const float AR_STEPS[AR_COUNT] = { 4.0f, 2.0f, 4.0f / 3.0f, 1.0f, 2.0f / 3.0f, 0.5f };
enum { GR_8, GR_16, GR_32, GR_COUNT };
static const char *const GR_NAME[GR_COUNT] = { "1/8", "1/16", "1/32" };
static const float GR_STEPS[GR_COUNT] = { 2.0f, 1.0f, 0.5f };
/* the gate's patterns to start from (F3 on the page): bit k = step k open */
#define GT_PATS 6
static const uint16_t GT_PAT[GT_PATS] = { 0xFFFF, 0x5555, 0xB6DB, 0xEEEE, 0x9249, 0xDDB6 };
static const char *const GT_PAT_NAME[GT_PATS] = { "ALL OPEN", "EIGHTHS", "TRANCE", "OFF ONE", "PULSE 3", "BROKEN" };

#define ARP_MAX 12
typedef struct {
  uint8_t hn, hnote[ARP_MAX], hvel[ARP_MAX];     /* held by hand, in the order played */
  uint8_t pn, pnote[OF_POLY], pvel;              /* the part's chord ... */
  float prem;                                    /* ... for this many steps more */
  uint32_t idx;                                  /* the next note */
  uint32_t rnd;
  float gt_g;                                    /* the gate's gain now */
} of_arpst;
static of_arpst ARP[OF_LAYERS];

static int arp_drum(const of_layer *ly)
{
  return ly->role == R_DRUMS || ly->role == R_PERC || ly->engine == E_DRUM || (ly->engine == E_SAMPLE && ly->patch.p.sm.mode != SM_PLAY && ly->patch.p.sm.mode != SM_MULTI);
}
static int arp_active(const of_layer *ly) { return ly->arp_on && !arp_drum(ly) && ly->role != R_AUDIO && ly->role != R_INPUT; }

/* switched on: what was never set gets a start – ARP and GATE each on their own (a knob turned before, or the other one
   set up already, must not leave this one empty: a GATE with no pattern and no depth does nothing) */
static void arp_layer_defaults(of_layer *ly)
{
  if (ly->arp_on && ly->arp_len <= 0.0f) {               /* ARP the first time */
    if (ly->arp_rate == AR_4) ly->arp_rate = AR_16;
    if (!ly->arp_oct) ly->arp_oct = 1;
    ly->arp_len = 0.6f;
  }
  if (ly->gt_on) {                                       /* GATE: the parts still empty */
    if (!ly->gt_len) { ly->gt_len = 16; if (ly->gt_rate == GR_8) ly->gt_rate = GR_16; if (ly->gt_smooth <= 0.0f) ly->gt_smooth = 0.2f; }
    if (!ly->gt_pat) ly->gt_pat = GT_PAT[2];
    if (ly->gt_depth <= 0.0f) ly->gt_depth = 1.0f;
  }
}

static void arp_hand(int li, int note, int vel, int down)
{
  of_arpst *a = &ARP[li];
  for (int i = 0; i < a->hn; i++) if (a->hnote[i] == note) { for (int k = i; k < a->hn - 1; k++) { a->hnote[k] = a->hnote[k + 1]; a->hvel[k] = a->hvel[k + 1]; } a->hn--; break; }
  if (down && a->hn < ARP_MAX) { if (!a->hn) a->idx = 0; a->hnote[a->hn] = (uint8_t)note; a->hvel[a->hn] = (uint8_t)vel; a->hn++; }
}

static void arp_part(int li, const of_step *st, int vel, float steps)
{
  of_arpst *a = &ARP[li];
  a->pn = st->n > OF_POLY ? OF_POLY : st->n;
  for (int k = 0; k < a->pn; k++) a->pnote[k] = (uint8_t)tr_note(li, st->note[k]);   /* (14 Dec: TRANSPOSE acts on the ARP too – it was left out) */
  a->pvel = (uint8_t)vel; a->prem = steps;
}

/* the notes of the next tick: n notes into out (CHORD: all of them), the velocity */
static int arp_next(const of_layer *ly, of_arpst *a, uint8_t *out, int *vel)
{
  uint8_t src[ARP_MAX]; int n = 0;
  if (a->hn) { for (int i = 0; i < a->hn; i++) src[n++] = a->hnote[i]; *vel = a->hvel[a->hn - 1]; }
  else if (a->pn && a->prem > 0.0f) { for (int i = 0; i < a->pn; i++) src[n++] = a->pnote[i]; *vel = a->pvel; }
  if (!n) return 0;
  if (ly->arp_mode != AM_PLAYED) for (int i = 1; i < n; i++) for (int k = i; k > 0 && src[k] < src[k - 1]; k--) { uint8_t t = src[k]; src[k] = src[k - 1]; src[k - 1] = t; }
  int oc = ly->arp_oct < 1 ? 1 : ly->arp_oct > 4 ? 4 : ly->arp_oct;
  int tot = n * oc;
  if (ly->arp_mode == AM_CHORD || ly->arp_mode == AM_STRUM) {   /* (STRUM: the caller spreads them) */
    int o = (int)(a->idx++ % (uint32_t)oc), k = 0;
    for (int i = 0; i < n && k < OF_POLY; i++) out[k++] = (uint8_t)vd_clamp(src[i] + 12 * o, 0, 127);
    return k;
  }
  int k;
  switch (ly->arp_mode) {
  case AM_DOWN: k = tot - 1 - (int)(a->idx % (uint32_t)tot); break;
  case AM_UPDOWN: { int per = tot > 1 ? 2 * tot - 2 : 1, p = (int)(a->idx % (uint32_t)per); k = p < tot ? p : per - p; break; }
  case AM_RANDOM: k = of_ri(&a->rnd, tot); break;
  case AM_DOWNUP: { int per = tot > 1 ? 2 * tot - 2 : 1, p = (int)(a->idx % (uint32_t)per); k = tot - 1 - (p < tot ? p : per - p); break; }
  case AM_CONVERGE: { int q = (int)(a->idx % (uint32_t)tot); k = q % 2 ? tot - 1 - q / 2 : q / 2; break; }
  case AM_DIVERGE: { int q = tot - 1 - (int)(a->idx % (uint32_t)tot); k = q % 2 ? tot - 1 - q / 2 : q / 2; break; }
  case AM_THUMB: { if (tot < 2) { k = 0; break; } int q = (int)(a->idx % (uint32_t)(2 * tot - 2)); k = q % 2 ? 1 + q / 2 : 0; break; }
  case AM_PINKY: { if (tot < 2) { k = 0; break; } int q = (int)(a->idx % (uint32_t)(2 * tot - 2)); k = q % 2 ? q / 2 : tot - 1; break; }
  default: k = (int)(a->idx % (uint32_t)tot); break;
  }
  a->idx++;
  out[0] = (uint8_t)vd_clamp(src[k % n] + 12 * (k / n), 0, 127);
  return 1;
}

#endif
