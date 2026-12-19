/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – patterns and the song, the audio flow's part (the page: of_songui.h; the file: of_session.h).
 *
 * A pattern is a whole snapshot of the band: every layer as it is (parts, sound, mix, feel, Siren Space, its
 * pedalboard, ARP / GATE, TAPE, TRACKER), the chords and the song section it was caught in. Up to 16, one per pad.
 * The song is a list of slots, each a pattern and how many times it plays: "pattern 1 twice, then pattern 3".
 *
 *   FREE  the composer writes, as ever
 *   HOLD  one pattern loops; nothing rewrites it (hand edits and knob moves are heard, saved again by hand)
 *   SONG  the slots one after the other, each pattern from its first bar; at the end the band stops, or LOOP
 *
 * A pattern comes in on a bar line and starts at its own bar 1: the sequencer counts from pt_off. The tempo and the
 * live input stay as they are (the input's mix and pedals, as every lane's sound, are one throughout the composition). Only this flow writes PT and SG.
 */
#ifndef OF_PATTERN_H
#define OF_PATTERN_H
#include "of_core.h"
#include "of_song.h"
#include "of_audio.h"
#include "of_tape.h"
#include "of_arp.h"

static uint8_t pt_mode = PT_FREE;
static int8_t pt_cur = -1, pt_cue = -1;
static uint8_t pt_bar;                   /* bars played of this pass of the pattern */
static uint8_t sg_slot, sg_rep, sg_start;
static int32_t pt_off;                   /* the cycle's step the pattern's bar 1 began on */
static uint8_t pt_end_hold;              /* the song ended: its last pattern's fades stay at their end (no jump back to full on the tails) */
static uint8_t pt_stop_now;              /* the song is over: the sequencer stops the band */
static double a_pos_now(void);           /* (overfall.c) */        /* the tempo the last pattern was made at: another one's brings its own */
#define PT_TEMPO 0x20                    /* (_r) TEMPO (26 Nov): the pattern sets its own tempo (h.bpm) when it comes in */
#define PT_GLIDE 0x40                    /* (_r) SEGUE's way out: the tempo glides to the next slot's */
static uint8_t pt_mt_new;                /* a pattern with another METER came in: the bar count starts again there */
static float pt_glide_from;              /* the tempo it glides from: as it was when the way out began */

/* the song form as it was before a pattern took over, back when the composer writes again */
static struct {
  uint8_t form, nsec, sec, sec_bar, root0, keychg, jump;
  uint8_t sec_type[16], sec_len[16], progs[3][OF_BARS];
} pt_form;
static uint8_t pt_form_kept;

static int pt_bars_of(int k)
{
  int b = PT[k % PT_N].bars;
  return b == 1 || b == 2 || b == 4 || b == 8 || b == 16 ? b : OF_BARS;
}

static void pt_form_keep(void)
{
  if (pt_form_kept) return;
  pt_form.form = S.form; pt_form.nsec = S.nsec; pt_form.sec = S.sec; pt_form.sec_bar = S.sec_bar;
  pt_form.root0 = S.root0; pt_form.keychg = S.keychg; pt_form.jump = S.jump;
  memcpy(pt_form.sec_type, S.sec_type, sizeof S.sec_type); memcpy(pt_form.sec_len, S.sec_len, sizeof S.sec_len);
  memcpy(pt_form.progs, S.progs, sizeof S.progs);
  pt_form_kept = 1;
}

static void pt_form_back(void)
{
  if (!pt_form_kept) return;
  S.form = pt_form.form; S.nsec = pt_form.nsec; S.sec = pt_form.sec; S.sec_bar = pt_form.sec_bar;
  S.root0 = pt_form.root0; S.keychg = pt_form.keychg; S.jump = pt_form.jump;
  memcpy(S.sec_type, pt_form.sec_type, sizeof S.sec_type); memcpy(S.sec_len, pt_form.sec_len, sizeof S.sec_len);
  memcpy(S.progs, pt_form.progs, sizeof S.progs);
  pt_form_kept = 0;
  sec_bright_t = 0.0f;
}

/* the section a pattern was caught in: a song of that one section, as long as the pattern (its fills, its push, the
 * layers that sit it out, a build's roll and sweep) – never moving on, so nothing is written again */
static void pt_sect(int k)
{
  pt_form_keep();
  S.keychg = 0; S.jump = 0;
  if (PT[k].sect >= SC_COUNT) { S.form = FORM_LOOP; S.nsec = 0; S.sec = 0; sec_bright_t = 0.0f; return; }
  S.form = FORM_JAM; S.nsec = 1; S.sec = 0; S.sec_bar = 0;
  S.sec_type[0] = PT[k].sect; S.sec_len[0] = (uint8_t)pt_bars_of(k);
  song_bright(PT[k].sect, 0, pt_bars_of(k));
}

/* changed, not saved (3 Dec): which tracks there are, their notes and length – what a pattern holds – differ from it */
static int pt_changed(void)
{
  if (pt_mode == PT_FREE || pt_cur < 0 || !PT[pt_cur].used) return 0;
  const of_pat *p = &PT[pt_cur];
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *a = &S.L[i], *b = &p->L[i];
    if (a->role == R_INPUT || b->role == R_INPUT) continue;
    if (!a->role != !b->role) return 1;
    if (!a->role) continue;
    if (a->role != b->role || a->bars != b->bars) return 1;
    for (int s = 0; s < RT_STEPS_MAX; s++) { const of_step *x = &a->part[s], *y = &b->part[s];
      if (x->n != y->n) return 1;
      if (x->n && (x->vel != y->vel || x->len != y->len)) return 1;
      for (int j = 0; j < x->n && j < OF_POLY; j++) if (x->note[j] != y->note[j]) return 1; }
  }
  return 0;
}
static void pt_publish(void)
{
  PUB.pt_dirty = (uint8_t)pt_changed();
  PUB.pt_mode = pt_mode; PUB.pt_cur = pt_cur; PUB.pt_cue = pt_cue;
  PUB.pt_bar = pt_bar >= 16 ? 0 : pt_bar; PUB.pt_len = (uint8_t)(pt_cur >= 0 ? pt_bars_of(pt_cur) : OF_BARS);
  PUB.sg_slot = sg_slot; PUB.sg_rep = sg_rep; PUB.sec_loop = sec_loop;
}

/* the band as it is now into pattern k (bars 0: as long as its longest part) */
static void pt_capture(int k, int bars)
{
  of_pat *p = &PT[k];
  memcpy(p->L, S.L, sizeof S.L);
  int longest = OF_BARS;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &p->L[i];
    for (int f = 0; f < F_COUNT; f++) if (ly->feel_pend & (1u << f)) ly->feel[f] = ly->feel_t[f];   /* where it was going */
    ly->feel_pend = 0;
    ly->sustain = 0; ly->expr_cut = 0.0f; ly->cue = 0; ly->pb = 0;
    if (ly->role && ly->role != R_INPUT && ly->bars > longest) longest = ly->bars;
  }
  uint8_t tk = p->used ? (uint8_t)(p->_r & PT_TEMPO) : 0; float tb = p->h.bpm;   /* (its own TEMPO stays, saved again or not) */
  p->h = S.h; p->h.meter1 = (uint8_t)(S.meter % MT_COUNT + 1);   /* (its METER: the song may change it) */
  { int st = S.h.plen >= 2 * OF_BARS && S.h.prog[0] == S.h.prog[1] && S.h.prog[2] == S.h.prog[3] ? 2 : 1;   /* the chords' colour, kept */
    for (int i = 0; i < 4; i++) { S.ptc[k][i] = S.hx[i * st]; S.ptc[k][4 + i] = S.hq[i * st]; }
    p->_r = (uint8_t)st; }                               /* (saved by hand: yours, no longer the composer's) */
  if (tk) { p->_r |= PT_TEMPO; p->h.bpm = tb; }
  int t = sec_type();
  p->sect = (uint8_t)(t < 0 ? 255 : t);
  if (!bars) bars = pt_cur == k && pt_mode != PT_FREE ? pt_bars_of(k) : longest;
  p->bars = (uint8_t)(bars == 1 || bars == 2 || bars == 4 || bars == 8 || bars == 16 ? bars : OF_BARS);
  p->used = 1;
}

/* A pattern is what you saved, as it was (2 Dec): nothing goes into one but a SAVE – no edits that stick, no sound
 * carried into the others. Moving to another pattern, it plays as it was saved; what you had changed and not saved
 * is gone with the move. */
static int pt_same_bytes(const void *a, const void *b, int n)
{
  const uint8_t *x = (const uint8_t *)a, *y = (const uint8_t *)b;
  for (int i = 0; i < n; i++) if (x[i] != y[i]) return 0;
  return 1;
}

/* School 1 (2 Dec, as Ableton, the MPC): a pattern is what plays – which tracks, their notes, how long; a track's
 * sound and its mix (instrument, knobs, FEEL, FX, volume, pan, mute, solo, sends) are the track's, and stay as you set
 * them from pattern to pattern. A track a pattern hasn't is put aside, its sound kept for the next pattern that has it.
 * The same track: the same kind and the same instrument, a sample its same sample. A pattern of another style (THE DEMO's
 * fifteen) is another band: it comes as it was saved. */
static of_layer pt_aside[OF_LAYERS]; static uint8_t pt_aside_on[OF_LAYERS];
static int pt_same_track(const of_layer *a, const of_layer *b)
{
  if (!a->role || a->role != b->role || a->role == R_INPUT || a->engine != b->engine || a->preset != b->preset) return 0;   /* (the same instrument: else the pattern's own) */
  if (a->role == R_AUDIO && (a->au != b->au || a->smp_src != b->smp_src || a->smp != b->smp)) return 0;
  int sa = a->engine == E_SAMPLE || a->engine == E_GRAIN, sb = b->engine == E_SAMPLE || b->engine == E_GRAIN;
  if (sa || sb) return a->engine == b->engine && pt_same_bytes(&a->patch, &b->patch, (int)sizeof a->patch);
  return 1;
}
static void pt_play_from(of_layer *o, const of_layer *p)   /* what plays: the pattern's */
{
  memcpy(o->part, p->part, sizeof o->part);
  o->bars = p->bars; o->seed = p->seed; o->once = p->once; o->rate = p->rate; o->xfade = p->xfade; o->comp = p->comp;
  o->ans_src = p->ans_src; o->ans_mode = p->ans_mode; o->ans_when = p->ans_when; o->ans_len = p->ans_len; o->ans_shift = p->ans_shift;
  memcpy(o->trim, p->trim, sizeof o->trim); o->bar0 = p->bar0; o->tp_lstart = p->tp_lstart; o->tp_llen = p->tp_llen;
  o->loop_steps = p->loop_steps; o->loop_bpm = p->loop_bpm;
}
static void pt_apply_p(const of_pat *p, int k);
static void pt_apply(int k)
{
  static of_pat tmp; tmp = PT[k];
  if (tmp.h.style1 != S.h.style1) {                         /* another style (THE DEMO: one a pattern): another band – as it was saved */
    memset(pt_aside_on, 0, sizeof pt_aside_on); pt_apply_p(&tmp, k); return;
  }
  for (int i = 0; i < OF_LAYERS; i++) {
    const of_layer *live = &S.L[i]; of_layer *nw = &tmp.L[i];
    if (live->role && live->role != R_INPUT && !pt_same_track(live, nw)) { pt_aside[i] = *live; pt_aside_on[i] = 1; }   /* (set aside: its sound kept) */
    if (live->role == R_INPUT && nw->role == R_INPUT) { *nw = *live; continue; }   /* (the input: as it is) */
    const of_layer *src = pt_same_track(live, nw) ? live : (pt_aside_on[i] && pt_same_track(&pt_aside[i], nw)) ? &pt_aside[i] : 0;
    if (src) { static of_layer o; o = *src; pt_play_from(&o, nw); *nw = o; }
  }
  pt_apply_p(&tmp, k);
}
static void pt_apply_p(const of_pat *p, int k)
{
  uint8_t pbk[OF_LAYERS], same[OF_LAYERS];
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    const of_layer *nw = &p->L[i];
    pbk[i] = 255; same[i] = 1;
    if (ly->role == R_INPUT || nw->role == R_INPUT) {
      if (ly->role == R_INPUT && nw->role == R_INPUT) {      /* the live input: its mix and pedals follow, not the plug */
        ly->level = nw->level; ly->pan = nw->pan; ly->pump = nw->pump; ly->rev = nw->rev; ly->dly = nw->dly; ly->width = nw->width;
        ly->mute = nw->mute; ly->solo = nw->solo;
        memcpy(ly->feel, nw->feel, sizeof ly->feel);
        ly->sp_az = nw->sp_az; ly->sp_dist = nw->sp_dist; ly->sp_h = nw->sp_h; ly->sp_move = nw->sp_move; ly->sp_bars = nw->sp_bars; ly->sp_depth = nw->sp_depth;
        ly->gt_on = nw->gt_on; ly->gt_rate = nw->gt_rate; ly->gt_len = nw->gt_len; ly->gt_pat = nw->gt_pat; ly->gt_depth = nw->gt_depth; ly->gt_smooth = nw->gt_smooth;
        memcpy(ly->lfo, nw->lfo, sizeof ly->lfo);
      }
      continue;
    }
    same[i] = ly->role == nw->role && ly->engine == nw->engine && (ly->role != R_AUDIO || (ly->au == nw->au && ly->smp_src == nw->smp_src && ly->smp == nw->smp))
           && ((ly->engine != E_SAMPLE && ly->engine != E_GRAIN) || pt_same_bytes(&ly->patch, &nw->patch, (int)sizeof ly->patch));   /* another sample */
    if (!same[i]) {                                          /* another kind of sound: the old voices can't go on */
      for (int v = 0; v < OF_VOICES; v++) if (V[v].active && V[v].layer == i) V[v].active = 0;
      for (int v = 0; v < OF_DVOICES; v++) if (DV[v].active && DV[v].layer == i) DV[v].active = 0;
    }
    float ex = ly->expr_cut; uint8_t sus = ly->sustain, cue = ly->cue;
    pbk[i] = ly->role ? ly->pb : 0;
    *ly = *nw;
    ly->expr_cut = ex; ly->sustain = sus; ly->cue = cue; ly->pb = 0;
  }
  /* the pedalboards' and tapes' running state: kept where a layer still needs one, a fresh one where it now does */
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    if (pbk[i] == 255 || !(ly->role == R_AUDIO || (ly->role && ly->board_n))) continue;
    if (pbk[i] && pbk[i] < PB_N) { ly->pb = pbk[i]; if (!same[i]) pb_reset(&pbs[ly->pb]); }
  }
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &S.L[i];
    if (pbk[i] == 255 || ly->pb || !(ly->role == R_AUDIO || (ly->role && ly->board_n))) continue;
    ly->pb = (uint8_t)pb_alloc();
  }
  float bpm = S.h.bpm;
  if (p->h.comp && S.h.comp && p->h.comp != S.h.comp && p->h.bpm >= 40.0f) bpm = p->h.bpm;   /* another composition's: its own tempo */
  if ((p->_r & PT_TEMPO) && p->h.bpm >= 40.0f) bpm = p->h.bpm;   /* its own TEMPO, set on PATTERNS (else the tempo goes on as it is) */
  S.h = p->h; S.h.bpm = bpm;
  if (p->h.style1 && p->h.style1 - 1 < ST_COUNT && p->h.style1 - 1 != S.style) {   /* a part of another style (THE DEMO): its style's
                                                            ways for what is written in it now – GENERATE, NEW CHORDS (25 Nov: the jazz part's bass got NU-METAL's riff) */
    int st = p->h.style1 - 1;
    S.style = (uint8_t)st; S.dstyle = STY[st].dstyle; S.bstyle = STY[st].bstyle; S.htags = ST_HTAGS[st];
  }
  if (p->h.meter1 && (p->h.meter1 - 1) % MT_COUNT != g_meter) {   /* its METER: its parts are laid out on it */
    int m = (p->h.meter1 - 1) % MT_COUNT; S.meter = (uint8_t)m; g_meter = m; g_bl = MT_BL[m]; pt_mt_new = 1;
  }                                 /* the tempo is the session's (a composition of another tempo brings it) */
  pt_glide_from = bpm;
  { int st = (p->_r & 3) == 2 ? 2 : 1;                     /* the chords' colour */
    memset(S.hx, 0, sizeof S.hx); memset(S.hq, 0, sizeof S.hq);
    for (int b = 0; b < OF_MAXBARS; b++) if (b / st < 4) { S.hx[b] = S.ptc[k][b / st]; S.hq[b] = S.ptc[k][4 + b / st]; }
      else if (!S.h.user && S.h.prog[b] == S.h.prog[b - 4 * st]) { S.hx[b] = S.hx[b - 4 * st]; S.hq[b] = S.hq[b - 4 * st]; } }   /* (round again, before a TRUGSCHLUSS) */
  trug_again();
  memset(ARP, 0, sizeof ARP);
  pt_sect(k);
  pt_cur = (int8_t)k; pt_bar = 0;
  au_gc();
  VIBE_RELEASE();
  PUB.pt_seq = PUB.pt_seq + 1;
}

/* the next slot of the song with a pattern in it, from slot s on; -1 none */
static int sg_next_used(int s)
{
  for (int t = 0; t < SG.n; t++) { int q = (s + t) % SG.n; if (PT[SG.s[q].pat % PT_N].used) return q; }
  return -1;
}

/* LOCATE: the sequence from slot pt_loc_slot, pt_loc_off bars into it (its passes counted), at the next bar line or
 * now; hold: that pattern then loops (to change it) */
static int8_t pt_loc_slot = -1; static uint16_t pt_loc_off; static uint8_t pt_loc_hold;
static void pt_locate_at(int step, int playing)
{
  int sl = pt_loc_slot; pt_loc_slot = -1;
  if (sl < 0 || sl >= SG.n) return;
  int k = SG.s[sl].pat % PT_N;
  if (!PT[k].used) return;
  int pb = pt_bars_of(k), reps = SG.s[sl].reps ? SG.s[sl].reps : 1;
  int rep = pt_loc_off / pb, bar = pt_loc_off % pb; if (rep >= reps) rep = reps - 1;
  if (pt_mode == PT_FREE) pt_form_keep();
  pt_mode = PT_SONG;
  pt_apply(k);
  sg_slot = (uint8_t)sl; sg_rep = (uint8_t)rep; pt_cue = -1;
  if (playing) { pt_bar = (uint8_t)bar; pt_off = ((step - bar * g_bl) % OF_CYCLE + OF_CYCLE) % OF_CYCLE; }
  else { pt_bar = (uint8_t)(bar ? bar - 1 : 255); pt_off = ((-bar * g_bl) % OF_CYCLE + OF_CYCLE) % OF_CYCLE; }   /* (the first bar line counts it) */
  if (pt_loc_hold) pt_mode = PT_HOLD;
  if (PT[k].sect < SC_COUNT) { S.sec_bar = (uint8_t)bar; song_bright(PT[k].sect, bar, pb); }
}

/* a bar line of the cycle (step: the cycle's step): the song moves on; 1 = another pattern came in */
static int pt_bar_line(int step)
{
  int in = -1;
  if (pt_loc_slot >= 0) { pt_locate_at(step, 1); pt_publish(); return 1; }
  if (pt_cue >= 0 && !PT[pt_cue].used) pt_cue = -1;
  if (pt_cue >= 0) { in = pt_cue; pt_cue = -1; }
  else if (pt_mode != PT_FREE && pt_cur >= 0) {
    pt_bar++;
    if (pt_bar >= pt_bars_of(pt_cur)) {
      pt_bar = 0; pt_off = step;
      if (pt_mode == PT_SONG && SG.n && !sec_loop) {    /* (LOOP: this pattern again, the sequence waits) */
        int reps = SG.s[sg_slot % SG.n].reps ? SG.s[sg_slot % SG.n].reps : 1;
        if (++sg_rep >= reps) {
          sg_rep = 0;
          int nx = sg_slot + 1;
          if (nx >= SG.n && !SG.loop) {                      /* the end: the band stops, ready to play the song again */
            sg_slot = sg_start; pt_stop_now = 1; pt_end_hold = 1;
            int q = sg_next_used(sg_slot); if (q >= 0) { sg_slot = (uint8_t)q; pt_cue = (int8_t)SG.s[q].pat; }
            pt_publish();
            return 0;
          }
          if (nx >= SG.n && SG.n > 1 && PT[SG.s[0].pat % PT_N].sect == SC_INTRO && (PT[SG.s[0].pat % PT_N]._r & 0x80)) nx = 1;   /* round again, past the intro */
          int q = sg_next_used(nx % SG.n);
          if (q >= 0) { sg_slot = (uint8_t)q; in = SG.s[q].pat; }
        }
      }
    }
  }
  else if (pt_mode == PT_SONG && SG.n) {                    /* its pattern was cleared: on to the next slot */
    int q = sg_next_used((sg_slot + 1) % SG.n);
    if (q >= 0) { sg_slot = (uint8_t)q; sg_rep = 0; in = SG.s[q].pat; }
  }
  if (in >= 0) { pt_apply(in); pt_off = step; pt_end_hold = 0; }
  if (pt_mode != PT_FREE && pt_cur >= 0 && PT[pt_cur].sect < SC_COUNT) { S.sec_bar = pt_bar; song_bright(PT[pt_cur].sect, pt_bar, pt_bars_of(pt_cur)); }
  pt_publish();
  return in >= 0;
}

/* SEGUE: from the composition in slot s to the one in slot s + 1, two patterns in between, as a band changes songs –
 * OUT: s's pattern with its drums and bass at full, the rest fading out, the tempo gliding to the next one's;
 * IN: the next pattern with its own drums and bass, the rest fading in. 2, 4 or 8 bars each. 1 = made */
static int pt_segue(int s, int bars)
{
  if (bars != 2 && bars != 4 && bars != 8) bars = 4;
  if (s < 0 || s + 1 >= SG.n || SG.n + 2 > SG_N) return 0;
  int ka = SG.s[s].pat % PT_N, kb = SG.s[s + 1].pat % PT_N, f[2], nf = 0;
  if (!PT[ka].used || !PT[kb].used) return 0;
  for (int k = 0; k < PT_N && nf < 2; k++) if (!PT[k].used) f[nf++] = k;
  if (nf < 2) return 0;
  for (int w = 0; w < 2; w++) {
    of_pat *p = &PT[f[w]];
    const of_pat *src = &PT[w ? kb : ka];
    *p = *src;
    p->bars = (uint8_t)bars; p->_r = (uint8_t)((src->_r & 3) | (w ? 0 : PT_GLIDE));
    p->sect = w ? SC_BUILD : SC_BREAK;
    for (int i = 0; i < OF_LAYERS; i++) {
      of_layer *ly = &p->L[i];
      ly->xfade = 0;
      if (ly->role && ly->role != R_DRUMS && ly->role != R_PERC && ly->role != R_BASS) ly->xfade = (uint8_t)(w ? 2 : 1);
    }
    for (int i = 0; i < 8; i++) S.ptc[f[w]][i] = S.ptc[w ? kb : ka][i];
  }
  for (int q = SG.n - 1; q > s; q--) SG.s[q + 2] = SG.s[q];
  SG.s[s + 1].pat = (uint8_t)f[0]; SG.s[s + 1].reps = 1;
  SG.s[s + 2].pat = (uint8_t)f[1]; SG.s[s + 2].reps = 1;
  SG.n = (uint8_t)(SG.n + 2);
  return 1;
}
/* REPEATS: a composer's pattern playing in the sequence – which bar of its slot this is, of how many. A pattern
 * plays its 4 bars over and over in a long section; on its repeats the drum fill keeps to the end of each 8-bar
 * phrase and of the slot, and the passes in between leave a few notes out. Yours (and LOOP) play as saved. 1 = yes */
static int pt_rep_info(int *bar_in_slot, int *slot_bars)
{
  if (pt_mode != PT_SONG || pt_cur < 0 || !SG.n || sec_loop || !(PT[pt_cur]._r & 0x80)) return 0;
  int pb = pt_bars_of(pt_cur), reps = SG.s[sg_slot % SG.n].reps ? SG.s[sg_slot % SG.n].reps : 1;
  *slot_bars = pb * reps; *bar_in_slot = sg_rep * pb + pt_bar;
  return 1;
}

/* how far into the playing pattern (0..1), and a layer's SEGUE gain */
static float pt_progress(void)
{
  if (pt_mode == PT_FREE || pt_cur < 0) return 0.0f;
  if (pt_end_hold) return 1.0f;
  double rp = a_pos_now() - pt_off; if (rp < 0) rp += OF_CYCLE;
  float p = (float)(rp / (double)(pt_bars_of(pt_cur) * g_bl));
  return p < 0.0f ? 0.0f : p > 1.0f ? 1.0f : p;
}
static float pt_xfade_gain(const of_layer *ly, float p)
{
  if (!ly->xfade || pt_mode == PT_FREE || pt_cur < 0) return 1.0f;
  return ly->xfade == 1 ? vd_sin(0.25f * (1.0f - p)) : vd_sin(0.25f * p);   /* (equal power, a quarter turn) */
}

/* back to the composer: the layers stay as the pattern left them */
static void pt_free(void)
{
  pt_mode = PT_FREE; pt_cur = -1; pt_cue = -1;
  pt_form_back();
}

/* the PLAY button: a song starts again from its first slot, a held pattern from its bar 1 */
static void pt_on_play(void)
{
  pt_off = 0;
  if (pt_mode == PT_SONG && SG.n) {
    int q = sg_next_used(sg_start % SG.n);
    if (q >= 0) { sg_slot = (uint8_t)q; sg_rep = 0; pt_cue = (int8_t)SG.s[q].pat; }
  } else if (pt_mode == PT_HOLD && pt_cur >= 0) pt_bar = 255;   /* the first bar line counts as bar 1 */
  pt_publish();
}

/* C_PAT: a = PO_*, b = the pattern or slot, f = the value. playing: the band runs. 1 = the band changed */
static int pt_cmd(int op, int b, float f, int playing)
{
  int changed = 0;
  int k = b % PT_N;
  switch (op) {
  case PO_SAVE: pt_capture(k, (int)f); break;
  case PO_SEGUE: PUB.segue_ok = (uint8_t)(pt_segue(b, (int)f) ? 1 : 2); break;   /* (b: the slot it starts from, f: bars each) */
  case PO_CLEAR:
    PT[k].used = 0;
    if (pt_cue == k) pt_cue = -1;
    if (pt_cur == k) { if (pt_mode == PT_SONG) pt_cur = -1; else pt_free(); }
    au_gc();
    break;
  case PO_CUE:
    if (!PT[k].used) break;
    if (pt_mode == PT_FREE) pt_form_keep();
    pt_mode = PT_HOLD;
    if (playing) pt_cue = (int8_t)k; else { pt_apply(k); pt_off = 0; pt_bar = 255; changed = 1; }
    break;
  case PO_LEN: {
    int v = (int)f;
    if (v == 1 || v == 2 || v == 4 || v == 8 || v == 16) {
      PT[k].bars = (uint8_t)v;
      if (pt_cur == k) { if (pt_bar >= v && pt_bar != 255) pt_bar = (uint8_t)(v - 1); if (PT[k].sect < SC_COUNT) S.sec_len[0] = (uint8_t)v; }
    }
    break; }
  case PO_SLOT_PAT: if (b < SG.n) SG.s[b].pat = (uint8_t)((int)f % PT_N); break;
  case PO_TEMPO:                                          /* b: the pattern, f: its TEMPO (0: SAME – the tempo goes on) */
    if (b < PT_N && PT[b].used) {
      if (f < 40.0f) PT[b]._r &= (uint8_t)~PT_TEMPO; else { PT[b]._r |= PT_TEMPO; PT[b].h.bpm = f > 300.0f ? 300.0f : f; }
      if (pt_mode != PT_FREE && pt_cur == b && f >= 40.0f) S.h.bpm = PT[b].h.bpm;   /* (playing it: heard now) */
    }
    break;
  case PO_SLOT_REPS: if (b < SG.n) { int r = (int)f; SG.s[b].reps = (uint8_t)(r < 1 ? 1 : r > 64 ? 64 : r); } break;
  case PO_INSERT:
    if (SG.n >= SG_N) break;
    if (b > SG.n) b = SG.n;
    for (int i = SG.n; i > b; i--) SG.s[i] = SG.s[i - 1];
    SG.s[b].pat = (uint8_t)((int)f % PT_N); SG.s[b].reps = 1;
    SG.n++;
    if (pt_mode == PT_SONG && sg_slot >= b && SG.n > 1) sg_slot++;
    break;
  case PO_DELETE:
    if (b >= SG.n) break;
    for (int i = b; i < SG.n - 1; i++) SG.s[i] = SG.s[i + 1];
    SG.n--;
    if (sg_slot > b) sg_slot--;
    if (sg_start > b) sg_start--;
    if (sg_slot >= SG.n) sg_slot = 0;
    if (sg_start >= SG.n) sg_start = 0;
    if (!SG.n && pt_mode == PT_SONG) pt_mode = PT_HOLD;
    break;
  case PO_SONG: {
    if (!SG.n) break;
    int q = sg_next_used(b % SG.n);
    if (q < 0) break;
    if (pt_mode == PT_FREE) pt_form_keep();
    pt_mode = PT_SONG; sg_start = (uint8_t)q; sg_slot = (uint8_t)q; sg_rep = 0;
    if (playing) pt_cue = (int8_t)SG.s[q].pat; else { pt_apply(SG.s[q].pat); pt_off = 0; pt_cue = (int8_t)SG.s[q].pat; changed = 1; }
    break; }
  case PO_STOP: if (pt_mode == PT_SONG) pt_mode = pt_cur >= 0 ? PT_HOLD : PT_FREE; if (pt_mode == PT_FREE) pt_free(); break;
  case PO_FREE: pt_free(); break;
  case PO_LOOP: SG.loop = (uint8_t)(f > 0.5f); break;
  case PO_LOOPSEC: sec_loop = (uint8_t)(f > 0.5f); break;
  default: break;
  }
  pt_publish();
  return changed;
}

/* KEEP / NEXT (PO_KEEP): the band as it is now into pattern k, into the sequence at slot at (255: not), and from now
 * on you're in it: it loops. The one you came from stays as it was saved; the new one starts as its copy (its length,
 * its kind of section). rel: steps since pt_off */
static void pt_keep(int k, int at, double rel, int playing)
{
  k %= PT_N;
  int from = pt_mode != PT_FREE && pt_cur >= 0 && PT[pt_cur].used ? pt_cur : -1;
  pt_capture(k, from >= 0 ? pt_bars_of(from) : 0);
  if (from >= 0) PT[k].sect = PT[from].sect;
  if (at != 255 && SG.n < SG_N) {
    if (at > SG.n) at = SG.n;
    for (int i = SG.n; i > at; i--) SG.s[i] = SG.s[i - 1];
    SG.s[at].pat = (uint8_t)k; SG.s[at].reps = 1; SG.n++;
    if (sg_start >= at && SG.n > 1) sg_start++;
    sg_slot = (uint8_t)at; sg_rep = 0;
  }
  if (pt_mode == PT_FREE) { pt_form_keep(); pt_sect(k); }
  pt_mode = PT_HOLD; pt_cur = (int8_t)k; pt_cue = -1;
  if (playing) { if (rel < 0) rel = 0; pt_bar = (uint8_t)((int)(rel / g_bl) % pt_bars_of(k)); S.sec_bar = pt_bar; }
  else { pt_off = 0; pt_bar = 255; }
  pt_publish();
}

/* the composer's groove as patterns in a sequence: each kind of section in the form (intro, verse, chorus…) becomes a
 * pattern of that kind – its chords, its parts – and the sequence plays them in the form's order, as long as each
 * lasts. Your own patterns stay; the composer's earlier ones make room. playing: from the next bar (past the intro). */
static int pt_cmd(int op, int b, float f, int playing);
static void pt_from_form(int playing)
{
  if (S.form == FORM_LOOP || !S.nsec) return;
  { int any = 0; for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role) any = 1; if (!any) return; }   /* (an empty band: nothing to keep) */
  for (int k = 0; k < PT_N; k++) if (PT[k].used && (PT[k]._r & 0x80)) PT[k].used = 0;
  int map[SC_COUNT]; for (int t = 0; t < SC_COUNT; t++) map[t] = -1;
  int n = S.nsec > SG_N ? SG_N : S.nsec;
  uint8_t keep_sec = S.sec, keep_bar = S.sec_bar, kc = S.keychg;
  int last_ch = -1, nch = 0; if (kc) for (int i = 0; i < n; i++) if (S.sec_type[i] == SC_CHORUS) { last_ch = i; nch++; }
  if (nch < 2) last_ch = -1;                             /* (one chorus: no key change, it would be every pass) */
  SG.n = 0;
  for (int i = 0; i < n; i++) {
    int t = S.sec_type[i] % SC_COUNT, bars = S.sec_len[i] ? S.sec_len[i] : 8;
    int pb = bars >= 16 ? 16 : bars >= 8 ? 8 : bars >= 4 ? 4 : bars >= 2 ? 2 : 1;
    S.keychg = (uint8_t)(i == last_ch);                   /* KEY CHANGE: the last chorus its own pattern, a step up */
    if (i == last_ch && map[t] >= 0) {
      int k = -1; for (int j = 0; j < PT_N; j++) if (!PT[j].used) { k = j; break; }
      if (k >= 0) { S.sec = (uint8_t)i; S.sec_bar = 0; song_harmony(); pt_capture(k, pb); PT[k]._r |= 0x80;
        int r = bars / pt_bars_of(k); if (r < 1) r = 1; SG.s[SG.n].pat = (uint8_t)k; SG.s[SG.n].reps = (uint8_t)r; SG.n++; continue; }
    }
    if (map[t] >= 0 && (S.arc_on || trug_at(i))) {         /* (or it has a TRUGSCHLUSS: a pattern of its own) */                       /* ARC: a section that comes back, a step further – the band evolved once */
      int k = -1; for (int j = 0; j < PT_N; j++) if (!PT[j].used) { k = j; break; }
      if (k >= 0) { S.sec = (uint8_t)i; S.sec_bar = 0; song_harmony(); if (S.arc_on) comp_evolve(); pt_capture(k, pb); PT[k]._r |= 0x80; if (S.arc_on) map[t] = k;
        int r = bars / pt_bars_of(k); if (r < 1) r = 1; SG.s[SG.n].pat = (uint8_t)k; SG.s[SG.n].reps = (uint8_t)r; SG.n++; continue; }
    }
    if (map[t] < 0) {
      int k = -1; for (int j = 0; j < PT_N; j++) if (!PT[j].used) { k = j; break; }
      if (k < 0) break;                                   /* (sixteen pads full: the rest as it was) */
      S.sec = (uint8_t)i; S.sec_bar = 0;
      song_harmony();                                     /* its chords, its parts */
      pt_capture(k, pb);
      PT[k]._r |= 0x80;                                   /* the composer's */
      map[t] = k;
    }
    int r = bars / pt_bars_of(map[t]); if (r < 1) r = 1;
    SG.s[SG.n].pat = (uint8_t)map[t]; SG.s[SG.n].reps = (uint8_t)r; SG.n++;
  }
  S.sec = keep_sec; S.sec_bar = keep_bar; S.keychg = kc;
  SG.loop = 1;
  if (SG.n < n) {                                        /* (the pads were full: not the whole form, so the composer plays it) */
    for (int k = 0; k < PT_N; k++) if (PT[k].used && (PT[k]._r & 0x80)) PT[k].used = 0;
    SG.n = 0; return; }
  if (!SG.n) return;
  int start = playing && SG.n > 1 && PT[SG.s[0].pat % PT_N].sect == SC_INTRO ? 1 : 0;   /* a band already playing skips the intro */
  pt_cmd(PO_SONG, start, 0.0f, playing);
}

/* a session cleared or loaded, a new groove: no pattern holds the band */
static void pt_reset(int clear)
{
  pt_mode = PT_FREE; pt_cur = -1; pt_cue = -1; pt_off = 0; pt_bar = 0; pt_form_kept = 0; pt_stop_now = 0; pt_end_hold = 0; sec_loop = 0;
  sg_slot = sg_rep = sg_start = 0;
  if (clear) { for (int k = 0; k < PT_N; k++) PT[k].used = 0; SG.n = 0; SG.loop = 1; }
  pt_publish();
}

#endif
