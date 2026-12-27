/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SEQ page (K6): the selected layer's part as a piano roll, the pads as the 16 steps of one bar, and REC.
 * The part is read from UL (the watched layer); steps are written with C_STEP, recording runs in the audio flow
 * (C_REC, overfall.c). Notes you set or record are the player's: the composer leaves them alone.
 *
 *   PADS     a step of the bar on knob 1: empty – the pen note goes in; with notes – cleared
 *   KNOBS    1 the bar, 2 the pen note, 3 its length, 4 its velocity
 *   REC / F1 record (count-in, then OVERDUB / REPLACE / CLEAN as REC says), again: stop
 *   F2 MODE  F3 UNDO (the last pass, or a clear)  F4 CLEAR (twice: the whole part)  F5 REC's settings  F6 the layer
 *
 * WRITE (the tab after SEQ): the composer writes the bar on the wheel, or the whole part, when you ask – chords on the
 * progression, a lead on the chord tones, a beat in the style. Knobs: 1 THIS BAR / ALL BARS, 2 BUSY (AS IT IS, 0..100 %),
 * 3 HEIGHT (octaves), 4 COMPOSER for this layer (AUTO: it writes along; ON REQUEST: only WRITE). F1 WRITE (again: another
 * take), F2 your own notes KEEP / REPLACE, F3 UNDO, F6 the layer.
 *
 * PLAYS (the tab after WRITE): knob 2 GRID – the part's steps: 1/8, 1/8T (triplets), 1/16, QUINT (five to a beat), 1/16T,
 * 1/32; each step its own notes, the part moved onto the new grid (finer than 1/16: 8 bars at most, the pads half a
 * bar at a time). When the layer plays – every pass (a loop, as always), or ONCE: its bars once when a
 * section starts (any, or one kind: the chorus, the drop…) and then silent, or from the next bar at F1 FIRE. A riser
 * before the drop, a vocal shout at the chorus, a crash on the first beat: placed once in the song, not every loop.
 */
#ifndef OF_SEQUI_H
#define OF_SEQUI_H

static int sq_bar;                       /* the bar the pads show */
static int sq_pen[OF_LAYERS], sq_len = 3, sq_vel = 100;   /* the pen: its note per layer, its length (quarter steps - 1), velocity */
static uint8_t sq_rb;                    /* PUB.rec_startband seen */
static int sq_tab;                       /* 0 SEQ, 1 WRITE, 2 PLAYS */
static void sq_tab_reset(void) { sq_tab = 0; }
/* PLAYS: its name (0 every pass, 1 every section, 2 + SC_*) */
static void once_name(int v, char *o)
{
  const char *q = v == 0 ? "OFF" : v == 1 ? "SECTIONS" : SECT_NAME[(v - 2) % SC_COUNT];   /* (once at: every section's start, or that one) */
  int n = 0; while (*q) o[n++] = *q++; o[n] = 0;
}
static int wr_all, wr_busy = 11, wr_oct, wr_keep = 1;   /* WRITE: all bars, BUSY (11 = as it is), HEIGHT, keep your notes */

static int sq_drum(int l) { return PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC || PUB.engine[l] == E_DRUM || PUB.kit[l] < KIT_MAX; }
static int sq_bars(int l) { int b = ul_for == l && UL.bars ? UL.bars : OF_BARS, m = ul_for == l ? ly_maxbars(&UL) : OF_MAXBARS; return b > m ? m : b; }
/* the layer's grid (PLAYS: GRID): its steps per bar; the pads show a bar, or half of one on a grid finer than 16 */
static int sq_spb(int l) { return ul_for == l ? ly_spb(&UL) : g_bl; }
static int sq_pp(int l) { return (sq_spb(l) + 15) / 16; }           /* pad pages per bar (16 pads a page) */
static int sq_half;                                                  /* which half of the bar the pads show */
static int sq_cur;                                                   /* the step knob 1 is on, of those (24 Nov: without pads – DATA pushed sets it) */
static int sq_per(int l) { int pp = sq_pp(l); return (sq_spb(l) + pp - 1) / pp; }   /* steps on a page */
static int sq_padstep(int l, int pad) { int spb = sq_spb(l), pp = sq_pp(l), per = sq_per(l), j = (sq_half % pp) * per + pad; return pad < per && j < spb ? sq_bar * spb + j : -1; }
/* the drum machine's drums by name, one note each (a sample kit keeps its numbers: its own pads) */
static const uint8_t SQ_DN[11] = { 36, 38, 39, 42, 46, 37, 45, 48, 70, 51, 49 };
static const char *const SQ_DNAME[11] = { "KICK", "SNARE", "CLAP", "HAT", "OPEN HAT", "RIM", "LOW TOM", "HIGH TOM", "SHAKER", "RIDE", "CRASH" };
/* a PERCUSSION lane's (24 Nov): the hand percussion and the mid tom too */
static const uint8_t SQ_PN[17] = { 36, 38, 39, 42, 46, 37, 45, 47, 48, 70, 51, 49, 62, 63, 64, 56, 54 };
static const char *const SQ_PNAME[18] = { "KICK", "SNARE", "CLAP", "HAT", "OPEN HAT", "RIM", "LOW TOM", "MID TOM", "HIGH TOM", "SHAKER", "RIDE", "CRASH",
                                          "CONGA MUTE", "CONGA HIGH", "CONGA LOW", "COWBELL", "TAMBOURINE", "CLAVES" };
/* drums EDIT takes (not a sliced loop, a take): their steps are set in EDIT only, SEQ shows them (26 Dec) */
static int sq_edonly(int l) { return sq_drum(l) && PUB.role[l] && PUB.role[l] < R_TAKE; }
static int sq_named(int l) { return sq_drum(l) && PUB.kit[l] >= KIT_MAX; }
static int sq_pc(int l) { return PUB.role[l] == R_PERC; }
static int sq_dn_n(int l) { return sq_pc(l) ? 18 : 11; }
static int sq_dn_at(int l, int k) { return sq_pc(l) ? (k < 17 ? SQ_PN[k] : 75) : SQ_DN[k]; }
static const char *sq_dn_name(int l, int k) { return sq_pc(l) ? SQ_PNAME[k] : SQ_DNAME[k]; }
static int sq_dkl(int l, int note) { for (int k = 0; k < sq_dn_n(l); k++) if (sq_dn_at(l, k) == note) return k; return -1; }
static int sq_pen_note(int l) { return sq_pen[l] ? sq_pen[l] : sq_drum(l) ? 36 : 60; }

/* a key played on the layer: the pen takes it */
static void sq_heard(int l, int note) { if (l >= 0 && l < OF_LAYERS) sq_pen[l] = note; }

static void sq_rec_toggle(void)
{
  int l = u_sel;
  if (PUB.rec_state) { cmd_send(C_REC, (uint8_t)l, RO_STOP, 0, 0.0f); toast("REC STOPPED"); return; }
  if (!PUB.role[l] || PUB.role[l] == R_INPUT || (PUB.role[l] == R_AUDIO && !(ul_for == l && UL.byhand == 2))) { toast("NOTES ARE RECORDED INTO A PLAYED TRACK"); return; }   /* (a sample lane ON STEPS: its keys, 29 Nov) */
  cmd_send(C_REC, (uint8_t)l, RO_START, 0, 0.0f);
  toast(RCS.count ? "REC: COUNT-IN" : "REC");
}

static void sq_work(void)
{
  uint8_t b = PUB.rec_startband;
  if (b != sq_rb) { sq_rb = b; u_playing = 1; }           /* REC started the band */
}

static int seq_event(const vibe_event *e)
{
  int l = u_sel;
  if (!PUB.role[l]) return 0;
  int bars = sq_bars(l);
  if (sq_bar >= bars) sq_bar = bars - 1;
  if ((e->type == VIBE_EV_PAD || (e->type == VIBE_EV_BUTTON && e->id == VB_DATA_PUSH)) && sq_tab == 0) {   /* a pad: its step; DATA pushed: knob 1's */
    int pid = e->type == VIBE_EV_PAD ? e->id : sq_cur;
    if (!e->down || pid >= 16) return 1;
    if (e->type == VIBE_EV_PAD) sq_cur = pid;
    if (sq_edonly(l)) { toast("DRUMS: STEP BY STEP IN EDIT (F2 ON HOME)"); return 1; }   /* (26 Dec: drums are edited in EDIT only –
                                                           a tap here cleared the whole step, every drum on it) */
    int step = sq_padstep(l, pid);
    if (step < 0 || step >= RT_STEPS_MAX) return 1;
    int has = ul_for == l && UL.part[step].n;
    if (has) cmd_send(C_STEP, (uint8_t)l, (uint8_t)step, SO_CLEAR, 0.0f);
    else cmd_send(C_STEP, (uint8_t)l, (uint8_t)step, SO_SET, (float)(sq_pen_note(l) | sq_vel << 8 | sq_len << 16));
    if (ul_for == l) { of_step *st = &UL.part[step]; if (has) { st->n = 0; st->roll = 0; } else { st->n = 1; st->note[0] = (uint8_t)sq_pen_note(l); st->vel = (uint8_t)sq_vel; st->len = (uint8_t)sq_len; } st->hand = 1; ul_hold = vibe_frames() + (uint64_t)(SR * 0.3f); }
    return 1;
  }
  if (sq_tab == 2 && e->type == VIBE_EV_ENCODER && e->id == VE_1) {   /* PLAYS */
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0, v = PUB.once[l] + d;
    if (v < 0) v = 0; if (v > 1 + SC_COUNT) v = 1 + SC_COUNT;
    cmd_send(C_ONCE, (uint8_t)l, (uint8_t)v, 0, 0.0f); PUB.once[l] = (uint8_t)v;
    return 1;
  }
  if (sq_tab == 2 && e->type == VIBE_EV_ENCODER && e->id == VE_2) {   /* GRID: sixteenths, triplets, quintuplets... */
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d || ul_for != l) return 1;
    static const uint8_t ORD[RT_COUNT] = { RT_8, RT_8T, RT_16, RT_5, RT_16T, RT_32 };   /* (coarse to fine) */
    int k = 0; while (k < RT_COUNT && ORD[k] != UL.rate % RT_COUNT) k++;
    k += d; if (k < 0) k = 0; if (k >= RT_COUNT) k = RT_COUNT - 1;
    int v = ORD[k];
    if (v == UL.rate) return 1;
    cmd_send(C_RATE, (uint8_t)l, (uint8_t)v, 0, 0.0f); UL.rate = (uint8_t)v; ul_hold = vibe_frames() + (uint64_t)(SR * 0.3f);
    sq_half = 0;
    toast(RT_WHAT[v]);
    return 1;
  }
  if (sq_tab == 2 && e->type == VIBE_EV_ENCODER && e->id >= VE_3 && e->id <= VE_4) return 1;
  if (sq_tab == 2 && e->type == VIBE_EV_BUTTON && e->down && e->id == VB_F1) {
    if (!PUB.once[l]) { toast("IT LOOPS: KNOB 1 FOR ONCE AT A SECTION"); return 1; }
    cmd_send(C_FIRE, (uint8_t)l, 0, 0, 0.0f); toast("ONCE, FROM THE NEXT BAR"); return 1;
  }
  if (sq_tab == 2 && e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_F2 || e->id == VB_F3 || e->id == VB_F4 || e->id == VB_F5)) return 1;
  if (sq_tab == 1 && ul_for == l && UL.comp == LC_ANSWER && e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_3) {   /* ANSWERS */
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_1) {                                 /* what it listens to: what you play, or one layer (itself too) */
      int v = UL.ans_src == 255 ? -1 : UL.ans_src, k = 0;
      do { v += d; if (v < -1) v = -1; if (v >= OF_LAYERS) { v = OF_LAYERS - 1; break; } if (++k > 20) break; } while (v >= 0 && !PUB.role[v]);
      if (v >= 0 && !PUB.role[v]) v = UL.ans_src == 255 ? -1 : UL.ans_src;
      int was = UL.ans_src;
      UL.ans_src = (uint8_t)(v < 0 ? 255 : v); cmd_send(C_ANSWER, (uint8_t)l, 0, 0, (float)UL.ans_src);
      if ((was == 255) != (UL.ans_src == 255) && UL.ans_mode != AM2_CANON) {   /* your hands: IN TURN (it waits for you); a lane playing on: BEHIND */
        UL.ans_when = UL.ans_src == 255 ? 0 : 1; cmd_send(C_ANSWER, (uint8_t)l, 2, 0, (float)UL.ans_when);
        toast(UL.ans_when ? "A TRACK: IT ANSWERS EVERY LENGTH BARS (BEHIND)" : "WHAT YOU PLAY: IT WAITS UNTIL YOU STOP (IN TURN)"); }
    } else if (e->id == VE_2) {
      int v = UL.ans_mode + d; if (v < 0) v = 0; if (v >= AM2_COUNT) v = AM2_COUNT - 1;
      if (v == AM2_CANON && UL.ans_src == l) v = AM2_CONTINUE;   /* (on itself: no round over your own notes) */
      UL.ans_mode = (uint8_t)v; cmd_send(C_ANSWER, (uint8_t)l, 1, 0, (float)v);
      static const char *const W[AM2_COUNT] = { "ECHO: YOUR PHRASE AGAIN", "REVERSE: YOUR PHRASE BACKWARDS", "CONTINUE: IT GOES ON WITH YOUR IDEA", "CANON: YOUR PHRASE BEHIND YOU, A ROUND" };
      toast(W[v]);
    } else {
      static const int8_t SH[7] = { -7, -2, 0, 2, 4, 5, 7 };
      int k = 2; for (int j = 0; j < 7; j++) if (SH[j] == UL.ans_shift) k = j;
      k += d; if (k < 0) k = 0; if (k > 6) k = 6;
      UL.ans_shift = SH[k]; cmd_send(C_ANSWER, (uint8_t)l, 4, 0, (float)SH[k]);
    }
    return 1;
  }
  if (sq_tab == 1 && ul_for == l && UL.comp == LC_ANSWER && e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_F1 || e->id == VB_F2)) {
    if (e->id == VB_F1) { if (UL.ans_mode == AM2_CANON) { toast("A CANON IS ALWAYS BEHIND YOU"); return 1; }
      UL.ans_when = !UL.ans_when; cmd_send(C_ANSWER, (uint8_t)l, 2, 0, (float)UL.ans_when);
      toast(UL.ans_when ? "BEHIND: EVERY LENGTH BARS, WHAT YOU PLAYED BEFORE" : "IN TURN: IT WAITS UNTIL YOU STOP, THEN ANSWERS"); }
    else { int v = UL.ans_len == 1 ? 2 : UL.ans_len == 2 ? 4 : 1; UL.ans_len = (uint8_t)v; cmd_send(C_ANSWER, (uint8_t)l, 3, 0, (float)v); }
    return 1;
  }
  if (sq_tab == 1 && e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_4) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_1) wr_all = d > 0;
    else if (e->id == VE_4 && (PUB.role[l] == R_DRUMS || PUB.role[l] == R_BASS)) {   /* BEAT / BASS LINE: how GENERATE writes them from now on */
      int bs = PUB.role[l] == R_BASS, n = bs ? BS_COUNT : DS_COUNT, v = ((bs ? PUB.bstyle : PUB.dstyle) + d + n) % n;
      cmd_send(C_BEAT, 0, (uint8_t)bs, (uint8_t)v, 0.0f); if (bs) PUB.bstyle = (uint8_t)v; else PUB.dstyle = (uint8_t)v;
      toast(bs ? "BASS LINE: GENERATE WRITES IT SO (F1)" : "BEAT: GENERATE WRITES IT SO (F1)"); return 1;
    }
    else if (e->id == VE_2) { if (PUB.role[l] == R_PAD || PUB.role[l] == R_TEXTURE) return 1;   /* (BUSY: nothing to make busier on a pad or SFX) */
      wr_busy += d; if (wr_busy < 0) wr_busy = 0; if (wr_busy > 11) wr_busy = 11; }
    else if (e->id == VE_3) { if (sq_drum(l)) return 1; wr_oct += d; if (wr_oct < -2) wr_oct = -2; if (wr_oct > 2) wr_oct = 2; }
    else if (ul_for == l && UL.comp == LC_ANSWER) { int v = UL.comp + d;   /* (knob 4: only an ANSWERS lane's – back to a plain one) */ if (v < 0) v = 0; if (v >= LC_COUNT) v = LC_COUNT - 1;
           if (sq_drum(l) && v == LC_ANSWER) v = LC_REQUEST;   /* (a kit does not answer) */
           cmd_send(C_LCOMP, (uint8_t)l, (uint8_t)v, 0, 0.0f); if (ul_for == l) UL.comp = (uint8_t)v;
           toast(v == LC_ANSWER ? "ANSWERS: IT LISTENS AND PLAYS BACK (KNOBS 1-3, F1, F2)" : v ? "ON REQUEST: ONLY WRITE CHANGES ITS NOTES" : "AUTO: THE COMPOSER WRITES ALONG"); }
    return 1;
  }
  if (sq_tab == 1 && e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_F1 || e->id == VB_F2 || e->id == VB_F4 || e->id == VB_F5)) {
    if (e->id == VB_F1) {
      cmd_send(C_WRITE, (uint8_t)l, wr_all ? 255 : (uint8_t)sq_bar, 0, (float)(wr_busy | (wr_oct + 2) << 4 | wr_keep << 8));
      ul_hold = 0;
      toast(wr_all ? "WRITTEN: THE WHOLE PART (F1: ANOTHER, F3: UNDO)" : "WRITTEN: THIS BAR (F1: ANOTHER, F3: UNDO)");
    } else if (e->id == VB_F2) { wr_keep = !wr_keep; toast(wr_keep ? "YOUR NOTES STAY" : "YOUR NOTES ARE WRITTEN OVER"); }
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_1 && !u_shift && sq_tab == 0) {      /* the step, over the bars (DATA pushed sets it, as a pad) */
      int spb = sq_spb(l), per = sq_per(l), pp = sq_pp(l), pos = sq_bar * spb + (sq_half % pp) * per + sq_cur + d;
      if (pos < 0) pos = 0; if (pos >= bars * spb) pos = bars * spb - 1;
      sq_bar = pos / spb; sq_half = (pos % spb) / per; sq_cur = (pos % spb) % per; return 1; }
    if (e->id == VE_DATA || e->id == VE_1) {             /* the bar (on a fine grid: half a bar at a time); SHIFT + knob 1 */
      int pp = sq_pp(l), at = sq_bar * pp + sq_half % pp + d;
      if (at < 0) at = 0; if (at >= bars * pp) at = bars * pp - 1;
      sq_bar = at / pp; sq_half = at % pp; return 1; }
    if (sq_edonly(l) && (e->id == VE_2 || e->id == VE_3 || e->id == VE_4)) return 1;   /* (drums: no pen – EDIT) */
    if (e->id == VE_2 && sq_named(l)) { int k = sq_dkl(l, sq_pen_note(l)); k = k < 0 ? 0 : k + d; if (k < 0) k = 0; if (k >= sq_dn_n(l)) k = sq_dn_n(l) - 1; sq_pen[l] = sq_dn_at(l, k); return 1; }   /* (drums: one by name) */
    if (e->id == VE_2) { int n = sq_pen_note(l) + d; sq_pen[l] = n < 0 ? 0 : n > 127 ? 127 : n; return 1; }
    if (e->id == VE_3) { int s = (sq_len + 1) / 4 + d; if (s < 1) s = 1; if (s > 16) s = 16; sq_len = s * 4 - 1; return 1; }
    if (e->id == VE_4) { sq_vel += d * 4; if (sq_vel < 1) sq_vel = 1; if (sq_vel > 127) sq_vel = 127; return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: sq_rec_toggle(); return 1;
  case VB_F2: rp_change(RP_MODE, 1, 1); toast(RM_NAME[RCS.mode % 3]); return 1;
  case VB_F3: if (PUB.rec_undo) { cmd_send(C_REC, (uint8_t)l, RO_UNDO, 0, 0.0f); toast("UNDONE"); } else toast("NOTHING TO UNDO"); return 1;
  case VB_F4: {
    static uint64_t armed;
    if (vibe_frames() - armed < (uint64_t)(SR * 2.0f)) { cmd_send(C_REC, (uint8_t)l, RO_CLEAR, 0, 0.0f); armed = 0; toast("THE PART IS EMPTY (F3: UNDO)"); }
    else { armed = vibe_frames(); toast("F4 AGAIN: CLEAR THE WHOLE PART"); }
    return 1; }
  case VB_F5: u_page = PG_REC; u_rec_from_seq = 1; return 1;
  case VB_F6: u_page = PG_LAYER; return 1;
  default: return 0;
  }
}

static void sq_leds(void)
{
  int l = u_sel, bars = sq_bars(l), spb = sq_spb(l), per = sq_per(l);
  int now = PUB.step >= 0 ? (PUB.step * spb / g_bl) % (bars * spb) : -1;   /* (in the layer's own steps) */
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  for (int p = 0; p < 16; p++) {
    int step = sq_padstep(l, p);
    if (step < 0) { vibe_led_pad(p, 0, 0.0f); continue; }
    int has = ul_for == l && UL.part[step % RT_STEPS_MAX].n;
    float lv = has ? 0.7f : 0.0f;
    uint32_t c = col;
    if (step == now) { c = FOAM; lv = 1.0f; }
    else if (now >= 0 && (now % spb) % per == p && now != step) { c = has ? col : FOAM; lv = has ? 1.0f : 0.25f; }   /* (elsewhere: where it is, dimmer) */
    vibe_led_pad(p, c, lv);
  }
}

static void draw_seq(void)
{
  int l = u_sel;
  lp_title("SEQ", l);
  int bars = sq_bars(l);
  if (sq_bar >= bars) sq_bar = bars - 1;
  /* REC's state, top right */
  {
    char b[32]; int n = 0; uint32_t c = DIM;
    const char *a;
    if (PUB.rec_state == 1 && PUB.rec_layer == l) { a = "COUNT-IN "; while (*a) b[n++] = *a++; vg_itoa(PUB.rec_count, b + n); c = WARN; }
    else if (PUB.rec_state == 2 && PUB.rec_layer == l) { a = (vibe_frames() / (uint64_t)(SR * 0.3f)) & 1 ? "REC  PASS " : "     PASS "; while (*a) b[n++] = *a++; vg_itoa(PUB.rec_pass + 1, b + n); c = HOT; }
    else { a = RM_NAME[RCS.mode % 3]; while (*a) b[n++] = *a++; b[n] = 0; }
    vg_text(b, 472, 31, VG_BOLD, c, VG_RIGHT);
  }
  /* the window: the whole part up to 4 bars, else the 4 bars around the pads' bar */
  int nb = bars <= 4 ? bars : 4, b0 = bars <= 4 ? 0 : (sq_bar / 4) * 4;
  int X0 = 34, W = 440, Y0 = 48, H = 172;
  int spb = sq_spb(l), steps = nb * spb, beat = spb / 4 ? spb / 4 : 1;   /* (the layer's own steps; a beat of them) */
  float sw = (float)W / steps;
  int lo = 127, hi = 0;
  if (ul_for == l) for (int s = b0 * spb; s < (b0 + nb) * spb && s < RT_STEPS_MAX; s++) { const of_step *st = &UL.part[s]; for (int k = 0; k < st->n && k < OF_POLY; k++) { if (st->note[k] < lo) lo = st->note[k]; if (st->note[k] > hi) hi = st->note[k]; } }
  int pen = sq_pen_note(l);
  if (pen < lo) lo = pen; if (pen > hi) hi = pen;
  if (hi - lo < 12) { int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
  lo -= 1; hi += 1; if (lo < 0) lo = 0; if (hi > 127) hi = 127;
  int span = hi - lo + 1;
  float rh = (float)H / span;
  vg_rect(X0, Y0, W, H, WELL);
  /* the keys at the left, the C's named */
  for (int n = lo; n <= hi; n++) {
    int y = Y0 + H - (int)((n - lo + 1) * rh);
    int black = (0x54A >> (n % 12)) & 1;
    if (black) vg_rect(X0, y, W, (int)rh > 0 ? (int)rh : 1, WELL);
    if (n % 12 == 0 && rh >= 5) { char t[6]; t[0] = 'C'; vg_itoa(n / 12 - 1, t + 1); vg_text(t, X0 - 3, y + (int)rh / 2 - 7, VG_SMALL, FAINT, VG_RIGHT); }
  }
  /* the pads' bar, the bars, the beats */
  if (sq_bar >= b0 && sq_bar < b0 + nb) { int per = sq_per(l); vg_rect_a(X0 + (int)(((sq_bar - b0) * spb + (sq_half % sq_pp(l)) * per) * sw), Y0, (int)(per * sw), H, TEAL, 0.10f);
    if (sq_tab == 0) vg_rect_a(X0 + (int)(((sq_bar - b0) * spb + (sq_half % sq_pp(l)) * per + sq_cur) * sw), Y0, (int)sw > 2 ? (int)sw : 2, H, WARN, 0.45f); }   /* (knob 1's step) */
  for (int b = 0; b < nb; b++) for (int q = 0; q < g_bl; q++) if (mt_beat(q)) vg_rect(X0 + (int)((b * spb + (float)q * spb / g_bl) * sw), Y0, 1, H, q ? LINE : DIM);   /* (the METER's beats) */
  vg_rect(X0 + W - 1, Y0, 1, H, DIM); (void)beat;
  /* the notes: yours bright, the composer's dimmer */
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  int smp = PUB.smp[l];
  if (ul_for == l && PUB.role[l] == R_AUDIO && smp != 255 && smp < sm_n && SMP[smp].rate > 0.0f) {
    /* a sample lane ON STEPS (29 Nov): each step as long as its sample sounds – its note's pitch and TUNE WITH SPEED
       make it shorter or longer; past the lane's end it goes on from its start, as it plays */
    int L = bars * spb;
    float tn = !u_tp[l].keep && u_tp[l].pitch ? vd_exp2(u_tp[l].pitch / 12.0f) : 1.0f;
    float stps = (PUB.bpm > 20.0f ? PUB.bpm : 120.0f) / 15.0f * spb / (g_bl ? g_bl : 16);       /* (the lane's steps a second) */
    for (int s = 0; s < L && s < RT_STEPS_MAX; s++) {
      const of_step *st = &UL.part[s];
      for (int k = 0; k < st->n && k < OF_POLY; k++) {
        int n = st->note[k]; if (n < lo || n > hi) continue;
        float dur = SMP[smp].len / SMP[smp].rate / (vd_exp2((n - 60) / 12.0f) * tn) * stps;   /* (in steps) */
        if (dur > L * 4.0f) dur = L * 4.0f;
        int y = Y0 + H - (int)((n - lo + 1) * rh), h = (int)rh - 1; if (h < 2) h = 2;
        float pos = (float)s, left = dur; int first = 1;
        for (int g = 0; g < 6 && left > 0.0f; g++) {
          float end = pos + left; if (end > L) end = (float)L;
          float a0 = pos - b0 * spb, a1 = end - b0 * spb;    /* (into the window) */
          if (a0 < 0) a0 = 0; if (a1 > steps) a1 = (float)steps;
          if (a1 > a0) { int x = X0 + (int)(a0 * sw), w = (int)((a1 - a0) * sw); if (w < 2) w = 2;
            vg_rect_a(x, y, w, h, col, first ? 0.55f : 0.30f); }
          left -= end - pos; pos = 0.0f; first = 0;
        }
        if (s >= b0 * spb && s < b0 * spb + steps) { int x = X0 + (int)((s - b0 * spb) * sw); vg_rect(x, y, 3, h, st->hand ? FOAM : col); }   /* (where it starts) */
      }
    }
  }
  else if (ul_for == l) for (int s = 0; s < steps; s++) {
    const of_step *st = &UL.part[(b0 * spb + s) % RT_STEPS_MAX];
    for (int k = 0; k < st->n && k < OF_POLY; k++) {
      int n = st->note[k];
      if (n < lo || n > hi) continue;
      int x = X0 + (int)(s * sw) + 1, y = Y0 + H - (int)((n - lo + 1) * rh);
      int w = (int)((st->len + 1) / 4.0f * sw) - 1; if (w < 2) w = 2; if (x + w > X0 + W) w = X0 + W - x;
      int h = (int)rh - 1; if (h < 2) h = 2;
      vg_rect(x, y, w, h, st->hand ? col : ((col & 0xFEFEFE) >> 1));
      if (st->hand && h >= 4) vg_rect(x, y, 2, h, FOAM);
    }
  }
  /* the pen note */
  if (pen >= lo && pen <= hi) { int y = Y0 + H - (int)((pen - lo + 1) * rh); vg_rect(X0 - 4, y, 3, (int)rh > 1 ? (int)rh : 1, WARN); }
  /* the playhead */
  if (PUB.step >= 0) {
    float ph = (float)(PUB.step % (bars * g_bl)) * spb / g_bl - b0 * spb;
    if (ph >= 0 && ph < steps) vg_rect(X0 + (int)(ph * sw), Y0, 2, H, PUB.rec_state == 2 && PUB.rec_layer == l ? HOT : FOAM);
  }
  /* the bar numbers */
  for (int b = 0; b < nb; b++) { char t[4]; vg_itoa(b0 + b + 1, t); vg_text(t, X0 + (int)(b * spb * sw) + 3, Y0 + H + 2, VG_SMALL, b0 + b == sq_bar ? TEAL : FAINT, VG_LEFT); }
  /* the knobs, the keys */
  static char kv[4][16];
  vg_itoa(sq_bar + 1, kv[0]); { int n = (int)strlen(kv[0]); kv[0][n++] = '.'; int st = (sq_half % sq_pp(l)) * sq_per(l) + sq_cur + 1; if (st < 10) kv[0][n++] = '0'; vg_itoa(st, kv[0] + n); }   /* (bar.step) */
  if (sq_named(l) && sq_dkl(l, pen) >= 0) md_cpy(kv[1], sq_dn_name(l, sq_dkl(l, pen)));
  else if (sq_drum(l)) vg_itoa(pen, kv[1]); else { const char *nm = NOTE_NAME[pen % 12]; int n = 0; while (*nm) kv[1][n++] = *nm++; vg_itoa(pen / 12 - 1, kv[1] + n); }
  { int s = (sq_len + 1) / 4; vg_itoa(s, kv[2]); int n = (int)strlen(kv[2]); const char *q = s == 1 ? " STEP" : " STEPS"; while (*q) kv[2][n++] = *q++; kv[2][n] = 0; }
  vg_itoa(sq_vel, kv[3]);
  if (sq_tab == 2) {                                     /* PLAYS */
    char pv[32]; once_name(PUB.once[l], pv);
    const char *st = !PUB.once[l] ? "LOOPS" : PUB.once_on[l] == 1 ? "PLAYS" : PUB.once_on[l] == 2 ? "NEXT BAR" : "WAITS";
    char bars[12]; vg_itoa(ul_for == l ? (UL.bars ? UL.bars : OF_BARS) : OF_BARS, bars); { int n = (int)strlen(bars); const char *q = " BARS"; while (*q) bars[n++] = *q++; bars[n] = 0; }
    const char *K[4] = { "ONCE AT", "GRID", "ITS LENGTH", "NOW" };
    const char *Vv[4] = { pv, RT_NAME[(ul_for == l ? UL.rate : 0) % RT_COUNT], bars, st };
    knobs4(K, Vv, 0x3);
    const char *F[6] = { PUB.once[l] ? "FIRE" : "", "", "", "", "", "TRACK" };
    fkeys(F, PUB.once_on[l] ? 1 : 0);
    return;
  }
  if (sq_tab == 1) {                                     /* WRITE */
    if (wr_all) md_cpy(kv[0], "ALL BARS"); else { md_cpy(kv[0], "BAR "); vg_itoa(sq_bar + 1, kv[0] + 4); }
    if (wr_busy > 10) md_cpy(kv[1], "AS IT IS"); else { vg_itoa(wr_busy * 10, kv[1]); int n = (int)strlen(kv[1]); kv[1][n++] = ' '; kv[1][n++] = '%'; kv[1][n] = 0; }
    if (sq_drum(l)) md_cpy(kv[2], "-"); else if (!wr_oct) md_cpy(kv[2], "AS IT IS"); else { int n = 0; kv[2][n++] = wr_oct > 0 ? '+' : '-'; kv[2][n++] = (char)('0' + (wr_oct > 0 ? wr_oct : -wr_oct)); md_cpy(kv[2] + n, " OCT"); }
    md_cpy(kv[3], LC_NAME[(ul_for == l ? UL.comp : 0) % LC_COUNT]);
    if (ul_for == l && UL.comp == LC_ANSWER) {           /* ANSWERS: what it listens to, how it answers, moved by, when, how long */
      static char s1[24], s3[16], f1[16], f2[16];
      if (UL.ans_src == 255) md_cpy(s1, "WHAT YOU PLAY"); else if (UL.ans_src == l) md_cpy(s1, "ITSELF"); else {
        int n = 0; s1[n++] = 'L'; s1[n++] = (char)('0' + (UL.ans_src + 1) / 10); s1[n++] = (char)('0' + (UL.ans_src + 1) % 10); s1[n++] = ' ';
        md_cpy(s1 + n, lane_rname(UL.ans_src % OF_LAYERS)); }
      static const char *const MN[AM2_COUNT] = { "ECHO", "REVERSE", "CONTINUE", "CANON" };
      int sh = UL.ans_shift; md_cpy(s3, sh == 0 ? "AS PLAYED" : sh == 2 ? "A THIRD UP" : sh == 4 ? "A FIFTH UP" : sh == 5 ? "A SIXTH UP" : sh == 7 ? "AN OCTAVE UP" : sh == -2 ? "A THIRD DOWN" : "AN OCTAVE DOWN");
      md_cpy(f1, UL.ans_mode == AM2_CANON || UL.ans_when ? "BEHIND" : "IN TURN");
      { int n = 0; f2[n++] = (char)('0' + (UL.ans_len ? UL.ans_len : 2)); md_cpy(f2 + n, UL.ans_len == 1 ? " BAR" : " BARS"); }
      const char *K[4] = { "LISTENS TO", "ANSWERS", "MOVED", "COMPOSER" };
      const char *Vv[4] = { s1, MN[UL.ans_mode % AM2_COUNT], s3, kv[3] };
      knobs4(K, Vv, 0xF);
      const char *F[6] = { f1, f2, "", "", "", "TRACK" };
      fkeys(F, 0);
      return;
    }
    int nob = PUB.role[l] == R_PAD || PUB.role[l] == R_TEXTURE;
    int bt = PUB.role[l] == R_DRUMS ? 1 : PUB.role[l] == R_BASS ? 2 : 0;   /* knob 4 (2 Dec): BEAT on drums, BASS LINE on a bass */
    int noh = sq_drum(l);                                 /* (HEIGHT: nothing to move on drums – 2 Dec) */
    const char *K[4] = { "BARS", nob ? "" : "BUSY", noh ? "" : "HEIGHT", bt == 1 ? "BEAT" : bt == 2 ? "BASS LINE" : "" };
    const char *Vv[4] = { kv[0], nob ? "" : kv[1], noh ? "" : kv[2], bt == 1 ? DS_NAME[PUB.dstyle % DS_COUNT] : bt == 2 ? BS_NAME[PUB.bstyle % BS_COUNT] : "" };
    knobs4(K, Vv, 0x1 | (nob ? 0 : 0x2) | (noh ? 0 : 0x4) | (bt ? 0x8 : 0));
    const char *F[6] = { "GENERATE", wr_keep ? "KEEP MINE" : "REPLACE MINE", "UNDO", "", "", "TRACK" };
    fkeys(F, 0);
    return;
  }
  int dr = sq_edonly(l);                                 /* (drums: the steps are set in EDIT – 26 Dec) */
  const char *K[4] = { dr ? "STEP (A)" : "STEP (A) · DATA PUSH: SET", dr ? 0 : "NOTE (B)", dr ? 0 : "LENGTH", dr ? 0 : "VELOCITY" };
  const char *Vv[4] = { kv[0], kv[1], kv[2], kv[3] };
  knobs4(K, Vv, 0xF);
  int rec = PUB.rec_state && PUB.rec_layer == l;
  static const char *const F[6] = { "REC", "MODE", "UNDO", "CLEAR", "REC SET", "TRACK" };
  static const char *const F2[6] = { "STOP REC", "MODE", "UNDO", "CLEAR", "REC SET", "TRACK" };
  fkeys(rec ? F2 : F, rec ? 1 : 0);
}

#endif
