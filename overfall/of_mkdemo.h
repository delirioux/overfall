/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the demo's maker (never in a release): composes the demo song with the firmware's own composer, the parts
 * one after the other (NEW SONG's template: style, key, scale, tempo, METER), each dressed (PUMP, pedals, ARP, LFO,
 * Siren Space), caught on a pad, chained into a song with SEGUEs, and EXPORTs it as a song file.
 * It is built in only when overfall/of_mkdemo_on.h exists (not in the repository):
 *   touch overfall/of_mkdemo_on.h && sh tools/build.sh   (then wasmtest, with a writable media source; see songs/README.md)
 */
#ifndef OF_MKDEMO_H
#define OF_MKDEMO_H

enum { MX_NONE, MX_AMBIENT, MX_HOUSE, MX_TRANCE, MX_TECH, MX_JAZZ, MX_BOSSA, MX_COSMIC, MX_POP, MX_POPUP, MX_JARRE, MX_VANGELIS, MX_DNB, MX_DISCO, MX_METAL, MX_LOFI };
typedef struct { uint8_t st; int8_t key; uint8_t scale, meter; float bpm; int8_t sev; float swing; uint8_t bars, reps, dress; } mk_part;
static const mk_part MK[] = {
  { ST_COSMIC,    1, S_LYDIAN,     MT_54, 100, -1, -1.0f,  8, 2, MX_COSMIC },    /* 0 C#, the opening (25 Nov: the best part): 5/4, FLANGER */
  { ST_COSMIC,    9, S_AEOLIAN,    MT_44, 116, -1, -1.0f,  8, 2, MX_JARRE },     /* 1 A,  Jarre's: the sequencer running, a phased string machine, a rhythm box */
  { ST_DOWNTEMPO, 2, S_DORIAN,     MT_44,  88, -1, -1.0f,  8, 1, MX_AMBIENT },   /* 2 D,  DOWNTEMPO's own smooth band (23 Nov) */
  { ST_HOUSE,     9, S_DORIAN,     MT_44, 124, -1, -1.0f,  8, 2, MX_HOUSE },     /* 3 A,  PUMP, the filter breathing, a melody on top */
  { ST_TRANCE,    4, S_AEOLIAN,    MT_44, 138, -1, -1.0f,  8, 2, MX_TRANCE },    /* 4 E,  ARP, CHORUS */
  { ST_TECHHOUSE, 5, S_PHRYGIAN,   MT_78, 126, -1, -1.0f,  8, 2, MX_TECH },      /* 5 F,  7/8, DRIVE, CRUSH */
  { ST_DISCO,    10, S_DORIAN,     MT_44, 118, -1, -1.0f,  8, 2, MX_DISCO },     /* 6 Bb, FRENCH DISCO: the filtered loop, pumping (27 Nov: for JAZZ) */
  { ST_LOFI,      7, S_DORIAN,     MT_44,  86, -1, -1.0f,  8, 2, MX_LOFI },      /* 7 G,  LO-FI (27 Nov: for BOSSA NOVA) – 86, half the DRUM & BASS after it */
  { ST_DNB,       6, S_AEOLIAN,    MT_44, 172, -1, -1.0f,  8, 2, MX_DNB },       /* 8 F#, DRUM & BASS (25 Nov, for the ballad): high energy before the finale, a SYNC LEAD on top */
  { ST_80S,       0, S_IONIAN,     MT_44, 118, -1, -1.0f,  8, 1, MX_POP },       /* 9 C,  80s pop, then a tone up (its own pad) */
  { ST_NUMETAL,   2, S_AEOLIAN,    MT_44, 100, -1, -1.0f,  8, 2, MX_NONE },      /* 10 D, NU-METAL (27 Nov: the first one kept – then COSMIC SYNTH's second part, the way out) */
};
#define MK_N ((int)(sizeof MK / sizeof MK[0]))
/* the song: the parts' pads in order (MK_N: the finale a tone up), then SEGUEs out of these parts */
static const uint8_t MK_SONG[] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1 };   /* (27 Nov: JARRE's part after NU-METAL) */   /* (pads: a part's, MX_POP's key change the pad after it) */
static const uint8_t MK_SEGUE_FROM[] = { 4 };              /* (27 Nov: TECH HOUSE into FRENCH DISCO only) */             /* (the slots, the last first: a SEGUE moves the ones after it; two pads each – 12 pads + 2 XFADEs = PT_N) */
/* a part's pad: its index, one more after MX_POP (whose key change takes the pad after its own); a pad's part (-1: the key change) */
static int mk_pad(int i) { int p = i; for (int k = 0; k < i; k++) if (MK[k].dress == MX_POP) p++; return p; }
static int mk_part_of(int pad) { for (int i = 0; i < MK_N; i++) if (mk_pad(i) == pad) return i; return -1; }

static int mk_step = -1, mk_part_i;
static uint64_t mk_at;
static void mk_log(const char *a, int n) { char t[64], b[12]; int k = 0; for (; *a && k < 40; a++) t[k++] = *a; if (n >= 0) { vg_itoa(n, b); t[k++] = ' '; for (const char *q = b; *q; q++) t[k++] = *q; } t[k] = 0; vibe_log(t); }
static int mk_pre(const char *s, const char *w) { while (*w) if (*s++ != *w++) return 0; return 1; }
static int mk_lane(int role) { for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] == role) return l; return -1; }
static int mk_lane_n(int role, int n) { for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] == role && n-- == 0) return l; return -1; }
static int mk_lane2(int r1, int r2) { int l = mk_lane(r1); return l >= 0 ? l : mk_lane(r2); }
static void mk_pedal(int l, int i, int type, float a, float b, float c, float mix)
{
  if (l < 0) return;
  if (i == 0) cmd_send(C_TB_CLEAR, (uint8_t)l, 0, 0, 0.0f);
  cmd_send(C_TB_PUT, (uint8_t)l, (uint8_t)i, (uint8_t)(type | 0x80), 0.0f);
  const float v[4] = { a, b, c, mix };
  for (int k = 0; k < 4; k++) cmd_send(C_TB_PARAM, (uint8_t)l, (uint8_t)i, (uint8_t)k, v[k]);
}
/* LFO k of lane l: on a SOUND setting whose name starts with one of the words, in time (sync: LF_SYNC_NAME's index) */
static void mk_lfo_sound(int l, int k, const char *w1, const char *w2, int shape, int sync, float depth)
{
  if (l < 0) return;
  int pids[64], n = lf_targets(l, pids, 64), at = -1;
  for (int i = 0; i < n && at < 0; i++) { const of_par *p = par_of(pids[i]); if (p && (mk_pre(p->name, w1) || (w2 && mk_pre(p->name, w2)))) at = i; }
  if (at < 0) { mk_log("MKDEMO NO LFO TARGET ON LANE", l); return; }
  lf_send(l, k, LF_ON, 1.0f); lf_send(l, k, LF_SHAPE, (float)shape); lf_send(l, k, LF_SYNC, 1.0f);
  lf_send(l, k, LF_RATE, (float)sync); lf_send(l, k, LF_DEPTH, depth);
  lf_dest_set(l, k, 4 + at, pids, n);
}
static void mk_lfo_plain(int l, int k, int dest, int shape, int sync, float depth)
{
  if (l < 0) return;
  lf_send(l, k, LF_ON, 1.0f); lf_send(l, k, LF_SHAPE, (float)shape); lf_send(l, k, LF_SYNC, 1.0f);
  lf_send(l, k, LF_RATE, (float)sync); lf_send(l, k, LF_DEPTH, depth); lf_send(l, k, LF_DEST, (float)dest);
}
static void mk_arp(int l, int mode, int rate, int oct)
{
  if (l < 0) return;
  par_set(&PR_ARP[0].p[0], l, (float)mode); par_set(&PR_ARP[0].p[1], l, (float)rate); par_set(&PR_ARP[0].p[2], l, (float)oct);
}
static void mk_space(int l, int move, int bars, float depth, float dist)
{
  if (l < 0) return;
  sp_set(l, 3, (float)move); sp_set(l, 4, (float)bars); sp_set(l, 5, depth); sp_set(l, 1, dist);
}

static void mk_snd(int l, const char *nm)
{
  if (l < 0) return;
  uint16_t k = wz_find(nm);
  if (k != TP_NONE) cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)k); else mk_log("MKDEMO NO SOUND ON LANE", l);
}
static void mk_dress(int d)
{
  int dr = mk_lane(R_DRUMS), bs = mk_lane(R_BASS), ch = mk_lane(R_CHORDS), pd = mk_lane(R_PAD), ld = mk_lane2(R_LEAD, R_PLUCK), pc = mk_lane(R_PERC);
  (void)dr;
  switch (d) {
  case MX_AMBIENT:
    mk_space(pd >= 0 ? pd : ch, MV_ORBIT, 4, 0.5f, 0.5f);                            /* the pad slowly round you */
    mk_lfo_sound(pd >= 0 ? pd : ch, 0, "CUTOFF", "TONE", LFS_SINE, 6, 0.25f);      /* and gently opening over 4 bars */
    break;
  case MX_HOUSE:
    if (ch >= 0) set_pump(ch, 0.75f);
    if (pd >= 0) set_pump(pd, 0.85f);
    if (bs >= 0) set_pump(bs, 0.35f);
    { int pids[64]; int l = lf_targets(pd, pids, 64) ? pd : ch; mk_lfo_sound(l, 0, "CUTOFF", "TONE", LFS_TRI, 6, 0.6f); }   /* the filter breathing */
    mk_pedal(pd, 0, PD_FILTER, 0.55f, 0.45f, 0.0f, 1.0f);
    mk_space(ld, MV_SWAY, 2, 0.35f, 0.3f); mk_pedal(ld, 0, PD_CHORUS, 0.25f, 0.5f, 0.7f, 0.35f);   /* the melody, a little wide */
    break;
  case MX_TRANCE: {                                       /* (27 Nov: the arp on the pluck, a plain bright lead over it – the arped SYNC lead was too odd) */
    int pl = mk_lane(R_PLUCK);
    mk_snd(pl, "PLUCK"); mk_arp(pl >= 0 ? pl : ch, 0, 3, 2);   /* UP, 1/16, 2 octaves */
    mk_snd(ld, "BRIGHT LEAD"); mk_pedal(ld, 0, PD_CHORUS, 0.25f, 0.5f, 0.7f, 0.35f);
    mk_snd(pd, "HARD PAD SAW");                            /* (27 Nov: the chords' pad a hard saw) */
    mk_pedal(pd, 0, PD_CHORUS, 0.25f, 0.7f, 0.9f, 0.6f);
    if (pd >= 0) set_pump(pd, 0.6f);
    break; }
  case MX_TECH:
    mk_snd(ch, "HARD PLUCK FM");                           /* (27 Nov) */
    mk_pedal(bs, 0, PD_DRIVE, 0.30f, 0.5f, 0.55f, 0.6f);   /* (softer, 23 Nov) */
    mk_pedal(pc, 0, PD_CRUSH, 0.20f, 0.45f, 0.3f, 0.4f);
    if (ch >= 0) set_pump(ch, 0.6f);
    break;
  case MX_JAZZ:
    cmd_send(C_PROG, 0, PO2_SEV, 0, 4.0f);                    /* CHORDS: 13THS */
    { uint16_t k = wz_find("GOSPEL ORGAN"); if (ch >= 0 && k != TP_NONE) cmd_send(C_PRESET, (uint8_t)ch, 0, 0, (float)k); else mk_log("MKDEMO NO ORGAN", ch); }   /* the chords on the GOSPEL ORGAN, its Leslie turning */
    mk_space(ld, MV_SWAY, 2, 0.4f, 0.3f);
    break;
  case MX_BOSSA:
    mk_pedal(ch >= 0 ? ch : ld, 0, PD_TAPE, 0.3f, 0.5f, 0.35f, 1.0f);
    mk_space(pc, MV_SWAY, 1, 0.5f, 0.4f);
    break;
  case MX_COSMIC:
    cmd_send(C_PROG, 0, PO2_SEV, 0, 2.0f);                    /* CHORDS: 9THS */
    mk_pedal(ld >= 0 ? ld : ch, 0, PD_FLANGER, 0.10f, 0.5f, 0.4f, 0.35f);   /* (lighter, 23 Nov) */
    mk_space(pd >= 0 ? pd : ch, MV_FLYBY, 4, 0.9f, 0.5f);
    mk_lfo_plain(ch, 0, LFD_PAN, LFS_SINE, 4, 0.6f);
    break;
  case MX_JARRE: {                                         /* the opening: the sequencer, the phased strings, the rhythm box */
    int pl = mk_lane(R_PLUCK);
    mk_snd(pl, "SEQ SQUARE"); mk_arp(pl, 0, 3, 2);         /* UP, 1/16, 2 octaves: the sequence running */
    mk_space(pl, MV_FLYBY, 4, 0.7f, 0.4f);
    mk_pedal(pd, 0, PD_FLANGER, 0.06f, 0.8f, 0.35f, 0.55f);  /* the string machine slowly phasing */
    mk_lfo_sound(bs, 0, "CUTOFF", "TONE", LFS_SINE, 6, 0.5f);   /* the bass sequence's filter sweeping */
    mk_snd(ld, "SYNC LEAD"); mk_space(ld, MV_SWAY, 2, 0.4f, 0.3f);
    break; }
  case MX_VANGELIS: {                                      /* on NU-METAL BALLAD's band: a grand, big drums, swelling brass, a choir, a lead */
    int pl = mk_lane(R_PLUCK), c2 = mk_lane_n(R_CHORDS, 1);
    mk_snd(dr, "SESSION DRUMS"); mk_space(dr, MV_STILL, 1, 0.0f, 0.6f);   /* (far: a big room) */
    mk_snd(bs, "SUB BASS");
    mk_snd(pl, "BRIGHT LEAD"); mk_space(pl, MV_SWAY, 4, 0.3f, 0.35f);
    mk_pedal(pl, 0, PD_CHORUS, 0.2f, 0.5f, 0.6f, 0.35f);
    mk_snd(c2, "REEL CHOIR"); mk_space(c2, MV_ORBIT, 8, 0.5f, 0.6f);
    mk_snd(pd, "CS BRASS");
    mk_lfo_sound(pd, 0, "CUTOFF", "TONE", LFS_SINE, 6, 0.45f);   /* the brass opening and closing over the bars */
    mk_space(pd, MV_ORBIT, 8, 0.6f, 0.7f);
    mk_pedal(pd, 0, PD_CHORUS, 0.15f, 0.6f, 0.7f, 0.45f);
    break; }
  case MX_DNB:                                             /* the pad pumping, the lead wide and flying */
    mk_snd(ch, "E PIANO");                                 /* (27 Nov: liquid keys – COLD KEYS DIGI was too odd) */
    if (pd >= 0) set_pump(pd, 0.7f);
    mk_space(ld, MV_FLYBY, 2, 0.5f, 0.3f); mk_pedal(ld, 0, PD_CHORUS, 0.25f, 0.5f, 0.7f, 0.35f);
    mk_pedal(bs, 0, PD_DRIVE, 0.25f, 0.5f, 0.5f, 0.4f);
    break;
  case MX_LOFI:                                            /* the chords on SILK STRINGS through worn TAPE, the drone slowly round you */
    mk_snd(ch, "SILK STRINGS");
    mk_pedal(ch >= 0 ? ch : ld, 0, PD_TAPE, 0.35f, 0.5f, 0.4f, 1.0f);
    mk_space(mk_lane(R_TEXTURE), MV_ORBIT, 8, 0.5f, 0.6f);
    break;
  case MX_DISCO:                                           /* the filtered loop: the chords' filter breathing over 4 bars, pumping */
    mk_lfo_sound(ch, 0, "CUTOFF", "TONE", LFS_SINE, 6, 0.5f);
    if (ch >= 0) set_pump(ch, 0.55f);
    if (pd >= 0) set_pump(pd, 0.6f);
    break;
  case MX_METAL: {                                         /* fewer scratches: the DJ thinner, a little back */
    int tx = mk_lane(R_TEXTURE);
    if (tx >= 0) { cmd_send(C_FEEL, (uint8_t)tx, F_DENSITY, 0, 0.15f); cmd_send(C_LEVEL, (uint8_t)tx, 0, 0, 0.6f); }
    break; }
  case MX_POP:
    if (pd >= 0) set_pump(pd, 0.4f);
    mk_pedal(ld, 0, PD_CHORUS, 0.3f, 0.5f, 0.8f, 0.4f);
    break;
  default: break;
  }
}

#if defined(OF_CTLCHK)
#include "of_ctlchk.h"
#elif defined(OF_BANDCHK)
static void mk_after(uint16_t *fb) { (void)fb; }
/* the band's check: ten random grooves; per groove the bass on the kick, the lanes' middle notes, the lead's clashes,
 * the busy lanes per bar – into the log. OF_BANDCHK 0: the band pass off (as before), 1: on */
static void bc_line(void)
{
  char t[200]; int k = 0; const char *q;
  #define BC_S(x) for (q = (x); *q && k < 190; q++) t[k++] = *q
  #define BC_N(v) { char nb[12]; vg_itoa((int)(v), nb); BC_S(nb); }
  BC_S("BANDCHK "); BC_S(PUB.style1 >= 1 && PUB.style1 <= ST_COUNT ? STYLE_NAME[PUB.style1 - 1] : "?");
  int bon = 0, btot = 0, lc = 0, ltot = 0, busy2 = 0, bars = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *l = &S.L[i]; if (!l->role || l->role >= R_TAKE) continue;
    int spb = ly_spb(l), nb = bd_bars(l);
    if (l->role == R_BASS) for (int b = 0; b < nb; b++) { uint32_t km = bd_kicks(b), om = bd_onsets(i, -1, b); btot += bd_pop(om); bon += bd_pop(om & km); }
    if (l->role == R_LEAD) for (int b = 0; b < nb; b++) { uint32_t om = bd_onsets(i, -1, b), o2 = bd_onsets(-1, i, b); ltot += bd_pop(om); lc += bd_pop(om & o2); }
    if (bd_mel(l->role) || l->role == R_BASS) {
      int hist[128] = { 0 }, cnt = 0;
      for (int s2 = 0; s2 < nb * spb; s2++) for (int j = 0; j < l->part[s2].n && j < OF_POLY; j++) { hist[l->part[s2].note[j] & 127]++; cnt++; }
      int med = 0, c = 0; if (cnt) while (med < 127 && c + hist[med] <= cnt / 2) c += hist[med++];
      BC_S(" "); BC_S(ROLE_NAME[l->role]); BC_S("="); BC_N(cnt ? med : -1);
    }
  }
  for (int b = 0; b < 4; b++) { int nbz = 0; for (int i = 0; i < OF_LAYERS; i++) { const of_layer *l = &S.L[i]; if (bd_mel(l->role) && b < bd_bars(l) && bd_pop(bd_onsets(i, -1, b)) * 2 > g_bl) nbz++; } bars++; if (nbz >= 2) busy2++; }
  { int dup = 0; for (int i = 0; i < OF_LAYERS; i++) for (int j = 0; j < i; j++) if (S.L[i].role && S.L[j].role && S.L[i].role < R_TAKE && S.L[j].role < R_TAKE && S.L[i].role != R_DRUMS && S.L[i].role != R_PERC && S.L[i].preset == S.L[j].preset) dup++;
    BC_S(" SAMESOUND="); BC_N(dup); }
  { int dup = 0; for (int i = 0; i < OF_LAYERS; i++) for (int j = 0; j < i; j++) if (S.L[i].role && S.L[j].role && S.L[i].role < R_TAKE && S.L[j].role < R_TAKE && S.L[i].role != R_DRUMS && S.L[i].role != R_PERC && S.L[i].preset == S.L[j].preset) dup++;
    BC_S(" SAMESOUND="); BC_N(dup); }
  { uint16_t sc = 0; for (int k = 0; k < 7; k++) sc |= (uint16_t)(1u << ((S.h.root + SCALE[S.h.scale % S_COUNT][k]) % 12));
    BC_S(" OUTKEY");
    for (int i = 0; i < OF_LAYERS; i++) { const of_layer *l = &S.L[i]; if (!l->role || l->role >= R_TAKE || l->role == R_DRUMS || l->role == R_PERC) continue;
      int spb = ly_spb(l), nbb = l->bars ? l->bars : 4, out = 0, all = 0;
      for (int s2 = 0; s2 < nbb * spb; s2++) for (int j = 0; j < l->part[s2].n && j < OF_POLY; j++) { all++; if (!(sc >> (l->part[s2].note[j] % 12) & 1)) out++; }
      BC_S(" "); BC_S(ROLE_NAME[l->role]); BC_S("="); BC_N(out); BC_S("/"); BC_N(all); } }
  BC_S(" "); BC_S(MT_NAME[g_meter % MT_COUNT]); BC_S(" | kick "); BC_N(bon); BC_S("/"); BC_N(btot); BC_S(" | leadclash "); BC_N(lc); BC_S("/"); BC_N(ltot); BC_S(" | 2busy "); BC_N(busy2); BC_S("/"); BC_N(bars);
  t[k] = 0; vibe_log(t);
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at;
  uint64_t now = vibe_frames();
  if (n < 0) { g_band_fit = OF_BANDCHK & 1; n = 0; at = now + (uint64_t)SR; return; }
  if (OF_BANDCHK >= 4) {                                  /* (4, 5: every style's template, one after the other) */
    if (n >= 2 * ST_COUNT || now < at) return;
    if (n % 2 == 0) { if (n / 2 == ST_SURPRISE) { n += 2; return; } wz_from_style(n / 2); wz_form(FORM_LOOP); wz_roll(); wz_build(); at = now + (uint64_t)(SR * 1.5f); }
    else { bc_line(); at = now + (uint64_t)(SR * 0.5f); }
    n++; return;
  }
  if (n >= 20 || now < at) return;
  if (n % 2 == 0) { cmd_send(C_NEW, 0, (uint8_t)(n * 37 + 11), (uint8_t)(n * 91 + 5), 0.0f);
    if (OF_BANDCHK >= 2) for (int l = 0; l < OF_LAYERS; l++) cmd_send(C_FEEL, (uint8_t)l, F_DENSITY, 0, 0.95f);   /* (2, 3: every lane busy) */
    at = now + (uint64_t)(SR * 1.5f); }
  else { bc_line(); at = now + (uint64_t)(SR * 0.5f); }
  n++;
}
#elif defined(OF_KNOBCHK)
static void mk_after(uint16_t *fb) { (void)fb; }
/* the knobs' check (1 Dec): every style's template; per track and writing control (ENERGY, DENSITY = BUSY, MOOD,
 * COMPLEX) the part written at 0 and at 1 with the same seeds – how many steps differ in notes, in rhythm, in velocity */
static of_step kc_a[RT_STEPS_MAX];
static void kc_write(int li, int c, float v, uint32_t seed)
{
  of_layer *ly = &S.L[li]; float k0 = ly->feel[c];
  for (int s = 0; s < RT_STEPS_MAX; s++) ly->part[s].hand = 0;
  ly->feel[c] = v; ly->seed = seed; gen_layer(li); ly->feel[c] = k0;
}
static void kc_track(int li)
{
  static const int C[4] = { F_ENERGY, F_DENSITY, F_MOOD, F_COMPLEX };
  of_layer *ly = &S.L[li]; uint32_t sd0 = ly->seed;
  char t[200]; int k = 0; const char *q;
  #define KC_S(x) for (q = (x); *q && k < 190; q++) t[k++] = *q
  #define KC_N(v) { char nb[12]; vg_itoa((int)(v), nb); KC_S(nb); }
  KC_S("KNOBCHK "); KC_S(PUB.style1 >= 1 && PUB.style1 <= ST_COUNT ? STYLE_NAME[PUB.style1 - 1] : "?"); KC_S(" "); KC_S(ROLE_NAME[ly->role]);
  int n = layer_bars(ly) * ly_spb(ly); if (n > RT_STEPS_MAX) n = RT_STEPS_MAX;
  for (int ci = 0; ci < 4; ci++) {
    int on = 0, nd = 0, rd = 0, vd = 0, vc = 0;
    for (int sd = 0; sd < 6; sd++) {
      uint32_t seed = sd0 * 2654435761u + (uint32_t)sd * 0x9E3779B9u + 1u;
      kc_write(li, C[ci], 0.0f, seed); memcpy(kc_a, ly->part, sizeof kc_a);
      kc_write(li, C[ci], 1.0f, seed);
      for (int s = 0; s < n; s++) {
        const of_step *a = &kc_a[s], *b = &ly->part[s];
        if (a->n || b->n) on++;
        if (!a->n != !b->n) { rd++; continue; }
        if (!a->n) continue;
        int same = a->n == b->n; for (int j = 0; same && j < a->n && j < OF_POLY; j++) same = a->note[j] == b->note[j];
        if (!same) nd++;
        vd += a->vel > b->vel ? a->vel - b->vel : b->vel - a->vel; vc++;
      }
    }
    KC_S(" "); KC_S(FEEL_NAME[C[ci]]); KC_S("="); KC_N(on ? nd * 100 / on : 0); KC_S("/"); KC_N(on ? rd * 100 / on : 0); KC_S("/"); KC_N(vc ? vd / vc : 0);
  }
  ly->seed = sd0; gen_layer(li);
  t[k] = 0; vibe_log(t);
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at;
  uint64_t now = vibe_frames();
  { static int lg; if (lg++ % 40 == 0) mk_log("KC TICK", n); }
  if (n < 0) { n = 0; at = now + (uint64_t)SR; return; }
  if (n >= 2 * ST_COUNT || now < at) return;
  if (n % 2 == 0) { if (n / 2 == ST_SURPRISE) { n += 2; return; } wz_from_style(n / 2); wz_form(FORM_LOOP); wz_roll(); wz_build(); at = now + (uint64_t)(SR * 1.5f); }
  else { for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE) kc_track(i); at = now + (uint64_t)(SR * 0.5f); }
  n++;
}
#elif defined(OF_CARRYCHK)
/* CARRY ACROSS's check (4 Dec): a STEP BY STEP groove with its ARC, playing; a track added, a level, a note set, the key –
 * then in every pattern? and after another pattern came in, still in the band? */
static void mk_after(uint16_t *fb) { (void)fb; }
static int cc_new = -1;
static void cc_log(const char *what)
{
  char t[160]; int k = 0; const char *q; int np = 0, hasn = 0, lv = 0, nt = 0, key = 0;
  for (int p = 0; p < PT_N; p++) if (PT[p].used) { np++; if (cc_new >= 0 && PT[p].L[cc_new].role == R_LEAD) hasn++;
    if ((int)(PT[p].L[0].level * 100 + 0.5f) == 33) lv++; if (st_has(&PT[p].L[1].part[3], 78)) nt++; if (PT[p].h.root == S.h.root) key++; }
  for (q = what; *q; q++) t[k++] = *q;
  #define CC_N(lbl, v) { for (q = lbl; *q; q++) t[k++] = *q; char nb[12]; vg_itoa(v, nb); for (q = nb; *q; q++) t[k++] = *q; }
  CC_N(" patterns=", np) CC_N(" withNewTrack=", hasn) CC_N(" level33=", lv) CC_N(" note=", nt) CC_N(" sameKey=", key)
  CC_N(" | band: newTrack=", cc_new >= 0 && S.L[cc_new].role == R_LEAD) CC_N(" level33=", (int)(S.L[0].level * 100 + 0.5f) == 33)
  CC_N(" note=", st_has(&S.L[1].part[3], 77)) CC_N(" root=", S.h.root) CC_N(" pattern=", pt_cur) CC_N(" L1role=", S.L[1].role) CC_N(" L1s3n=", S.L[1].part[3].n) CC_N(" L1s3note=", S.L[1].part[3].note[0])
  t[k] = 0; vibe_log(t);
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at; uint64_t now = vibe_frames();
  if (n < 0) { n = 0; at = now + (uint64_t)SR; return; }
  if (n > 8 || now < at) return;
  if (n == 0) { wz_from_style(ST_MELODIC); wz_form(FORM_POP); wz_roll(); wz_build(); at = now + (uint64_t)(SR * 2.0f); }
  else if (n == 1) { cmd_send(C_PLAY, 0, 1, 0, 0.0f); at = now + (uint64_t)(SR * 1.0f); }
  else if (n == 2) {
    for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { cc_new = i; break; }
    cmd_send(C_LAYER_ADD, (uint8_t)cc_new, R_LEAD, 0, 0.0f);
    cmd_send(C_LEVEL, 0, 0, 0, 0.33f);
    cmd_send(C_STEP, 1, 3, SO_ADD, 77.0f);
    cmd_send(C_KEY, 0, 4, 0, 0.0f);
    at = now + (uint64_t)(SR * 0.5f);
  } else if (n == 3) { cc_log("CARRY after the edits:"); at = now + (uint64_t)(SR * 0.1f); }
  else if (n == 4) { int k = -1; for (int p = 0; p < PT_N; p++) if (PT[p].used && p != pt_cur) { k = p; break; } if (k >= 0) cmd_send(C_PAT, 0, PO_CUE, (uint8_t)k, 0.0f); at = now + (uint64_t)(SR * 4.0f); }
  else if (n == 5) { cc_log("CARRY another pattern in:"); at = now + (uint64_t)(SR * 0.1f); }
  else if (n == 6) { cmd_send(C_UNDO, 0, 0, 0, 0.0f); cmd_send(C_UNDO, 0, 0, 0, 0.0f); cmd_send(C_UNDO, 0, 0, 0, 0.0f); cmd_send(C_UNDO, 0, 0, 0, 0.0f); at = now + (uint64_t)(SR * 0.5f); }
  else if (n == 7) { cc_log("CARRY four UNDOs:"); }
  n++;
}
#elif defined(OF_TRAPCHK)
#ifndef OF_TRAPCHK_ST
#define OF_TRAPCHK_ST ST_TRAP                       /* (the style to check: of_mkdemo_on.h may set another) */
#endif
/* TRAP's check (4 Dec): the TRAP style built; per bar the drums (K kick, C clap, h hat, a roll's hits as its count,
 * o open hat, S snare, r rim) and the 808 (the note where it starts, '-' held) – at DENSITY 0.1 and 0.9 */
static void mk_after(uint16_t *fb) { (void)fb; }
static void tc_dump(const char *tag)
{
  for (int li = 0; li < OF_LAYERS; li++) {
    of_layer *ly = &S.L[li];
    if (ly->role != R_DRUMS && ly->role != R_BASS) continue;
    int W = ly_spb(ly), nb = layer_bars(ly); if (nb > 4) nb = 4;
    for (int b = 0; b < nb; b++) {
      char t[120]; int k = 0; const char *q;
      for (q = tag; *q; q++) t[k++] = *q; t[k++] = ' '; for (q = ROLE_NAME[ly->role]; *q; q++) t[k++] = *q; t[k++] = ' '; t[k++] = (char)('1' + b); t[k++] = ' ';
      int hold = 0;
      for (int s = 0; s < W && k < 110; s++) {
        const of_step *st = &ly->part[b * W + s]; char c = '.';
        if (ly->role == R_DRUMS) {
          int K = st_has(st, 36), C = st_has(st, 39), H = st_has(st, 42), O = st_has(st, 46), Sn = st_has(st, 38), R = st_has(st, 37);
          c = K ? 'K' : C ? 'C' : Sn ? 'S' : O ? 'o' : H ? 'h' : R ? 'r' : '.';
          if (st->roll && (H || Sn)) c = (char)('0' + ROLL_N[st->roll]);
        } else {
          if (st->n) { c = (char)('a' + st->note[0] % 12); if (st->note[0] >= 40) c = (char)(c - 32); hold = st->len / 4; }
          else if (hold > 0) { c = '-'; hold--; }
        }
        t[k++] = c;
      }
      t[k] = 0; vibe_log(t);
    }
  }
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at;
  uint64_t now = vibe_frames();
  if (n < 0) { n = 0; at = now + (uint64_t)SR; return; }
  if (n > 4 || now < at) return;
  if (n == 0) { wz_from_style(OF_TRAPCHK_ST); wz_form(FORM_LOOP); wz_roll(); wz_build(); at = now + (uint64_t)(SR * 1.5f); }
  else if (n == 1 || n == 3) {
    float dn = n == 1 ? 0.1f : 0.9f;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_DRUMS) { S.L[i].feel[F_DENSITY] = dn; S.L[i].feel[F_COMPLEX] = dn; for (int s = 0; s < RT_STEPS_MAX; s++) S.L[i].part[s].hand = 0; gen_layer(i); }
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_BASS) { for (int s = 0; s < RT_STEPS_MAX; s++) S.L[i].part[s].hand = 0; gen_layer(i); }
    at = now + (uint64_t)(SR * 0.2f);
  } else { tc_dump(n == 2 ? "TRAP LO" : "TRAP HI"); { char t[60] = "TRAP BPM "; vg_itoa((int)S.h.bpm, t + 9); vibe_log(t); }
      for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role) { char t[80] = "TRAP SND "; int k = 9; const char *q; for (q = ROLE_NAME[S.L[i].role]; *q; q++) { t[k++] = *q; } t[k++] = ' ';
        const char *nm = snd_ok(S.L[i].preset) ? snd_name(S.L[i].preset) : "(PACK)"; for (q = nm; *q && k < 78; q++) t[k++] = *q; t[k] = 0; vibe_log(t); } at = now + (uint64_t)(SR * 0.2f); }
  n++;
}
#elif defined(OF_LVLCHK)
#ifndef OF_LVLCHK_ST
#define OF_LVLCHK_ST ST_SCIFI
#endif
/* the levels' check (15 Dec): a style built, after 90 s (every track in) for about 80 s each track's meter averaged (its loudness as the
 * mixer sees it, dB) and its level setting – to match the tracks of a style by ear's numbers */
static void mk_after(uint16_t *fb) { (void)fb; }
static void mk_tick(void)
{
  static int n = -1; static uint64_t at; static double acc[OF_LAYERS]; static int cnt;
  uint64_t now = vibe_frames();
  if (n < 0) { n = 0; at = now + (uint64_t)SR; return; }
  if (n > 2 || now < at) return;
  if (n == 0) { wz_from_style(OF_LVLCHK_ST); wz_form(FORM_LOOP); wz_roll(); wz_build();
    at = now + (uint64_t)(SR * 90.0f); n++; return; }
  if (n == 1) {
    for (int i = 0; i < OF_LAYERS; i++) acc[i] += (double)PUB.meter[i] * PUB.meter[i];
    cnt++; at = now + (uint64_t)(SR * 0.05f);
    if (cnt < 600) return;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role) {
      char t[96] = "LVL "; int k = 4; const char *q;
      for (q = ROLE_NAME[S.L[i].role]; *q; q++) t[k++] = *q; t[k++] = ' ';
      const char *nm = snd_ok(S.L[i].preset) ? snd_name(S.L[i].preset) : "(PACK)"; for (q = nm; *q && k < 60; q++) t[k++] = *q;
      t[k++] = ' '; vg_itoa((int)(acc[i] / cnt * 1e6), t + k); k = (int)strlen(t);   /* (mean square x 1e6: the dB outside) */
      t[k++] = ' '; t[k++] = 'L'; vg_itoa((int)(S.L[i].level * 100.0f), t + k); k = (int)strlen(t);
      { int ns = 0; for (int st2 = 0; st2 < RT_STEPS_MAX; st2++) if (S.L[i].part[st2].n) ns++; t[k++] = ' '; t[k++] = 'N'; vg_itoa(ns, t + k); k = (int)strlen(t); t[k++] = ' '; t[k++] = 'M'; vg_itoa(u_mute[i] + 2 * S.L[i].comp, t + k); 
        k = (int)strlen(t); int f = -1; for (int st2 = 0; st2 < RT_STEPS_MAX; st2++) if (S.L[i].part[st2].n) { f = st2; break; }
        t[k++] = ' '; t[k++] = 'B'; vg_itoa(S.L[i].bars, t + k); k = (int)strlen(t); t[k++] = ' '; t[k++] = 'F'; vg_itoa(f, t + k); k = (int)strlen(t);
        if (f >= 0) { t[k++] = ' '; vg_itoa(S.L[i].part[f].note[0], t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(S.L[i].part[f].vel, t + k); k = (int)strlen(t); }
        t[k++] = ' '; t[k++] = 'O'; vg_itoa(S.L[i].once + 10 * S.L[i].engine, t + k); }
      vibe_log(t);
    }
    n++;
  }
}
#elif defined(OF_FKCHK)
/* F1–F4 under the knobs (2 Dec): per page and tab, which knobs work while the F-key under them says nothing */
static void mk_tick(void) { }
static void mk_after(uint16_t *fb)
{
  (void)fb;
  int m = u_kn_now & ~u_fk_now & 0x0F; if (!m) return;
  char t[160]; int k = 0; const char *q;
  #define FK_S(x) for (q = (x); *q && k < 150; q++) t[k++] = *q
  FK_S("FKCHK P"); { char nb[8]; vg_itoa(u_page, nb); FK_S(nb); }
  if (u_page != PG_MAIN && u_page != PG_MENU) { int l = u_song ? -1 : u_sel; lt_tab tb[LT_MAX]; int n = lt_build(l, tb), c = lt_cur(l, tb, n);
    if (c >= 0 && c < n) { char nm[40] = { 0 }; lt_name(l, tb[c], nm); FK_S(" "); FK_S(u_song ? "GROOVE:" : "TRACK:"); FK_S(nm); } }
  FK_S(" |");
  for (int i = 0; i < 4; i++) if (m >> i & 1) { FK_S(" F"); t[k++] = (char)('1' + i); FK_S("="); FK_S(u_kn_nm[i] ? u_kn_nm[i] : "?"); }
  t[k] = 0;
  static uint32_t seen[512]; static int ns; uint32_t h = 2166136261u; for (int i = 0; i < k; i++) h = (h ^ (uint8_t)t[i]) * 16777619u;
  for (int i = 0; i < ns; i++) if (seen[i] == h) return;
  if (ns < 512) seen[ns++] = h;
  vibe_log(t);
}
#elif defined(OF_MKSONG)
/* THE OVERFALL SONG's maker (4 Dec): THE DEMO's opening (its pad 0: COSMIC SYNTH, C# lydian, 5/4, 100) as it is – its notes,
 * sounds and dressing – arranged into a whole groove of 3:25 (68 bars of 3 s and the tail): tracks in and out per section,
 * fades at both ends, the opening itself twice as the theme; the song ends (no loop). Then the song file out. */
static void mk_after(uint16_t *fb) { (void)fb; }
static of_pat ms_base;
static void ms_sec(int k, int bars, uint32_t keep, int fade)   /* keep: bit per role; fade: 2 in, 1 out (the kept tracks) */
{
  PT[k] = ms_base; PT[k].bars = (uint8_t)bars; PT[k].sect = 255; PT[k]._r = (uint8_t)((ms_base._r & 0x0F) | 0x80);
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &PT[k].L[i];
    if (!ly->role) continue;
    if (!(keep >> ly->role & 1)) { memset(ly, 0, sizeof *ly); continue; }
    ly->xfade = (uint8_t)fade;
  }
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at; uint64_t now = vibe_frames();
  if (n < 0) { n = 0; at = now + (uint64_t)(SR * 2.0f); return; }
  if (now < at || n > 4) return;
  if (n == 0) {
    cmd_send(C_PLAY, 0, 0, 0, 0.0f); u_playing = 0;
    { char t[90] = "MKSONG BASE bars ", b[12]; int q = 17; const char *c;
      #define MS_N(v) { vg_itoa((int)(v), b); for (c = b; *c; c++) t[q++] = *c; t[q++] = ' '; }
      MS_N(PT[0].bars) MS_N(PT[0].h.bpm) MS_N(PT[0].h.meter1) MS_N(PT[0].h.style1) MS_N(PT[0].h.root) MS_N(SG.n) MS_N(SG.s[0].pat) MS_N(SG.s[0].reps) MS_N(S.composer)
      t[q] = 0; vibe_log(t); }
    ms_base = PT[0];
    #define RB_(r) (1u << (r))
    const uint32_t ALL = RB_(R_DRUMS) | RB_(R_BASS) | RB_(R_PAD) | RB_(R_LEAD) | RB_(R_PLUCK) | RB_(R_CHORDS);
    for (int k = 0; k < PT_N; k++) PT[k].used = 0;
    ms_sec(0, 8, ALL, 0);                                                                  /* THEME: the opening */
    ms_sec(1, 4, RB_(R_PAD) | RB_(R_CHORDS), 2);                                           /* INTRO: in out of nothing */
    ms_sec(2, 8, RB_(R_PAD) | RB_(R_CHORDS) | RB_(R_PLUCK) | RB_(R_BASS), 0);              /* RISE */
    ms_sec(3, 8, ALL & ~RB_(R_LEAD), 0);                                                   /* GROOVE: no melody yet */
    ms_sec(4, 8, RB_(R_PAD) | RB_(R_PLUCK) | RB_(R_LEAD), 0);                              /* BREAK: the melody alone */
    ms_sec(5, 4, RB_(R_DRUMS) | RB_(R_BASS) | RB_(R_CHORDS) | RB_(R_PLUCK), 0);            /* BUILD */
    ms_sec(6, 4, RB_(R_PAD) | RB_(R_CHORDS) | RB_(R_PLUCK), 1);                            /* OUTRO: away */
    static const uint8_t SL[][2] = { { 1, 1 }, { 2, 1 }, { 3, 1 }, { 0, 2 }, { 4, 1 }, { 5, 1 }, { 0, 2 }, { 6, 1 } };
    SG.n = 0; for (int i = 0; i < (int)(sizeof SL / sizeof SL[0]); i++) { SG.s[i].pat = SL[i][0]; SG.s[i].reps = SL[i][1]; SG.n++; }
    SG.loop = 0;
    cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f);
    { const char *nm = "OVERFALL SONG"; for (int i = 0; i < 13; i++) cmd_send(C_GNAME, 0, (uint8_t)i, (uint8_t)nm[i], 0.0f); }
    cmd_send(C_PAT, 0, PO_SONG, 0, 0.0f);
    n = 1; at = now + (uint64_t)(SR * 1.0f); return;
  }
  if (n == 1) { int bars = 0; for (int i = 0; i < SG.n; i++) bars += pt_bars_of(SG.s[i].pat) * SG.s[i].reps;
    mk_log("MKSONG BARS", bars); n = 2; at = now + (uint64_t)(SR * 0.5f); return; }
  if (n == 2) { gs_demo = 0; xu_what = XW_SONG; xu_start(); mk_log("MKSONG EXPORT", -1); n = 3; at = now + (uint64_t)SR; return; }
  if (n == 3 && !xu_busy()) { mk_log("MKSONG DONE", -1); n = 4; at = now + (uint64_t)(SR * 0.5f); return; }
  if (n == 4) {                                          /* OF_MKSONG 2: play it through, a line per slot */
    if (OF_MKSONG < 2) { n = 9; return; }
    static int started, last = -1; static uint64_t t0;
    if (!started) { cmd_send(C_PLAY, 0, 1, 0, 0.0f); u_playing = 1; started = 1; t0 = now; mk_log("MKSONG PLAY", -1); }
    if (PUB.pt_cur != last) { last = PUB.pt_cur; mk_log("MKSONG PAT AT DS", (int)((now - t0) * 10 / SR) * 100 + (last < 0 ? 99 : last)); }
    at = now + (uint64_t)(SR * 0.1f);
  }
}
#elif defined(OF_MKEDIT)
static void mk_after(uint16_t *fb) { (void)fb; }
/* the demo edited in place (27 Nov): THE DEMO as it loads, a lane's sound swapped in a few patterns, the song file out –
   nothing composed again. OF_MKEDIT 1: list the lanes of every pattern; 2: swap and export */
static int mke_find(const char *nm) { for (int i = 0; i < N_SOUND; i++) if (snd_ok(i) && !strcmp(snd_name(i), nm)) return i; return -1; }
static void mke_set(int pat, int role, int nth, const char *nm)
{
  int c = mke_find(nm); if (c < 0) { mk_log("MKEDIT NO SOUND", pat); return; }
  for (int i = 0; i < OF_LAYERS; i++) { of_layer *ly = &PT[pat].L[i]; if (ly->role != role || nth-- > 0) continue;
    ly->preset = (uint16_t)c; ly->patch = *snd_patch(c); ly->engine = ly->patch.engine;
    for (int k = 0; k < 2; k++) if (ly->lfo[k].dest == LFD_SOUND && (ly->lfo[k].pid >> 8) != ly->engine) ly->lfo[k].dest = LFD_NONE;
    mk_log("MKEDIT SET", pat * 100 + i); return; }
  mk_log("MKEDIT NO LANE", pat);
}
static void mk_tick(void)
{
  static int n = -1; static uint64_t at; uint64_t now = vibe_frames();
  if (n < 0) { n = 0; at = now + (uint64_t)(SR * 2.0f); return; }
  if (now < at || n > 3) return;
  if (n == 0) {
    cmd_send(C_PLAY, 0, 0, 0, 0.0f); u_playing = 0;
    for (int k = 0; k < PT_N; k++) if (PT[k].used) for (int i = 0; i < OF_LAYERS; i++) { const of_layer *ly = &PT[k].L[i]; if (!ly->role) continue;
      char t[80]; int q = 0; const char *s; char b[8];
      for (s = "MKEDIT P"; *s; s++) t[q++] = *s; vg_itoa(k, b); for (s = b; *s; s++) t[q++] = *s; t[q++] = ' ';
      vg_itoa(i, b); for (s = b; *s; s++) t[q++] = *s; t[q++] = ' ';
      for (s = ROLE_NAME[ly->role % R_COUNT]; *s; s++) t[q++] = *s; t[q++] = ' ';
      for (s = snd_name(ly->preset); *s && q < 76; s++) t[q++] = *s; t[q] = 0; vibe_log(t); }
    n = OF_MKEDIT >= 2 ? 1 : 9; at = now + (uint64_t)SR; return;
  }
  if (n == 1) { MKEDIT_DO n = 2; at = now + (uint64_t)SR; return; }
  if (n == 2) { gs_demo = 0; xu_what = XW_SONG; xu_start(); mk_log("MKEDIT EXPORT", -1); n = 3; at = now + (uint64_t)SR; return; }
  if (n == 3 && !xu_busy()) { mk_log("MKEDIT DONE", -1); n = 9; }
}
#elif defined(OF_MKMON)
static void mk_after(uint16_t *fb) { (void)fb; }
/* the demo's check: what plays when – METER, tempo, key, pattern – into the log (wasmtest prints it) */
static void mk_tick(void)
{
  static int lm = -1, lb = -1, lr = -1, lp = -99;
  int b = (int)(PUB.bpm + 0.5f);
  if (PUB.mt != lm || b != lb || PUB.root != lr || PUB.pt_cur != lp) {
    char t[80], n[12]; int k = 0; const char *q;
    lm = PUB.mt; lb = b; lr = PUB.root; lp = PUB.pt_cur;
    for (q = "MKMON t="; *q; q++) t[k++] = *q;
    vg_itoa((int)(vibe_frames() * 10 / (uint64_t)SR), n); for (q = n; *q; q++) t[k++] = *q;
    for (q = " pat="; *q; q++) t[k++] = *q; vg_itoa(lp, n); for (q = n; *q; q++) t[k++] = *q;
    for (q = " mt="; *q; q++) t[k++] = *q; for (q = MT_NAME[lm % MT_COUNT]; *q; q++) t[k++] = *q;
    for (q = " bpm="; *q; q++) t[k++] = *q; vg_itoa(b, n); for (q = n; *q; q++) t[k++] = *q;
    for (q = " key="; *q; q++) t[k++] = *q; for (q = NOTE_NAME[lr % 12]; *q; q++) t[k++] = *q;
    t[k] = 0; vibe_log(t);
  }
}
#else
static void mk_after(uint16_t *fb) { (void)fb; }
/* one step every so often, from vibe_on_draw (the control flow) */
static void mk_tick(void)
{
  uint64_t now = vibe_frames();
  if (mk_step < 0) { mk_step = 0; mk_at = now + (uint64_t)(SR * 1.0f); mk_log("MKDEMO START", -1); return; }
  if (now < mk_at) return;
  float wait = 0.6f;
  if (mk_step == 0) {                                     /* a part: composed */
    const mk_part *m = &MK[mk_part_i];
    wz_from_style(m->st);
    WZ.key = m->key; WZ.scale = m->scale; WZ.bpm = m->bpm; WZ.meter = m->meter;
    if (m->sev >= 0) WZ.sevenths = (uint8_t)m->sev;
    if (m->swing >= 0.0f) WZ.swing = m->swing;
    if ((m->dress == MX_HOUSE || m->dress == MX_DNB) && WZ.nl < TP_LAYERS) {   /* HOUSE, DRUM & BASS: a melody on top (25 Nov: the styles have none) */
      WZ.role[WZ.nl] = R_LEAD; WZ.snd[WZ.nl] = wz_find(m->dress == MX_DNB ? "SYNC LEAD" : "SOFT LEAD"); wz_alt[WZ.nl] = TP_NONE; WZ.nl++;
    }
    wz_form(FORM_LOOP); wz_roll();
    wz_keep_pats = 1; wz_build(); wz_keep_pats = 0;      /* (the patterns caught so far stay: 25 Nov, wz_build cleans up since 24 Nov) */
    mk_log("MKDEMO PART", mk_part_i);
    mk_step = 1; wait = 1.0f;
  } else if (mk_step == 1) {                              /* dressed */
    mk_dress(MK[mk_part_i].dress);
    mk_step = 2; if (MK[mk_part_i].dress == MX_METAL) wait = 3.0f;   /* (a feel lands on the next bar line) */
  } else if (mk_step == 2) {                              /* caught on its pad */
    cmd_send(C_PAT, 0, PO_SAVE, (uint8_t)mk_pad(mk_part_i), (float)MK[mk_part_i].bars);
    if (MK[mk_part_i].dress == MX_POP) mk_step = 10;
    else { mk_part_i++; mk_step = mk_part_i < MK_N ? 0 : 20; }
  } else if (mk_step == 10) {                             /* the finale a tone up: the same band in D */
    cmd_send(C_SEED_KEY, 0, (uint8_t)((MK[mk_part_i].key + 2) % 12), MK[mk_part_i].scale, 0.0f);
    cmd_send(C_RESEED, 0, 0, 0, 0.0f);                    /* (the parts written again in it, as the composer's KEY CHANGE does) */
    mk_step = 11;
  } else if (mk_step == 11) {
    cmd_send(C_PAT, 0, PO_SAVE, (uint8_t)(mk_pad(mk_part_i) + 1), 8.0f);
    mk_part_i++; mk_step = mk_part_i < MK_N ? 0 : 20;
  } else if (mk_step == 20) {                             /* the song */
    for (int i = 0; i < (int)sizeof MK_SONG; i++) {
      cmd_send(C_PAT, 0, PO_INSERT, (uint8_t)i, (float)MK_SONG[i]);
      int pi = mk_part_of(MK_SONG[i]), reps = pi >= 0 ? MK[pi].reps : 2;
      cmd_send(C_PAT, 0, PO_SLOT_REPS, (uint8_t)i, (float)reps);
    }
    mk_step = 21;
  } else if (mk_step == 21) {
    for (int i = 0; i < (int)sizeof MK_SEGUE_FROM; i++) cmd_send(C_PAT, 0, PO_SEGUE, MK_SEGUE_FROM[i], 4.0f);
    cmd_send(C_PAT, 0, PO_LOOP, 0, 1.0f);
    cmd_send(C_PAT, 0, PO_SONG, 0, 0.0f);
    mk_step = 22; wait = 1.0f;
  } else if (mk_step == 22) {                             /* the song file */
    xu_what = XW_SONG; xu_start();
    mk_log("MKDEMO EXPORT", -1);
    mk_step = 23;
  } else if (mk_step == 23) {
    if (!xu_busy()) { mk_log("MKDEMO DONE", -1); mk_step = 99; }
  }
  mk_at = now + (uint64_t)(SR * wait);
}
#endif
#endif
