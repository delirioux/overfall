/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – UNDO and REDO for everything you change (SHIFT + LEFT / SHIFT + RIGHT): the audio flow's part.
 * Before a command that changes the session is applied, the session as it was is kept (24 steps). A gesture is one step:
 * the same knob on the same layer within a second and a half is the same step. A NEW groove, NEW SONG, a METER change
 * and the pattern edits keep the patterns in use and the sequence too (40 patterns' room, the oldest steps' go first). What is not undone: playing
 * (notes, mutes, solos, scenes, drops), the transport, the live input, recording passes (SEQ's own UNDO has those).
 * An undone step plays on from where the band is: the notes stop, the bar and the section stay.
 */
#ifndef OF_UNDO_H
#define OF_UNDO_H

#define UD_N 24                                 /* steps kept (the oldest goes) */
#define UD_PPN 40                               /* patterns kept for the steps that change them (only the ones in use) */
static of_session UD_S[UD_N + 1];               /* + 1: where you were when you began to undo (REDO comes back to it) */
static uint8_t UD_BIGF[UD_N + 1];               /* 1: the step keeps the patterns, the sequence and the takes' table */
static int8_t UD_PI[UD_N + 1][PT_N];            /* a pattern's copy in the pool, -1: the pattern was empty */
static of_songc UD_SG[UD_N + 1];
static of_au UD_AU[UD_N + 1][AU_SLOTS];
static uint8_t UD_C[UD_N + 1];                  /* the command it was taken before (for the toast) */
static of_pat UD_PP[UD_PPN];
static int8_t ud_pp_owner[UD_PPN];              /* the ring slot a pool entry belongs to, -1 free */
static int ud_base, ud_cur, ud_n;               /* the ring: the oldest step, where we are (0..ud_n), the steps there are */
static int ud_top;                              /* 1: UD_S[ring(ud_n)] holds where you were before the first UNDO */
static uint8_t ud_last_t = 255, ud_last_l, ud_last_a; /* the gesture going on */
static uint64_t ud_last_at;

static inline int ud_ring(int i) { return (ud_base + i) % (UD_N + 1); }

/* the commands that change the session, and those that change the patterns too */
static int ud_kind(const of_cmdmsg *m)
{
  if (m->type == C_STEP || m->type == C_WRITE || m->type == C_VAR || m->type == C_KEY || m->type == C_SCALE || m->type == C_PROG) {
    for (int k = 0; k < PT_N; k++) if (PT[k].used && (PT[k]._r & 0x80)) return 2;   /* (CARRY ACROSS does it again in the composer's patterns: they come back too) */
  }
  switch (m->type) {
  case C_NEW: case C_TMPL: case C_METER: return 2;
  case C_PAT: return m->a == PO_SAVE || m->a == PO_CLEAR || m->a == PO_LEN || m->a == PO_SLOT_PAT || m->a == PO_SLOT_REPS || m->a == PO_TEMPO
                  || m->a == PO_INSERT || m->a == PO_DELETE || m->a == PO_SEGUE ? 2 : 0;
  case C_LEVEL: case C_PAN: case C_PUMP: case C_MASTER: case C_FEEL: case C_SEED_KEY: case C_SEED_PROG: case C_RESEED: case C_TEMPO:
  case C_SWING: case C_BOARD_CLEAR: case C_PEDAL_PUT: case C_PEDAL_PARAM: case C_AUDIO_MAKE: case C_SAMPLE_MAKE:
  case C_TAKE_MAKE: case C_TAKE_KILL: case C_SEND: case C_TAPE: case C_TB_CLEAR: case C_TB_PUT: case C_TB_PARAM:
  case C_TRACKER: case C_FORM: case C_KEYCHG: case C_PRESET: case C_SPACE: case C_PARAM: case C_VAR: case C_STEP:
  case C_LAYER_ADD: case C_PROG: case C_LFO: case C_KIT_SOUND: case C_COMPOSER: case C_WRITE: case C_LCOMP: case C_TRIM:
  case C_ONCE: case C_RATE: case C_BYHAND: case C_ANSWER: case C_FOLLOW: case C_KEY: case C_SCALE: case C_GNAME:
    return 1;
  default: return 0;
  }
}

static void ud_publish(void)
{
  PUB.ud_back = (uint8_t)ud_cur;
  PUB.ud_fwd = (uint8_t)(ud_top ? ud_n - ud_cur : 0);
}

static void ud_free_big(int r)
{
  for (int k = 0; k < UD_PPN; k++) if (ud_pp_owner[k] == r) ud_pp_owner[k] = -1;
  UD_BIGF[r] = 0;
}

/* keep the session as it is now in ring slot r (big: with the patterns in use, the sequence, the takes' table) */
static void ud_take(int r, int big)
{
  ud_free_big(r);
  UD_S[r] = S;
  if (!big) return;
  int need = 0;
  for (int k = 0; k < PT_N; k++) if (PT[k].used) need++;
  for (;;) {                                             /* room in the pool: the oldest steps' patterns go first */
    int fr = 0; for (int k = 0; k < UD_PPN; k++) if (ud_pp_owner[k] < 0) fr++;
    if (fr >= need) break;
    int gone = 0;
    for (int i = 0; i <= ud_n && !gone; i++) { int q = ud_ring(i); if (q != r && UD_BIGF[q]) { ud_free_big(q); gone = 1; } }
    if (!gone) return;                                   /* (more patterns than the pool: this step undoes the session only) */
  }
  int p = 0;
  for (int k = 0; k < PT_N; k++) {
    UD_PI[r][k] = -1;
    if (!PT[k].used) continue;
    while (ud_pp_owner[p] >= 0) p++;
    UD_PP[p] = PT[k]; ud_pp_owner[p] = (int8_t)r; UD_PI[r][k] = (int8_t)p;
  }
  UD_SG[r] = SG; memcpy(UD_AU[r], AU, sizeof AU);
  UD_BIGF[r] = 1;
}

static void ud_init(void)
{
  for (int i = 0; i <= UD_N; i++) UD_BIGF[i] = 0;
  for (int k = 0; k < UD_PPN; k++) ud_pp_owner[k] = -1;
  ud_base = ud_cur = ud_n = ud_top = 0;
  ud_publish();
}

/* before a command is applied (apply_cmd): keep the session if it changes it */
static void ud_before(const of_cmdmsg *m)
{
  int k = ud_kind(m);
  if (!k) return;
  uint8_t key_a = (m->type == C_PARAM || m->type == C_FEEL || m->type == C_TAPE || m->type == C_SPACE || m->type == C_PEDAL_PARAM || m->type == C_TB_PARAM) ? m->a : 0;
  if (k == 1 && m->type == ud_last_t && m->layer == ud_last_l && key_a == ud_last_a && ud_cur > 0 && !ud_top
      && a_clock - ud_last_at < (uint64_t)(SR * 1.5f)) { ud_last_at = a_clock; return; }   /* the same gesture: one step */
  ud_last_t = m->type; ud_last_l = m->layer; ud_last_a = key_a; ud_last_at = a_clock;
  for (int i = ud_cur; i <= ud_n; i++) ud_free_big(ud_ring(i));   /* a change after undoing: what was undone can't come back */
  ud_top = 0;
  ud_n = ud_cur;
  if (ud_n == UD_N) {                                    /* full: the oldest goes */
    ud_free_big(ud_ring(0));
    ud_base = (ud_base + 1) % (UD_N + 1); ud_n--; ud_cur--;
  }
  int r = ud_ring(ud_cur);
  ud_take(r, k == 2);
  UD_C[r] = m->type;
  ud_cur++; ud_n = ud_cur;
  ud_publish();
}

/* bring ring slot r back: the band plays on, the notes stop; the live input, the pedals' state, the bar stay */
static void ud_restore(int r)
{
  all_off(); pend_n = 0; midi_all_off();
  static of_session keep;
  keep = S;
  S = UD_S[r];
  S.sec = keep.sec; S.sec_bar = keep.sec_bar; S.cycles = keep.cycles;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    const of_layer *k = &keep.L[i];
    if (k->role == R_INPUT || ly->role == R_INPUT) { *ly = *k; continue; }   /* (the live input is not undone) */
    ly->sustain = k->sustain; ly->expr_cut = k->expr_cut; ly->cue = k->cue;
    ly->pb = k->role ? k->pb : 0;
    a_dirty[i] = 1;
  }
  if (UD_BIGF[r]) {
    ud_was_big = 1;                                      /* (the patterns come back with it: not carried, overfall.c) */
    for (int k = 0; k < PT_N; k++) { int p = UD_PI[r][k]; if (p >= 0) PT[k] = UD_PP[p]; else PT[k].used = 0; }
    SG = UD_SG[r]; memcpy(AU, UD_AU[r], sizeof AU); au_publish();
  }
  for (int i = 0; i < OF_LAYERS; i++) {                  /* the pedalboards: a layer that has one now and had none gets one */
    of_layer *ly = &S.L[i];
    int needs = ly->role == R_AUDIO || (ly->role && ly->role != R_INPUT && ly->board_n);
    if (needs && !ly->pb) ly->pb = (uint8_t)pb_alloc();
    if (!ly->role) ly->pb = 0;
  }
  g_meter = S.meter % MT_COUNT; g_bl = MT_BL[g_meter];
  memset(ARP, 0, sizeof ARP);
  publish_session(); publish_bar((int)a_barno);
  PUB.ud_seq++;
}

/* C_UNDO: a = 0 back, 1 forward */
static void ud_cmd(int fwd)
{
  if (!fwd) {
    if (ud_cur <= 0) return;
    if (!ud_top) { int r = ud_ring(ud_n); ud_take(r, 1); UD_C[r] = 255; ud_top = 1; }   /* where you are: REDO's way back */
    ud_cur--;
    int r = ud_ring(ud_cur);
    PUB.ud_what = UD_C[r];
    ud_restore(r);
  } else {
    if (!ud_top || ud_cur >= ud_n) return;
    PUB.ud_what = UD_C[ud_ring(ud_cur)];
    ud_cur++;
    ud_restore(ud_ring(ud_cur));
    if (ud_cur == ud_n) { ud_free_big(ud_ring(ud_n)); ud_top = 0; }   /* back where you were: the top is the live session again */
  }
  ud_last_t = 255;
  ud_publish();
}

#endif
