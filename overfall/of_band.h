/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the band listens (22 Nov): the composer writes a lane, then fits it to the others.
 *   1 the bass on the drums' real kick     2 every melodic lane in its own register
 *   3 the lead in the gaps the others leave  4 one busy melodic lane at a time
 * Only the composer's lanes (LC_AUTO) and never a step set by hand. The audio flow (gen_layer's end, and after the whole
 * band is written: a new groove, GENERATE on the GROOVE lane). Lanes on other grids (triplets) meet on a bar of 192 ticks.
 */
#ifndef OF_BAND_H
#define OF_BAND_H

#define BT 192                                         /* ticks in a bar */
static uint8_t g_band_fit = 1;                          /* (0: as before – for measuring) */

static int bd_bars(const of_layer *ly) { int b = ly->bars ? ly->bars : OF_BARS, m = ly_maxbars(ly); return b > m ? m : b; }
static int bd_mel(int r) { return r == R_CHORDS || r == R_PAD || r == R_LEAD || r == R_PLUCK; }
static int bd_tick(const of_layer *ly, int s) { int spb = ly_spb(ly); return (s % spb) * BT / spb; }
static int bd_mine(const of_layer *ly) { return ly->role && ly->role < R_TAKE && ly->comp == LC_AUTO; }

/* a bar's places: its 16ths in the METER (12 in 3/4, 14 in 7/8 …); a lane on a finer grid (32nds, 16ths of 6) maps
 * onto them, one on triplets keeps out (its steps fall between) */
static int bd_P(void) { return g_bl; }
static int bd_q(const of_layer *ly) { int spb = ly_spb(ly); return spb % bd_P() ? 0 : spb / bd_P(); }
static int bd_beat(int p) { return g_meter >= MT_58A ? mt_beat(p % MT_BL[g_meter % MT_COUNT]) : g_meter == MT_68 || g_meter == MT_128 ? p % 6 == 0 : p % 4 == 0; }   /* (dotted beats in 6/8, 12/8; the odd groupings: their own beats) */   /* (dotted beats in 6/8, 12/8) */

/* the drums' kicks in bar b: a bit per place */
static uint32_t bd_kicks(int b)
{
  uint32_t m = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *d = &S.L[i];
    if (d->role != R_DRUMS) continue;
    int spb = ly_spb(d), bb = b % bd_bars(d);
    for (int s = 0; s < spb; s++) { const of_step *st = &d->part[bb * spb + s]; for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] == 36) m |= 1u << (s * bd_P() / spb); }
  }
  return m;
}
/* the onsets of lane `only` (else of every melodic lane but `skip`) in bar b: a bit per place */
static uint32_t bd_onsets(int only, int skip, int b)
{
  uint32_t m = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *l = &S.L[i];
    if (only >= 0 ? i != only : (i == skip || !bd_mel(l->role))) continue;
    if (!l->role || l->role >= R_TAKE) continue;
    int spb = ly_spb(l), bb = b % bd_bars(l);
    for (int s = 0; s < spb; s++) if (l->part[bb * spb + s].n) m |= 1u << (s * bd_P() / spb);
  }
  return m;
}
static int bd_pop(uint32_t v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }

/* 1 the bass onto the real kick: a note a place or two off a kick moves onto it (where the bass is free there) */
static void bd_bass(int li)
{
  of_layer *ly = &S.L[li]; int q = bd_q(ly), P = bd_P(), nb = bd_bars(ly), spb = ly_spb(ly);
  if (!q) return;
  for (int b = 0; b < nb; b++) {
    uint32_t km = bd_kicks(b); if (!km) continue;
    of_step *bar = &ly->part[b * spb];
    for (int s = 0; s < spb; s++) {
      if (!bar[s].n || bar[s].hand || ((km >> (s / q)) & 1)) continue;
      for (int d = 1; d <= 2; d++) for (int sg = -1; sg <= 1; sg += 2) {
        int t = s / q + d * sg; if (t < 0 || t >= P || !((km >> t) & 1)) continue;
        int ts = t * q; if (bar[ts].n || bar[ts].hand) continue;
        bar[ts] = bar[s]; memset(&bar[s], 0, sizeof bar[s]); goto moved;
      }
      moved:;
    }
  }
}

/* the middle note of a lane (-1: none) */
static int bd_median(const of_layer *ly)
{
  int n = bd_bars(ly) * ly_spb(ly), hist[128] = { 0 }, cnt = 0;
  for (int s = 0; s < n; s++) { const of_step *st = &ly->part[s]; for (int k = 0; k < st->n && k < OF_POLY; k++) { hist[st->note[k] & 127]++; cnt++; } }
  if (!cnt) return -1;
  int med = 0, c = 0; while (med < 127 && c + hist[med] <= cnt / 2) c += hist[med++];
  return med;
}
static void bd_shift(of_layer *ly, int sh)
{
  int n = bd_bars(ly) * ly_spb(ly);
  for (int s = 0; s < n; s++) { of_step *st = &ly->part[s]; for (int k = 0; k < st->n && k < OF_POLY; k++) { int v = st->note[k] + sh; while (v > 108) v -= 12; while (v < 24) v += 12; st->note[k] = (uint8_t)v; } }
}
/* 2 its own register: moved by octaves so its middle note sits nearest its role's place (a second lane of a role an
 *   octave up, a third back at its place); the lead on top of the others */
static void bd_register(int li)
{
  of_layer *ly = &S.L[li]; int r = ly->role;
  static const uint8_t AT[R_COUNT] = { 0, 0, 40, 62, 57, 74, 69, 0, 0, 0, 0, 0 };   /* bass E2, pad A3, chords D4, pluck A4, lead D5 */
  if (!AT[r]) return;
  { int n = bd_bars(ly) * ly_spb(ly); for (int s = 0; s < n; s++) if (ly->part[s].hand) return; }
  int at = AT[r], same = 0; for (int i = 0; i < li; i++) if (S.L[i].role == r) same++;
  if (same & 1) at += 12;                               /* (lanes of one kind: its place, an octave up, its place … – never climbing away) */
  int med = bd_median(ly); if (med < 0) return;
  int sh = 0; while (med + sh - at >= 6) sh -= 12; while (med + sh - at <= -6) sh += 12;
  if (r == R_LEAD) {                                     /* the lead on top: on another melodic lane's spot, or under it – an octave up, once */
    int clash = 0;
    for (int i = 0; i < OF_LAYERS; i++) {
      if (i == li || !bd_mel(S.L[i].role) || S.L[i].role == R_LEAD) continue;
      int m2 = bd_median(&S.L[i]); if (m2 >= 0 && med + sh - m2 < 5) clash = 1;
    }
    if (clash && med + sh + 12 <= 88) sh += 12;
  }
  if (sh) bd_shift(ly, sh);
}

/* 3 the lead in the gaps: a note on a place where another melodic lane starts one moves to a free place next to it;
 *   no room, off the beat, and the bar has notes to spare: it rests */
static void bd_lead(int li)
{
  of_layer *ly = &S.L[li]; int q = bd_q(ly), P = bd_P(), nb = bd_bars(ly), spb = ly_spb(ly);
  if (!q) return;
  for (int b = 0; b < nb; b++) {
    uint32_t o = bd_onsets(-1, li, b);
    of_step *bar = &ly->part[b * spb];
    int have = 0; for (int s = 0; s < spb; s++) if (bar[s].n) have++;
    for (int s = 0; s < spb; s += q) {
      if (!bar[s].n || bar[s].hand || !((o >> (s / q)) & 1)) continue;
      int to = -1;
      for (int sg = 1; sg >= -1 && to < 0; sg -= 2) {
        int t = s / q + sg; if (t < 0 || t >= P || ((o >> t) & 1)) continue;
        if (!bar[t * q].n && !bar[t * q].hand) to = t * q;
      }
      if (to >= 0) { bar[to] = bar[s]; memset(&bar[s], 0, sizeof bar[s]); }
      else if (!bd_beat(s / q) && have > 3) { memset(&bar[s], 0, sizeof bar[s]); have--; }
    }
  }
}

/* 4 one busy melodic lane at a time: a bar where two or more are busy (more than half the bar's places) – every busy
 *   one but the busiest keeps its beats and every other place (the bass is the floor: not counted, never thinned) */
static void bd_budget(void)
{
  int P = bd_P();
  for (int b = 0; b < OF_MAXBARS; b++) {
    int busy[OF_LAYERS], nbz = 0, top = -1, topn = 0;
    for (int i = 0; i < OF_LAYERS; i++) {
      const of_layer *l = &S.L[i];
      if (!bd_mel(l->role) || b >= bd_bars(l)) continue;   /* (the bass: the groove's floor, busy as it likes) */
      int n = bd_pop(bd_onsets(i, -1, b));
      if (n * 2 > P) { busy[nbz++] = i; if (n > topn) { topn = n; top = i; } }
    }
    if (nbz < 2) continue;
    for (int k = 0; k < nbz; k++) {
      int i = busy[k]; of_layer *l = &S.L[i]; int q = bd_q(l);
      if (i == top || !bd_mine(l) || !q) continue;
      of_step *bar = &l->part[b * ly_spb(l)];
      for (int s = 0; s < ly_spb(l); s += q) if (bar[s].n && !bar[s].hand && !bd_beat(s / q) && (s / q) % 2) memset(&bar[s], 0, sizeof bar[s]);
    }
  }
}

/* a lane just written: fit it to the band as it is */
static void band_fit_one(int li)
{
  of_layer *ly = &S.L[li];
  if (!g_band_fit || !bd_mine(ly)) return;
  if (ly->role == R_BASS) bd_bass(li);
  bd_register(li);
  if (ly->role == R_LEAD) bd_lead(li);
  bd_budget();                                           /* (a busier lane may make another one too many) */
}
/* the whole band just written: in order – the bass to the drums, the registers, the lead last – then the budget */
static void band_fit_all_w(void);
static void band_fit_all(void)
{
  if (!g_band_fit) return;
  int was[OF_LAYERS]; for (int i = 0; i < OF_LAYERS; i++) was[i] = gen_as(i);   /* (a lead on CHORDS fits in as chords) */
  band_fit_all_w();
  for (int i = 0; i < OF_LAYERS; i++) gen_back(i, was[i]);
}
static void band_fit_all_w(void)
{
  static const uint8_t ORD[] = { R_BASS, R_PAD, R_CHORDS, R_PLUCK, R_LEAD };
  for (int o = 0; o < (int)sizeof ORD; o++) for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == ORD[o] && bd_mine(&S.L[i])) {
    if (ORD[o] == R_BASS) bd_bass(i);
    bd_register(i);
    if (ORD[o] == R_LEAD) bd_lead(i);
  }
  bd_budget();
}
#endif
