/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the LIVE page: the input channel and its pedalboard. The control flow keeps its own copy of the board
 * and sends every change to the audio flow (C_BOARD_CLEAR, C_PEDAL_PUT, C_PEDAL_PARAM).
 */
#ifndef OF_LIVEUI_H
#define OF_LIVEUI_H
#include "of_live.h"

static of_pedal u_board[BOARD_N], u_board2[BOARD_N];   /* LIVE 1's board, LIVE 2's */
static int u_board_n, u_board2_n, u_pedal_sel, u_live_mode = -1, u_live_mode2 = -1;   /* -1: the input channel is off */
static int u_live_asked, u_board_init, u_board2_init;
static int u_lc;                                       /* the LIVE page shows LIVE 1 (0) or LIVE 2 (1): the input's channel */

/* the board being edited: LIVE's (u_bt < 0: LIVE 1 or 2) or an audio layer's own (u_bt = the layer, the TAPE page's PEDALS) */
static int u_bt = -1;
#define UB  (u_bt < 0 ? (u_lc ? u_board2 : u_board) : u_lboard[u_bt])
#define UBN (*(u_bt < 0 ? (u_lc ? &u_board2_n : &u_board_n) : &u_lboard_n[u_bt]))
#define LVC (u_lc ? &LV2 : &LV)                        /* the channel shown */
#define LM (*(u_lc ? &u_live_mode2 : &u_live_mode))    /* its input: -1 off, 0 IN 1, 1 IN 2, 2 IN 1 + 2 (LIVE 1 only) */

/* the knobs: MIX first (live mixing, 23 Nov), then the pedal's own three – kept as stored (p[3] is MIX), so files stay */
static const uint8_t PK_OF[4] = { 3, 0, 1, 2 };
/* a knob that chooses rather than turns (24 Nov: it moved 1 % a detent – 33 to the next): its stops, else 0 */
static int pk_stops(int type, int k)
{
  if (type == PD_HARMONY && k == 0) return 3;            /* HARMONY's VOICES: 1, 2 or 3 (25 Nov) */
  if (type == PD_AMP && k == 0) return 3;                /* AMP's MODEL: CLEAN, CRUNCH, LEAD */
  if (type == PD_TREMOLO && k == 0) return 5;            /* TREMOLO's RATE, in time */
  if (type == PD_DELAY && k == 0) return 6;              /* DELAY's TIME, in time */
  if (k != 2) return 0;
  return type == PD_FILTER || type == PD_AUTOTUNE || type == PD_VOCODER ? 3 : type == PD_HARMONY ? 2 : 0;
}
static void ub_param(int i, int k, float v)
{
  if (u_bt < 0) cmd_send(C_PEDAL_PARAM, (uint8_t)u_lc, (uint8_t)i, (uint8_t)k, v);
  else cmd_send(C_TB_PARAM, (uint8_t)u_bt, (uint8_t)i, (uint8_t)k, v);
}

static void board_send(void)
{
  if (u_bt >= 0) {
    cmd_send(C_TB_CLEAR, (uint8_t)u_bt, 0, 0, 0.0f);
    for (int i = 0; i < UBN; i++) {
      const of_pedal *p = &UB[i];
      cmd_send(C_TB_PUT, (uint8_t)u_bt, (uint8_t)i, (uint8_t)(p->type | (p->on ? 0x80 : 0)), 0.0f);
      for (int k = 0; k < 4; k++) ub_param(i, k, p->p[k]);
      ub_param(i, 11, (float)p->mode);
    }
    return;
  }
  cmd_send(C_BOARD_CLEAR, (uint8_t)u_lc, 0, 0, 0.0f);
  for (int i = 0; i < UBN; i++) {
    const of_pedal *p = &UB[i];
    cmd_send(C_PEDAL_PUT, (uint8_t)u_lc, (uint8_t)i, (uint8_t)(p->type | (p->on ? 0x80 : 0)), 0.0f);
    for (int k = 0; k < 4; k++) cmd_send(C_PEDAL_PARAM, (uint8_t)u_lc, (uint8_t)i, (uint8_t)k, p->p[k]);
    cmd_send(C_PEDAL_PARAM, (uint8_t)u_lc, (uint8_t)i, 11, (float)p->mode);
  }
}

/* the input jacks' type (LINE, MIC, HI-Z for a guitar), kept on the device ("inputs") */
static uint8_t u_in_type[2];
static const char *const IN_TYPE[3] = { "LINE", "MIC", "HI-Z" };
static void inputs_apply(void)
{
  vibe_input_mode(0, u_in_type[0] % 3); vibe_input_mode(1, u_in_type[1] % 3);
  vibe_input_link(u_live_mode == 2);
}
static void inputs_load(void) { if (vibe_store_read("inputs", u_in_type, 2) != 2) u_in_type[0] = u_in_type[1] = 0; }

static void live_open(void)
{
  if (u_bt < 0 && PUB.role[u_sel] == R_INPUT) u_lc = LV2.on && LV2.slot == u_sel ? 1 : 0;   /* (the input lane picked: its channel) */
  if (u_bt < 0 && !u_lc && !u_board_init) { board_default(UB, &UBN); u_board_init = 1; }
  if (u_bt < 0 && u_lc && !u_board2_init) { board_default(UB, &UBN); u_board2_init = 1; }
  if (!u_live_asked) { vibe_request(VIBE_REQ_AUDIO_INPUT); u_live_asked = 1; inputs_load(); inputs_apply(); }
}

static void live_set_mode(int mode)
{
  LM = mode;
  inputs_apply();
  cmd_send(C_LIVE, (uint8_t)u_lc, (uint8_t)(mode < 0 ? 255 : mode), 0, 0.0f);
  if (mode >= 0) board_send();
}

/* ---- the input lanes (23 Nov): ADD, INPUT makes one – two at most, the device has two channels; its LAYER page
 * holds what LIVE did: the jack, its type, DRY, FOLLOW (the band follows one input at most) ---------------------- */
static int in_ch(int l) { return LV2.on && LV2.slot == l ? 1 : 0; }
static const of_livepub *in_pub(int l) { return in_ch(l) ? &LV2 : &LV; }
static void in_use(int l) { u_bt = -1; u_lc = in_ch(l); }   /* (UB, LM: this lane's channel) */
static int in_add(void)                                  /* the next free channel on: INPUT 1 on IN 1, INPUT 2 on IN 2; the slot it takes */
{
  int ch = !LV.on ? 0 : !LV2.on ? 1 : -1;
  if (ch < 0) { toast("TWO INPUTS AT MOST: THE DEVICE HAS TWO"); return -1; }
  int slot = -1; for (int i = 0; i < OF_LAYERS && slot < 0; i++) if (!PUB.role[i]) slot = i;   /* (as the audio flow picks it) */
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return -1; }
  u_bt = -1; u_lc = ch; live_open(); u_lc = ch;
  board_default(UB, &UBN); u_pedal_sel = 0;              /* a new input lane starts empty: not the board of the one before (25 Nov) */
  if (LVC->dry) cmd_send(C_MONITOR, (uint8_t)ch, 0, 0, 0.0f);   /* (and not DRY) */
  live_set_mode(ch ? 1 : 0);                             /* (sends the empty board) */
  PUB.role[slot] = R_INPUT;                              /* (shown at once; the audio flow says the same soon) */
  return slot;
}
static void in_mode_step(int l, int d)                   /* INPUT: IN 1, IN 2, IN 1 + 2 (INPUT 1 only: stereo) */
{
  in_use(l);
  int m = LM + d, top = u_lc ? 1 : 2; if (m < 0) m = 0; if (m > top) m = top;
  if (m != LM) live_set_mode(m);
}
static void in_type_step(int l, int d)                   /* TYPE: LINE, MIC, HI-Z (a guitar) */
{
  in_use(l);
  int a = LM == 1 ? 1 : 0, t = u_in_type[a] + d; if (t < 0) t = 0; if (t > 2) t = 2;
  u_in_type[a] = (uint8_t)t; if (LM == 2) u_in_type[1] = u_in_type[0];
  vibe_store_write("inputs", u_in_type, 2); inputs_apply();
}
static void in_follow(int l)
{
  int ch = in_ch(l); const of_livepub *c = in_pub(l);
  cmd_send(C_FOLLOW, (uint8_t)ch, (uint8_t)!c->follow, 0, 0.0f);
  toast(c->follow ? "FOLLOW OFF" : ch ? "FOLLOW: THE BAND FOLLOWS INPUT 2 (KEY, CHORDS)" : "FOLLOW: THE BAND FOLLOWS INPUT 1 (KEY, CHORDS)");
}
static void in_dry(int l)
{
  int ch = in_ch(l);
  cmd_send(C_MONITOR, (uint8_t)ch, (uint8_t)!in_pub(l)->dry, 0, 0.0f); toast(in_pub(l)->dry ? "PEDALS ON" : "DRY: PEDALS SKIPPED");
}

/* ADD: every pedal there is, to choose from (those on the board already are marked) */
static const char *const PEDAL_WHAT[PD_COUNT] = { "LOW, BAND, HIGH", "WARM OVERDRIVE", "HARD, SQUARED DIRT", "WIDE, MOVING",
                                                  "THE JET SWEEP", "WOW AND WARMTH", "PULLED TO THE KEY", "VOICES ON CHORDS",
                                                  "BAND THROUGH YOU", "FEWER BITS",
                                                  "VALVES + SPEAKER", "THE SPRING TANK", "PULSING IN TIME",
                                                  "ECHOES IN TIME", "EVEN AND LONGER", "THE VOWEL SWEEP" };   /* (short: a third of the screen) */
/* a choosing knob's stop, by name */
static const char *pk_name(const of_pedal *p, int q)
{
  static const char *const TR[5] = { "1/4", "1/8", "1/8T", "1/16", "1/16T" };
  static const char *const DL[6] = { "1/16", "1/8", "1/8 DOT", "1/4", "1/4 DOT", "1/2" };
  static const char *const AM[3] = { "CLEAN", "CRUNCH", "LEAD" };
  if (p->type == PD_AMP) return AM[pk_stop(p->p[0], 3)];
  if (p->type == PD_TREMOLO) return TR[pk_stop(p->p[0], 5)];
  if (p->type == PD_DELAY) return DL[pk_stop(p->p[0], 6)];
  if (p->type == PD_HARMONY && q == 0) return p->p[0] < 0.33f ? "1 VOICE" : p->p[0] < 0.66f ? "2 VOICES" : "3 VOICES";
  if (p->type == PD_FILTER) return p->p[2] < 0.33f ? "LOW-PASS" : p->p[2] < 0.66f ? "BAND-PASS" : "HIGH-PASS";
  if (p->type == PD_HARMONY) return p->p[2] > 0.5f ? "BELOW" : "ABOVE";
  return p->p[2] < 0.33f ? "-1 OCT" : p->p[2] > 0.66f ? "+1 OCT" : "0";
}
static int pd_on_board(int t) { for (int i = 0; i < UBN; i++) if (UB[i].type == t) return 1; return 0; }
static void pd_add(int t)
{
  if (pd_on_board(t)) { toast("ALREADY ON THE BOARD"); return; }
  if (UBN >= BOARD_N) { toast("THE BOARD IS FULL: TEN PEDALS"); return; }
  if (t == PD_DELAY) {                                   /* three DELAYs in the session: their memory */
    int n = 0;
    for (int i = 0; i < u_board_n; i++) n += u_board[i].type == t;
    for (int i = 0; i < u_board2_n; i++) n += u_board2[i].type == t;
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l]) for (int i = 0; i < u_lboard_n[l] && i < OF_PEDALS; i++) n += u_lboard[l][i].type == t;
    if (n >= PDL_MAX) { toast("THREE DELAYS AT MOST"); return; }
  }
  if (t == PD_VOCODER || t == PD_HARMONY) {              /* the heavy ones: two of each in the session, so nothing crackles */
    int n = 0;
    for (int i = 0; i < u_board_n; i++) n += u_board[i].type == t;
    for (int i = 0; i < u_board2_n; i++) n += u_board2[i].type == t;
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l]) for (int i = 0; i < u_lboard_n[l] && i < OF_PEDALS; i++) n += u_lboard[l][i].type == t;
    if (n >= PD_HEAVY_MAX) { toast(t == PD_VOCODER ? "TWO VOCODERS AT MOST: MORE WOULD CRACKLE" : "TWO HARMONYS AT MOST: MORE WOULD CRACKLE"); return; }
  }
  int at = UBN ? u_pedal_sel + 1 : 0;                   /* after the selected one */
  for (int i = UBN; i > at; i--) UB[i] = UB[i - 1];
  of_pedal *p = &UB[at];
  p->type = (uint8_t)t; p->on = 1; p->mode = 0; p->spare = 0;
  for (int k = 0; k < 4; k++) p->p[k] = PEDAL_DEF[t][k];
  p->p[3] = 0.0f;                                        /* MIX at 0: it comes in as you turn knob 1 */
  UBN++; u_pedal_sel = at; u_pick = -1;
  board_send(); { static char m[40]; int n = 0; for (const char *q = PEDAL_NAME[t]; *q; q++) m[n++] = *q; for (const char *q = ": MIX 0, TURN KNOB 1"; *q; q++) m[n++] = *q; m[n] = 0; toast_knob(m, VE_1); }
}
static void draw_pick(void)
{
  vg_rect(0, 50, 480, 184, WELL);
  int on = 0; for (int t = 0; t < PD_COUNT; t++) on += pd_on_board(t);
  for (int t = 0; t < PD_COUNT; t++) {                  /* (sixteen: three columns, top to bottom) */
    int x = 4 + (t / 6) * 158, y = 52 + (t % 6) * 28, sel = t == u_pick, used = pd_on_board(t);
    vg_round(x, y, 154, 27, 4, sel ? PANEL2 : PANEL);
    if (sel) vg_rect(x, y, 3, 27, TEAL);
    vg_round(x + 7, y + 6, 14, 14, 3, PEDAL_COLOUR[t]);
    vg_text(PEDAL_NAME[t], x + 27, y - 1, OF_SEL(VG_BOLD, sel), used ? FAINT : sel ? FOAM : TEXT2, VG_LEFT);
    of_text_fit(used ? "ON THE BOARD" : PEDAL_WHAT[t], x + 27, y + 12, VG_SMALL, used ? FAINT : DIM, VG_LEFT, 124);
  }
  char b[48]; vg_itoa(on, b); { int n = (int)strlen(b); const char *q = " OF 10 ON THE BOARD   PUSH: ADD   RETURN: BACK"; while (*q) b[n++] = *q++; b[n] = 0; }
  vg_text(b, 240, 220, VG_SMALL, FAINT, VG_CENTER);
}

/* ---- the TUNER (25 Nov): F6 on an input's board. The channel goes silent while it is open, as a tuner pedal ---- */
static int u_tun = -1;                                 /* the channel being tuned (0 LIVE 1, 1 LIVE 2), -1 = closed */
static void tuner_set(int ch)
{
  if (u_tun >= 0) cmd_send(C_MONITOR, (uint8_t)u_tun, 0, 1, 0.0f);
  u_tun = ch;
  if (ch >= 0) { cmd_send(C_MONITOR, (uint8_t)ch, 1, 1, 0.0f); toast("TUNER: SILENT WHILE YOU TUNE, ANY KEY CLOSES IT"); }
}
/* closes it when you leave its board (every frame, of_ui.h draw_frame) – it must never stay silent behind your back */
static void tuner_guard(void) { if (u_tun >= 0 && (u_page != PG_LIVE || u_bt >= 0 || u_lc != u_tun || u_help || u_pick >= 0)) tuner_set(-1); }
static void draw_tuner(void)
{
  vg_rect(0, 50, 480, 184, WELL);
  float t = (u_tun ? &LV2 : &LV)->tune;
  if (t < 12.0f) { vg_text("PLAY ONE STRING", 240, 120, VG_BIG, DIM, VG_CENTER); return; }
  int n = (int)(t + 0.5f); float c = (t - n) * 100.0f;
  int ok = c > -3.0f && c < 3.0f;
  char nb[8]; int k = 0;
  for (const char *q = NOTE_NAME[n % 12]; *q; q++) nb[k++] = *q;
  nb[k++] = (char)('0' + (n / 12 - 1) % 10); nb[k] = 0;
  vg_text(nb, 240, 62, VG_HUGE, ok ? TEAL : FOAM, VG_CENTER);
  /* the cents: -50 .. +50, the middle mark is in tune */
  vg_rect(40, 168, 400, 4, LINE);
  for (int m = -50; m <= 50; m += 10) vg_rect(240 + m * 4 - 1, m ? 162 : 156, 2, m ? 16 : 28, m ? LINE : TEAL);
  int x = 240 + (int)(vd_clamp(c, -50.0f, 50.0f) * 4.0f);
  vg_round(x - 5, 152, 10, 36, 3, ok ? TEAL : HOT);
  char cb[32]; int cn = 0;
  if (ok) { for (const char *q = "IN TUNE"; *q; q++) cb[cn++] = *q; }
  else { cb[cn++] = c > 0 ? '+' : '-'; char d[8]; vg_itoa((int)(vd_absf(c) + 0.5f), d); for (char *q = d; *q; q++) cb[cn++] = *q;
         for (const char *q = c > 0 ? " CENTS: LOWER IT" : " CENTS: RAISE IT"; *q; q++) cb[cn++] = *q; }
  cb[cn] = 0;
  vg_text(cb, 240, 198, VG_BOLD, ok ? TEAL : TEXT2, VG_CENTER);
}

static int live_event(const vibe_event *e)
{
  if (u_tun >= 0) {                                     /* the TUNER open: the knobs rest, any key closes it */
    if (e->type == VIBE_EV_ENCODER) return 1;
    if (e->type == VIBE_EV_BUTTON && e->down && ((e->id >= VB_F1 && e->id <= VB_F6) || e->id == VB_DATA_PUSH)) { tuner_set(-1); return 1; }
  }
  if (u_pick >= 0) {                                    /* ADD's chooser */
    if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1)) {
      int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
      if (e->id == VE_DATA) d = wl(d);
      u_pick += d; if (u_pick < 0) u_pick = 0; if (u_pick >= PD_COUNT) u_pick = PD_COUNT - 1;
      return 1;
    }
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_F1)) { pd_add(u_pick); return 1; }
    if (e->type == VIBE_EV_BUTTON && e->down && e->id >= VB_F1 && e->id <= VB_F6) { u_pick = -1; return 1; }
    if (e->type == VIBE_EV_ENCODER) return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA && UBN) {
      u_pedal_sel += e->value > 0 ? 1 : -1;
      if (u_pedal_sel < 0) u_pedal_sel = 0;
      if (u_pedal_sel >= UBN) u_pedal_sel = UBN - 1;
      return 1;
    }
    if (e->id <= VE_4 && UBN) {
      of_pedal *p = &UB[u_pedal_sel];
      int k = PK_OF[e->id], st = pk_stops(p->type, k);
      if (st) { int at = (int)(p->p[k] * (st - 1) + 0.5f) + (e->value > 0 ? 1 : e->value < 0 ? -1 : 0); if (at < 0) at = 0; if (at > st - 1) at = st - 1; p->p[k] = (float)at / (float)(st - 1); }   /* (one stop a detent) */
      else p->p[k] = vd_clamp(p->p[k] + e->value * 0.01f, 0.0f, 1.0f);
      ub_param(u_pedal_sel, k, p->p[k]);
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  /* the keys from the left, no gaps (25 Nov): F1 ADD · F2 REMOVE · F3 MOVE · F4 BYPASS · F5 the pedal's own (AUTOTUNE: SCALE / CHROMA) */
  int id = e->id == VB_F1 ? VB_F4 : e->id == VB_F2 ? VB_F3 : e->id == VB_F3 ? VB_F5 : e->id == VB_F4 ? VB_F6 : e->id == VB_F5 ? VB_F1 : e->id == VB_F6 ? VB_F2 : e->id;
  if (id == VB_F3) goto remove;                      /* F3 REMOVE (an input lane's board too, 23 Nov: INPUT, FOLLOW, DRY are on its LAYER page) */
  if (id == VB_F1 && UBN && UB[u_pedal_sel].type == PD_AUTOTUNE) {   /* AUTOTUNE: SCALE / CHROMATIC (24 Nov; F5) */
    of_pedal *p = &UB[u_pedal_sel];
    p->mode = !p->mode;
    ub_param(u_pedal_sel, 11, (float)p->mode);
    toast(p->mode ? "AUTOTUNE: CHROMATIC, ALL 12 NOTES" : "AUTOTUNE: THE BAND'S SCALE");
    return 1;
  }
  if (id == VB_F1 && UBN && UB[u_pedal_sel].type == PD_WAH) {   /* WAH: AUTO (how hard you play) / PEDAL (the expression pedal; F5) */
    of_pedal *p = &UB[u_pedal_sel];
    p->mode = !p->mode;
    ub_param(u_pedal_sel, 11, (float)p->mode);
    toast(p->mode ? "WAH: THE EXPRESSION PEDAL (OR KNOB 2) MOVES IT" : "WAH: HOW HARD YOU PLAY OPENS IT");
    return 1;
  }
  if (id == VB_F2) {                                    /* F6 TUNER (an input's board) */
    if (u_bt >= 0) return 1;
    if (LM < 0) { toast("TURN THE INPUT ON FIRST"); return 1; }
    tuner_set(u_lc);
    return 1;
  }
  if (id == VB_F1) return 1;
  switch (id) {
  case VB_F4:                                           /* ADD the next pedal type not on the board; SHIFT: remove */
    if (u_shift) {
    remove:                                              /* the selected pedal off the board */
      if (!UBN) { toast("NO PEDAL TO REMOVE"); return 1; }
      { static char m[32]; int n = 0; for (const char *q = PEDAL_NAME[UB[u_pedal_sel].type % PD_COUNT]; *q && n < 20; q++) m[n++] = *q;
        for (const char *q = " REMOVED"; *q; q++) m[n++] = *q; m[n] = 0; toast(m); }
      for (int i = u_pedal_sel; i < UBN - 1; i++) UB[i] = UB[i + 1];
      UBN--; if (u_pedal_sel >= UBN && u_pedal_sel) u_pedal_sel--;
      board_send();
      return 1;
    }
    if (UBN >= BOARD_N) { toast("THE BOARD IS FULL: TEN PEDALS"); return 1; }
    u_pick = 0; while (u_pick < PD_COUNT - 1 && pd_on_board(u_pick)) u_pick++;   /* ADD: choose which */
    return 1;
  case VB_F5: {                                         /* MOVE right; SHIFT: left */
    int to = u_pedal_sel + (u_shift ? -1 : 1);
    if (to < 0 || to >= UBN) { toast(!UBN ? "NO PEDAL YET: F1 ADDS ONE" : u_shift ? "THE FIRST ALREADY" : "THE LAST ALREADY (SHIFT: MOVE LEFT)"); return 1; }   /* (27 Dec: it said nothing) */
    of_pedal t = UB[to]; UB[to] = UB[u_pedal_sel]; UB[u_pedal_sel] = t;
    u_pedal_sel = to; board_send();
    return 1; }
  case VB_F6:                                           /* the selected pedal on or off (a push pages – 27 Nov) */
    if (!UBN) { toast("NO PEDAL YET: F1 ADDS ONE"); return 1; }
    UB[u_pedal_sel].on = !UB[u_pedal_sel].on;
    ub_param(u_pedal_sel, 10, UB[u_pedal_sel].on ? 1.0f : 0.0f);
    return 1;
  default: return 0;
  }
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */
static void lknob(int cx, int cy, int r, float v, uint32_t c)
{
  vg_circle(cx, cy, r, LINE);
  vg_circle(cx, cy, r - 2, PANEL2);
  float a = -0.375f + v * 0.75f;
  float dx = vd_sin(a), dy = -vd_sin(a + 0.25f);
  vg_line(cx, cy, cx + dx * (r - 2), cy + dy * (r - 2), 2, c);
}

static void draw_pedal(int x, int y, const of_pedal *p, int sel, int dim)
{
  int w = 84, h = 150, on = p->on && !dim;
  if (sel) vg_round(x - 3, y - 3, w + 6, h + 6, 8, TEAL);
  vg_round(x, y, w, h, 6, PEDAL_COLOUR[p->type]);
  vg_round(x + 4, y + 4, w - 8, 18, 3, WELL);
  vg_text(PEDAL_NAME[p->type], x + w / 2, y + 6, VG_BOLD, on ? FOAM : FAINT, VG_CENTER);
  lknob(x + 22, y + 48, 13, p->p[3], on ? FOAM : FAINT);   /* (MIX, then its first own) */
  lknob(x + 62, y + 48, 13, p->p[0], on ? FOAM : FAINT);
  vg_text(PEDAL_KNOB[p->type][3], x + 22, y + 66, VG_SMALL, DIM, VG_CENTER);
  vg_text(PEDAL_KNOB[p->type][0], x + 62, y + 66, VG_SMALL, DIM, VG_CENTER);
  vg_circle(x + w / 2, y + 96, 5, p->on ? 0xFF4A3D : 0x3A1A1A);
  if (p->on) vg_circle(x + w / 2, y + 96, 2, 0xFFC0B0);
  vg_round(x + 18, y + 112, w - 36, 28, 6, LINE);
  vg_round(x + 22, y + 116, w - 44, 20, 5, FAINT);
}

static void draw_live(void)
{
  char buf[24];
  int lb = u_bt >= 0;                                   /* an audio layer's board */
  if (lb) {
    int tx = 12 + vg_text("PEDALS", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
    buf[0] = (char)('0' + (u_bt + 1) / 10); buf[1] = (char)('0' + (u_bt + 1) % 10); buf[2] = ' '; buf[3] = 0;
    { int n = 3; for (const char *q = lane_rname(u_bt); *q; q++) buf[n++] = *q; buf[n] = 0; }
    tx += vg_text(buf, tx, 31, VG_BOLD, TEAL, VG_LEFT) + 12;
    of_text_fit(PUB.role[u_bt] == R_AUDIO ? "THE TRACK'S OWN BOARD, AFTER TAPE" : "FX: THE TRACK'S OWN BOARD, AFTER ITS SOUND", 468, 31, VG_SMALL, DIM, VG_RIGHT, 468 - tx);
  } else {
  int tx = 12 + vg_text(u_lc ? "LIVE 2" : "LIVE 1", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  const char *mode = LM < 0 ? "INPUT OFF" : LM == 0 ? "IN 1" : LM == 1 ? "IN 2" : "IN 1+2";
  tx += vg_text(mode, tx, 31, VG_BOLD, LM < 0 ? DIM : TEAL, VG_LEFT) + 8;
  if (LM >= 0) tx += vg_text(IN_TYPE[u_in_type[LM == 1] % 3], tx, 31, VG_SMALL, DIM, VG_LEFT) + 8;
  tx += vg_text(LVC->dry ? "DRY" : "FX", tx, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  tx += vg_text(u_lc ? "< LIVE 1" : "LIVE 2 >", tx, 31, VG_SMALL, FAINT, VG_LEFT) + 8;
  if (!u_lc && LV.on && LV.heard > 0) {                          /* the note the tracker hears (FOLLOW, the voice pedals) */
    char nb[8]; int n = 0;
    for (const char *p = NOTE_NAME[LV.heard % 12]; *p; p++) nb[n++] = *p;
    nb[n++] = (char)('0' + (LV.heard / 12 - 1) % 10); nb[n] = 0;
    vg_text(nb, tx, 31, VG_BOLD, LV.follow ? TEAL : FOAM, VG_LEFT);
  }
  vg_text("IN", 330, 31, VG_SMALL, DIM, VG_LEFT);
  const of_livepub *lc = LVC;
  float il = vd_clamp((of_db(lc->in_l) + 48.0f) / 48.0f, 0.0f, 1.0f), ir = vd_clamp((of_db(lc->in_r) + 48.0f) / 48.0f, 0.0f, 1.0f);
  float ol = vd_clamp((of_db(lc->out_l) + 48.0f) / 48.0f, 0.0f, 1.0f), orr = vd_clamp((of_db(lc->out_r) + 48.0f) / 48.0f, 0.0f, 1.0f);
  hbar(348, 32, 56, 4, il, lc->in_l > 0.9f ? HOT : TEAL, LINE);
  hbar(348, 39, 56, 4, ir, lc->in_r > 0.9f ? HOT : TEAL, LINE);
  vg_text("OUT", 412, 31, VG_SMALL, DIM, VG_LEFT);
  hbar(440, 32, 32, 4, ol, lc->out_l > 0.9f ? HOT : TEAL, LINE);
  hbar(440, 39, 32, 4, orr, lc->out_r > 0.9f ? HOT : TEAL, LINE);
  }

  if (u_pick >= 0) draw_pick(); else if (u_tun >= 0 && !lb) draw_tuner(); else {
  vg_rect(0, 50, 480, 184, WELL);
  vg_line(4, 140, 476, 140, 2, LINE);
  int first = u_pedal_sel > 4 ? u_pedal_sel - 4 : 0;
  for (int i = 0; i < 5 && first + i < UBN; i++)
    draw_pedal(8 + i * 94, 64, &UB[first + i], first + i == u_pedal_sel, !lb && (LM < 0 || LVC->dry));
  if (lb && !UBN) vg_text("ADD (F1) puts a pedal on", 240, 132, VG_BOLD, DIM, VG_CENTER);
  if (!lb && LM < 0) {
    vg_round(100, 120, 280, 40, 6, TEAL_D);
    vg_text("THE INPUT IS OFF", 240, 132, VG_BOLD, FOAM, VG_CENTER);
  }
  if (!lb && LM >= 0 && PUB.role[LVC->slot] == R_INPUT) {
    buf[0] = (char)('0' + (LVC->slot + 1) / 10); buf[1] = (char)('0' + (LVC->slot + 1) % 10); buf[2] = 0;
    int x = vg_text("TRACK", 8, 222, VG_SMALL, DIM, VG_LEFT) + 12;
    vg_text(buf, x, 222, VG_SMALL, TEAL, VG_LEFT);
  }
  vg_itoa(UBN, buf); { int n = (int)strlen(buf); const char *s = UBN == 1 ? " PEDAL" : " PEDALS"; while (*s) buf[n++] = *s++; buf[n] = 0; }
  vg_text(buf, 472, 222, VG_SMALL, FAINT, VG_RIGHT);
  }

  /* the selected pedal on the knobs */
  char v[4][12];
  const char *K[4] = { "", "", "", "" };
  const char *Vv[4] = { v[0], v[1], v[2], v[3] };
  for (int k = 0; k < 4; k++) v[k][0] = 0;
  if (UBN) {
    const of_pedal *p = &UB[u_pedal_sel];
    for (int k = 0; k < 4; k++) {
      int q = PK_OF[k];
      K[k] = PEDAL_KNOB[p->type][q];
      if (p->type == PD_WAH && q == 0 && p->mode) K[k] = "POS";   /* (WAH on the expression pedal: where it stands) */
      if (pk_stops(p->type, q)) {                         /* (a choice: its name) */
        const char *s = pk_name(p, q);
        int n = 0; while (*s && n < 11) v[k][n++] = *s++; v[k][n] = 0; }
      else { vg_itoa((int)(p->p[q] * 100.0f + 0.5f), v[k]); int n = (int)strlen(v[k]); v[k][n] = ' '; v[k][n + 1] = '%'; v[k][n + 2] = 0; }
    }
  }
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 4; i++) {
    int x = i * 120;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    vg_text(K[i], x + 10, 242, VG_SMALL, DIM, VG_LEFT);
    kv_text(Vv[i], x + 10, FOAM);
  }
  const char *FL[6] = { "ADD", "REMOVE", u_shift ? "MOVE <" : "MOVE >", "BYPASS", "", "" };   /* (every board the same: a lane's, an input lane's; from the left; SHIFT: MOVE left) */
  if (UBN && UB[u_pedal_sel].type == PD_AUTOTUNE) FL[4] = UB[u_pedal_sel].mode ? "CHROMA" : "SCALE";   /* (what it snaps to) */
  if (UBN && UB[u_pedal_sel].type == PD_WAH) FL[4] = UB[u_pedal_sel].mode ? "PEDAL" : "AUTO";   /* (what moves it) */
  if (!lb && LM >= 0) FL[5] = "TUNER";
  for (int i = 0; i < 6; i++) { int x = i * 80; vg_round(x + 3, 287, 74, 28, 4, PANEL2); vg_text(FL[i], x + 40, 293, VG_BOLD, DIM, VG_CENTER); }
}

#endif
