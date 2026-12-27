/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the composer: key, scale and progression, a fresh session at every start, the parts per role, and the
 * slow evolution of the parts while they play. Runs in vibe_on_init and then in the audio flow at 4-bar boundaries
 * (bounded work: a few thousand operations).
 */
#ifndef OF_COMP_H
#define OF_COMP_H
#include "of_synth.h"
#include "of_space.h"
#include "of_samples.h"                             /* (SLICES: its kit – slice_lay, slice_gen) */

/* scale degrees (0 = the key's chord), four bars; the scale makes them major or minor. The first ten are the old ones
 * (the wizard's CHORDS and the songs refer to them by what they are, not by number) */
static const uint8_t PROGS[][OF_BARS] = {
  { 0, 5, 3, 4 }, { 0, 3, 4, 0 }, { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 0, 3, 4 },
  { 0, 6, 5, 6 }, { 0, 3, 0, 4 }, { 0, 2, 3, 4 }, { 0, 5, 1, 4 }, { 3, 4, 0, 5 },
  { 0, 4, 3, 4 }, { 0, 3, 5, 4 }, { 0, 5, 2, 3 }, { 0, 2, 5, 3 }, { 0, 1, 4, 0 }, { 0, 1, 2, 3 },
  { 0, 3, 1, 4 }, { 0, 5, 3, 1 }, { 0, 6, 3, 0 }, { 0, 6, 5, 4 }, { 0, 4, 1, 5 }, { 0, 2, 1, 4 },
  { 5, 4, 3, 4 }, { 5, 1, 4, 0 }, { 5, 3, 4, 4 }, { 5, 2, 3, 0 }, { 3, 0, 4, 5 }, { 3, 5, 4, 0 },
  { 3, 2, 1, 0 }, { 3, 4, 2, 5 }, { 1, 4, 0, 0 }, { 1, 4, 0, 5 }, { 1, 3, 4, 0 }, { 2, 5, 1, 4 },
  { 0, 0, 5, 5 }, { 0, 0, 3, 3 }, { 0, 6, 0, 6 }, { 0, 1, 0, 1 }, { 0, 3, 6, 2 }, { 4, 3, 0, 0 },
};
#define N_PROGS (int)(sizeof PROGS / sizeof PROGS[0])

/* ---- chord colour: chords beyond the scale ----------------------------------------------------------------------
 * A bar's chord can be one the scale does not have: borrowed (iv, bVI, bVII in major), a secondary dominant (II7, III7),
 * the Royal Road's sevenths, the Andalusian V, deep house's parallel minor 7ths and 11ths. It is kept as its root
 * above the key and its kind and extension (S.hx, S.hq); while a bar is written, the scale under it becomes the chord's
 * own (cs_begin: a major chord lydian, a minor one dorian, a dominant mixolydian, a diminished locrian), so every part
 * – bass, chords, pads, plucks, the lead – plays that chord's notes without knowing it. */
static const int8_t CQ_MODE[CQ_COUNT][7] = {
  { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 3, 5, 7, 9, 10 },
  { 0, 2, 4, 5, 7, 9, 10 }, { 0, 1, 3, 5, 6, 8, 10 }, { 0, 2, 5, 5, 7, 9, 10 } };
static uint8_t cs_on, cs_ext, cs_kind, cs_xok = 1;   /* (cs_xok: this bar may wear an extension, ext_bar_ok) */
static uint8_t cs_maxlv = CH_LV_N;      /* a holding part (cs_plain): the CHORDS knob a seventh at most */
static int8_t cs_sc[7];
/* the scale's own kind of chord on a degree */
static int deg_kind(int deg)
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT];
  int r = sc[deg % 7], t = (sc[(deg + 2) % 7] - r + 12) % 12, f = (sc[(deg + 4) % 7] - r + 12) % 12;
  return f == 6 ? CQ_DIM : t == 3 ? CQ_MIN : CQ_MAJ;
}
static void cs_begin(int bar)
{
  bar = ((bar % OF_MAXBARS) + OF_MAXBARS) % OF_MAXBARS;
  int x = S.hx[bar], q = S.hq[bar] & 15;
  cs_ext = (uint8_t)(S.hq[bar] >> 4); cs_on = 0; cs_kind = 0; cs_maxlv = CH_LV_N;
  cs_xok = (uint8_t)ext_bar_ok(S.h.prog, bar);
  if (!x && !q) return;
  int deg = S.h.prog[bar] % 7;
  int root = x ? x - 1 : SCALE[S.h.scale % S_COUNT][deg];
  if (!q || q >= CQ_COUNT) q = x ? CQ_MAJ : deg_kind(deg);
  cs_kind = (uint8_t)q;
  if (!x) {                                              /* the key's own chord (a seventh, a ninth on it): the key's own scale */
    const int8_t *sc = SCALE[S.h.scale % S_COUNT];
    int nat = deg_kind(deg), b7 = ((sc[(deg + 6) % 7] - sc[deg]) % 12 + 12) % 12 == 10;
    if (q == nat || (q == CQ_DOM && nat == CQ_MAJ && b7)) return;
  }
  for (int i = 0; i < 7; i++) { int j = deg + i; cs_sc[j % 7] = (int8_t)(root + CQ_MODE[q][i] - (j >= 7 ? 12 : 0)); }
  cs_on = 1;
}
static void cs_end(void) { cs_on = 0; cs_ext = 0; cs_kind = 0; cs_maxlv = CH_LV_N; cs_xok = 1; }
/* a part that holds or repeats the chord (pads, plucks): a seventh at most, the ninths and up are the chords' alone */
static void cs_plain(void) { if (cs_ext > CE_7) cs_ext = cs_ext == CE_ADD9 ? CE_TRIAD : CE_7; cs_maxlv = 1; }

/* the nearest degree of the scale to a root (an anchor for a chord from outside it) */
static int deg_near(int semi)
{
  const int8_t *sc = SCALE[S.h.scale % S_COUNT]; int best = 0, bd = 99;
  for (int d = 0; d < 7; d++) { int dd = ((sc[d] - semi) % 12 + 12) % 12; if (dd > 6) dd = 12 - dd; if (dd < bd) { bd = dd; best = d; } }
  return best;
}

/* the coloured progressions: four chords, each its root above the key, kind and extension; for a major key or a minor
 * one; and the styles they fit */
typedef struct { uint8_t tags, minor; uint8_t c[4][3]; } of_cprog;
#define CP(s, k, e) { s, k, e }
static const of_cprog CPROGS[] = {
  /* borrowed from the minor, in a major key */
  { HT_POP,                     0, { CP(0, CQ_MAJ, 0), CP(5, CQ_MAJ, 0), CP(5, CQ_MIN, 0), CP(0, CQ_MAJ, 0) } },   /* I IV iv I */
  { HT_POP | HT_SYNTH,          0, { CP(0, CQ_MAJ, 0), CP(10, CQ_MAJ, 0), CP(5, CQ_MAJ, 0), CP(0, CQ_MAJ, 0) } },  /* I bVII IV I */
  { HT_CINE | HT_POP | HT_SYNTH, 0, { CP(0, CQ_MAJ, 0), CP(7, CQ_MAJ, 0), CP(8, CQ_MAJ, 0), CP(10, CQ_MAJ, 0) } }, /* I V bVI bVII */
  { HT_CINE | HT_POP,           0, { CP(8, CQ_MAJ, 0), CP(10, CQ_MAJ, 0), CP(0, CQ_MAJ, 0), CP(0, CQ_MAJ, 0) } },  /* bVI bVII I */
  { HT_POP | HT_CINE,           0, { CP(0, CQ_MAJ, 0), CP(9, CQ_MIN, 0), CP(5, CQ_MAJ, 0), CP(8, CQ_MAJ, 0) } },   /* I vi IV bVI */
  { HT_CINE | HT_SYNTH,         0, { CP(0, CQ_MAJ, 0), CP(8, CQ_MAJ, 0), CP(0, CQ_MAJ, 0), CP(3, CQ_MAJ, 0) } },   /* I bVI I bIII */
  { HT_CINE,                    0, { CP(0, CQ_MAJ, 0), CP(4, CQ_MAJ, 0), CP(5, CQ_MAJ, 0), CP(5, CQ_MIN, 0) } },   /* I III IV iv */
  /* secondary dominants */
  { HT_POP | HT_JAZZ,           0, { CP(0, CQ_MAJ, 0), CP(2, CQ_DOM, CE_7), CP(5, CQ_MAJ, 0), CP(0, CQ_MAJ, 0) } },  /* I II7 IV I */
  { HT_POP | HT_JPOP,           0, { CP(0, CQ_MAJ, 0), CP(4, CQ_DOM, CE_7), CP(9, CQ_MIN, 0), CP(5, CQ_MAJ, 0) } },  /* I III7 vi IV */
  /* J-pop, neo soul */
  { HT_JPOP | HT_HOUSE,         0, { CP(5, CQ_MAJ, CE_7), CP(7, CQ_DOM, CE_7), CP(4, CQ_MIN, CE_7), CP(9, CQ_MIN, CE_7) } },  /* the Royal Road */
  { HT_JPOP | HT_JAZZ | HT_HOUSE, 0, { CP(5, CQ_MAJ, CE_7), CP(4, CQ_DOM, CE_7), CP(9, CQ_MIN, CE_7), CP(0, CQ_DOM, CE_7) } },  /* Just the Two of Us */
  /* jazz */
  { HT_JAZZ,                    0, { CP(2, CQ_MIN, CE_7), CP(10, CQ_DOM, CE_9), CP(0, CQ_MAJ, CE_7), CP(0, CQ_MAJ, CE_7) } },  /* the backdoor */
  { HT_JAZZ,                    0, { CP(2, CQ_MIN, CE_9), CP(7, CQ_DOM, CE_13), CP(0, CQ_MAJ, CE_9), CP(9, CQ_DOM, CE_7) } },  /* ii V I VI7 */
  { HT_JAZZ | HT_HOUSE,         0, { CP(0, CQ_MAJ, CE_9), CP(9, CQ_MIN, CE_9), CP(2, CQ_MIN, CE_9), CP(7, CQ_DOM, CE_9) } },  /* I vi ii V, ninths */
  /* deep house: parallel minor sevenths and elevenths, two-chord loops */
  { HT_HOUSE,                   0, { CP(0, CQ_MIN, CE_7), CP(7, CQ_MIN, CE_7), CP(9, CQ_MIN, CE_7), CP(9, CQ_MIN, CE_7) } },  /* i v vi, all m7 */
  { HT_HOUSE,                   1, { CP(0, CQ_MIN, CE_11), CP(3, CQ_MIN, CE_11), CP(0, CQ_MIN, CE_11), CP(3, CQ_MIN, CE_11) } },  /* m11 up a minor third */
  { HT_HOUSE,                   1, { CP(0, CQ_MIN, CE_9), CP(5, CQ_MIN, CE_9), CP(0, CQ_MIN, CE_9), CP(5, CQ_MIN, CE_9) } },  /* i9 iv9 */
  { HT_HOUSE | HT_JAZZ,         1, { CP(0, CQ_MIN, CE_11), CP(10, CQ_MIN, CE_11), CP(8, CQ_MAJ, CE_7), CP(10, CQ_MIN, CE_11) } },
  { HT_HOUSE,                   1, { CP(0, CQ_MIN, CE_7), CP(10, CQ_MIN, CE_7), CP(0, CQ_MIN, CE_7), CP(10, CQ_MIN, CE_7) } },  /* down a step and back */
  { HT_HOUSE | HT_JPOP,         1, { CP(0, CQ_MIN, CE_9), CP(5, CQ_DOM, CE_9), CP(0, CQ_MIN, CE_9), CP(5, CQ_DOM, CE_9) } },  /* dorian: i IV9 */
  /* the minor key */
  { HT_LATIN | HT_POP | HT_CINE, 1, { CP(0, CQ_MIN, 0), CP(10, CQ_MAJ, 0), CP(8, CQ_MAJ, 0), CP(7, CQ_DOM, CE_7) } },  /* Andalusian */
  { HT_LATIN | HT_JAZZ,         1, { CP(0, CQ_MIN, 0), CP(5, CQ_MIN, 0), CP(7, CQ_DOM, CE_7), CP(0, CQ_MIN, 0) } },   /* i iv V7 i */
  { HT_JPOP | HT_POP,           1, { CP(5, CQ_MIN, CE_9), CP(10, CQ_DOM, CE_7), CP(7, CQ_MIN, CE_7), CP(0, CQ_MIN, 0) } },  /* iv9 VII7 v7 i */
  { HT_JPOP,                    1, { CP(5, CQ_MIN, CE_7), CP(7, CQ_MIN, CE_7), CP(3, CQ_MAJ, CE_7), CP(8, CQ_MAJ, 0) } },  /* the minor Royal Road */
  { HT_CINE,                    1, { CP(0, CQ_MIN, 0), CP(8, CQ_MAJ, 0), CP(5, CQ_MIN, 0), CP(7, CQ_DOM, CE_7) } },   /* i bVI iv V7 */
  { HT_DARK | HT_LATIN,         1, { CP(0, CQ_MIN, 0), CP(1, CQ_MAJ, 0), CP(0, CQ_MIN, 0), CP(1, CQ_MAJ, 0) } },     /* i bII (phrygian) */
  { HT_JAZZ | HT_HOUSE,         1, { CP(2, CQ_DIM, CE_7), CP(7, CQ_DOM, CE_9), CP(0, CQ_MIN, CE_9), CP(0, CQ_MIN, CE_9) } },  /* minor ii V i */
  { HT_DARK | HT_CINE,          1, { CP(0, CQ_MIN, 0), CP(6, CQ_MAJ, 0), CP(0, CQ_MIN, 0), CP(8, CQ_MAJ, 0) } },     /* the tritone, dark */
  { HT_SYNTH | HT_CINE,         1, { CP(0, CQ_MIN, 0), CP(8, CQ_MAJ, 0), CP(3, CQ_MAJ, 0), CP(10, CQ_MAJ, CE_ADD9) } },
};
#define N_CPROGS (int)(sizeof CPROGS / sizeof CPROGS[0])

/* RICH: the scale's own chords with their sevenths, ninths, elevenths (minor ones), major sevenths and ninths */
static void prog_rich(uint32_t *r, const uint8_t *prog, uint8_t *oq, int n)
{
  for (int i = 0; i < n; i++) {
    int k = deg_kind(prog[i] % 7); float x = of_rf(r);
    oq[i] = (uint8_t)((k == CQ_MIN ? (x < 0.35f ? CE_7 : x < 0.7f ? CE_9 : CE_11) : k == CQ_DIM ? CE_7 : (x < 0.5f ? CE_7 : x < 0.8f ? CE_9 : CE_ADD9)) << 4);
  }
}

/* a progression: from the table, or written fresh – a walk where each chord goes where chords like to go (back home
 * through IV or V more often than not); never the same as `avoid` (a section's other chords), never one chord only.
 * With CHORD COLOUR, now and then one with chords from outside the scale that suits the style (ox, oq: their colour;
 * 0 when not) – and RICH gives the scale's own chords sevenths, ninths and elevenths too. */
static void prog_roll_gen(uint32_t *r, uint8_t *out, const uint8_t *avoid, uint8_t *ox, uint8_t *oq)
{
  static const uint8_t NEXT[7][6] = {                   /* where a degree likes to go (repeats weigh more) */
    { 3, 4, 5, 3, 1, 2 }, { 4, 4, 6, 3, 2, 5 }, { 5, 5, 3, 1, 3, 4 }, { 4, 0, 1, 4, 5, 2 },
    { 0, 0, 5, 3, 2, 0 }, { 3, 1, 4, 3, 2, 6 }, { 0, 2, 0, 5, 3, 0 } };
  uint8_t tx[OF_BARS], tq[OF_BARS];
  int col = !ox ? 0 : S.hcolour > 2 ? 2 : S.hcolour, minor = deg_kind(0) != CQ_MAJ;   /* (no place for colour: the scale's own) */
  if (!ox) ox = tx;
  if (!oq) oq = tq;
  memset(ox, 0, OF_BARS); memset(oq, 0, OF_BARS);
  if (col && of_rf(r) < (col == 1 ? 0.30f : 0.55f)) {   /* a coloured one that fits */
    int cand[N_CPROGS], n = 0;
    for (int i = 0; i < N_CPROGS; i++) if ((CPROGS[i].tags & S.htags) && CPROGS[i].minor == minor) cand[n++] = i;
    if (n) {
      const of_cprog *p = &CPROGS[cand[of_ri(r, n)]];
      for (int i = 0; i < OF_BARS; i++) {
        int semi = p->c[i][0], k = p->c[i][1], e = p->c[i][2], d = deg_near(semi);
        out[i] = (uint8_t)d;
        if (SCALE[S.h.scale % S_COUNT][d] == semi && deg_kind(d) == k) { ox[i] = 0; oq[i] = (uint8_t)(e << 4); }   /* the scale's own, maybe extended */
        else { ox[i] = (uint8_t)(semi + 1); oq[i] = (uint8_t)(k | e << 4); }
      }
      int same = avoid != 0; if (avoid) for (int i = 0; i < OF_BARS; i++) if (out[i] != avoid[i]) same = 0;
      if (!same) return;
    }
  }
  for (int tries = 0; tries < 8; tries++) {
    if (of_rf(r) < 0.5f) memcpy(out, PROGS[of_ri(r, N_PROGS)], OF_BARS);
    else {
      float st = of_rf(r);
      out[0] = st < 0.65f ? 0 : st < 0.85f ? 5 : st < 0.95f ? 3 : 1;
      for (int i = 1; i < OF_BARS; i++) out[i] = NEXT[out[i - 1] % 7][of_ri(r, 6)];
      if (out[OF_BARS - 1] == 0 && of_rf(r) < 0.6f) out[OF_BARS - 1] = of_rf(r) < 0.6f ? 4 : 3;   /* end leaning home, not home */
    }
    int diff = 0; for (int i = 1; i < OF_BARS; i++) if (out[i] != out[0]) diff = 1;
    int same = avoid != 0; if (avoid) for (int i = 0; i < OF_BARS; i++) if (out[i] != avoid[i]) same = 0;
    if (diff && !same) break;
  }
  if (col == 2) prog_rich(r, out, oq, OF_BARS);
}


/* ---- each style's own chords ------------------------------------------------------------------------------------
 * What the records of a style do (researched November 2026): Detroit and Chicago house's parallel minor chords and
 * Kerri Chandler's m7s over a pedal bass; techno's one chord (or i and isus4); deep house's m9s and m11s; French house's
 * I-vi-ii-V in sevenths; trance and Eurodance's i-VI-III-VII, i-VI-VII and VI-VII-i, two bars a chord; synthwave's
 * minor loops with bVI and bVII; lo-fi's ii-V-I and turnarounds, never a plain triad; liquid DnB's i-VI-iv-v in ninths;
 * jazz's ii-V-I, backdoor and secondary dominants; bossa's IVmaj7-iii7-ii7-V7 and the tritone sub of Ipanema; latin's
 * Andalusian cadence; ambient's I-bVII; the cinematic bVI and bVII. Each a root above the key, a kind, an extension;
 * for a major key or a minor one; a weight. */
#define SB(x) (1u << (x))
typedef struct { uint32_t styles; uint8_t minor, w; uint8_t c[4][3]; } of_sprog;
#define M_ CQ_MAJ
#define m_ CQ_MIN
#define D_ CQ_DOM
#define o_ CQ_DIM
#define s_ CQ_SUS
static const of_sprog SPROGS[] = {
  /* house: parallel minors, Kerri Chandler, the piano anthem */
  { SB(ST_HOUSE) | SB(ST_OLDSKOOL) | SB(ST_DEEP) | SB(ST_TECHHOUSE), 1, 3, { CP(0, m_, 0), CP(7, m_, 0), CP(10, m_, 0), CP(5, m_, 0) } },
  { SB(ST_HOUSE) | SB(ST_DEEP) | SB(ST_OLDSKOOL), 1, 3, { CP(0, m_, CE_7), CP(7, m_, CE_7), CP(9, m_, CE_7), CP(9, m_, CE_7) } },
  { SB(ST_HOUSE) | SB(ST_TECHHOUSE) | SB(ST_DEEP), 1, 2, { CP(0, m_, 0), CP(10, m_, 0), CP(0, m_, 0), CP(10, m_, 0) } },
  { SB(ST_HOUSE) | SB(ST_DEEP) | SB(ST_OLDSKOOL), 1, 2, { CP(0, m_, CE_7), CP(5, m_, CE_7), CP(0, m_, CE_7), CP(5, m_, CE_7) } },
  { SB(ST_HOUSE) | SB(ST_DEEP) | SB(ST_DISCO), 1, 2, { CP(0, m_, CE_7), CP(5, D_, CE_9), CP(0, m_, CE_7), CP(5, D_, CE_9) } },
  { SB(ST_HOUSE) | SB(ST_EURO), 1, 2, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_HOUSE) | SB(ST_OLDSKOOL) | SB(ST_EURO) | SB(ST_80S), 0, 2, { CP(0, M_, 0), CP(7, M_, 0), CP(9, m_, 0), CP(5, M_, 0) } },
  { SB(ST_OLDSKOOL), 1, 2, { CP(0, m_, CE_7), CP(0, m_, CE_7), CP(3, M_, CE_7), CP(5, m_, CE_7) } },
  /* techno: one chord, or it and its sus4 */
  { SB(ST_TECHHOUSE) | SB(ST_AMBIENT), 1, 3, { CP(0, m_, 0), CP(0, m_, 0), CP(0, m_, 0), CP(0, m_, 0) } },
  { SB(ST_TECHHOUSE) | SB(ST_AMBIENT), 1, 3, { CP(0, m_, 0), CP(0, s_, 0), CP(0, m_, 0), CP(0, s_, 0) } },
  { SB(ST_TECHHOUSE), 1, 2, { CP(0, m_, CE_7), CP(0, m_, CE_7), CP(10, m_, CE_7), CP(0, m_, CE_7) } },
  { SB(ST_TECHHOUSE) | SB(ST_AMBIENT), 1, 1, { CP(0, m_, 0), CP(5, m_, 0), CP(0, m_, 0), CP(5, m_, 0) } },
  { SB(ST_AMBIENT), 1, 2, { CP(0, m_, CE_7), CP(0, m_, CE_7), CP(8, M_, CE_7), CP(8, M_, CE_7) } },
  /* deep house and lounge: ninths and elevenths moving over the bass */
  { SB(ST_DEEP) | SB(ST_LOUNGE), 1, 3, { CP(0, m_, CE_11), CP(3, m_, CE_11), CP(0, m_, CE_11), CP(3, m_, CE_11) } },
  { SB(ST_DEEP) | SB(ST_LOUNGE), 1, 3, { CP(0, m_, CE_9), CP(5, m_, CE_9), CP(0, m_, CE_9), CP(5, m_, CE_9) } },
  { SB(ST_DEEP), 1, 2, { CP(0, m_, CE_11), CP(10, m_, CE_11), CP(8, M_, CE_7), CP(10, m_, CE_11) } },
  { SB(ST_DEEP) | SB(ST_LOUNGE) | SB(ST_LOFI), 1, 2, { CP(0, m_, CE_9), CP(5, m_, CE_7), CP(10, D_, CE_7), CP(3, M_, CE_7) } },
  { SB(ST_LOUNGE), 1, 3, { CP(0, m_, CE_9), CP(0, m_, CE_9), CP(5, D_, CE_9), CP(5, D_, CE_9) } },
  { SB(ST_LOUNGE) | SB(ST_DISCO), 0, 2, { CP(0, M_, CE_7), CP(5, M_, CE_7), CP(0, M_, CE_7), CP(5, M_, CE_7) } },
  /* French house and disco: jazz turnarounds in sevenths, the Discovery chords */
  { SB(ST_DISCO), 0, 3, { CP(0, M_, CE_7), CP(9, m_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_7) } },
  { SB(ST_DISCO), 1, 2, { CP(8, M_, CE_7), CP(7, m_, CE_7), CP(0, m_, CE_9), CP(5, s_, CE_9) } },
  { SB(ST_DISCO), 1, 2, { CP(0, m_, CE_9), CP(9, m_, CE_11), CP(8, M_, CE_7), CP(10, D_, CE_7) } },
  { SB(ST_DISCO) | SB(ST_80S), 0, 2, { CP(5, M_, CE_7), CP(7, D_, CE_7), CP(4, m_, CE_7), CP(9, m_, CE_7) } },
  /* Eurodance: minor, loop-friendly */
  { SB(ST_EURO) | SB(ST_TRANCE) | SB(ST_SYNTHWAVE) | SB(ST_80S), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_EURO), 1, 2, { CP(0, m_, 0), CP(8, M_, 0), CP(5, m_, 0), CP(7, M_, 0) } },
  { SB(ST_EURO) | SB(ST_TRANCE), 1, 2, { CP(0, m_, 0), CP(10, M_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  { SB(ST_EURO), 1, 2, { CP(8, M_, 0), CP(5, m_, 0), CP(0, m_, 0), CP(7, M_, 0) } },
  /* trance: i-VI-VII, VI-VII-i, starting on iv, the uplifting major */
  { SB(ST_TRANCE), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(10, M_, 0), CP(10, M_, 0) } },
  { SB(ST_TRANCE), 1, 2, { CP(8, M_, 0), CP(10, M_, 0), CP(0, m_, 0), CP(0, m_, 0) } },
  { SB(ST_TRANCE) | SB(ST_SYNTHWAVE), 1, 2, { CP(0, m_, 0), CP(3, M_, 0), CP(10, M_, 0), CP(8, M_, 0) } },
  { SB(ST_TRANCE), 1, 2, { CP(5, m_, 0), CP(8, M_, 0), CP(10, M_, 0), CP(0, m_, 0) } },
  { SB(ST_TRANCE), 0, 2, { CP(5, M_, 0), CP(7, M_, 0), CP(9, m_, 0), CP(9, m_, 0) } },
  { SB(ST_TRANCE) | SB(ST_80S), 0, 1, { CP(0, M_, 0), CP(7, M_, 0), CP(9, m_, 0), CP(5, M_, 0) } },
  /* 80s pop and synthwave */
  { SB(ST_80S) | SB(ST_SYNTHWAVE), 1, 2, { CP(5, m_, 0), CP(10, M_, 0), CP(0, m_, 0), CP(0, m_, 0) } },
  { SB(ST_80S) | SB(ST_SYNTHWAVE), 0, 1, { CP(0, M_, 0), CP(10, M_, 0), CP(5, M_, 0), CP(0, M_, 0) } },
  { SB(ST_80S), 0, 1, { CP(5, M_, CE_7), CP(7, D_, CE_7), CP(4, m_, CE_7), CP(9, m_, 0) } },
  { SB(ST_SYNTHWAVE), 1, 3, { CP(0, m_, 0), CP(8, M_, CE_7), CP(3, M_, 0), CP(10, M_, CE_ADD9) } },
  { SB(ST_SYNTHWAVE), 1, 2, { CP(0, m_, 0), CP(10, M_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  /* lo-fi: jazz in slow loops, sevenths at least */
  { SB(ST_LOFI), 0, 3, { CP(2, m_, CE_7), CP(7, D_, CE_7), CP(0, M_, CE_7), CP(0, M_, CE_7) } },
  { SB(ST_LOFI), 0, 3, { CP(0, M_, CE_7), CP(9, m_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_7) } },
  { SB(ST_LOFI), 0, 2, { CP(4, m_, CE_7), CP(9, m_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_7) } },
  { SB(ST_LOFI), 0, 2, { CP(5, M_, CE_7), CP(5, m_, CE_7), CP(0, M_, CE_7), CP(0, M_, CE_7) } },
  { SB(ST_LOFI), 1, 3, { CP(2, o_, CE_7), CP(7, D_, CE_7), CP(0, m_, CE_9), CP(0, m_, CE_9) } },
  { SB(ST_LOFI), 1, 2, { CP(9, M_, CE_7), CP(7, s_, 0), CP(0, M_, CE_7), CP(5, M_, CE_7) } },
  /* latin */
  { SB(ST_LATIN), 1, 3, { CP(0, m_, 0), CP(10, M_, 0), CP(8, M_, 0), CP(7, D_, CE_7) } },
  { SB(ST_LATIN), 1, 3, { CP(0, m_, 0), CP(5, m_, 0), CP(7, D_, CE_7), CP(0, m_, 0) } },
  { SB(ST_LATIN), 1, 2, { CP(0, m_, 0), CP(5, m_, 0), CP(10, D_, CE_7), CP(3, M_, 0) } },
  { SB(ST_LATIN), 0, 2, { CP(0, M_, 0), CP(5, M_, 0), CP(7, M_, 0), CP(5, M_, 0) } },
  { SB(ST_LATIN), 1, 1, { CP(0, m_, 0), CP(1, M_, 0), CP(0, m_, 0), CP(1, M_, 0) } },
  /* jazz and big band */
  { SB(ST_JAZZ) | SB(ST_BIGBAND), 0, 3, { CP(2, m_, CE_9), CP(7, D_, CE_13), CP(0, M_, CE_9), CP(9, D_, CE_7) } },
  { SB(ST_JAZZ) | SB(ST_BIGBAND), 0, 3, { CP(0, M_, CE_7), CP(9, m_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_9) } },
  { SB(ST_JAZZ), 0, 2, { CP(2, m_, CE_7), CP(10, D_, CE_9), CP(0, M_, CE_7), CP(0, M_, CE_7) } },
  { SB(ST_JAZZ) | SB(ST_BIGBAND), 0, 2, { CP(4, m_, CE_7), CP(9, D_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_7) } },
  { SB(ST_JAZZ), 0, 2, { CP(0, M_, CE_7), CP(0, D_, CE_7), CP(5, M_, CE_7), CP(5, m_, CE_7) } },
  { SB(ST_JAZZ) | SB(ST_BIGBAND), 1, 2, { CP(2, o_, CE_7), CP(7, D_, CE_9), CP(0, m_, CE_9), CP(0, m_, CE_9) } },
  { SB(ST_BIGBAND), 0, 3, { CP(0, D_, CE_7), CP(5, D_, CE_7), CP(0, D_, CE_7), CP(7, D_, CE_7) } },
  /* chamber: the classical cadences */
  { SB(ST_CHAMBER) | SB(ST_FANFARE), 0, 3, { CP(0, M_, 0), CP(5, M_, 0), CP(7, M_, 0), CP(0, M_, 0) } },
  { SB(ST_CHAMBER), 1, 3, { CP(0, m_, 0), CP(5, m_, 0), CP(7, D_, CE_7), CP(0, m_, 0) } },
  { SB(ST_CHAMBER), 0, 2, { CP(0, M_, 0), CP(7, M_, 0), CP(9, m_, 0), CP(4, m_, 0) } },
  { SB(ST_CHAMBER), 1, 2, { CP(0, m_, 0), CP(8, M_, 0), CP(5, m_, 0), CP(7, D_, CE_7) } },
  { SB(ST_CHAMBER), 0, 2, { CP(0, M_, 0), CP(9, m_, 0), CP(2, m_, 0), CP(7, D_, CE_7) } },
  /* drum & bass: liquid ninths, the dark one */
  { SB(ST_DNB), 1, 3, { CP(0, m_, CE_9), CP(8, M_, CE_7), CP(5, m_, CE_9), CP(7, m_, CE_7) } },
  { SB(ST_DNB), 1, 2, { CP(0, m_, CE_9), CP(7, m_, CE_7), CP(8, M_, CE_7), CP(3, M_, CE_7) } },
  { SB(ST_DNB), 1, 1, { CP(0, m_, 0), CP(3, M_, 0), CP(10, M_, 0), CP(8, M_, 0) } },
  { SB(ST_DNB), 1, 1, { CP(0, m_, 0), CP(0, m_, 0), CP(0, m_, 0), CP(1, M_, 0) } },
  /* fanfare */
  { SB(ST_FANFARE), 0, 2, { CP(0, M_, 0), CP(7, M_, 0), CP(0, M_, 0), CP(5, M_, 0) } },
  { SB(ST_FANFARE), 0, 2, { CP(0, M_, 0), CP(5, M_, 0), CP(0, M_, 0), CP(7, M_, 0) } },
  { SB(ST_FANFARE), 0, 1, { CP(0, M_, 0), CP(10, M_, 0), CP(5, M_, 0), CP(0, M_, 0) } },
  /* ambient: modal, no strong resolution */
  { SB(ST_CALM), 0, 3, { CP(0, M_, CE_7), CP(10, M_, CE_7), CP(0, M_, CE_7), CP(10, M_, CE_7) } },
  { SB(ST_CALM), 0, 2, { CP(0, M_, CE_7), CP(2, M_, CE_ADD9), CP(0, M_, CE_7), CP(2, M_, CE_ADD9) } },
  { SB(ST_CALM), 0, 2, { CP(0, M_, CE_7), CP(4, m_, CE_7), CP(5, M_, CE_7), CP(0, M_, CE_7) } },
  { SB(ST_CALM), 1, 2, { CP(0, m_, CE_9), CP(8, M_, CE_7), CP(0, m_, CE_9), CP(8, M_, CE_7) } },
  /* cosmic synth: the cinematic bVI and bVII, mediants */
  { SB(ST_COSMIC), 0, 2, { CP(0, M_, 0), CP(7, M_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  { SB(ST_COSMIC), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, CE_ADD9) } },
  { SB(ST_COSMIC), 0, 2, { CP(0, M_, 0), CP(8, M_, 0), CP(0, M_, 0), CP(3, M_, 0) } },
  { SB(ST_COSMIC), 1, 1, { CP(0, m_, 0), CP(8, M_, 0), CP(5, m_, 0), CP(7, M_, 0) } },
  { SB(ST_COSMIC), 0, 1, { CP(0, s_, 0), CP(0, M_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  /* bossa nova */
  /* DOWNTEMPO: slow, warm sevenths and ninths that drift (22 Nov) */
  { SB(ST_DOWNTEMPO), 1, 3, { CP(0, m_, CE_9), CP(8, M_, CE_7), CP(3, M_, CE_7), CP(10, M_, CE_ADD9) } },
  { SB(ST_DOWNTEMPO), 1, 3, { CP(0, m_, CE_7), CP(5, m_, CE_9), CP(0, m_, CE_7), CP(5, m_, CE_9) } },
  { SB(ST_DOWNTEMPO), 0, 2, { CP(0, M_, CE_7), CP(5, M_, CE_7), CP(9, m_, CE_7), CP(5, M_, CE_9) } },
  { SB(ST_DOWNTEMPO), 0, 2, { CP(2, m_, CE_9), CP(7, D_, CE_9), CP(0, M_, CE_7), CP(0, M_, CE_7) } },
  { SB(ST_BOSSA), 0, 3, { CP(5, M_, CE_7), CP(4, m_, CE_7), CP(2, m_, CE_7), CP(7, D_, CE_7) } },
  { SB(ST_BOSSA), 0, 3, { CP(0, M_, CE_7), CP(2, D_, CE_7), CP(2, m_, CE_7), CP(1, D_, CE_7) } },
  { SB(ST_BOSSA), 0, 2, { CP(0, M_, CE_7), CP(3, M_, CE_7), CP(2, m_, CE_7), CP(1, D_, CE_7) } },
  { SB(ST_BOSSA), 0, 2, { CP(2, m_, CE_9), CP(7, D_, CE_9), CP(0, M_, CE_9), CP(0, M_, CE_9) } },
  { SB(ST_BOSSA), 1, 2, { CP(0, m_, CE_7), CP(5, m_, CE_7), CP(2, o_, CE_7), CP(7, D_, CE_7) } },
  /* NU-METAL: minor and heavy – i bVI bIII bVII, the half step down, the pedal and its fall (24 Nov) */
  { SB(ST_NUMETAL) | SB(ST_NUBALLAD), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_NUMETAL), 1, 3, { CP(0, m_, 0), CP(0, m_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  { SB(ST_NUMETAL), 1, 2, { CP(0, m_, 0), CP(1, M_, 0), CP(0, m_, 0), CP(8, M_, 0) } },
  { SB(ST_NUMETAL), 1, 2, { CP(0, m_, 0), CP(5, m_, 0), CP(8, M_, 0), CP(7, m_, 0) } },
  { SB(ST_NUMETAL) | SB(ST_NUBALLAD), 1, 2, { CP(8, M_, 0), CP(10, M_, 0), CP(0, m_, 0), CP(0, m_, 0) } },
  { SB(ST_NUBALLAD), 1, 3, { CP(0, m_, CE_ADD9), CP(8, M_, CE_ADD9), CP(5, m_, 0), CP(10, M_, 0) } },
  { SB(ST_NUBALLAD), 1, 2, { CP(0, m_, 0), CP(10, M_, 0), CP(8, M_, CE_ADD9), CP(10, M_, 0) } },
  /* TRAP: minor and dark, few chords that go round – i bVI bIII bVII, i iv, the half step up (Phrygian) (4 Dec) */
  { SB(ST_TRAP), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_TRAP), 1, 3, { CP(0, m_, 0), CP(0, m_, 0), CP(8, M_, CE_ADD9), CP(8, M_, CE_ADD9) } },
  { SB(ST_TRAP), 1, 2, { CP(0, m_, 0), CP(5, m_, 0), CP(8, M_, 0), CP(7, M_, 0) } },
  { SB(ST_TRAP), 1, 2, { CP(0, m_, 0), CP(1, M_, 0), CP(0, m_, 0), CP(1, M_, 0) } },
  /* MELODIC EDM: minor, four chords round and round – i bVI bIII bVII above all, then its turns (4 Dec) */
  { SB(ST_MELODIC), 1, 4, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_MELODIC), 1, 2, { CP(8, M_, 0), CP(10, M_, 0), CP(0, m_, 0), CP(0, m_, 0) } },
  { SB(ST_MELODIC), 1, 2, { CP(0, m_, 0), CP(10, M_, 0), CP(8, M_, 0), CP(10, M_, 0) } },
  { SB(ST_MELODIC), 1, 2, { CP(8, M_, CE_ADD9), CP(3, M_, 0), CP(10, M_, 0), CP(0, m_, 0) } },
  /* EPIC SCORE (14 Dec): the big film chords – minor, slow, wide; a plain triad or an added ninth, no jazz */
  { SB(ST_SCORE), 1, 3, { CP(0, m_, 0), CP(8, M_, 0), CP(3, M_, 0), CP(10, M_, 0) } },
  { SB(ST_SCORE), 1, 3, { CP(0, m_, 0), CP(7, m_, 0), CP(10, M_, 0), CP(5, M_, 0) } },
  { SB(ST_SCORE), 1, 2, { CP(0, m_, 0), CP(5, m_, 0), CP(0, m_, 0), CP(8, M_, CE_ADD9) } },
  { SB(ST_SCORE), 0, 2, { CP(0, M_, CE_ADD9), CP(9, m_, 0), CP(5, M_, CE_ADD9), CP(7, M_, 0) } },
  /* SCI-FI (14 Dec): dark and mysterious, held long – minor with its ninth, the half step above (bII), bVI and bVII */
  { SB(ST_SCIFI), 1, 3, { CP(0, m_, CE_9), CP(8, M_, CE_7), CP(0, m_, CE_9), CP(8, M_, CE_7) } },
  { SB(ST_SCIFI), 1, 3, { CP(0, m_, CE_9), CP(1, M_, CE_7), CP(0, m_, CE_9), CP(10, M_, 0) } },
  { SB(ST_SCIFI), 1, 2, { CP(0, m_, 0), CP(8, M_, 0), CP(10, M_, 0), CP(5, m_, CE_9) } },
  { SB(ST_SCIFI), 1, 2, { CP(0, m_, CE_9), CP(5, m_, CE_9), CP(3, M_, CE_7), CP(1, M_, CE_7) } },
};
#define N_SPROGS (int)(sizeof SPROGS / sizeof SPROGS[0])
#undef M_
#undef m_
#undef D_
#undef o_
#undef s_
/* per style: how many bars a chord lasts, the least extension a chord has (CE_7: never a plain triad), the most */
static const uint8_t ST_HOLD[ST_COUNT] = { 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2, 2, 1, 2, 1, 1, 1, 1, 2, 2, 2, 1 };
static const uint8_t ST_EMIN[ST_COUNT] = { 0, 0, CE_7, CE_7, 0, 0, 0, 0, 0, 0, CE_7, 0, CE_7, 0, CE_7, 0, CE_7, 0, CE_7, 0, 0, CE_7, CE_7, 0, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t ST_EMAX[ST_COUNT] = { CE_13, CE_7, CE_13, CE_13, CE_7, CE_7, CE_7, CE_7, CE_9, CE_ADD9, CE_13, CE_7, CE_13, CE_7, CE_11, CE_13, CE_13, CE_TRIAD, CE_13, CE_ADD9, CE_ADD9, CE_13, CE_9, CE_TRIAD, CE_ADD9, CE_ADD9, CE_ADD9, CE_ADD9, CE_9, CE_ADD9, CE_7 };
static int prog_hold(void) { return st_real(S.style) ? ST_HOLD[S.style] : 1; }

/* is a chord the scale's own (root and kind)? */
static int chord_in_key(int semi, int kind)
{
  int d = deg_near(semi);
  return SCALE[S.h.scale % S_COUNT][d] == semi && deg_kind(d) == kind;
}
/* one from the style's own; 0 when it has none for this key (or none the CHORD COLOUR allows) */
static int prog_style(uint32_t *r, uint8_t *out, const uint8_t *avoid, uint8_t *ox, uint8_t *oq)
{
  if (!st_real(S.style)) return 0;
  int minor = deg_kind(0) != CQ_MAJ, cand[N_SPROGS], n = 0, tot = 0;
  for (int i = 0; i < N_SPROGS; i++) {
    const of_sprog *p = &SPROGS[i];
    if (!(p->styles & SB(S.style)) || p->minor != minor) continue;
    if (S.hcolour == 0) { int ok = 1; for (int k = 0; k < 4; k++) if (!chord_in_key(p->c[k][0], p->c[k][1])) ok = 0; if (!ok) continue; }   /* DIATONIC: the key's own only */
    cand[n++] = i; tot += p->w;
  }
  if (!n) return 0;
  for (int tries = 0; tries < 4; tries++) {
    int x = of_ri(r, tot), i = 0;
    while (x >= SPROGS[cand[i]].w) { x -= SPROGS[cand[i]].w; i++; }
    const of_sprog *p = &SPROGS[cand[i]];
    for (int k = 0; k < OF_BARS; k++) {
      int semi = p->c[k][0], kd = p->c[k][1], e = p->c[k][2], d = deg_near(semi);
      out[k] = (uint8_t)d;
      if (chord_in_key(semi, kd)) { ox[k] = 0; oq[k] = (uint8_t)(e << 4); }
      else { ox[k] = (uint8_t)(semi + 1); oq[k] = (uint8_t)(kd | e << 4); }
    }
    int same = avoid != 0; if (avoid) for (int k = 0; k < OF_BARS; k++) if (out[k] != avoid[k]) same = 0;
    if (!same || n == 1) return 1;
  }
  return 1;
}
/* the style's rules for extensions: never under its least (lo-fi, jazz: a seventh at least), never over its most (techno) */
static void prog_ext(uint32_t *r, const uint8_t *prog, uint8_t *ox, uint8_t *oq, int n)
{
  if (!st_real(S.style)) return;
  int lo = ST_EMIN[S.style], hi = ST_EMAX[S.style];
  for (int i = 0; i < n; i++) {
    int e = oq[i] >> 4, k = oq[i] & 15;
    if (!k) k = ox[i] ? CQ_MAJ : deg_kind(prog[i] % 7);
    if (lo && (e == CE_AUTO || e == CE_TRIAD || e < lo) && e != CE_ADD9) e = (k == CQ_MIN && of_rf(r) < 0.5f) ? CE_9 : CE_7;
    if (e != CE_AUTO && e > hi && !(hi == CE_ADD9 && e == CE_ADD9)) e = hi == CE_ADD9 ? CE_7 : hi;
    if (e == CE_9 || e == CE_11 || e == CE_13) {        /* the colour's amount: how often a ninth, and from 70 % the 11ths and 13ths */
      float a = hc_pct(S.hcolour) / 100.0f;
      if (e != CE_9 && of_rf(r) >= (a - 0.6f) * 2.5f) e = CE_9;
      if (e == CE_9 && of_rf(r) >= (a > 0.0f ? 0.1f : 0.0f) + 0.6f * a) e = CE_7;
    }
    oq[i] = (uint8_t)((oq[i] & 15) | e << 4);
  }
}
/* a progression for the current style: its own most of the time, now and then the general pool for variety */
static void prog_roll(uint32_t *r, uint8_t *out, const uint8_t *avoid, uint8_t *ox, uint8_t *oq)
{
  uint8_t tx[OF_BARS], tq[OF_BARS];
  if (!ox) { prog_roll_gen(r, out, avoid, 0, 0); return; }   /* (no place for colour: the scale's own, as the wizard asks) */
  if (!oq) oq = tq;
  (void)tx;
  memset(ox, 0, OF_BARS); memset(oq, 0, OF_BARS);
  uint8_t col = S.hcolour;
  float a = hc_pct(col) / 100.0f;                        /* CHORD COLOUR's amount: how many progressions get colour, how much */
  int most = a < 0.5f ? 1 : a < 0.8f ? 2 : 4;            /* (chords from outside the key in one progression) */
  S.hcolour = (uint8_t)(of_rf(r) < a ? hc_level(hc_pct(col)) : 0);   /* (the pools below go by 0 / 1 / 2) */
  for (int tries = 0; tries < 6; tries++) {
    memset(ox, 0, OF_BARS); memset(oq, 0, OF_BARS);
    if (!(of_rf(r) < 0.85f && prog_style(r, out, avoid, ox, oq))) prog_roll_gen(r, out, avoid, ox, oq);
    int outside = 0; for (int k = 0; k < OF_BARS; k++) if (ox[k]) outside++;
    if (!S.hcolour || outside <= most) break;
    if (tries == 4) S.hcolour = 0;
  }
  S.hcolour = col;
  prog_ext(r, out, ox, oq, OF_BARS);
}

/* the MIDI note of a scale degree (any integer) in an octave (4 = middle C's) */
static int sc_note(int deg, int oct)
{
  int d = deg % 7; if (d < 0) d += 7;
  int o = (deg - d) / 7;
  return 12 * (oct + 1 + o) + S.h.root + (cs_on ? cs_sc[d] : SCALE[S.h.scale][d]);   /* (a coloured bar: its chord's scale) */
}

/* chord tones of a degree, close voiced around `centre`; returns the count */
static int chord_notes(int deg, int sevenths, int centre, uint8_t *out)
{
  /* the tones by the bar's extension (CE_*): AUTO the triad, with the seventh when SEVENTHS allows; a dominant always
     its seventh; a ninth and up leave the fifth out (four voices) */
  static const uint8_t TONES[CE_COUNT][4] = { { 0, 2, 4, 6 }, { 0, 2, 4, 255 }, { 0, 2, 4, 6 }, { 0, 2, 6, 8 },
                                              { 0, 2, 6, 10 }, { 0, 2, 6, 12 }, { 0, 2, 4, 8 } };
  int e = cs_ext < CE_COUNT ? cs_ext : 0;
  if (!cs_xok) {                                         /* a plain bar: a triad (a dominant keeps its seventh; your own chords as you set them) */
    if (!S.h.user && e != CE_AUTO && cs_kind != CQ_DOM) e = CE_AUTO;
    if (e == CE_AUTO) sevenths = 0;
  }
  if (sevenths > cs_maxlv) sevenths = cs_maxlv;
  if (sevenths > 1 && cs_kind) sevenths = 1;            /* (a chord from outside the key: a seventh at most) */
  if (e == CE_AUTO && sevenths >= 2) e = ext_up(deg, sevenths, SCALE[S.h.scale % S_COUNT]);
  if (e == CE_AUTO && cs_kind == CQ_DOM) e = CE_7;
  if (e == CE_11 && cs_kind == CQ_DOM) e = CE_9;          /* (an eleventh on a dominant fights its third) */
  const uint8_t *T = TONES[e];
  int n = e == CE_AUTO ? (sevenths ? 4 : 3) : (T[3] == 255 ? 3 : 4);
  for (int i = 0; i < n; i++) {
    int note = sc_note(deg + T[i], 4);
    while (note < centre - 6) note += 12;
    while (note >= centre + 6) note -= 12;
    out[i] = (uint8_t)note;
  }
  /* sort low to high */
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && out[j] < out[j - 1]; j--) { uint8_t t = out[j]; out[j] = out[j - 1]; out[j - 1] = t; }
  return n;
}

/* MOOD on a chord: tense (low) adds the ninth and the seventh, warm (high) keeps it a triad with the root below */
static int chord_mood(const of_layer *ly, int deg, int n, int centre, uint8_t *c)
{
  float mo = ly->feel[F_MOOD];
  if (cs_ext > CE_TRIAD) return n;                       /* (a chord with its extension chosen: as it is) */
  if (mo < 0.35f && cs_xok) {                            /* (tense: on the bars that may wear it) */
    int extra[2] = { sc_note(deg + 8, 4), sc_note(deg + 6, 4) };
    int want = mo < 0.15f ? 2 : 1;
    for (int k = 0; k < want && n < OF_POLY; k++) {
      int note = extra[k], dup = 0;
      while (note < centre - 6) note += 12;
      while (note >= centre + 8) note -= 12;
      for (int i = 0; i < n; i++) if ((c[i] - note) % 12 == 0) dup = 1;
      if (!dup) c[n++] = (uint8_t)note;
    }
  } else if (mo > 0.65f) {
    if (n > 3) n = 3;
    int root = sc_note(deg, 3);
    while (root >= c[0]) root -= 12;
    if (n < OF_POLY && root > 24) {                    /* the root an octave under the chord */
      for (int i = n; i > 0; i--) c[i] = c[i - 1];
      c[0] = (uint8_t)root; n++;
    }
  }
  return n;
}

/* a note in the scale under the bar being written (the key's, or a borrowed chord's own) */
static int in_bar_scale(int note)
{
  for (int d = 0; d < 7; d++) if (((note - sc_note(d, 0)) % 12 + 12) % 12 == 0) return 1;
  return 0;
}
static int is_chord_tone(int note, int deg)
{
  for (int i = 0; i < 3; i++) if (((note - sc_note(deg + 2 * i, 0)) % 12 + 12) % 12 == 0) return 1;
  return 0;
}

static void step_set(of_step *st, int note, int vel, int len_q)
{
  if (st->hand) return;
  st->n = 1; st->note[0] = (uint8_t)note; st->vel = (uint8_t)vd_clamp((float)vel, 1.0f, 127.0f);
  st->len = (uint8_t)vd_clamp((float)len_q, 1.0f, 255.0f);
}

static void step_add(of_step *st, int note, int vel, int len_q)
{
  if (st->hand) return;
  if (st->n == 0) { step_set(st, note, vel, len_q); return; }
  for (int i = 0; i < st->n; i++) if (st->note[i] == note) return;
  if (st->n < OF_POLY) st->note[st->n++] = (uint8_t)note;
  if (vel > st->vel) st->vel = (uint8_t)vel;
}

/* ---- the parts ------------------------------------------------------------------------------------------------ */
static void clear_bar(of_layer *ly, int bar)
{
  for (int s = 0; s < OF_STEPS; s++) { of_step *st = &ly->part[bar * OF_STEPS + s]; if (!st->hand) { st->n = 0; st->roll = 0; } }
}

/* ---- the styles' beats and bass lines (NEW SONG, of_style.h); 0 = Overfall's own as before ---------------------- */
enum { DS_AUTO, DS_FOUR, DS_DISCO, DS_BREAK, DS_80S, DS_LATIN, DS_SPARSE, DS_DNB, DS_SWING, DS_MARCH, DS_BOSSA, DS_METAL, DS_TRAP, DS_SCORE, DS_COUNT };   /* (TRAP: 4 Dec; SCORE: 14 Dec, last) */
static const char *const DS_NAME[DS_COUNT] = { "AUTO", "FOUR", "DISCO", "BREAK", "80S", "LATIN", "SPARSE", "DNB", "SWING", "MARCH", "BOSSA", "METAL", "TRAP", "SCORE" };
enum { BS_AUTO, BS_OFFBEAT, BS_OCTAVE, BS_ROLL, BS_TUMBAO, BS_SUSTAIN, BS_WALK, BS_OOMPAH, BS_BOSSA, BS_RIFF, BS_808, BS_COUNT };   /* (808: 4 Dec, last) */
static const char *const BS_NAME[BS_COUNT] = { "AUTO", "OFFBEAT", "OCTAVE", "ROLL", "TUMBAO", "SUSTAIN", "WALK", "OOMPAH", "BOSSA", "RIFF", "808" };

/* VARIATION where a part was chosen by its seed alone (23 Nov: CHORDS, PAD, SFX and the plain DRUMS ignored it): 0 = the part as made; others another rhythm (its
   seed), another inversion (var % 3: the lowest notes an octave up) and voicing (var / 3 % 3: open – the top up an
   octave – or deeper – the bottom down one) */
static uint32_t var_seed(const of_layer *ly) { return ly->seed + ly->var * 2654435761u; }
static void var_voice(const of_layer *ly, uint8_t *c, int n)
{
  if (!ly->var || n < 2) return;
  int inv = ly->var % 3, sp = ly->var / 3 % 3;
  for (int k = 0; k < inv && k < n - 1; k++) c[k] += 12;
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && c[j - 1] > c[j]; j--) { uint8_t t = c[j]; c[j] = c[j - 1]; c[j - 1] = t; }
  if (sp == 1 && c[n - 1] < 104) c[n - 1] += 12;
  else if (sp == 2 && c[0] > 36) c[0] -= 12;
}
/* ---- NU-METAL's riff (24 Nov): one riff a groove, the guitar, the bass and the kick on it. X an open power chord (the
 * bar's chord), x a palm-muted chug on the low tonic (drop-tuned: D2 .. C#3), . rest. The fourth bar of four: another. */
static const char *const NM_RIFF[6] = { "X..x..x.X..x.x..", "X.xx.xx.X.xx.x.x", "X...x.x.X...x.xx",
                                        "X..X..X.x.x.X...", "Xxx.Xxx.Xx.xX...", "X.x.x..xX.x.x..x" };
static int nm_ballad(void) { return S.style == ST_NUBALLAD; }
static const char *nm_riff(int bar) { int k = (int)((S.seed >> 5) % 6u); return NM_RIFF[(bar & 3) == 3 ? (k + 1) % 6 : k]; }
static int nm_low(int n) { return 38 + ((n - 38) % 12 + 12) % 12; }            /* into drop D: 38 .. 49 */
static int nm_heavy(const of_layer *ly) { return ly->feel[F_ENERGY] >= 0.5f && !nm_ballad(); }   /* chugs; else open chords held */
static int nm_amp(const of_layer *ly) { return ly->engine == E_PHYS && ly->patch.p.pm.type == PM_DGTR; }
/* the guitar: power chords on the riff (root, fifth, octave) – held open where it is calm */
static void gen_nm_guitar(of_layer *ly, int bar)
{
  float e = ly->feel[F_ENERGY];
  of_step *b = &ly->part[bar * OF_STEPS];
  int ve = (int)(78 + 40 * e), tonic = nm_low(S.h.root), root = nm_low(sc_note(S.h.prog[bar % OF_MAXBARS], 2));
  if (!nm_heavy(ly)) {                                   /* open: the chord on one (and three, a bit busier) */
    int half = ly->feel[F_DENSITY] > 0.45f;
    for (int h = 0; h < (half ? 2 : 1); h++) { int s = h * 8, n[3] = { root, root + 7, root + 12 };
      for (int k = 0; k < 3; k++) step_add(&b[s], n[k], ve - 6, half ? 31 : 63); }
    return;
  }
  const char *R = nm_riff(bar);
  for (int s = 0; s < 16; s++) {
    if (R[s] == '.') continue;
    int nx = s + 1; while (nx < 16 && R[nx] == '.') nx++;
    int open = R[s] == 'X', n = open ? root : tonic, len = open ? (nx - s) * 4 - 1 : 3;
    step_add(&b[s], n, open ? ve : ve - 14, len); step_add(&b[s], n + 7, open ? ve : ve - 14, len);
    if (open) step_add(&b[s], n + 12, ve - 6, len);
  }
}
/* ---- the drums' variety (27 Nov): every GENERATE (a new seed) picks per element – kick figure, hats, a percussion
 * voice, the fill – one of several, each still the style's; the same in every bar of that take */
static int dvar(const of_layer *ly, int k, int n) { uint32_t h = (ly->seed ^ ((uint32_t)k * 0x9E3779B9u)) * 2654435761u; h ^= h >> 15; return (int)((h >> 8) % (uint32_t)n); }
/* the hats: 0 sixteenths, accents on the eighths; 1 eighths; 2 "x.xx"; 3 the offbeats and a pickup; 4 the ride in eighths */
static void dr_hats(of_step *b, int v, int ve, uint32_t *r, int skip_off)
{
  for (int s = 0; s < 16; s++) {
    if (skip_off && s % 4 == 2) continue;               /* (the open hat's place) */
    int on = 0, acc = s % 2 == 0;
    switch (v) { case 0: on = 1; break; case 1: on = s % 2 == 0; break; case 2: on = s % 4 != 1; break; case 3: on = s % 4 == 2 || s % 4 == 3; acc = s % 4 == 2; break; default: on = s % 2 == 0; break; }
    if (on) step_add(&b[s], v == 4 ? 51 : 42, acc ? ve - (v == 4 ? 22 : 24) : ve - 40 + of_ri(r, 8), 2);
  }
}
/* a percussion voice over it: 0 none, 1 a soft shaker in sixteenths, 2 rims on the "a"s, 3 a rim and clap answer */
static void dr_perc(of_step *b, int v, int ve, uint32_t *r)
{
  if (v == 1) for (int s = 0; s < 16; s++) step_add(&b[s], 70, (s % 2 ? ve - 52 : ve - 44) + of_ri(r, 6), 2);
  else if (v == 2) { step_add(&b[3], 37, ve - 30, 2); step_add(&b[11], 37, ve - 30, 2); if (of_rf(r) < 0.5f) step_add(&b[14], 37, ve - 36, 2); }
  else if (v == 3) { step_add(&b[7], 37, ve - 26, 2); step_add(&b[10], 37, ve - 30, 2); step_add(&b[15], 39, ve - 28, 2); }
}
/* the last bar's fill: 0 snare sixteenths rising, 1 toms down, 2 snare and kick, 3 a snare triplet-ish run into the tom,
   4 a stop (the hats out on the last beat) */
static void dr_fill(of_step *b, int v, int ve, uint32_t *r)
{
  switch (v) {
  case 0: for (int s = 12; s < 16; s++) { b[s].n = 0; step_add(&b[s], 38, ve - 26 + (s - 12) * 8, 2); } break;
  case 1: { static const uint8_t T[4] = { 48, 47, 45, 43 }; for (int s = 12; s < 16; s++) { b[s].n = 0; step_add(&b[s], T[s - 12], ve - 4, 3); } break; }
  case 2: b[14].n = 0; b[15].n = 0; step_add(&b[13], 38, ve - 12, 2); step_add(&b[14], 38, ve - 4, 2); step_add(&b[15], 36, ve, 3); break;
  case 3: for (int s = 13; s < 16; s++) { b[s].n = 0; step_add(&b[s], s == 15 ? 45 : 38, ve - 14 + (s - 13) * 6, 2); } break;
  default: for (int s = 12; s < 16; s++) for (int j = 0; j < b[s].n; ) { if (b[s].note[j] == 42 || b[s].note[j] == 46 || b[s].note[j] == 51) { b[s].note[j] = b[s].note[b[s].n - 1]; b[s].n--; } else j++; } break;
  }
  (void)r;
}
/* TRAP (4 Dec): a step's hats as a ROLL – mostly 1/32s and triplets, now and then 1/64s, rarely sextuplets */
static void step_roll(of_step *st, int code) { if (!st->hand && st->n) st->roll = (uint8_t)code; }
static int trap_roll(uint32_t *r, float cx)
{
  float x = of_rf(r);
  return x < 0.45f ? 1 : x < 0.78f ? 2 : (x < 0.94f || cx < 0.55f) ? 3 : 4;
}
static int st_has(const of_step *st, int nt) { for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] == nt) return 1; return 0; }
static void gen_drums_style(of_layer *ly, int bar, uint32_t *r, int ds)
{
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  int ve = (int)(70 + 50 * e), last = bar == OF_BARS - 1;
  switch (ds) {
  case DS_FOUR: case DS_DISCO: case DS_SPARSE: {
    for (int s = 0; s < 16; s += 4) step_add(&b[s], 36, ds == DS_SPARSE ? ve - 15 : ve + 8, 4);
    { int xk = dvar(ly, 1, 4); static const uint8_t XK[4] = { 255, 14, 7, 15 };   /* (27 Nov) an extra kick, or none */
      if (XK[xk] < 16 && ds != DS_SPARSE) step_add(&b[XK[xk]], 36, ve - 12, 3); }
    if (ds != DS_SPARSE) {
      int bb = dvar(ly, 2, 4);                            /* the backbeat: clap, snare, both, clap with a snare pickup */
      int n1 = ds == DS_DISCO ? 38 : (bb == 1 ? 38 : 39);
      step_add(&b[4], n1, ve, 4); step_add(&b[12], n1, ve, 4);
      if (bb == 2) { step_add(&b[4], n1 == 38 ? 39 : 38, ve - 10, 4); step_add(&b[12], n1 == 38 ? 39 : 38, ve - 10, 4); }
      if (bb == 3) step_add(&b[15], 38, ve - 24, 2);
    }
    else for (int s = 6; s < 16; s += 8) if (of_rf(r) < 0.5f + cx * 0.4f) step_add(&b[s], 37, ve - 25, 2);
    for (int s = 2; s < 16; s += 4) step_add(&b[s], 46, ds == DS_SPARSE ? ve - 35 : ve - 18, 6);
    if (ds == DS_DISCO || dn > 0.45f) dr_hats(b, ds == DS_DISCO ? (dvar(ly, 3, 2) ? 0 : 2) : dvar(ly, 3, 4), ve + 4, r, 1);
    if (ds == DS_SPARSE && dn > 0.3f) { for (int s = 1; s < 16; s += 2) if (of_rf(r) < dn) step_add(&b[s], 70, 40 + of_ri(r, 12), 2); }
    else if (ds != DS_SPARSE && dn > 0.3f) dr_perc(b, dvar(ly, 4, 4), ve, r);
    if (last && cx > 0.4f && ds != DS_SPARSE) dr_fill(b, dvar(ly, 5, 5), ve, r);
    break; }
  case DS_SCORE: {                                       /* SCORE (14 Dec): a film's drums – a deep boom on one, now and then
                                                            a second one, the toms rising into the next phrase; no hats */
    step_add(&b[0], 36, ve, 8);
    if ((bar & 1) && of_rf(r) < 0.3f + cx * 0.5f) step_add(&b[10], 36, ve - 18, 6);
    if (dn > 0.5f && (bar & 1)) step_add(&b[8], 41, ve - 20, 6);
    if (last && e > 0.35f) for (int s = 8; s < 16; s += 2) step_add(&b[s], s < 12 ? 41 : 45, ve - 30 + (s - 8) * 4, 3);
    break; }
  case DS_METAL: {                                       /* NU-METAL: the kick on the riff, the snare on two and four (half time:
                                                            three) – slow or calm: half time; loud: the ride and the crash */
    int half = nm_ballad() || e < 0.4f;
    const char *R = nm_riff(bar);
    for (int s = 0; s < 16; s++) if (R[s] == 'X' || (R[s] == 'x' && e > 0.6f)) step_add(&b[s], 36, R[s] == 'X' ? ve + 8 : ve - 4, 3);
    if (!half) { step_add(&b[4], 38, ve + 10, 5); step_add(&b[12], 38, ve + 10, 5); } else step_add(&b[8], 38, ve + 10, 6);
    if (e > 0.7f && !half) for (int s = 0; s < 16; s += 2) step_add(&b[s], 51, s % 4 ? ve - 30 : ve - 18, 3);
    else for (int s = 0; s < 16; s += dn < 0.3f ? 4 : dn > 0.65f ? 1 : 2) step_add(&b[s], 42, s % 4 ? ve - 34 : ve - 20, 2);   /* (2 Dec) DENSITY: the hats */
    if (bar % 2 == 0 && e > 0.55f) step_add(&b[0], 49, ve, 8);   /* a crash every other bar */
    if (dn > 0.4f && !half) for (int s = 6; s < 16; s += 8) if (of_rf(r) < (dn - 0.3f) * 0.9f) step_add(&b[s], 38, 34 + of_ri(r, 12), 2);   /* ghosts */
    if (dn > 0.75f && !half && (bar & 1)) for (int s = 12; s < 16; s++) step_add(&b[s], 36, ve - 8, 2);   /* the double kick */
    if (last && cx > 0.35f) { static const uint8_t T[4] = { 48, 47, 45, 43 }; for (int s = 12; s < 16; s++) step_add(&b[s], T[s - 12], ve - 6, 3); }
    break; }
  case DS_TRAP: {                                        /* TRAP: half time (the clap on three), a sparse kick, the hats in
                                                            sixteenths (eighths, sparse) and here and there a ROLL – more of them
                                                            as DENSITY and COMPLEX go up; the last bar a snare roll into the next */
    static const uint8_t K[5][4] = { { 0, 10, 255, 255 }, { 0, 6, 10, 255 }, { 0, 3, 11, 255 }, { 0, 7, 10, 14 }, { 0, 11, 14, 255 } };
    const uint8_t *k = K[dvar(ly, 1, 5)];
    for (int i = 0; i < 4; i++) if (k[i] < 16) step_add(&b[k[i]], 36, i ? ve : ve + 8, 4);
    step_add(&b[8], 39, ve + 6, 4); step_add(&b[8], 38, ve - 10, 4);
    int hs = dn < 0.3f ? 2 : 1;
    for (int s = 0; s < 16; s += hs) step_add(&b[s], 42, s % 4 == 0 ? ve - 14 : s % 2 == 0 ? ve - 24 : ve - 34 + of_ri(r, 8), 2);
    static const uint8_t RS[8] = { 7, 15, 6, 14, 3, 11, 13, 5 };   /* where rolls go: into the clap, into the next bar, before the beats */
    int nr = (int)(dn * 2.4f + cx * 1.4f + of_rf(r)); if (nr > 4) nr = 4;
    for (int j = 0, o = dvar(ly, 6, 8); j < nr; j++) {
      int s = RS[(o + j * 3) % 8];
      if (!st_has(&b[s], 42)) step_add(&b[s], 42, ve - 26, 2);
      step_roll(&b[s], trap_roll(r, cx));
    }
    if (cx > 0.5f && of_rf(r) < 0.5f) step_add(&b[dvar(ly, 3, 2) ? 14 : 6], 46, ve - 22, 4);   /* an open hat */
    if (dn > 0.55f) step_add(&b[dvar(ly, 4, 2) ? 13 : 5], 37, ve - 30, 2);                     /* a rim */
    if (last && cx > 0.35f) for (int s = 12; s < 16; s++) { step_add(&b[s], 38, ve - 22 + (s - 12) * 8, 2); step_roll(&b[s], s < 14 ? 1 : s == 14 ? 2 : 3); }
    break; }
  case DS_BREAK: case DS_DNB: {
    static const uint8_t K[6][4] = { { 0, 10, 255, 255 }, { 0, 7, 10, 255 }, { 0, 3, 10, 255 }, { 0, 2, 10, 255 }, { 0, 8, 10, 255 }, { 0, 6, 11, 255 } };
    static const uint8_t KD[4][4] = { { 0, 10, 255, 255 }, { 0, 10, 13, 255 }, { 0, 3, 10, 255 }, { 0, 6, 10, 255 } };   /* (27 Nov: the two-step's ways) */
    const uint8_t *k = ds == DS_DNB ? KD[dvar(ly, 1, 4)] : K[dvar(ly, 1, 6)];
    for (int i = 0; i < 4; i++) if (k[i] < 16) step_add(&b[k[i]], 36, ve + 6, 4);
    if (ds == DS_DNB && (bar & 1) && of_rf(r) < 0.5f) step_add(&b[6], 36, ve - 10, 3);
    step_add(&b[4], 38, ve + 4, 4); step_add(&b[12], 38, ve + 4, 4);
    for (int s = 0; s < 16; s += (ds == DS_DNB || dn > 0.6f) ? 1 : 2) step_add(&b[s], 42, (s % 4 == 2) ? ve - 15 : ve - 35 + of_ri(r, 10), 2);
    { static const uint8_t G[3][2] = { { 7, 15 }, { 9, 14 }, { 3, 11 } }; const uint8_t *g = G[dvar(ly, 2, 3)];   /* ghosts, where this take puts them */
      for (int j = 0; j < 2; j++) if (of_rf(r) < cx * 0.7f) step_add(&b[g[j]], 38, 30 + of_ri(r, 12), 2); }
    if (dn > 0.3f) dr_perc(b, dvar(ly, 4, 4), ve, r);
    if (last && cx > 0.4f) dr_fill(b, dvar(ly, 5, 5), ve, r);
    break; }
  case DS_80S:
    { static const uint8_t K[4][3] = { { 0, 8, 255 }, { 0, 6, 8 }, { 0, 8, 10 }, { 0, 3, 8 } }; const uint8_t *k = K[dvar(ly, 1, 4)];   /* (27 Nov) */
      for (int j = 0; j < 3; j++) if (k[j] < 16 && (j == 0 || k[j] == 8 || e > 0.4f)) step_add(&b[k[j]], 36, k[j] % 8 ? ve - 6 : ve + 6, 4); }
    step_add(&b[4], 38, ve + 12, 6); step_add(&b[12], 38, ve + 12, 6);
    dr_hats(b, dn < 0.3f ? 1 : dn > 0.65f ? 0 : dvar(ly, 3, 2) ? 1 : 2, ve, r, 0);   /* (2 Dec) DENSITY: eighths .. sixteenths */
    if (dn > 0.55f) dr_perc(b, dvar(ly, 4, 4), ve, r);
    if (dn > 0.75f) step_add(&b[10], 36, ve - 10, 3);
    if (last) dr_fill(b, dvar(ly, 5, 2) ? 1 : 0, ve + 4, r);
    break;
  case DS_LATIN: {
    static const uint8_t CLAVE[5] = { 0, 3, 6, 10, 12 };   /* son clave, 3-2, in a bar */
    for (int i = 0; i < 5; i++) step_add(&b[CLAVE[i]], 37, ve - 5, 2);
    step_add(&b[0], 36, ve - 20, 4); step_add(&b[10], 36, ve - 25, 4);            /* a soft bombo */
    for (int s = 0; s < 16; s += 4) step_add(&b[s], 46, ve - 18, 4);              /* the bell */
    for (int s = 0; s < 16; s += 2) step_add(&b[s], 42, (s % 4 == 2) ? ve - 20 : ve - 35, 2);   /* the shaker */
    step_add(&b[7], 47, ve - 8, 3); step_add(&b[14], 47, ve - 4, 3); step_add(&b[15], 45, ve - 6, 3);   /* the tumbao */
    for (int s = 2; s < 16; s += 4) if (of_rf(r) < 0.5f + dn * 0.4f) step_add(&b[s], 39, ve - 22, 2);   /* bongo */
    break; }
  case DS_SWING: {                                         /* the ride: ding, ding-a ding, ding-a (the "a" swung late: the sequencer) */
    for (int s = 0; s < 16; s += 4) step_add(&b[s], 51, (s % 8 == 4) ? ve - 8 : ve - 16, 4);
    if (dn > 0.25f) { step_add(&b[6], 51, ve - 28, 2); step_add(&b[14], 51, ve - 28, 2); }   /* (2 Dec) DENSITY: the skip beats */
    if (dn > 0.7f) { step_add(&b[2], 51, ve - 30, 2); step_add(&b[10], 51, ve - 30, 2); }
    step_add(&b[4], 44, ve - 30, 2); step_add(&b[12], 44, ve - 30, 2);                    /* the hat's foot on 2 and 4 */
    for (int s = 0; s < 16; s += 4) if (of_rf(r) < 0.3f + e * 0.5f) step_add(&b[s], 36, ve - 48, 4);   /* feathered */
    for (int s = 2; s < 16; s += 4) if (of_rf(r) < dn * 0.6f) step_add(&b[s], 38, 34 + of_ri(r, 30), 2);  /* comping: as busy as DENSITY */
    if (e > 0.6f && of_rf(r) < 0.3f) step_add(&b[14], 36, ve - 20, 2);                     /* a bomb */
    if (last && cx > 0.4f) { step_add(&b[10], 38, ve - 10, 2); step_add(&b[14], 38, ve - 4, 2); step_add(&b[15], 43, ve - 6, 2); }
    if (bar == 0 && e > 0.55f) step_add(&b[0], 49, ve - 10, 8);
    break; }
  case DS_MARCH: {                                         /* a street march: bass drum on 1 and 3, cymbals on 2 and 4, the snare's cadence */
    step_add(&b[0], 36, ve + 6, 4); step_add(&b[8], 36, ve, 4);
    step_add(&b[4], 49, ve - 12, 4); step_add(&b[12], 49, ve - 12, 4);
    static const uint8_t CAD[2][9] = { { 0, 3, 4, 6, 8, 10, 11, 12, 14 }, { 0, 2, 4, 6, 7, 8, 12, 13, 14 } };
    const uint8_t *c = CAD[(ly->seed >> 4) & 1];
    for (int i = 0; i < 9; i++) if (c[i] % 4 == 0 || of_rf(r) < 0.2f + dn) step_add(&b[c[i]], 38, (c[i] % 8 == 4) ? ve + 8 : ve - 18 + of_ri(r, 8), 2);   /* (2 Dec) DENSITY: the cadence */
    if (last || (dn > 0.6f && (bar & 1)) || dn > 0.85f) for (int s = 12; s < 16; s++) step_add(&b[s], 38, ve - 20 + (s - 12) * 8, 1);   /* a roll in */
    break; }
  case DS_BOSSA: {                                         /* bossa nova: the cross-stick's clave over two bars, a soft bass drum, the hats in eighths */
    static const uint8_t RIM[2][3] = { { 0, 6, 12 }, { 4, 10, 255 } };
    for (int i = 0; i < 3; i++) if (RIM[bar & 1][i] < 16) step_add(&b[RIM[bar & 1][i]], 37, ve - 12, 2);
    step_add(&b[0], 36, ve - 22, 4); step_add(&b[6], 36, ve - 30, 3); step_add(&b[8], 36, ve - 22, 4); step_add(&b[14], 36, ve - 30, 3);
    for (int s = 0; s < 16; s += 2) step_add(&b[s], 42, (s % 4 == 0) ? ve - 30 : ve - 40, 2);
    if (dn > 0.5f) for (int s = 1; s < 16; s += 2) if (of_rf(r) < dn * 0.6f) step_add(&b[s], 70, 30 + of_ri(r, 12), 2);   /* a shaker */
    break; }
  default: break;
  }
}

/* AMBIENT (the style): a chord held as long as it lasts, the parts slow – no pulse anywhere */
static int amb(void) { return S.style == ST_CALM; }
/* (18 Dec) a step holds 255 quarter steps at most: a chord that stays longer is struck again every so many bars (W steps each; four of 4/4) */
static int chord_max(int W) { int m = W > 0 ? 64 / W : 64; return m < 1 ? 1 : m; }   /* (W 0: never, but no division by it) */
static int chord_in(int bar) { int p = 0; while (bar - p > 0 && S.h.prog[bar - p - 1] == S.h.prog[bar]) p++; return p; }   /* bars into it */
static int chord_start(int bar, int W) { return chord_in(bar) % chord_max(W) == 0; }
static int chord_run(int bar, int W)
{
  int L = prog_len(&S.h), n = 1, m = chord_max(W) - chord_in(bar) % chord_max(W);
  while (n < m && bar + n < L && S.h.prog[bar + n] == S.h.prog[bar]) n++;
  return n;
}
static int amb_len(int bar) { int q = chord_run(bar, OF_STEPS) * 64 - 1; return q > 255 ? 255 : q; }   /* a step's length in quarter steps */
/* the four chords at the start of the bars (S.h.prog/hx/hq 0-3) laid out as the style holds them: a bar each, or two
 * (8 bars) – and the progression's length */
static void prog_fit(void)
{
  if (prog_hold() < 2) { S.h.plen = OF_BARS; return; }
  uint8_t p[OF_BARS], x[OF_BARS], q[OF_BARS];
  memcpy(p, S.h.prog, OF_BARS); memcpy(x, S.hx, OF_BARS); memcpy(q, S.hq, OF_BARS);
  for (int i = 0; i < 2 * OF_BARS; i++) { S.h.prog[i] = p[i / 2]; S.hx[i] = x[i / 2]; S.hq[i] = q[i / 2]; }
  S.h.plen = 2 * OF_BARS;
}
/* a section's chords (k) into the bars, with their colour, as the style holds them */
static void prog_take(int k)
{
  memset(S.hx, 0, sizeof S.hx); memset(S.hq, 0, sizeof S.hq);
  memcpy(S.h.prog, S.progs[k], OF_BARS); memcpy(S.hx, S.pcx[k], OF_BARS); memcpy(S.hq, S.pcq[k], OF_BARS);
  prog_fit();
}

/* BUSY on a bass (1 Dec): a bassist's pickup at the end of the bar – the third, the fifth or a step of the key to the
 * next chord's root (as the walking bass leads) – and with more BUSY a fifth or an octave inside the figure. How often:
 * the track's DENSITY (BUSY), never quite never. b0 = the last beat's step, hb = half a beat, W = the bar's steps */
static int bass_lead(int bar, uint32_t *r)
{
  int nbar = (bar + 1) % prog_len(&S.h), next = S.h.prog[nbar], to, ap, up = of_ri(r, 2);
  { uint8_t so = cs_on, se = cs_ext, sk = cs_kind; int8_t ss[7]; memcpy(ss, cs_sc, 7);
    cs_begin(nbar); to = sc_note(next, 1); ap = sc_note(next + (up ? 1 : -1), 1); cs_on = so; cs_ext = se; cs_kind = sk; memcpy(cs_sc, ss, 7); }
  if (to < 33) to += 12;
  while (ap < to - 6) ap += 12; while (ap > to + 6) ap -= 12;
  return ap;
}
static void bass_busy(of_layer *ly, of_step *b, int W, int b0, int hb, int bar, uint32_t *r, int root, int vel)
{
  float dn = ly->feel[F_DENSITY];
  int deg = S.h.prog[bar % OF_MAXBARS];
  int third = sc_note(deg + 2, 1), fifth = sc_note(deg + 4, 1);
  while (third < root) third += 12; while (fifth < root) fifth += 12;
  if (dn > 0.35f)                                        /* inside the figure: a fifth or an octave instead of a root, now and then */
    for (int s = 1; s < b0; s++) if (b[s].n && b[s].note[0] % 12 == root % 12 && of_rf(r) < (dn - 0.35f) * 0.35f)
      b[s].note[0] = (uint8_t)(of_ri(r, 2) ? fifth : b[s].note[0] == root ? root + 12 : root);
  if (of_rf(r) >= 0.12f + 0.78f * dn) return;           /* the pickup: how often */
  for (int s = b0; s < W; s++) b[s].n = 0;
  int ap = bass_lead(bar, r);
  int first = of_ri(r, 3) == 0 ? third : fifth;
  if (dn > 0.55f && hb > 1 && b0 + hb < W) {             /* busy: two notes – the third or fifth, then the step to the next root */
    step_set(&b[b0], first, vel - 6, hb * 4 - 2); step_set(&b[b0 + hb], ap, vel - 10, (W - b0 - hb) * 4 - 2);
  } else step_set(&b[b0], of_ri(r, 2) ? first : ap, vel - 6, (W - b0) * 4 - 2);
}

/* 808 (4 Dec): the bass on the kick drum – the drums' kicks in this bar (none: one and the and of three), each held to
   the next, low; now and then an octave up (the sound's glide slides it, as an 808 does) */
static int kick_pos(int bar, int W, uint8_t *pos)
{
  int n = 0;
  for (int l = 0; l < OF_LAYERS && !n; l++) {
    const of_layer *d = &S.L[l];
    if (d->role != R_DRUMS || ly_spb(d) != W) continue;
    for (int s = 0; s < W && bar * W + s < RT_STEPS_MAX && n < 32; s++) if (st_has(&d->part[bar * W + s], 36) || st_has(&d->part[bar * W + s], 35)) pos[n++] = (uint8_t)s;
  }
  if (!n) { pos[n++] = 0; pos[n++] = (uint8_t)(W * 10 / 16); }
  return n;
}
static int fr_len(int steps);
static void bass_808(of_step *b, int bar, int W, int root, int vel, float cx, uint32_t *r)
{
  uint8_t pos[32]; int n = kick_pos(bar, W, pos);
  while (root > 40) root -= 12; while (root < 28) root += 12;
  for (int i = 0; i < n; i++) {
    int s = pos[i], next = i + 1 < n ? pos[i + 1] : W;
    int nt = i > 0 && of_rf(r) < 0.15f + cx * 0.45f ? root + 12 : root;
    step_set(&b[s], nt, i ? vel - 6 : vel, fr_len(next - s));
  }
}
/* (18 Dec) SUSTAIN with ENERGY or BUSY (DENSITY) turned up: more notes, each held to the next – 0 as it is, 1 to 3 busier.
   Measured from what the style itself asks (sty_feel, of_style.h), so a style's own bass stays as it was. */
static float sty_feel(int f);
static int bass_more(const of_layer *ly)
{
  float a = 0.0f;
  for (int k = 0; k < 2; k++) {
    int f = k ? F_DENSITY : F_ENERGY;
    float lo = sty_feel(f); if (lo < 0.5f) lo = 0.5f;
    lo += 0.15f; if (lo > 0.95f) lo = 0.95f;               /* (a new track's own spread is +-0.1) */
    float x = (ly->feel[f] - lo) / (1.0f - lo); if (x > a) a = x;
  }
  return a <= 0.0f ? 0 : a < 0.34f ? 1 : a < 0.67f ? 2 : 3;
}
static int fr_len(int steps);
static void bass_held(of_step *b, const uint8_t *at, int n, int W, int root, int fifth, int vel, uint32_t *r)
{
  for (int i = 0; i < n; i++) {
    int nx = i + 1 < n ? at[i + 1] : W, o = i ? of_ri(r, 4) : 3;   /* the root; now and then the fifth or the octave */
    step_set(&b[at[i]], o == 0 ? fifth : o == 1 ? root + 12 : root, i ? vel - 10 : vel - 5, fr_len(nx - at[i]));
  }
}
static void gen_bass_style(of_layer *ly, int bar, uint32_t *r, int bs)
{
  float e = ly->feel[F_ENERGY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  int deg = S.h.prog[bar % OF_MAXBARS];
  int root = sc_note(deg, 1); if (root < 33) root += 12;
  int fifth = sc_note(deg + 4, 1); while (fifth < root) fifth += 12;
  int vel = (int)(80 + 35 * e);
  switch (bs) {
  case BS_OFFBEAT: for (int s = 2; s < 16; s += 4) step_set(&b[s], (s == 14 && of_rf(r) < cx * 0.6f) ? root + 12 : root, vel, 6); break;
  case BS_OCTAVE: for (int s = 0; s < 16; s += 2) step_set(&b[s], (s % 4 == 2) ? root + 12 : root, (s % 4 == 0) ? vel : vel - 12, 6); break;
  case BS_ROLL: for (int s = 0; s < 16; s++) if (s % 4) step_set(&b[s], root, (s % 4 == 2) ? vel : vel - 15, 3); break;
  case BS_TUMBAO:                                          /* the anticipated bass: the fifth on the and of two, the root on four */
    step_set(&b[6], fifth, vel, 22); step_set(&b[12], root, vel - 5, 16);
    if (of_rf(r) < cx * 0.4f) step_set(&b[0], root, vel - 15, 6);
    break;
  case BS_SUSTAIN: {
    if (S.style == ST_GLASS && (bar + 1) % prog_len(&S.h) == 0) {   /* SOFT GLASS (27 Dec): the last bar walks down onto the tonic */
      int t = sc_note(0, 1); if (t < 33) t += 12;
      for (int i = 0; i < 4; i++) { int n = sc_note(3 - i, 1); while (n < t) n += 12; while (n - t >= 12) n -= 12; step_set(&b[i * 4], n, vel - 8 - 3 * i, 4); }   /* (3, 2, 1: the tonic on the last beat) */
      break;
    }
    static const uint8_t AT[3][6] = { { 0, 8 }, { 0, 4, 8, 12 }, { 0, 3, 6, 8, 11, 14 } };
    int m = bass_more(ly);
    if (m) { bass_held(b, AT[m - 1], m * 2, 16, root, fifth, vel, r); break; }
    step_set(&b[0], root, vel - 5, 60); if (of_rf(r) < cx * 0.4f) step_set(&b[12], fifth, vel - 15, 14);
    break; }
  case BS_OOMPAH:                                          /* the tuba: the root on one, the fifth on three, a pickup on four */
    step_set(&b[0], root, vel, 6); step_set(&b[8], fifth - 12 >= 28 ? fifth - 12 : fifth, vel - 8, 6);
    if (of_rf(r) < cx * 0.6f) step_set(&b[12], root + 12 > 52 ? root : root + 12, vel - 18, 3);
    break;
  case BS_808: bass_808(b, bar, 16, root, vel, cx, r); break;
  case BS_RIFF: {                                          /* NU-METAL: under the guitar's riff, the octave below; calm: held */
    int tonic = nm_low(S.h.root) - 12, rt = nm_low(sc_note(deg, 2)) - 12;
    if (!nm_heavy(ly)) { step_set(&b[0], rt, vel - 5, nm_ballad() ? 63 : 31); if (!nm_ballad()) step_set(&b[8], rt, vel - 10, 31); break; }
    const char *R = nm_riff(bar);
    for (int s = 0; s < 16; s++) {
      if (R[s] == '.') continue;
      int nx = s + 1; while (nx < 16 && R[nx] == '.') nx++;
      step_set(&b[s], R[s] == 'X' ? rt : tonic, R[s] == 'X' ? vel : vel - 12, R[s] == 'X' ? (nx - s) * 4 - 1 : 3);
    }
    break; }
  case BS_BOSSA:                                           /* root, the fifth on the and of two, root, the fifth again */
    step_set(&b[0], root, vel - 5, 10); step_set(&b[6], fifth, vel - 15, 2); step_set(&b[8], fifth, vel - 8, 10); step_set(&b[14], root, vel - 15, 2);
    break;
  case BS_WALK: {                                          /* quarter notes: the root, a step, the fifth, a step to the next chord */
    int nb = (bar + 1) % prog_len(&S.h), next = S.h.prog[nb];
    int to, ap, up = of_ri(r, 2);
    { uint8_t so = cs_on, se = cs_ext, sk = cs_kind; int8_t ss[7]; memcpy(ss, cs_sc, 7);
      cs_begin(nb); to = sc_note(next, 1); ap = sc_note(next + (up ? 1 : -1), 1); cs_on = so; cs_ext = se; cs_kind = sk; memcpy(cs_sc, ss, 7); }   /* (its own colour) */
    if (to < 33) to += 12;
    while (ap < to - 6) ap += 12; while (ap > to + 6) ap -= 12;   /* the step to the next root: a note of the key, not a semitone off it (23 Nov) */
    step_set(&b[0], root, vel, 14);
    step_set(&b[4], sc_note(deg + 1 + of_ri(r, 2), 1) + (sc_note(deg + 1, 1) < root ? 12 : 0), vel - 10, 14);
    step_set(&b[8], fifth, vel - 6, 14);
    step_set(&b[12], ap, vel - 10, 14);
    break; }
  default: break;
  }
}

static void gen_drums(of_layer *ly, int bar, uint32_t *r)
{
  if (S.dstyle) { gen_drums_style(ly, bar, r, S.dstyle); return; }
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  int ve = (int)(70 + 50 * e);
  /* kick */
  /* the kick (27 Nov: 10 figures, and four on the floor among them – every GENERATE its own) */
  { static const uint8_t K[10][4] = { { 0, 4, 8, 12 }, { 0, 10, 255, 255 }, { 0, 7, 10, 255 }, { 0, 8, 255, 255 }, { 0, 6, 8, 14 },
                                      { 0, 3, 8, 10 }, { 0, 8, 11, 255 }, { 0, 6, 10, 255 }, { 0, 2, 8, 10 }, { 0, 4, 8, 12 } };
    int kv = e > 0.7f ? (dvar(ly, 1, 3) ? 0 : 9) : dvar(ly, 1, 10);
    const uint8_t *k = K[kv];
    for (int i = 0; i < 4; i++) if (k[i] < 16) step_add(&b[k[i]], 36, k[i] % 4 ? ve - 4 : ve + 8, 4);
    if (kv == 9) step_add(&b[14], 36, ve - 12, 3); }
  /* the backbeat: snare, clap, both, or the snare with a pickup */
  { int bv = dvar(ly, 2, 4), bb = bv == 1 ? 39 : 38;
    step_add(&b[4], bb, ve, 4); step_add(&b[12], bb, ve, 4);
    if (bv == 2) { step_add(&b[4], 39, ve - 10, 4); step_add(&b[12], 39, ve - 10, 4); }
    if (bv == 3) step_add(&b[15], 38, ve - 22, 2); }
  /* ghosts */
  for (int s = 1; s < 16; s += 2) if (of_rf(r) < dn * cx * 0.35f) step_add(&b[s], 38, 34 + of_ri(r, 14), 2);
  /* the hats, the way this take has them; quiet: eighths at most */
  { int hv = dvar(ly, 3, 5); if (dn < 0.35f && (hv == 0 || hv == 2)) hv = 1;
    int open = e > 0.5f && dvar(ly, 6, 2) && hv != 4;
    dr_hats(b, hv, ve + 6, r, open);
    if (open) for (int s = 2; s < 16; s += 4) step_add(&b[s], 46, ve - 20, 6); }
  /* a percussion voice */
  if (dn > 0.3f) dr_perc(b, dvar(ly, 4, 4), ve, r);
  /* the fill at the end of the last bar */
  if (bar == OF_BARS - 1 && cx > 0.4f) dr_fill(b, dvar(ly, 5, 5), ve, r);
}

/* ---- the percussion's own (24 Nov): CONGAS (a tumbao: the muted high one on the beats, the slap on the backbeat, the
 * low one open on the last beat), CLAVES (the son clave over two bars – 3 then 2; BOSSA's), COWBELL (the beats, the
 * ands as it gets busy), TAMBOURINE (sixteenths shaken, the backbeat hit), TOMS (low on the beats, the mid one between,
 * a roll down into the next bar). On any bar: kind[s] 2 a beat, 1 a pulse, 0 between; AUTO: the style's own */
static int pk_of(const of_layer *ly)
{
  if (ly->pkind == PK_SHAKER) return PK_AUTO;           /* (shakers and rims: gen_perc's own) */
  if (ly->pkind && ly->pkind < PK_COUNT) return ly->pkind;
  int t = S.style;
  return t == ST_LATIN ? PK_CONGAS : t == ST_BOSSA ? PK_CLAVES : (t == ST_DISCO || t == ST_80S) ? PK_TAMB : PK_AUTO;
}
static void pk_write(of_layer *ly, of_step *b, int W, const uint8_t *kind, int bar, uint32_t *r, int pk)
{
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  int ve = (int)(60 + 45 * e), nb = 0, bi[32], last = 0;
  for (int s = 0; s < W; s++) { if (kind[s] == 2) nb++; bi[s] = nb - 1; }   /* (each step's beat) */
  last = nb - 1;
  for (int s = 0; s < W; s++) {
    int k = kind[s], i = bi[s] < 0 ? 0 : bi[s];
    switch (pk) {
    case PK_CONGAS:
      if (k == 2) step_add(&b[s], i == last ? 64 : (i & 1) ? 63 : 62, i == last ? ve : (i & 1) ? ve + 5 : ve - 25, 3);
      else if (k == 1) { if (i == last) step_add(&b[s], 64, ve - 5, 3); else if (of_rf(r) < 0.3f + dn * 0.5f) step_add(&b[s], of_rf(r) < cx * 0.4f ? 63 : 62, ve - 28, 2); }
      else if (dn > 0.6f && of_rf(r) < (dn - 0.6f) * 1.5f) step_add(&b[s], 62, ve - 35, 2);
      break;
    case PK_CLAVES: {
      int hit = 0;
      if (W == 16) { static const uint8_t SON[2][3] = { { 0, 6, 12 }, { 4, 8, 255 } }, BOS[2][3] = { { 0, 6, 12 }, { 4, 10, 255 } };
        const uint8_t *P = (S.style == ST_BOSSA ? BOS : SON)[bar & 1]; for (int j = 0; j < 3; j++) if (P[j] == s) hit = 1; }
      else if (bar & 1) hit = k == 2 && (i == 1 || (i == nb - 2 && nb > 3));
      else hit = (k == 2 && (i == 0 || i == last)) || (k == 1 && i == nb / 2 - 1);
      if (hit) step_add(&b[s], 75, ve, 2);
      break; }
    case PK_COWBELL:
      if (k == 2) step_add(&b[s], 56, i == 0 ? ve + 5 : ve - 5, 3);
      else if (k == 1 && of_rf(r) < 0.15f + dn * 0.7f) step_add(&b[s], 56, cx > 0.5f ? ve : ve - 20, 2);
      break;
    case PK_TAMB:
      if (k == 2) step_add(&b[s], 54, (i & 1) ? ve + 8 : ve - 12, 3);
      else if (k == 1) step_add(&b[s], 54, ve - 18, 2);
      else if (of_rf(r) < dn * 0.9f) step_add(&b[s], 54, ve - 32, 2);
      break;
    case PK_TOMS:
      if (k == 2) step_add(&b[s], (i & 1) && cx > 0.3f ? 47 : 43, i == 0 ? ve + 5 : ve - 8, 4);
      else if (k == 1 && of_rf(r) < 0.2f + dn * 0.5f) step_add(&b[s], 47, ve - 20, 3);
      if ((bar & 3) == 3 && i == last && k != 2 && of_rf(r) < 0.3f + cx * 0.6f) step_add(&b[s], s == W - 1 ? 43 : 48, ve - 5, 3);   /* (into the next phrase) */
      break;
    default: break;
    }
  }
}

static void gen_perc(of_layer *ly, int bar, uint32_t *r)
{
  { int pk = pk_of(ly);
    if (pk) { uint8_t K[16]; for (int s = 0; s < 16; s++) K[s] = (uint8_t)(s % 4 == 0 ? 2 : s % 2 == 0 ? 1 : 0); pk_write(ly, &ly->part[bar * OF_STEPS], 16, K, bar, r, pk); return; } }
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  int ve = (int)(55 + 45 * e);
  for (int s = 0; s < 16; s++) if (of_rf(r) < 0.35f + dn * 0.6f) step_add(&b[s], 70, (s % 4 == 2) ? ve : ve - 20, 2);
  static const uint8_t RIM[] = { 3, 6, 11, 14 };
  for (int i = 0; i < 4; i++) if (of_rf(r) < cx * 0.6f) step_add(&b[RIM[i]], 37, ve - 5, 2);
  if (of_rf(r) < cx * 0.5f) step_add(&b[7 + 8 * of_ri(r, 2)], of_ri(r, 2) ? 45 : 48, ve - 10, 4);
}

static void gen_bass_w(of_layer *ly, int bar, uint32_t *r);
static void gen_bass(of_layer *ly, int bar, uint32_t *r)
{
  gen_bass_w(ly, bar, r);
  if (amb() || S.bstyle == BS_WALK || S.bstyle == BS_RIFF || S.bstyle == BS_808) return;   /* (a drone; the walk leads already; the riff is the guitar's) */
  int root = sc_note(S.h.prog[bar % OF_MAXBARS], 1); if (root < 33) root += 12;
  bass_busy(ly, &ly->part[bar * OF_STEPS], 16, 12, 2, bar, r, root, (int)(80 + 35 * ly->feel[F_ENERGY]));
}
static void gen_bass_w(of_layer *ly, int bar, uint32_t *r)
{
  if (amb()) {                                           /* the drone: the chord's root, low, held */
    if (!chord_start(bar, OF_STEPS)) return;
    int root = sc_note(S.h.prog[bar], 1); if (root < 31) root += 12;
    step_set(&ly->part[bar * OF_STEPS], root, 62, amb_len(bar));
    return;
  }
  if (S.bstyle) { gen_bass_style(ly, bar, r, S.bstyle); return; }
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  int deg = S.h.prog[bar];
  int root = sc_note(deg, 1);
  if (root < 33) root += 12;
  static const uint8_t T[][8] = {
    { 0, 8, 255 }, { 0, 3, 6, 8, 11, 14, 255 }, { 0, 2, 6, 10, 14, 255 }, { 0, 4, 7, 8, 12, 15, 255 }, { 0, 6, 10, 255 },
  };
  int t = e < 0.35f ? (dn < 0.4f ? 0 : 4) : e < 0.65f ? 1 + (int)(ly->seed % 2) * 2 : 2 + (int)(ly->seed % 2);
  const uint8_t *p = T[t];
  int n = 0; while (p[n] != 255) n++;
  for (int i = 0; i < n; i++) {
    int s = p[i], next = i + 1 < n ? p[i + 1] : 16;
    int note = root;
    if (i > 0 && of_rf(r) < cx * 0.5f) note = of_ri(r, 2) ? sc_note(deg + 4, 1) : root + 12;
    if (note < 30) note += 12;
    int len = (int)((next - s) * 4 * (0.55f + 0.4f * (1.0f - e)));
    step_set(&b[s], note, (int)(80 + 35 * e) - (s % 4 ? 12 : 0), len);
  }
  if (dn > 0.6f) for (int s = 1; s < 16; s += 2) if (!b[s].n && of_rf(r) < (dn - 0.6f)) step_set(&b[s], root, 70, 2);
}

static void gen_chords(of_layer *ly, int bar, uint32_t *r)
{
  if (nm_amp(ly)) { gen_nm_guitar(ly, bar); (void)r; return; }   /* an amp guitar on CHORDS: power chords on the riff */
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * OF_STEPS];
  uint8_t c[4];
  int n = chord_notes(S.h.prog[bar], (cx > 0.4f ? S.h.sevenths : 0), 64, c);
  n = chord_mood(ly, S.h.prog[bar], n, 64, c);
  var_voice(ly, c, n);
  static const uint8_t T[][8] = {
    { 0, 255 }, { 0, 8, 255 }, { 2, 6, 10, 14, 255 }, { 0, 3, 6, 8, 11, 14, 255 }, { 0, 6, 8, 14, 255 },
  };
  static const uint8_t LEN[] = { 60, 24, 6, 8, 10 };
  uint32_t sd = var_seed(ly);
  int t = dn < 0.3f ? 0 : e > 0.6f ? 2 + (int)(sd % 2) : (int)(1 + (sd % 4));
  if (t > 4) t = 4;
  (void)r;
  for (int i = 0; T[t][i] != 255; i++) {
    of_step *st = &b[T[t][i]];
    for (int k = 0; k < n; k++) step_add(st, c[k], (int)(68 + 40 * e), LEN[t]);
    if (!st->hand) st->len = LEN[t];
  }
}

static void gen_pad(of_layer *ly, int bar, uint32_t *r)
{
  if (amb()) {                                           /* one swell per chord, held to the next */
    of_step *b = &ly->part[bar * OF_STEPS];
    if (!chord_start(bar, OF_STEPS)) return;
    uint8_t c[4];
    cs_plain();
    int n = chord_notes(S.h.prog[bar], S.h.sevenths, 58, c);
    n = chord_mood(ly, S.h.prog[bar], n, 58, c);
    var_voice(ly, c, n);
    for (int k = 0; k < n; k++) step_add(&b[0], c[k], (int)(50 + 25 * ly->feel[F_ENERGY]), amb_len(bar));
    if (!b[0].hand) b[0].len = (uint8_t)amb_len(bar);
    (void)r; return;
  }
  of_step *b = &ly->part[bar * OF_STEPS];
  uint8_t c[4];
  cs_plain();
  int n = chord_notes(S.h.prog[bar], S.h.sevenths, 58, c);
  n = chord_mood(ly, S.h.prog[bar], n, 58, c);
  var_voice(ly, c, n);
  (void)r;
  for (int k = 0; k < n; k++) step_add(&b[0], c[k], (int)(55 + 30 * ly->feel[F_ENERGY]), 63);
  if (!b[0].hand) b[0].len = 63;
}

static void gen_texture(of_layer *ly, int bar, uint32_t *r)
{
  of_step *b = &ly->part[bar * OF_STEPS];
  (void)r;
  if (amb()) { if (chord_start(bar, OF_STEPS)) { int deg = S.h.prog[bar]; step_add(&b[0], sc_note(deg + 4, 4), 48, amb_len(bar)); } return; }
  if (ly->engine == E_PHYS && ly->patch.p.pm.type == PM_SCRATCH) {   /* SCRATCHES: the DJ answers the riff – the bar's end, more as it gets loud */
    float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY];
    int n = sc_note(S.h.prog[bar], 4), ve = (int)(70 + 40 * e);
    if ((bar & 1) || e > 0.75f) { step_add(&b[12], n, ve, 7); step_add(&b[14], n + 5, ve - 6, 7); }
    if ((bar & 3) == 3 && dn > 0.4f) { step_add(&b[8], n, ve - 4, 15); }
    return;
  }
  if (bar % 2) return;
  int deg = S.h.prog[bar], iv = ly->var ? (int[3]){ 4, 2, 5 }[ly->var % 3] : 4, oc = ly->var / 3 % 2;   /* VARIATION: a fifth, a third, a sixth; higher */
  step_add(&b[0], sc_note(deg, 4 + oc), 60, 127);
  step_add(&b[0], sc_note(deg + iv, 4 + oc), 60, 127);
}

static void gen_pluck(of_layer *ly, int bar, uint32_t *r)
{
  if (amb()) {                                           /* a bell now and then, high, soft, never on a grid that pulses */
    of_step *b = &ly->part[bar * OF_STEPS];
    uint8_t c[4];
    cs_plain();
    int n = chord_notes(S.h.prog[bar], 0, 72, c);
    static const uint8_t AT[6] = { 0, 3, 6, 9, 10, 13 };
    int notes = of_rf(r) < 0.45f + 0.4f * ly->feel[F_DENSITY] ? 1 + (of_rf(r) < 0.25f) : 0;
    for (int i = 0; i < notes; i++) step_set(&b[AT[of_ri(r, 6)]], c[of_ri(r, n)] + (of_rf(r) < 0.3f ? 12 : 0), 42 + of_ri(r, 18), 63);
    return;
  }
  float dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX], e = ly->feel[F_ENERGY];
  of_step *b = &ly->part[bar * OF_STEPS];
  uint8_t c[4];
  cs_plain();
  int n = chord_notes(S.h.prog[bar], (cx > 0.5f ? S.h.sevenths : 0), 67, c);
  n = chord_mood(ly, S.h.prog[bar], n, 67, c);
  int span = cx > 0.55f ? 2 : 1;
  int rate = dn > 0.5f ? 1 : 2;
  int mode = (int)(ly->seed % 3);         /* up, up-down, random */
  int total = n * span, idx = 0, dir = 1;
  for (int s = 0; s < 16; s += rate) {
    int k;
    if (mode == 2) k = of_ri(r, total);
    else { k = idx; idx += dir; if (idx >= total) { if (mode == 1) { dir = -1; idx = total - 2; } else idx = 0; } if (idx < 0) { dir = 1; idx = 1; } }
    if (k < 0) k = 0;
    int note = c[k % n] + 12 * (k / n);
    step_set(&b[s], note, (int)(70 + 35 * e) - (s % 4 ? 15 : 0), rate * 3);
  }
}

/* the lead: a two-bar motif, repeated, with the fourth bar answering */
static void gen_lead_motif(of_layer *ly, int bar0, uint32_t *r)
{
  float dn = ly->feel[F_DENSITY], e = ly->feel[F_ENERGY];
  int pos = 4 + of_ri(r, 3);              /* scale position, 0 = root at octave 4 */
  for (int bb = 0; bb < 2; bb++) {
    int bar = bar0 + bb;
    of_step *b = &ly->part[bar * OF_STEPS];
    int deg = S.h.prog[bar];
    int last = -1;
    cs_begin(bar);
    for (int s = 0; s < 16; s++) {
      float p = (s % 4 == 0) ? 0.55f : (s % 2 == 0) ? 0.35f : 0.12f;
      p *= 0.5f + dn;
      if (bb == 1 && s >= 12) p *= 0.3f;  /* breathe at the end of the phrase */
      if (of_rf(r) >= p) continue;
      int step = of_ri(r, 5) - 2; if (step == 0) step = of_ri(r, 2) ? 1 : -1;
      pos += step; if (pos < 2) pos = 3; if (pos > 11) pos = 9;
      int note = sc_note(pos, 4);
      if (s % 4 == 0 && !is_chord_tone(note, deg)) { pos++; note = sc_note(pos, 4); if (!is_chord_tone(note, deg)) { pos -= 2; note = sc_note(pos, 4); } }
      if (last >= 0) { of_step *pl = &b[last]; if (!pl->hand) pl->len = (uint8_t)((s - last) * 4 - 1); }
      step_set(&b[s], note, (int)(78 + 35 * e) - (s % 4 ? 12 : 0), 6);
      last = s;
    }
    if (last >= 0 && !b[last].hand) b[last].len = (uint8_t)((16 - last) * 4 - 2);
  }
  cs_end();
}

/* a 4-bar phrase of the lead from bar b0 (call, call again, answer) */
static void gen_lead_block(of_layer *ly, int b0, uint32_t *r)
{
  for (int bar = b0; bar < b0 + 4; bar++) clear_bar(ly, bar);
  gen_lead_motif(ly, b0, r);
  /* bar 3 repeats bar 1 (fitted to its chord), bar 4 answers */
  int d2 = S.h.prog[b0 + 2];
  cs_begin(b0 + 2);
  for (int s = 0; s < OF_STEPS; s++) {
    of_step *src = &ly->part[b0 * OF_STEPS + s], *dst = &ly->part[(b0 + 2) * OF_STEPS + s];
    if (dst->hand) continue;
    *dst = *src; dst->hand = 0;
    if (dst->n && s % 4 && !in_bar_scale(dst->note[0])) {   /* off the beat: at least in this bar's scale (a borrowed chord's too) */
      int up = dst->note[0] + 1, dn = dst->note[0] - 1;
      while (!in_bar_scale(up) && up < dst->note[0] + 3) up++;
      while (!in_bar_scale(dn) && dn > dst->note[0] - 3) dn--;
      dst->note[0] = (uint8_t)(up - dst->note[0] <= dst->note[0] - dn ? up : dn);
    }
    if (dst->n && s % 4 == 0 && !is_chord_tone(dst->note[0], d2)) {
      int up = dst->note[0] + 1, dn = dst->note[0] - 1;
      while (!is_chord_tone(up, d2) && up < dst->note[0] + 5) up++;
      while (!is_chord_tone(dn, d2) && dn > dst->note[0] - 5) dn--;
      dst->note[0] = (uint8_t)(up - dst->note[0] <= dst->note[0] - dn ? up : dn);
    }
  }
  uint32_t r2 = *r ^ 0x5bd1e995u ^ (uint32_t)b0;
  for (int s = 0; s < OF_STEPS; s++) { of_step *st = &ly->part[(b0 + 3) * OF_STEPS + s]; if (!st->hand) { st->n = 0; st->roll = 0; } }
  of_step *b = &ly->part[(b0 + 3) * OF_STEPS];
  int deg = S.h.prog[b0 + 3], pos = 5;
  cs_begin(b0 + 3);
  for (int s = 0; s < 12; s += 2) if (of_rf(&r2) < 0.3f + ly->feel[F_DENSITY] * 0.4f) {
    pos += of_ri(&r2, 3) - 1; step_set(&b[s], sc_note(pos, 4), 85, 7);
  }
  step_set(&b[12], sc_note(deg, 5) - 12 >= 60 ? sc_note(deg, 4) : sc_note(deg, 5), 92, 14);
  for (int bar = b0; bar < b0 + 4; bar++) {              /* a chord from outside the key: the lead keeps to its tones */
    if (!S.hx[bar % OF_MAXBARS]) continue;
    cs_begin(bar);
    int dg = S.h.prog[bar];
    for (int s = 0; s < OF_STEPS; s++) {
      of_step *st = &ly->part[bar * OF_STEPS + s];
      if (!st->n || st->hand || is_chord_tone(st->note[0], dg)) continue;
      int up = st->note[0] + 1, dn = st->note[0] - 1;
      while (!is_chord_tone(up, dg) && up < st->note[0] + 5) up++;
      while (!is_chord_tone(dn, dg) && dn > st->note[0] - 5) dn--;
      st->note[0] = (uint8_t)(up - st->note[0] <= st->note[0] - dn ? up : dn);
    }
  }
  cs_end();
}

/* the lead: a phrase per 4 bars of the progression */
static void gen_lead(of_layer *ly, uint32_t *r)
{
  int L = prog_len(&S.h);
  for (int b0 = 0; b0 < L; b0 += 4) gen_lead_block(ly, b0, r);
  ly->bars = (uint8_t)L;
}

static void gen_bar16(int li, int bar, uint32_t *r)
{
  of_layer *ly = &S.L[li];
  clear_bar(ly, bar);
  cs_begin(bar);                                         /* (a coloured chord: its own scale under this bar) */
  switch (ly->role) {
  case R_DRUMS: gen_drums(ly, bar, r); break;
  case R_PERC: gen_perc(ly, bar, r); break;
  case R_BASS: gen_bass(ly, bar, r); break;
  case R_CHORDS: gen_chords(ly, bar, r); break;
  case R_PAD: gen_pad(ly, bar, r); break;
  case R_TEXTURE: gen_texture(ly, bar, r); break;
  case R_PLUCK: gen_pluck(ly, bar, r); break;
  default: break;
  }
  cs_end();
}

static void gen_layer16(int li)
{
  of_layer *ly = &S.L[li];
  uint32_t r = ly->seed * 2654435761u + S.seed + S.cycles * 97u + ly->var * 0x27D4EB2Fu;   /* VARIATION */
  if (ly->role == R_TAKE || ly->role == R_INPUT || ly->role == R_AUDIO) return;  /* a take and the input are the player's: never rewritten */
  if (ly->role == R_LEAD) { gen_lead(ly, &r); return; }
  /* the chords' layers as long as the progression (4, 8, 16 bars); the beat stays 4 */
  int L = ly->role == R_DRUMS || ly->role == R_PERC ? OF_BARS : prog_len(&S.h);
  for (int bar = 0; bar < L; bar++) gen_bar16(li, bar, &r);
  ly->bars = (uint8_t)L;
}

/* ---- the composer in the METER and in threes ---------------------------------------------------------------------
 * The 4/4 sixteenths above are the composer's home. Any other bar – 3/4, 5/4, 6/8, 12/8, 7/8 – and a part on triplets
 * (1/8T, 1/16T) are written here, natively: a bar is a FRAME of beats, each beat two pulses (a simple beat: eighths)
 * or three (a compound beat, or a beat of triplets), each pulse one or two steps of the part's grid. The beats know
 * which are downbeats, where the kick and the backbeat fall (3/4: one; 5/4: three and two; 7/8: two, two and three;
 * 6/8 and 12/8: dotted beats), and every part is written on them – beats, bass lines, comping, arpeggios, the lead's
 * phrases, the fills on the bar's last beat – instead of a 4/4 bar cut to size. */
typedef struct {
  int W, nb, ps, comp, trip;            /* steps in the bar, beats, steps per pulse, beats of three, (of them) triplets */
  uint8_t at[8], np[8], acc[8];         /* a beat's first step, its pulses, its weight (2 the one, 1 a group's start) */
  uint8_t kick, snare;                  /* the beats the kick and the backbeat fall on (bits) */
  uint8_t kind[32];                     /* each step: 2 a beat, 1 a pulse, 0 between */
} of_frame;

static int fr_make(int rate, of_frame *f)
{
  static const struct { uint8_t nb, np[5], acc[5], kick, snare; } MT[MT_COUNT] = {
    { 4, { 2, 2, 2, 2 }, { 2, 0, 1, 0 }, 0x05, 0x0A },          /* 4/4 */
    { 3, { 2, 2, 2 }, { 2, 0, 0 }, 0x01, 0x04 },                /* 3/4: the one, the backbeat on three */
    { 2, { 3, 3 }, { 2, 1 }, 0x01, 0x02 },                      /* 6/8 */
    { 4, { 3, 3, 3, 3 }, { 2, 0, 1, 0 }, 0x05, 0x0A },          /* 12/8 */
    { 5, { 2, 2, 2, 2, 2 }, { 2, 0, 0, 1, 0 }, 0x09, 0x14 },    /* 5/4: three and two */
    { 3, { 2, 2, 3 }, { 2, 1, 1 }, 0x05, 0x02 },                /* 7/8: two, two and three */
    { 2, { 2, 3 }, { 2, 1 }, 0x01, 0x02 },                      /* 5/8: two and three */
    { 2, { 3, 2 }, { 2, 1 }, 0x01, 0x02 },                      /* 5/8: three and two */
    { 3, { 3, 3, 2 }, { 2, 1, 1 }, 0x03, 0x04 },                /* 8/8: three, three and two – the kick on the first two, the snare on the two */
    { 3, { 3, 2, 3 }, { 2, 1, 1 }, 0x05, 0x02 },                /* 8/8: three, two and three */
    { 3, { 3, 2, 2 }, { 2, 1, 1 }, 0x05, 0x02 },                /* 7/8: three, two and two */
    { 3, { 2, 3, 2 }, { 2, 1, 1 }, 0x05, 0x02 },                /* 7/8: two, three and two */
  };
  int m = g_meter % MT_COUNT, trip = rate == RT_8T || rate == RT_16T;
  memset(f, 0, sizeof *f);
  if (rate == RT_16) {
    f->nb = MT[m].nb; f->ps = 2; f->comp = m == MT_68 || m == MT_128;
    for (int i = 0; i < f->nb; i++) { f->np[i] = MT[m].np[i]; f->acc[i] = MT[m].acc[i]; }
  } else if (trip && (m == MT_44 || m == MT_34 || m == MT_54) && rt_fits(rate)) {   /* simple beats, each in three */
    f->nb = MT[m].nb; f->ps = rate == RT_8T ? 1 : 2; f->comp = 1; f->trip = 1;
    for (int i = 0; i < f->nb; i++) { f->np[i] = 3; f->acc[i] = MT[m].acc[i]; }
  } else return 0;
  f->kick = MT[m].kick; f->snare = MT[m].snare;
  int s = 0;
  for (int i = 0; i < f->nb; i++) {
    f->at[i] = (uint8_t)s;
    for (int k = 0; k < f->np[i] * f->ps && s + k < 32; k++) f->kind[s + k] = k == 0 ? 2 : k % f->ps == 0 ? 1 : 0;
    s += f->np[i] * f->ps;
  }
  f->W = s;
  return f->W == rt_spb(rate) && f->W <= 32;
}
static int fr_lp(const of_frame *f, int i) { return f->at[i] + (f->np[i] - 1) * f->ps; }        /* a beat's last pulse */
static int fr_end(const of_frame *f, int i) { return i + 1 < f->nb ? f->at[i + 1] : f->W; }
static int fr_len(int steps) { int q = steps * 4 - 1; return q > 255 ? 255 : q < 1 ? 1 : q; }    /* a length in quarter steps */
static void fr_clear(of_layer *ly, int bar, int W)
{
  for (int s = 0; s < W && bar * W + s < RT_STEPS_MAX; s++) { of_step *st = &ly->part[bar * W + s]; if (!st->hand) { st->n = 0; st->roll = 0; } }
}

static void fg_drums(of_layer *ly, int bar, int L, uint32_t *r, const of_frame *f)
{
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * f->W];
  int ve = (int)(70 + 50 * e), last = bar == L - 1, ds = S.dstyle, P = f->ps, nb = f->nb, W = f->W;
  int lb = nb - 1, waltz = nb == 3 && !(f->kick & 4) && f->np[2] == f->np[0] && (ly->seed & 1);   /* 3/4: oom-pah-pah now and then */
  int fill = last && cx > 0.4f;
  switch (ds) {
  case DS_SWING:                                          /* the ride: each beat, and its last pulse (swung by the grid itself) */
    for (int i = 0; i < nb; i++) {
      step_add(&b[f->at[i]], 51, (f->snare >> i) & 1 ? ve - 8 : ve - 16, 4);
      if ((i & 1 || f->comp || dn > 0.7f) && dn > 0.25f) step_add(&b[fr_lp(f, i)], 51, ve - 28, 2);   /* (2 Dec) DENSITY: the skip beats */
      if ((f->snare >> i) & 1) step_add(&b[f->at[i]], 44, ve - 30, 2);
      if (of_rf(r) < 0.3f + e * 0.5f) step_add(&b[f->at[i]], 36, ve - 48, 4);
    }
    for (int s = P; s < W; s += P) if (f->kind[s] == 1 && of_rf(r) < dn * 0.55f) step_add(&b[s], 38, 34 + of_ri(r, 30), 2);   /* comping: as busy as DENSITY */
    if (fill) for (int s = f->at[lb]; s < W; s += P) step_add(&b[s], s + P >= W ? 43 : 38, ve - 10, 2);
    if (bar == 0 && e > 0.55f) step_add(&b[0], 49, ve - 10, 8);
    return;
  case DS_TRAP: {                                        /* TRAP on any bar: the kick on one (and a pushed one), the clap half way,
                                                            the hats on every pulse (sparse: the beats), rolls before the beats */
    step_add(&b[0], 36, ve + 8, 4);
    if (nb > 2 && dvar(ly, 1, 2)) step_add(&b[fr_lp(f, nb / 2 - 1)], 36, ve, 3);
    if (nb > 1) { int c = f->at[nb / 2]; step_add(&b[c], 39, ve + 6, 4); step_add(&b[c], 38, ve - 10, 4); }
    for (int s = 0; s < W; s += dn < 0.3f ? P * 2 : P) step_add(&b[s], 42, f->kind[s] == 2 ? ve - 14 : ve - 30 + of_ri(r, 8), 2);
    int nr = (int)(dn * 2.4f + cx * 1.4f + of_rf(r)); if (nr > nb) nr = nb;
    for (int j = 0, o = dvar(ly, 6, nb); j < nr; j++) {
      int s = fr_lp(f, (o + j * 2) % nb);
      if (!st_has(&b[s], 42)) step_add(&b[s], 42, ve - 26, 2);
      step_roll(&b[s], trap_roll(r, cx));
    }
    if (fill) for (int s = f->at[lb]; s < W; s += P) { step_add(&b[s], 38, ve - 20 + (s - f->at[lb]) * 6, 2); step_roll(&b[s], s + P >= W ? 3 : 1); }
    return; }
  case DS_SCORE:                                         /* SCORE on any bar: the boom on one, the toms rising into the next phrase */
    step_add(&b[0], 36, ve, 8);
    if (fill && e > 0.35f) for (int s = f->at[lb]; s < W; s += P) step_add(&b[s], 41, ve - 26 + (s - f->at[lb]) * 4, 3);
    return;
  case DS_MARCH:
    for (int i = 0; i < nb; i++) {
      if ((f->kick >> i) & 1) step_add(&b[f->at[i]], 36, ve + 3, 4);
      if ((f->snare >> i) & 1) step_add(&b[f->at[i]], 49, ve - 12, 4);
    }
    for (int s = 0; s < W; s += P) if (f->kind[s] == 2 || of_rf(r) < 0.2f + dn * 0.9f) step_add(&b[s], 38, f->kind[s] == 2 ? ve + 4 : ve - 18 + of_ri(r, 8), 2);   /* (2 Dec) DENSITY: the cadence */
    if (last || (dn > 0.6f && (bar & 1)) || dn > 0.85f) for (int s = f->at[lb]; s < W; s++) step_add(&b[s], 38, ve - 20 + (s - f->at[lb]) * 6, 1);
    return;
  case DS_LATIN: case DS_BOSSA: {                         /* the clave laid over the bar: three and two, wherever the beats fall */
    static const uint8_t CL[2][5] = { { 0, 3, 6, 255, 255 }, { 2, 4, 255, 255, 255 } }, SON[5] = { 0, 3, 6, 10, 12 };
    if (ds == DS_LATIN) for (int k = 0; k < 5; k++) step_add(&b[(SON[k] * W / 16) / P * P], 37, ve - 5, 2);
    else for (int k = 0; k < 5 && CL[bar & 1][k] != 255; k++) step_add(&b[(CL[bar & 1][k] * W / 8) / P * P], 37, ve - 12, 2);
    step_add(&b[0], 36, ve - 22, 4);
    if (nb > 1) step_add(&b[f->at[nb / 2 + nb % 2 - (nb > 2 ? 0 : 1)]], 36, ve - 26, 4);
    for (int s = 0; s < W; s += P) step_add(&b[s], 42, f->kind[s] == 2 ? ve - 30 : ve - 40, 2);
    if (ds == DS_LATIN) { for (int i = 0; i < nb; i++) step_add(&b[f->at[i]], 46, ve - 18, 4); step_add(&b[fr_lp(f, lb)], 47, ve - 6, 3); }
    if (dn > 0.5f) for (int s = 1; s < W; s += 2) if (f->kind[s] == 0 && of_rf(r) < dn * 0.6f) step_add(&b[s], 70, 30 + of_ri(r, 12), 2);
    return; }
  default: break;
  }
  /* the kick */
  int four = ds == DS_FOUR || ds == DS_DISCO || (ds == DS_AUTO && e > 0.55f);
  for (int i = 0; i < nb; i++) {
    if (ds == DS_SPARSE) { if (i == 0) step_add(&b[0], 36, ve - 15, 4); continue; }
    if (four || ((f->kick >> i) & 1)) step_add(&b[f->at[i]], 36, ve + 8, 4);
  }
  if ((ds == DS_BREAK || ds == DS_DNB || (ds == DS_AUTO && !four && dvar(ly, 1, 2))) && nb > 1) {   /* a kick pushed onto a beat's last pulse */
    int kb = 0; for (int i = 1; i < nb && !kb; i++) if ((f->kick >> i) & 1) kb = i;
    step_add(&b[fr_lp(f, kb ? kb : nb > 2 ? nb - 2 : 0)], 36, ve, 4);
  }
  if (ds != DS_SPARSE && nb > 2) { int xb = dvar(ly, 7, nb + 2); if (xb < nb) step_add(&b[fr_lp(f, xb)], 36, ve - 12, 3); }   /* (27 Nov) an extra kick, this take's – or none */
  /* the backbeat: snare, clap, both (27 Nov: every take its own) */
  int bv = dvar(ly, 2, 3), bb = ds == DS_DISCO ? 38 : bv == 1 ? 39 : 38;
  for (int i = 0; i < nb; i++) {
    if (ds == DS_SPARSE) break;
    if (waltz && i > 0) { step_add(&b[f->at[i]], bb, ve - 18, 4); continue; }
    if ((f->snare >> i) & 1) { step_add(&b[f->at[i]], bb, ds == DS_80S ? ve + 12 : ve, ds == DS_80S ? 6 : 4); if (bv == 2 && ds != DS_DISCO) step_add(&b[f->at[i]], 39, ve - 10, 4); }
  }
  if (ds == DS_SPARSE) for (int i = 0; i < nb; i++) if (of_rf(r) < 0.5f + cx * 0.4f) step_add(&b[fr_lp(f, i)], 37, ve - 25, 2);
  /* ghosts between the pulses */
  for (int s = 1; s < W; s++) if (f->kind[s] == 0 && of_rf(r) < dn * cx * 0.35f) step_add(&b[s], 38, 34 + of_ri(r, 14), 2);
  /* the hats: every step, every pulse, or the shuffle's ding-a */
  int every = ds == DS_DNB || ds == DS_DISCO || dn > (ds == DS_AUTO ? 0.35f : 0.6f);
  int hv = ds == DS_DNB || ds == DS_DISCO ? 0 : dvar(ly, 3, 4);   /* (27 Nov) the hats: as it was, the pulses only, the offbeat pulses, the ride */
  if (hv == 1 || hv == 3) every = 0;
  for (int s = 0; s < W; s++) {
    int k = f->kind[s];
    if (!every && !k) continue;
    if (hv == 2 && k == 2) continue;
    if (hv == 3) { if (k) step_add(&b[s], 51, k == 2 ? ve - 20 : ve - 30, 2); continue; }
    if (f->trip && !every && k == 1) { int i = 0; while (i + 1 < nb && f->at[i + 1] <= s) i++; if (s != fr_lp(f, i)) continue; }   /* (a shuffle) */
    step_add(&b[s], 42, k == 2 ? ve - 18 : k == 1 ? ve - 26 : ve - 42 + of_ri(r, 10), 2);
  }
  if ((ds == DS_FOUR || ds == DS_DISCO || (e > 0.6f && (var_seed(ly) & 4))) && ds != DS_SPARSE)
    for (int i = 0; i < nb; i++) { of_step *st = &b[fr_lp(f, i)]; if (st->hand) continue; if (st->n == 1 && st->note[0] == 42) st->n = 0; step_add(st, 46, ve - 20, 6); }
  /* a percussion voice (27 Nov): none, a soft shaker on the steps between, rims on the beats' last pulses */
  if (dn > 0.3f && ds != DS_SPARSE) { int pv = dvar(ly, 4, 3);
    if (pv == 1) for (int s = 0; s < W; s++) { if (f->kind[s] != 2) step_add(&b[s], 70, ve - 48 + of_ri(r, 6), 2); }
    else if (pv == 2) for (int i = 1; i < nb; i += 2) step_add(&b[fr_lp(f, i)], 37, ve - 28, 2); }
  /* a fill on the last beat of the last bar (27 Nov: this take's – the toms down, a snare run, a stop; 80S: the toms) */
  int fv = ds == DS_80S ? 0 : dvar(ly, 5, 3);
  if (fill && fv == 1) { int a = f->at[lb]; for (int s = a; s < W; s++) { if (b[s].hand) continue; b[s].n = 0; step_add(&b[s], 38, ve - 26 + (s - a) * 24 / (W - a), 2); } }
  else if (fill && fv == 2) { int a = f->at[lb]; for (int s = a; s < W; s++) for (int j = 0; j < b[s].n; ) { int n = b[s].note[j]; if (!b[s].hand && (n == 42 || n == 46 || n == 51 || n == 70)) { b[s].note[j] = b[s].note[b[s].n - 1]; b[s].n--; } else j++; } }
  else if (fill || (last && ds == DS_80S)) {
    static const uint8_t T[6] = { 48, 48, 47, 45, 43, 41 };
    int a = f->at[lb], n = W - a;
    for (int s = a; s < W; s++) if (ds == DS_80S || of_rf(r) < 0.4f + cx * 0.5f) { of_step *st = &b[s]; if (st->hand) continue; if (ds == DS_80S) st->n = 0; step_add(st, T[(s - a) * 6 / n], ve - 10 + (s - a) * 3, 3); }
  }
}

static void fg_perc(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  { int pk = pk_of(ly); if (pk) { pk_write(ly, &ly->part[bar * f->W], f->W, f->kind, bar, r, pk); return; } }
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * f->W];
  int ve = (int)(55 + 45 * e), rims = 0;
  for (int s = 0; s < f->W; s++) if (of_rf(r) < 0.35f + dn * 0.6f) step_add(&b[s], 70, f->kind[s] == 1 ? ve : f->kind[s] == 2 ? ve - 10 : ve - 20, 2);
  for (int s = 0; s < f->W && rims < 4; s++) if (f->kind[s] == 1 && of_rf(r) < cx * 0.6f) { step_add(&b[s], 37, ve - 5, 2); rims++; }
  if (of_rf(r) < cx * 0.5f) step_add(&b[fr_lp(f, of_ri(r, f->nb))], of_ri(r, 2) ? 45 : 48, ve - 10, 4);
}

static void fg_notes(of_step *b, const uint8_t *pos, int n, int W, int root, int deg, float e, float cx, uint32_t *r, const of_frame *f)
{
  for (int i = 0; i < n; i++) {
    int s = pos[i], next = i + 1 < n ? pos[i + 1] : W;
    int note = root;
    if (i > 0 && of_rf(r) < cx * 0.5f) note = of_ri(r, 2) ? sc_note(deg + 4, 1) : root + 12;
    if (note < 30) note += 12;
    step_set(&b[s], note, (int)(80 + 35 * e) - (f->kind[s] == 2 ? 0 : 12), (int)((next - s) * 4 * (0.55f + 0.4f * (1.0f - e))));
  }
}

static void fg_bass_w(of_layer *ly, int bar, uint32_t *r, const of_frame *f);
static void fg_bass(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  fg_bass_w(ly, bar, r, f);
  if (amb() || S.bstyle == BS_WALK || S.bstyle == BS_RIFF || S.bstyle == BS_808) return;   /* (a drone; the walk leads already; the riff is the guitar's) */
  int root = sc_note(S.h.prog[bar % OF_MAXBARS], 1); if (root < 33) root += 12;
  bass_busy(ly, &ly->part[bar * f->W], f->W, f->at[f->nb - 1], (f->W - f->at[f->nb - 1]) / 2, bar, r, root, (int)(80 + 35 * ly->feel[F_ENERGY]));
}
static void fg_bass_w(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  of_step *b = &ly->part[bar * f->W];
  int W = f->W, nb = f->nb, P = f->ps;
  if (amb()) {
    if (!chord_start(bar, W)) return;
    int root = sc_note(S.h.prog[bar], 1); if (root < 31) root += 12;
    step_set(&b[0], root, 62, fr_len(chord_run(bar, W) * W));
    return;
  }
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  int deg = S.h.prog[bar % OF_MAXBARS];
  int root = sc_note(deg, 1); if (root < 33) root += 12;
  int fifth = sc_note(deg + 4, 1); while (fifth < root) fifth += 12;
  int vel = (int)(80 + 35 * e);
  uint8_t pos[32]; int n = 0;
  switch (S.bstyle) {
  case BS_808: bass_808(b, bar, W, root, vel, cx, r); return;
  case BS_OFFBEAT: for (int i = 0; i < nb; i++) step_set(&b[fr_lp(f, i)], (i == nb - 1 && of_rf(r) < cx * 0.6f) ? root + 12 : root, vel, fr_len(P)); return;
  case BS_OCTAVE: for (int s = 0; s < W; s += P) step_set(&b[s], f->kind[s] == 2 ? root : root + 12, f->kind[s] == 2 ? vel : vel - 12, fr_len(P) - 1); return;
  case BS_ROLL: for (int s = 0; s < W; s++) if (f->kind[s] != 2) step_set(&b[s], root, f->kind[s] == 1 ? vel : vel - 15, 3); return;
  case BS_TUMBAO: {                                       /* anticipated: the fifth on the pulse before the middle, the root on the last beat */
    int mid = nb / 2, a = fr_lp(f, mid > 0 ? mid - 1 : 0); step_set(&b[a], fifth, vel, fr_len(f->at[nb - 1] - a));
    step_set(&b[f->at[nb - 1]], root, vel - 5, fr_len(W - f->at[nb - 1]));
    if (of_rf(r) < cx * 0.4f) step_set(&b[0], root, vel - 15, fr_len(P));
    return; }
  case BS_SUSTAIN: {
    if (S.style == ST_GLASS && nb >= 2 && (bar + 1) % prog_len(&S.h) == 0) {   /* SOFT GLASS (27 Dec): the progression's last bar walks
                                                            down the scale, a note a beat, onto the tonic on the next one */
      int t = sc_note(0, 1); if (t < 33) t += 12;
      for (int i = 0; i < nb; i++) {
        int n = sc_note(nb - 1 - i, 1); while (n < t) n += 12; while (n - t >= 12) n -= 12;   /* (the tonic on the last beat) */
        int to = i + 1 < nb ? f->at[i + 1] : W;
        step_set(&b[f->at[i]], n, vel - 8 - 3 * i, fr_len(to - f->at[i]));
      }
      return;
    }
    int m = bass_more(ly);
    if (m) {                                              /* (18 Dec) the middle beat too, every beat, every pulse */
      uint8_t at[32]; int k = 0;
      if (m == 1) { at[k++] = 0; if (nb > 1) at[k++] = f->at[nb / 2]; }
      else if (m == 2) for (int i = 0; i < nb && k < 32; i++) at[k++] = f->at[i];
      else for (int s = 0; s < W && k < 32; s += P) at[k++] = (uint8_t)s;
      bass_held(b, at, k, W, root, fifth, vel, r); return;
    }
    step_set(&b[0], root, vel - 5, fr_len(W)); if (nb > 2 && of_rf(r) < cx * 0.4f) step_set(&b[f->at[nb - 1]], fifth, vel - 15, fr_len(W - f->at[nb - 1])); return; }
  case BS_OOMPAH:                                         /* the tuba: the root on one, the fifth on each group's start, a pickup */
    step_set(&b[0], root, vel, fr_len(P * 2));
    for (int i = 1; i < nb; i++) if (f->acc[i] == 1 || (nb == 4 && i == 2)) step_set(&b[f->at[i]], fifth - 12 >= 28 ? fifth - 12 : fifth, vel - 8, fr_len(P * 2));
    if (nb != 3 && of_rf(r) < cx * 0.6f) step_set(&b[f->at[nb - 1]], root + 12 > 52 ? root : root + 12, vel - 18, 3);
    return;
  case BS_BOSSA: for (int i = 0; i < nb; i++) { step_set(&b[f->at[i]], i & 1 ? fifth : root, vel - (i ? 8 : 5), fr_len(P * 2)); if (i & 1 || i == nb - 1) step_set(&b[fr_lp(f, i)], i & 1 ? root : fifth, vel - 15, 2); } return;
  case BS_WALK: {                                         /* a note a beat: the root, steps up, the last one leading to the next chord */
    int nbar = (bar + 1) % prog_len(&S.h), next = S.h.prog[nbar], to, ap, up = of_ri(r, 2);
    { uint8_t so = cs_on, se = cs_ext, sk = cs_kind; int8_t ss[7]; memcpy(ss, cs_sc, 7);
      cs_begin(nbar); to = sc_note(next, 1); ap = sc_note(next + (up ? 1 : -1), 1); cs_on = so; cs_ext = se; cs_kind = sk; memcpy(cs_sc, ss, 7); }
    if (to < 33) to += 12;
    while (ap < to - 6) ap += 12; while (ap > to + 6) ap -= 12;   /* (a note of the key, 23 Nov) */
    for (int i = 0; i < nb; i++) {
      int nt = i == 0 ? root : i == nb - 1 ? ap : i == nb / 2 ? fifth : sc_note(deg + i + of_ri(r, 2), 1);
      while (nt < root - 5) nt += 12;
      step_set(&b[f->at[i]], nt, i ? vel - 8 : vel, fr_len(fr_end(f, i) - f->at[i]) - 2);
    }
    return; }
  default: break;
  }
  /* Overfall's own: by energy and density, on the frame's beats and pulses */
  int t = e < 0.35f ? (dn < 0.4f ? 0 : 4) : e < 0.65f ? 1 + (int)(ly->seed % 2) * 2 : 2 + (int)(ly->seed % 2);
  for (int i = 0; i < nb; i++) {
    int at = f->at[i], lp = fr_lp(f, i);
    switch (t) {
    case 0: if (i == 0 || f->acc[i]) pos[n++] = (uint8_t)at; break;
    case 4: if (i == 0) pos[n++] = (uint8_t)at; if (i == nb - 1 || (i == nb / 2 && nb > 2)) pos[n++] = (uint8_t)lp; break;
    case 1: if (i == 0 || ((f->kick >> i) & 1)) pos[n++] = (uint8_t)at; if (i + 1 < nb && ((f->snare >> (i + 1)) & 1)) pos[n++] = (uint8_t)lp; break;
    case 3: pos[n++] = (uint8_t)at; if (i & 1) pos[n++] = (uint8_t)lp; break;
    default: if (i == 0) pos[n++] = (uint8_t)at; pos[n++] = (uint8_t)lp; if (f->np[i] == 3) pos[n++] = (uint8_t)(at + P); break;
    }
  }
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && pos[j] < pos[j - 1]; j--) { uint8_t q = pos[j]; pos[j] = pos[j - 1]; pos[j - 1] = q; }
  int m = 0; for (int i = 0; i < n; i++) if (!m || pos[i] != pos[m - 1]) pos[m++] = pos[i];
  fg_notes(b, pos, m, W, root, deg, e, cx, r, f);
  if (dn > 0.6f) for (int s = 1; s < W; s++) if (f->kind[s] == 0 && !b[s].n && of_rf(r) < (dn - 0.6f)) step_set(&b[s], root, 70, 2);
}

static void fg_chords(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  float e = ly->feel[F_ENERGY], dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX];
  of_step *b = &ly->part[bar * f->W];
  int W = f->W, nb = f->nb, P = f->ps;
  uint8_t c[4];
  int n = chord_notes(S.h.prog[bar], (cx > 0.4f ? S.h.sevenths : 0), 64, c);
  n = chord_mood(ly, S.h.prog[bar], n, 64, c);
  var_voice(ly, c, n);
  uint32_t sd = var_seed(ly);
  int t = dn < 0.3f ? 0 : e > 0.6f ? 2 + (int)(sd % 2) : (int)(1 + (sd % 4));
  if (t > 4) t = 4;
  if (nb == 3 && !f->comp && t == 1 && (sd & 8)) t = 4;   /* 3/4: pah-pah now and then */
  int vel = (int)(68 + 40 * e);
  for (int s = 0; s < W; s++) {
    int k = f->kind[s], i = 0; while (i + 1 < nb && f->at[i + 1] <= s) i++;
    int on = 0, len = P * 2;
    switch (t) {
    case 0: on = s == 0; len = W - 1; break;
    case 1: on = k == 2 && (s == 0 || f->acc[i]); { int j = i + 1; while (j < nb && !f->acc[j]) j++; len = (j < nb ? f->at[j] : W) - s - 1; } break;
    case 2: on = s == fr_lp(f, i); len = P + P / 2; break;
    case 3: on = (k == 2 && i == 0) || (k == 1 && of_rf(r) < 0.6f) || s == fr_lp(f, i); len = P * 3 / 2 + 1; break;
    default: on = k == 2 && !((f->kick >> i) & 1); len = P * 2; break;   /* the beats after the one: pah-pah */
    }
    if (!on) continue;
    of_step *st = &b[s];
    for (int q = 0; q < n; q++) step_add(st, c[q], vel, fr_len(len));
    if (!st->hand) st->len = (uint8_t)fr_len(len);
  }
}

static void fg_pad(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  of_step *b = &ly->part[bar * f->W];
  uint8_t c[4];
  (void)r;
  if (amb() && !chord_start(bar, f->W)) return;
  cs_plain();
  int n = chord_notes(S.h.prog[bar], S.h.sevenths, 58, c);
  n = chord_mood(ly, S.h.prog[bar], n, 58, c);
  var_voice(ly, c, n);
  int len = fr_len((amb() ? chord_run(bar, f->W) : 1) * f->W);
  for (int k = 0; k < n; k++) step_add(&b[0], c[k], (int)((amb() ? 50 : 55) + (amb() ? 25 : 30) * ly->feel[F_ENERGY]), len);
  if (!b[0].hand) b[0].len = (uint8_t)len;
}

static void fg_texture(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  of_step *b = &ly->part[bar * f->W];
  (void)r;
  int deg = S.h.prog[bar];
  if (amb()) { if (chord_start(bar, f->W)) step_add(&b[0], sc_note(deg + 4, 4), 48, fr_len(chord_run(bar, f->W) * f->W)); return; }
  if (bar % 2) return;
  { int iv = ly->var ? (int[3]){ 4, 2, 5 }[ly->var % 3] : 4, oc = ly->var / 3 % 2;   /* VARIATION: a fifth, a third, a sixth; higher */
    step_add(&b[0], sc_note(deg, 4 + oc), 60, fr_len(2 * f->W));
    step_add(&b[0], sc_note(deg + iv, 4 + oc), 60, fr_len(2 * f->W)); }
}

static void fg_pluck(of_layer *ly, int bar, uint32_t *r, const of_frame *f)
{
  of_step *b = &ly->part[bar * f->W];
  int W = f->W;
  uint8_t c[4];
  cs_plain();
  if (amb()) {
    int n = chord_notes(S.h.prog[bar], 0, 72, c);
    int notes = of_rf(r) < 0.45f + 0.4f * ly->feel[F_DENSITY] ? 1 + (of_rf(r) < 0.25f) : 0;
    for (int i = 0; i < notes; i++) { int s = of_ri(r, W); if (f->kind[s] == 2 && s + 1 < W) s++; step_set(&b[s], c[of_ri(r, n)] + (of_rf(r) < 0.3f ? 12 : 0), 42 + of_ri(r, 18), 63); }
    return;
  }
  float dn = ly->feel[F_DENSITY], cx = ly->feel[F_COMPLEX], e = ly->feel[F_ENERGY];
  int n = chord_notes(S.h.prog[bar], (cx > 0.5f ? S.h.sevenths : 0), 67, c);
  n = chord_mood(ly, S.h.prog[bar], n, 67, c);
  int span = cx > 0.55f ? 2 : 1, rate = dn > 0.5f ? 1 : f->ps;
  int mode = (int)(ly->seed % 3), total = n * span, idx = 0, dir = 1;
  for (int s = 0; s < W; s += rate) {
    int k;
    if (mode == 2) k = of_ri(r, total);
    else { k = idx; idx += dir; if (idx >= total) { if (mode == 1) { dir = -1; idx = total - 2; } else idx = 0; } if (idx < 0) { dir = 1; idx = 1; } }
    if (k < 0) k = 0;
    if (f->kind[s] == 2 && mode != 2) { idx = 1; dir = 1; k = 0; }   /* each beat from the chord's root: the arpeggio keeps the bar's shape */
    step_set(&b[s], c[k % n] + 12 * (k / n), (int)(70 + 35 * e) - (f->kind[s] == 2 ? 0 : 15), rate * 3);
  }
}

/* the lead: a two-bar motif on the frame, again (fitted), then an answer that lands on the last beat */
static void fg_lead_motif(of_layer *ly, int bar0, uint32_t *r, const of_frame *f)
{
  float dn = ly->feel[F_DENSITY], e = ly->feel[F_ENERGY];
  int W = f->W, pos = 4 + of_ri(r, 3), lb = f->at[f->nb - 1];
  for (int bb = 0; bb < 2; bb++) {
    int bar = bar0 + bb;
    of_step *b = &ly->part[bar * W];
    int deg = S.h.prog[bar], last = -1;
    cs_begin(bar);
    for (int s = 0; s < W; s++) {
      float p = f->kind[s] == 2 ? 0.55f : f->kind[s] == 1 ? 0.35f : 0.12f;
      p *= 0.5f + dn;
      if (bb == 1 && s >= lb) p *= 0.3f;
      if (of_rf(r) >= p) continue;
      int step = of_ri(r, 5) - 2; if (step == 0) step = of_ri(r, 2) ? 1 : -1;
      pos += step; if (pos < 2) pos = 3; if (pos > 11) pos = 9;
      int note = sc_note(pos, 4);
      if (f->kind[s] == 2 && !is_chord_tone(note, deg)) { pos++; note = sc_note(pos, 4); if (!is_chord_tone(note, deg)) { pos -= 2; note = sc_note(pos, 4); } }
      if (last >= 0) { of_step *pl = &b[last]; if (!pl->hand) pl->len = (uint8_t)fr_len(s - last); }
      step_set(&b[s], note, (int)(78 + 35 * e) - (f->kind[s] == 2 ? 0 : 12), 6);
      last = s;
    }
    if (last >= 0 && !b[last].hand) b[last].len = (uint8_t)fr_len(W - last);
  }
  cs_end();
}
static void fg_fit(of_step *dst, int s, int deg, const of_frame *f)   /* a copied note: in this bar's scale, on the beat a chord tone */
{
  if (dst->n && f->kind[s] != 2 && !in_bar_scale(dst->note[0])) {
    int up = dst->note[0] + 1, dn = dst->note[0] - 1;
    while (!in_bar_scale(up) && up < dst->note[0] + 3) up++;
    while (!in_bar_scale(dn) && dn > dst->note[0] - 3) dn--;
    dst->note[0] = (uint8_t)(up - dst->note[0] <= dst->note[0] - dn ? up : dn);
  }
  if (dst->n && f->kind[s] == 2 && !is_chord_tone(dst->note[0], deg)) {
    int up = dst->note[0] + 1, dn = dst->note[0] - 1;
    while (!is_chord_tone(up, deg) && up < dst->note[0] + 5) up++;
    while (!is_chord_tone(dn, deg) && dn > dst->note[0] - 5) dn--;
    dst->note[0] = (uint8_t)(up - dst->note[0] <= dst->note[0] - dn ? up : dn);
  }
}
static void fg_lead_block(of_layer *ly, int b0, uint32_t *r, const of_frame *f)
{
  int W = f->W, P = f->ps, lb = f->at[f->nb - 1];
  for (int bar = b0; bar < b0 + 4; bar++) fr_clear(ly, bar, W);
  fg_lead_motif(ly, b0, r, f);
  int d2 = S.h.prog[b0 + 2];
  cs_begin(b0 + 2);
  for (int s = 0; s < W; s++) {
    of_step *src = &ly->part[b0 * W + s], *dst = &ly->part[(b0 + 2) * W + s];
    if (dst->hand) continue;
    *dst = *src; dst->hand = 0;
    fg_fit(dst, s, d2, f);
  }
  uint32_t r2 = *r ^ 0x5bd1e995u ^ (uint32_t)b0;
  fr_clear(ly, b0 + 3, W);
  of_step *b = &ly->part[(b0 + 3) * W];
  int deg = S.h.prog[b0 + 3], pos = 5;
  cs_begin(b0 + 3);
  for (int s = 0; s < lb; s += P) if (of_rf(&r2) < 0.3f + ly->feel[F_DENSITY] * 0.4f) { pos += of_ri(&r2, 3) - 1; step_set(&b[s], sc_note(pos, 4), 85, P * 4 - 1); }
  step_set(&b[lb], sc_note(deg, 5) - 12 >= 60 ? sc_note(deg, 4) : sc_note(deg, 5), 92, fr_len(W - lb) - 1);
  for (int bar = b0; bar < b0 + 4; bar++) {              /* a chord from outside the key: the lead keeps to its tones */
    if (!S.hx[bar % OF_MAXBARS]) continue;
    cs_begin(bar);
    int dg = S.h.prog[bar];
    for (int s = 0; s < W; s++) {
      of_step *st = &ly->part[bar * W + s];
      if (!st->n || st->hand || is_chord_tone(st->note[0], dg)) continue;
      int up = st->note[0] + 1, dn = st->note[0] - 1;
      while (!is_chord_tone(up, dg) && up < st->note[0] + 5) up++;
      while (!is_chord_tone(dn, dg) && dn > st->note[0] - 5) dn--;
      st->note[0] = (uint8_t)(up - st->note[0] <= st->note[0] - dn ? up : dn);
    }
  }
  cs_end();
}

static void fg_bar(int li, int bar, uint32_t *r, const of_frame *f)
{
  of_layer *ly = &S.L[li];
  if ((bar + 1) * f->W > RT_STEPS_MAX) return;
  int L = ly->role == R_DRUMS || ly->role == R_PERC ? OF_BARS : prog_len(&S.h);
  fr_clear(ly, bar, f->W);
  cs_begin(bar);
  switch (ly->role) {
  case R_DRUMS: fg_drums(ly, bar, L, r, f); break;
  case R_PERC: fg_perc(ly, bar, r, f); break;
  case R_BASS: fg_bass(ly, bar, r, f); break;
  case R_CHORDS: fg_chords(ly, bar, r, f); break;
  case R_PAD: fg_pad(ly, bar, r, f); break;
  case R_TEXTURE: fg_texture(ly, bar, r, f); break;
  case R_PLUCK: fg_pluck(ly, bar, r, f); break;
  default: break;
  }
  cs_end();
}
static void fg_layer(int li, const of_frame *f)
{
  of_layer *ly = &S.L[li];
  uint32_t r = ly->seed * 2654435761u + S.seed + S.cycles * 97u + ly->var * 0x27D4EB2Fu;   /* VARIATION */
  if (ly->role == R_TAKE || ly->role == R_INPUT || ly->role == R_AUDIO) return;
  int L = ly->role == R_DRUMS || ly->role == R_PERC ? OF_BARS : prog_len(&S.h), mb = rt_maxbars(f->W);
  if (L > mb) L = mb;
  if (ly->role == R_LEAD) { for (int b0 = 0; b0 + 4 <= L; b0 += 4) fg_lead_block(ly, b0, &r, f); }
  else for (int bar = 0; bar < L; bar++) fg_bar(li, bar, &r, f);
  ly->bars = (uint8_t)L;
}

/* a layer on a grid the composer doesn't write in (1/8, 1/32, QUINT; triplets in 6/8, 12/8, 7/8): written on the
 * METER's sixteenths, moved onto its own grid where its steps fall in time; what you set by hand, and the bars not
 * written, stay as they were */
static of_layer gr_keep;
static int gr_classic(const of_layer *ly) { return (ly->rate % RT_COUNT) == RT_16 && g_bl == OF_STEPS; }   /* 4/4 in sixteenths */
static void gr_begin(of_layer *ly) { gr_keep = *ly; rt_convert(ly, RT_16); }
static void gr_end(of_layer *ly, int rt, int b0, int b1)
{
  rt_convert(ly, rt);
  int spb = rt_spb(rt), nb = ly->bars ? ly->bars : OF_BARS, ob = gr_keep.bars ? gr_keep.bars : OF_BARS;
  for (int b = 0; b < nb && b * spb < RT_STEPS_MAX; b++) for (int j = 0; j < spb && b * spb + j < RT_STEPS_MAX; j++) {
    int s = b * spb + j;
    const of_step *o = &gr_keep.part[s];
    if (b < ob && (b < b0 || b >= b1 || (o->hand && o->n))) ly->part[s] = *o;
  }
}
/* a bar of a layer, or the whole layer: 4/4 sixteenths as ever; another METER or triplets on the frame (above) */
/* VOICES (22 Nov): a lead set to CHORDS is written as chords – GENERATE writes what the lane plays */
static int gen_as(int li) { of_layer *ly = &S.L[li]; if (ly->role == R_LEAD && ly->voices == 1) { ly->role = R_CHORDS; return 1; } return 0; }
static void gen_back(int li, int was) { if (was) S.L[li].role = R_LEAD; }
static void gen_bar_w(int li, int bar, uint32_t *r);
static void gen_bar(int li, int bar, uint32_t *r) { int w = gen_as(li); gen_bar_w(li, bar, r); gen_back(li, w); }
static void gen_bar_w(int li, int bar, uint32_t *r)
{
  of_layer *ly = &S.L[li]; int rt = ly->rate % RT_COUNT;
  of_frame f;
  if (ly->comp == LC_ANSWER) return;                     /* (ANSWERS: its notes are what it heard) */
  if (gr_classic(ly)) { gen_bar16(li, bar, r); return; }
  if (fr_make(rt, &f)) { fg_bar(li, bar, r, &f); return; }
  gr_begin(ly);
  if (g_bl == OF_STEPS) gen_bar16(li, bar, r); else { fr_make(RT_16, &f); fg_bar(li, bar, r, &f); }
  gr_end(ly, rt, bar, bar + 1);
}
#include "of_band.h"
static void gen_layer_w(int li);
/* SLICES (2 Dec): the slices where they were in the loop, kept as the player's; a short loop repeats to fill the bars */
static void slice_lay(int li, int k, int lb)
{
  of_layer *ly = &S.L[li]; const of_kit *kt = &KIT[k];
  int bars = lb <= 4 ? 4 : lb <= 8 ? 8 : 16;
  ly->bars = (uint8_t)bars;
  memset(ly->part, 0, sizeof ly->part);
  for (int rep = 0; rep * lb < bars; rep++) for (int i = 0; i < kt->n; i++) {
    int st = rep * lb * OF_STEPS + kt->e[i].step;
    if (st >= bars * OF_STEPS) continue;
    of_step *sp = &ly->part[st];
    sp->n = 1; sp->note[0] = (uint8_t)(36 + i); sp->vel = 100; sp->len = 8; sp->hand = 1;
  }
}
/* GENERATE on SLICES (2 Dec): the loop chopped anew, as a producer would – the rhythm of the hits kept, bar 1's downbeat
   its own slice; the others shuffled; with BUSY (DENSITY) a stutter at a bar's end and extra hits between. Each bar new. */
static void slice_gen(int li)
{
  of_layer *ly = &S.L[li]; uint32_t k = ly->patch.p.sm.smp;
  if (k >= kit_n || KIT[k].n < 2) return;
  const of_kit *kt = &KIT[k]; int n = kt->n, last = 0;
  for (int i = 0; i < n; i++) if (kt->e[i].step > last) last = kt->e[i].step;
  int lsteps = OF_STEPS; while (lsteps <= last && lsteps < 16 * OF_STEPS) lsteps *= 2;   /* the loop: its bars */
  int on[16 * OF_STEPS] = { 0 };
  for (int i = 0; i < n; i++) on[kt->e[i].step] = i + 1;
  float busy = ly->feel[F_DENSITY];
  uint32_t r = ly->seed * 2654435761u + 0x51C3u;
  int total = ly->bars * OF_STEPS; if (total > RT_STEPS_MAX) total = RT_STEPS_MAX;
  memset(ly->part, 0, sizeof ly->part);
  for (int st = 0; st < total; st++) {
    int ls = st % lsteps, bs = st % OF_STEPS, sl = -1;
    if (on[ls]) sl = (ls == 0 || (bs == 0 && of_rf(&r) < 0.7f)) ? on[ls] - 1 : of_ri(&r, n);   /* the downbeats mostly their own */
    else if (busy > 0.55f && (bs & 1) == 0 && of_rf(&r) < (busy - 0.55f) * 0.5f) sl = of_ri(&r, n);   /* busy: hits between */
    if (sl < 0) continue;
    of_step *sp = &ly->part[st]; sp->n = 1; sp->note[0] = (uint8_t)(36 + sl); sp->vel = 100; sp->len = 8; sp->hand = 1;
  }
  for (int b = 0; b * OF_STEPS < total; b++) {           /* the stutter: the bar's last beat, one slice again and again */
    if (of_rf(&r) >= 0.10f + 0.75f * busy) continue;
    int s0 = b * OF_STEPS + OF_STEPS - 4, sl = of_ri(&r, n), steps = busy > 0.7f ? 4 : 2;
    for (int i = 0; i < 4; i++) { of_step *sp = &ly->part[s0 + i]; sp->n = 0; }
    for (int i = 0; i < 4; i += 4 / steps) { of_step *sp = &ly->part[s0 + i]; sp->n = 1; sp->note[0] = (uint8_t)(36 + sl); sp->vel = (uint8_t)(100 - i * 6); sp->len = 4; sp->hand = 1; }
  }
}
static void gen_layer(int li) { int w = gen_as(li); gen_layer_w(li); band_fit_one(li); gen_back(li, w); }   /* written, then fitted to the band (of_band.h) */
static void gen_layer_w(int li)
{
  of_layer *ly = &S.L[li]; int rt = ly->rate % RT_COUNT;
  of_frame f;
  if (ly->role == R_TAKE && ly->engine == E_SAMPLE && ly->patch.p.sm.mode == SM_SLICE) { slice_gen(li); return; }   /* SLICES: chopped anew */
  if (ly->role == R_TAKE || ly->role == R_INPUT || ly->role == R_AUDIO || ly->comp == LC_ANSWER) return;   /* (ANSWERS: what it heard) */
  if (ly->role == R_PAD && !ly->tie_set) { ly->tie = (uint8_t)((ly->seed >> 9) % 100 < (amb() ? 90u : 60u)); ly->tie_set = 1; }   /* TIE: a pad often
                                                            holds the notes chords share – chosen once; after that it stays (yours or this) */
  if (gr_classic(ly)) { gen_layer16(li); return; }
  if (fr_make(rt, &f)) { fg_layer(li, &f); return; }
  gr_begin(ly);
  if (g_bl == OF_STEPS) gen_layer16(li); else { fr_make(RT_16, &f); fg_layer(li, &f); }
  gr_end(ly, rt, 0, OF_MAXBARS);
}

/* the styles that swing in threes now and then get a layer on triplets: the percussion of jazz, big band, lo-fi and
 * latin on eighth triplets, a lead or pluck of drum'n'bass on sixteenth triplets */
static void comp_grids(uint32_t *r)
{
  int t = S.style;
  for (int i = 0; i < OF_LAYERS; i++) S.L[i].rate = RT_16;
  for (int i = 0; i < OF_LAYERS; i++) {
    int ro = S.L[i].role;
    if (ro == R_PERC && (t == ST_JAZZ || t == ST_BIGBAND || t == ST_LOFI) && of_rf(r) < 0.5f) S.L[i].rate = RT_8T;
    else if (ro == R_PERC && t == ST_LATIN && of_rf(r) < 0.3f) S.L[i].rate = RT_8T;
    else if ((ro == R_PLUCK || ro == R_LEAD) && t == ST_DNB && of_rf(r) < 0.25f) S.L[i].rate = RT_16T;
  }
}

/* ---- a fresh session ------------------------------------------------------------------------------------------ */
/* AMBIENT picks only the smooth ones: soft pads, drones, air, soft keys, a soft kit (no bells) */
static const char *const AMB_SOUNDS[] = { "HALO PAD", "DEEP DRONE", "CLOUD PAD", "SOFT PAD", "WARM PAD", "GLASS PAD",
  "FM PAD", "CHOIR", "BREATH", "AIR", "DRIFT", "REEL CHOIR", "REEL STRINGS", "REEL FLUTE", "VIBES", "KALIMBA", "HARP",
  "PAN FLUTE", "SOFT LEAD", "FLUTE", "SUB BASS", "WARM KEYS", "E PIANO", "SOFT KIT", 0 };
static int amb_sound(int i) { for (int k = 0; AMB_SOUNDS[k]; k++) if (!strcmp(PRESET[i].name, AMB_SOUNDS[k])) return 1; return 0; }
/* a sound for lane li's role – not one a lane before it already has (two lanes, two sounds; a kit may be shared) */
static int pick_used(int i, int li) { for (int j = 0; j < li; j++) if (S.L[j].role && S.L[j].role != R_DRUMS && S.L[j].role != R_PERC && S.L[j].preset == i) return 1; return 0; }
static int nm_has(const char *s, const char *w)        /* (no strstr here: the word w in s) */
{
  for (; *s; s++) { const char *a = s, *b = w; while (*a && *b && *a == *b) { a++; b++; } if (!*b) return 1; }
  return 0;
}
/* (3 Dec) warm before harsh, by a large factor: a warm sound six times as likely as another, a harsh one far less */
static float snd_warmth(int i)
{
  static const char *const WARM[] = { "WARM", "SOFT", "ROUND", "SUB ", "DEEP", "HALO", "CLOUD", "AIR", "CHOIR", "BREATH", "PIANO",
    "NYLON", "HARP", "MARIMBA", "VIBES", "KALIMBA", "FLUTE", "ORGAN", "STRING", "DRIFT", "MALLET", "CELESTA", "CLEAN GUITAR",
    "SWEEP PAD", "LOUNGE", "FEATHER", "BRUSHES", "SESSION", "LO-FI", "PICK BASS", "CS BRASS", "REEL", 0 };
  static const char *const HARSH[] = { "BRIGHT", "SYNC", "VOWEL", "WOBBLE", "DIRTY", "DIGI", "PPG", "GLASS STAB", "GLASS DUST",
    "DIST", "LEAD GUITAR", "SQUARE", "FM BRASS", "METAL", "SCRATCH", "POLY STAB", 0 };
  if (i < 0 || i >= N_PRESET) return 1.0f;
  const char *nm = PRESET[i].name;
  for (int k = 0; HARSH[k]; k++) if (nm_has(nm, HARSH[k])) return 0.15f;
  for (int k = 0; WARM[k]; k++) if (nm_has(nm, WARM[k])) return 6.0f;
  return 1.0f;
}
static int pick_preset(int role, uint32_t *r, int li)
{
  int cand[N_PRESET], n = 0, kit = role == R_DRUMS || role == R_PERC;
  for (int pass = 0; pass < 2 && !n; pass++) {          /* (all taken: a sound twice after all) */
    if (amb()) for (int i = 0; i < N_PRESET; i++) if ((PRESET[i].roles & RB(role)) && amb_sound(i) && !snd_bell(i) && (pass || kit || !pick_used(i, li))) cand[n++] = i;
    if (!n) for (int i = 0; i < N_PRESET; i++) if ((PRESET[i].roles & RB(role)) && !(PRESET[i].roles & (RB_INIT | RB_STYLE)) && !snd_bell(i) && (pass || kit || !pick_used(i, li))) cand[n++] = i;
  }
  if (!n) return 0;
  float tot = 0.0f; for (int k = 0; k < n; k++) tot += snd_warmth(cand[k]);
  float x = of_rf(r) * tot;
  for (int k = 0; k < n; k++) { x -= snd_warmth(cand[k]); if (x <= 0.0f) return cand[k]; }
  return cand[n - 1];
}

static void layer_setup(int li, int role, uint32_t *r, const float *base)
{
  of_layer *ly = &S.L[li];
  memset(ly, 0, sizeof *ly);
  ly->role = (uint8_t)role;
  ly->bars = OF_BARS;
  ly->preset = (uint8_t)pick_preset(role, r, li);
  ly->patch = PRESET[ly->preset].patch;
  ly->engine = ly->patch.engine;
  ly->seed = of_rng(r);
  for (int f = 0; f < F_COUNT; f++) ly->feel[f] = vd_clamp(base[f] + (of_rf(r) - 0.5f) * 0.2f, 0.0f, 1.0f);
  if (role != R_DRUMS && role != R_PERC) ly->feel[F_SWING] *= 0.6f;
  ly->swing8 = S.dstyle == DS_SWING;
  static const float LEVEL[R_COUNT] = { 0, 0.82f, 0.74f, 0.55f, 0.48f, 0.70f, 0.46f, 0.45f, 0.24f, 0.62f, 0.70f, 0.66f };   /* (LEAD 0.58 -> 0.70, 4 Dec: +3.3 dB, the melody on top; SFX 0.36 -> 0.24, 15 Dec: a whisper of ambience, -7 dB) */
  static const float REV[R_COUNT]   = { 0, 0.06f, 0.00f, 0.22f, 0.40f, 0.25f, 0.28f, 0.10f, 0.55f, 0.25f, 0.15f, 0.18f };
  static const float PUMP[R_COUNT]  = { 0, 0.00f, 0.30f, 0.35f, 0.45f, 0.15f, 0.25f, 0.00f, 0.40f, 0.10f, 0.00f, 0.10f };
  static const float WIDTH[R_COUNT] = { 0, 0.00f, 0.00f, 0.55f, 0.85f, 0.25f, 0.45f, 0.20f, 0.90f, 0.20f, 0.00f, 0.15f };
  static const float DLY[R_COUNT]   = { 0, 0.00f, 0.00f, 0.10f, 0.08f, 0.22f, 0.26f, 0.06f, 0.15f, 0.18f, 0.10f, 0.10f };
  /* (6 Dec) HUMANIZE a little: the hands' touch on what the composer writes – not on a pad's or an SFX's long notes, least on the beat's backbone */
  static const uint8_t HUM[R_COUNT] = { 0, 10, 10, 15, 0, 20, 15, 15, 0, 0, 0, 0 };
  ly->level = LEVEL[role]; ly->rev = REV[role]; ly->pump = PUMP[role]; ly->width = WIDTH[role]; ly->dly = DLY[role]; ly->hum = HUM[role];
  /* places: drums and bass in the middle, the rest spread */
  ly->pan = (role == R_DRUMS || role == R_BASS) ? 0.0f : (of_rf(r) - 0.5f) * 1.1f;
  /* Siren Space, by role: the rhythm close and in the middle, the harmony wider and further, the air above and moving */
  ly->sp_az = ly->pan * 90.0f;
  { static const float DIST[R_COUNT] = { 0, 0.15f, 0.10f, 0.35f, 0.60f, 0.25f, 0.40f, 0.40f, 0.70f, 0.30f, 0.20f, 0.30f };
    static const float HGT[R_COUNT]  = { 0, 0.0f, -0.1f, 0.0f, 0.2f, 0.1f, 0.1f, 0.15f, 0.4f, 0.0f, 0.0f, 0.0f };
    ly->sp_dist = DIST[role % R_COUNT]; ly->sp_h = HGT[role % R_COUNT]; ly->sp_depth = 0.5f; ly->sp_bars = 3;
    ly->sp_move = role == R_TEXTURE ? MV_ORBIT : (role == R_PAD || role == R_PERC) ? MV_SWAY : MV_STILL;
    if (role == R_PERC) ly->sp_bars = 1; }
}

static void comp_new(uint32_t seed)
{
  memset(&S, 0, sizeof S);
  S.seed = seed;
  uint32_t r = seed * 747796405u + 2891336453u;
  float base[F_COUNT];
  base[F_ENERGY] = 0.30f + 0.5f * of_rf(&r);
  base[F_DENSITY] = 0.30f + 0.45f * of_rf(&r);
  base[F_SWING] = of_rf(&r) < 0.4f ? 0.15f + 0.3f * of_rf(&r) : 0.0f;
  base[F_GROOVE] = 0.4f + 0.2f * of_rf(&r);
  base[F_BRIGHT] = 0.35f + 0.35f * of_rf(&r);
  base[F_MOOD] = SET.mood < 0 ? of_rf(&r) : SET.mood ? 0.65f + 0.35f * of_rf(&r) : 0.35f * of_rf(&r);
  base[F_COMPLEX] = 0.25f + 0.5f * of_rf(&r);

  /* harmony */
  S.h.root = (uint8_t)(SET.key >= 0 && SET.key < 12 ? SET.key : of_ri(&r, 12));
  static const uint8_t BRIGHTS[] = { S_IONIAN, S_LYDIAN, S_MIXOLYDIAN }, DARKS[] = { S_AEOLIAN, S_DORIAN, S_PHRYGIAN, S_HARMMINOR },
                       MIDS[] = { S_DORIAN, S_MIXOLYDIAN, S_AEOLIAN, S_IONIAN };
  S.h.scale = base[F_MOOD] > 0.62f ? BRIGHTS[of_ri(&r, 3)] : base[F_MOOD] < 0.38f ? DARKS[of_ri(&r, 4)] : MIDS[of_ri(&r, 4)];
  if (SET.all_scales && of_rf(&r) < 0.35f) {           /* the rarer colours, when asked for */
    static const uint8_t RB_[] = { S_HARMMAJOR, S_MELMINOR, S_LYDIAN }, RD_[] = { S_PHRYGDOM, S_HUNGMINOR, S_DBLHARM, S_LOCRIAN };
    S.h.scale = base[F_MOOD] > 0.5f ? RB_[of_ri(&r, 3)] : RD_[of_ri(&r, 4)];
  }
  { float c = of_rf(&r); S.hcolour = hc_set(c < 0.6f ? 0 : 15 + of_ri(&r, 4) * 5); S.htags = 0xFF; }   /* a random groove: the key's own, or now and then a chord from outside */
  S.style = ST_SURPRISE;                                   /* (a random groove: no style of its own) */
  S.h.style1 = 255; S.h.comp = (uint8_t)(1 + (seed >> 7) % 255u);
  if (S.composer == CM_OFF) S.composer = CM_EVOLVES;      /* (MANUAL switched it off: a composed groove has it on again) */
  { float x = of_rf(&r); int mt = x < 0.80f ? MT_44 : x < 0.86f ? MT_34 : x < 0.91f ? MT_68 : x < 0.95f ? MT_128 : x < 0.98f ? MT_54 : MT_78;   /* METER: mostly 4/4 */
    S.meter = (uint8_t)mt; g_meter = mt; g_bl = MT_BL[mt]; }
  prog_roll(&r, S.h.prog, 0, S.hx, S.hq); S.h.plen = OF_BARS; S.h.user = 0;
  S.h.sevenths = base[F_COMPLEX] > 0.45f;                 /* (7THS at most: the ninths and up are yours to turn on) */
  {
    int lo = SET.tempo_min, hi = SET.tempo_max;
    if (lo < 40) lo = 40;
    if (hi > 240) hi = 240;
    if (hi < lo) hi = lo;
    float t = vd_clamp(base[F_ENERGY] + (of_rf(&r) - 0.5f) * 0.25f, 0.0f, 1.0f);
    S.h.bpm = (float)(int)(lo + (hi - lo) * t + 0.5f);
  }

  /* the band: always drums, bass and a lead, harmony, then a few more */
  int roles[OF_LAYERS], n = 0;
  roles[n++] = R_DRUMS; roles[n++] = R_BASS;
  if (of_rf(&r) < 0.75f) roles[n++] = R_CHORDS;
  if (n < 3 || of_rf(&r) < 0.6f) roles[n++] = R_PAD;
  of_rf(&r); roles[n++] = R_LEAD;                        /* (always a LEAD, 22 Nov; the draw kept: the rest rolls as before) */
  if (of_rf(&r) < 0.6f) roles[n++] = R_PLUCK;
  if (of_rf(&r) < 0.5f) roles[n++] = R_PERC;
  if (of_rf(&r) < 0.4f) roles[n++] = R_TEXTURE;
  for (int i = 0; i < n; i++) layer_setup(i, roles[i], &r, base);
  comp_grids(&r);
  for (int i = 0; i < n; i++) gen_layer(i);
}

/* ---- evolution: called at the end of every 4-bar cycle -------------------------------------------------------- */
static void comp_evolve(void)
{
  S.cycles++;
  uint32_t r = S.seed ^ (S.cycles * 0x9E3779B9u);
  /* every 4 cycles, sometimes a new progression for the harmony */
  int new_prog = S.form == 0 && !S.h.user && (S.cycles % 4 == 0) && of_rf(&r) < 0.35f;   /* a song's chords are its sections'; yours stay */
  if (new_prog) { uint8_t was[OF_BARS]; memcpy(was, S.h.prog, OF_BARS); memset(S.hx, 0, sizeof S.hx); memset(S.hq, 0, sizeof S.hq); prog_roll(&r, S.h.prog, was, S.hx, S.hq); prog_fit(); }
  for (int li = 0; li < OF_LAYERS; li++) {
    of_layer *ly = &S.L[li];
    if (ly->role == R_NONE || ly->role == R_TAKE || ly->role == R_INPUT || ly->role == R_AUDIO) continue;
    if (ly->comp != LC_AUTO) continue;                    /* ON REQUEST: only WRITE writes it; ANSWERS: what it hears */
    if (new_prog && ly->role != R_DRUMS && ly->role != R_PERC) { gen_layer(li); continue; }
    if (of_rf(&r) < 0.3f) {
      if (ly->role == R_LEAD) { ly->seed = of_rng(&r); gen_layer(li); }
      else { uint32_t r2 = of_rng(&r); gen_bar(li, of_ri(&r, ly->role == R_DRUMS || ly->role == R_PERC ? OF_BARS : prog_len(&S.h)), &r2); }
    }
  }
}

#endif
