/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the PEDAL page (MENU > PEDAL): what the PEDAL jack does, set per layer. The pedal always works on the
 * selected layer, with that layer's functions: a footswitch (SWITCH) and an expression pedal (EXPR), the jack tells
 * which is plugged in. AUTO picks by the layer's role: keys get SUSTAIN and EXPRESSION, drums MUTE and ENERGY, the
 * input lane CATCH (kept as audio, hands-free) and WAH. Saved on the device ("pedal"). Control flow only.
 */
#ifndef OF_PEDALUI_H
#define OF_PEDALUI_H

enum { PS_AUTO, PS_SUSTAIN, PS_CATCH, PS_MUTE, PS_SOLO, PS_BYPASS, PS_FOLLOW, PS_TAP, PS_PLAY, PS_OFF, PS_COUNT };
enum { PX_AUTO, PX_EXPRESSION, PX_ENERGY, PX_DENSITY, PX_BRIGHT, PX_MOOD, PX_PUMP, PX_WAH, PX_OFF, PX_COUNT };
static const char *const PS_NAME[PS_COUNT] = { "AUTO", "SUSTAIN", "CATCH", "MUTE", "SOLO", "BYPASS", "FOLLOW", "TAP TEMPO", "PLAY / STOP", "OFF" };
static const char *const PX_NAME[PX_COUNT] = { "AUTO", "EXPRESSION", "ENERGY", "DENSITY", "BRIGHT", "MOOD", "PUMP", "WAH", "OFF" };

typedef struct { uint8_t sw[OF_LAYERS], ex[OF_LAYERS]; } of_pedalset;
static void set_energy(int li, float v);
static void set_pump(int li, float v);
static of_pedalset PD;
static int pd_sel, pd_top;
static uint8_t pd_down, pd_sus_layer = 255, pd_seen;
static float pd_expr = -1.0f;            /* the last expression value, -1 = none seen */
static float pd_sent = -1.0f;
static uint64_t pd_taps[4]; static int pd_ntap;
static int pd_auto_audio;                /* a CATCH started from the pedal on an input lane: kept as audio */
static uint32_t pd_take0;

static uint8_t pd_pin;                   /* WORKS ON: 0 the selected lane, 1 LIVE 1, 2 LIVE 2 ("pedalpin") – a guitarist's feet
                                            stay on their channel whatever the hands pick */
static void pd_save(void) { vibe_store_write("pedal", &PD, sizeof PD); vibe_store_write("pedalpin", &pd_pin, 1); }
static void pd_load(void)
{
  if (vibe_store_read("pedal", &PD, sizeof PD) != (int)sizeof PD) memset(&PD, 0, sizeof PD);
  if (vibe_store_read("pedalpin", &pd_pin, 1) != 1 || pd_pin > 2) pd_pin = 0;
}
/* the lane the pedal works on now: pinned to a LIVE channel (when it is on), or the selected one */
static int pd_lane(void)
{
  if (pd_pin == 1 && LV.on && PUB.role[LV.slot] == R_INPUT) return LV.slot;
  if (pd_pin == 2 && LV2.on && PUB.role[LV2.slot] == R_INPUT) return LV2.slot;
  return u_sel;
}
/* an input lane's channel: 1 LIVE 2, else 0 */
static int pd_ch(int l) { return LV2.on && LV2.slot == l ? 1 : 0; }

/* AUTO, resolved for a layer's role */
static int pd_sw_of(int l)
{
  int f = PD.sw[l] % PS_COUNT;
  if (f != PS_AUTO) return f;
  int r = PUB.role[l];
  if (r == R_DRUMS || r == R_PERC || r == R_AUDIO) return PS_MUTE;
  if (r == R_INPUT) return PS_CATCH;
  return PS_SUSTAIN;
}
static int pd_ex_of(int l)
{
  int f = PD.ex[l] % PX_COUNT;
  if (f != PX_AUTO) return f;
  int r = PUB.role[l];
  if (r == R_DRUMS || r == R_PERC) return PX_ENERGY;
  if (r == R_INPUT) return PX_WAH;
  return PX_EXPRESSION;
}

static void pd_catch(int l)
{
  int st = CT.state;
  if (st == CT_REC || st == CT_COUNT || st == CT_WAIT) { cmd_send(C_CT_STOP, 0, 0, 0, 0.0f); toast("CATCH: ENDS ON THE BAR LINE"); return; }
  int audio = PUB.role[l] == R_INPUT || PUB.role[l] == R_AUDIO;
  if (!audio) { lane_rec(u_on_layer_page() ? l : -1); return; }   /* (as REC: into the lane, or a new one) */
  if (audio && PUB.role[l] == R_INPUT) c_input = (pd_ch(l) ? LV2.mode : LV.mode) == 1 ? 1 : 0;   /* (its channel's jack) */
  c_open(); c_kill_preview();
  pd_auto_audio = audio; pd_take0 = CT.take_no;
  c_arm();
  u_page = PG_CATCH;
}

static void pedal_switch(int down)
{
  int l = pd_lane(), f = pd_sw_of(l);
  if (!down && pd_sus_layer < OF_LAYERS) { pd_sus_layer = 255; sus_pedal(1, 0, -1); return; }   /* (up is up, whatever this track's pedal does) */
  if (f == PS_SUSTAIN) {
    /* held: notes of this layer ring on, and of one picked and played meanwhile (sus_join) */
    if (down) { pd_sus_layer = (uint8_t)l; sus_pedal(1, 1, l); }
    return;
  }
  if (!down) return;
  switch (f) {
  case PS_CATCH: pd_catch(l); break;
  case PS_MUTE: u_mute[l] = !u_mute[l]; cmd_send(C_MUTE, (uint8_t)l, u_mute[l], 0, 0.0f); toast(u_mute[l] ? "PEDAL: MUTED" : "PEDAL: ON"); break;
  case PS_SOLO: u_solo[l] = !u_solo[l]; cmd_send(C_SOLO, (uint8_t)l, u_solo[l], 0, 0.0f); toast(u_solo[l] ? "PEDAL: SOLO" : "PEDAL: SOLO OFF"); break;
  case PS_BYPASS: { int ch = pd_ch(l); const of_livepub *c = ch ? &LV2 : &LV;   /* (the channel of the lane it works on) */
    cmd_send(C_MONITOR, (uint8_t)ch, (uint8_t)!c->dry, 0, 0.0f); toast(c->dry ? (ch ? "PEDAL: INPUT 2 PEDALS ON" : "PEDAL: INPUT 1 PEDALS ON") : (ch ? "PEDAL: INPUT 2 DRY" : "PEDAL: INPUT 1 DRY")); break; }
  case PS_FOLLOW:
    { int ch = PUB.role[l] == R_INPUT ? pd_ch(l) : LV2.follow ? 1 : 0; const of_livepub *c = ch ? &LV2 : &LV;   /* (the input lane it works on; else the one followed) */
      if (!c->on) { toast("FOLLOW NEEDS AN INPUT TRACK (ADD, INPUT)"); break; }
      cmd_send(C_FOLLOW, (uint8_t)ch, (uint8_t)!c->follow, 0, 0.0f); toast(c->follow ? "PEDAL: FOLLOW OFF" : ch ? "PEDAL: THE BAND FOLLOWS INPUT 2" : "PEDAL: THE BAND FOLLOWS INPUT 1"); }
    break;
  case PS_TAP: {
    uint64_t now = vibe_frames();
    if (pd_ntap && now - pd_taps[(pd_ntap - 1) % 4] > (uint64_t)(SR * 2.0f)) pd_ntap = 0;
    pd_taps[pd_ntap % 4] = now; pd_ntap++;
    if (pd_ntap >= 2) {
      int n = pd_ntap < 4 ? pd_ntap : 4;
      uint64_t a = pd_taps[(pd_ntap - n) % 4], b = pd_taps[(pd_ntap - 1) % 4];
      float bpm = 60.0f * SR * (n - 1) / (float)(b - a);
      user_tempo((float)(int)(vd_clamp(bpm, 40.0f, 240.0f) + 0.5f));
    }
    toast("TAP");
    break; }
  case PS_PLAY: ln_play(!PUB.playing); u_playing = !u_playing; if (u_playing) play_start(); else cmd_send(C_PLAY, 0, 0, 0, 0.0f); toast(u_playing ? "PEDAL: PLAY" : "PEDAL: PAUSED (AGAIN: PLAY GOES ON)"); break;
  default: break;
  }
}

static void pedal_expr(float v)
{
  pd_expr = v;
  if (pd_sent >= 0.0f && vd_absf(v - pd_sent) < 0.004f) return;
  pd_sent = v;
  int l = pd_lane();
  switch (pd_ex_of(l)) {
  case PX_EXPRESSION: cmd_send(C_EXPR, (uint8_t)l, 0, 0, v); break;
  case PX_ENERGY: set_energy(l, v); break;
  case PX_DENSITY: cmd_send(C_FEEL, (uint8_t)l, F_DENSITY, 0, v); break;
  case PX_BRIGHT: cmd_send(C_FEEL, (uint8_t)l, F_BRIGHT, 0, v); break;
  case PX_MOOD: cmd_send(C_FEEL, (uint8_t)l, F_MOOD, 0, v); break;
  case PX_PUMP: set_pump(l, v); break;
  case PX_WAH: {                                          /* the WAH on the channel's own board (it goes to PEDAL), else its FILTER */
    int ch = pd_ch(l); of_pedal *bd = ch ? u_board2 : u_board; int bn = ch ? u_board2_n : u_board_n;
    for (int i = 0; i < bn; i++) if (bd[i].type == PD_WAH) {
      if (!bd[i].mode) { bd[i].mode = 1; cmd_send(C_PEDAL_PARAM, (uint8_t)ch, (uint8_t)i, 11, 1.0f); }
      bd[i].p[0] = v; cmd_send(C_PEDAL_PARAM, (uint8_t)ch, (uint8_t)i, 0, v);
      return;
    }
    for (int i = 0; i < bn; i++) if (bd[i].type == PD_FILTER) {
      bd[i].p[0] = v; cmd_send(C_PEDAL_PARAM, (uint8_t)ch, (uint8_t)i, 0, v);
      return;
    }
    break; }
  default: break;
  }
}

static void pedal_event(const vibe_event *e)
{
  pd_seen = 1;
  if (e->id == VIBE_PEDAL_SWITCH) { pd_down = e->down; pedal_switch(e->down); }
  else if (e->id == VIBE_PEDAL_EXPR) pedal_expr(vd_clamp(e->value, 0.0f, 1.0f));
}

/* each frame: a pedal CATCH on an input lane is kept as audio by itself, the hands stay on the guitar */
static void pedal_work(void)
{
  if (!pd_auto_audio || CT.state != CT_DONE || CT.take_no == pd_take0) return;
  pd_auto_audio = 0;
  int slot = -1;
  for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) { slot = i; break; }
  if (slot < 0) toast("ALL 16 TRACKS ARE IN USE");
  else if (!PUB.au_free) toast("AUDIO MEMORY FULL: DROP AN AUDIO TRACK FIRST");
  else {
    int b = CT.bars_done ? CT.bars_done : 1;
    int bars = b <= 4 ? 4 : b <= 8 ? 8 : 16;
    cmd_send(C_AUDIO_MAKE, (uint8_t)slot, (uint8_t)bars, 0, 0.0f);
    u_lboard_n[slot] = 0; tape_ui_new(slot);
    toast("A NEW AUDIO TRACK");
  }
  cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f);
  u_page = PG_MAIN;
}

/* what the pedal does on the selected layer, for the main screen */
static void pedal_caption(char *o)
{
  int n = 0;
  int l = pd_lane();
  const char *a = PS_NAME[pd_sw_of(l)], *b = PX_NAME[pd_ex_of(l)];
  const char *p = "PEDAL "; while (*p) o[n++] = *p++;
  while (*a) o[n++] = *a++;
  o[n++] = ' '; o[n++] = '/'; o[n++] = ' ';
  while (*b) o[n++] = *b++;
  o[n] = 0;
}

/* ---- the page: one row per layer, knob 1 the switch, knob 2 the expression --------------------------------------- */
static int pedal_page_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : (e->value < 0 ? -1 : 0);
    if (e->id == VE_DATA) { pd_sel += wl(d); if (pd_sel < 0) pd_sel = 0; if (pd_sel >= OF_LAYERS) pd_sel = OF_LAYERS - 1; return 1; }
    if (e->id == VE_1 && d) { int v = PD.sw[pd_sel] + d; if (v < 0) v = 0; if (v >= PS_COUNT) v = PS_COUNT - 1; PD.sw[pd_sel] = (uint8_t)v; pd_save(); return 1; }
    if (e->id == VE_2 && d) { int v = PD.ex[pd_sel] + d; if (v == PX_MOOD) v += d; /* (MOOD: no longer a control – 1 Dec) */ if (v < 0) v = 0; if (v >= PX_COUNT) v = PX_COUNT - 1; PD.ex[pd_sel] = (uint8_t)v; pd_save(); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_F1) {   /* ALL AUTO */
    memset(&PD, 0, sizeof PD); pd_save(); toast("EVERY TRACK: AUTO"); return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_F2) {   /* WORKS ON: the selected lane, LIVE 1, LIVE 2 */
    pd_pin = (uint8_t)((pd_pin + 1) % 3); pd_save();
    toast(pd_pin == 0 ? "THE PEDAL WORKS ON THE SELECTED TRACK" : pd_pin == 1 ? "THE PEDAL WORKS ON INPUT 1, WHATEVER IS SELECTED" : "THE PEDAL WORKS ON INPUT 2, WHATEVER IS SELECTED");
    return 1;
  }
  return 0;
}

static void pd_name(int sw, int l, char *o)
{
  int f = sw ? PD.sw[l] % PS_COUNT : PD.ex[l] % PX_COUNT, n = 0;
  const char *s = sw ? PS_NAME[f] : PX_NAME[f];
  if (f == 0) {                                          /* AUTO: show what it means here */
    const char *r = sw ? PS_NAME[pd_sw_of(l)] : PX_NAME[pd_ex_of(l)];
    const char *a = "AUTO: "; while (*a) o[n++] = *a++;
    while (*r) o[n++] = *r++;
  } else while (*s) o[n++] = *s++;
  o[n] = 0;
}

static void draw_pedal_page(void)
{
  vg_text("PEDAL", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text(pd_pin == 0 ? "WORKS ON THE SELECTED TRACK" : pd_pin == 1 ? "WORKS ON INPUT 1" : "WORKS ON INPUT 2", 472, 31, VG_SMALL, pd_pin ? TEAL : FAINT, VG_RIGHT);
  const int ROWS = 8, rh = 21, y0 = 52;
  vg_rect(4, y0 - 6, 472, ROWS * rh + 10, PANEL);
  vg_text("TRACK", 24, y0 - 4, VG_SMALL, DIM, VG_LEFT);
  vg_text("SWITCH (KNOB 1)", 190, y0 - 4, VG_SMALL, DIM, VG_LEFT);
  vg_text("EXPRESSION (KNOB 2)", 340, y0 - 4, VG_SMALL, DIM, VG_LEFT);
  if (pd_sel < pd_top) pd_top = pd_sel;
  if (pd_sel >= pd_top + ROWS - 1) pd_top = pd_sel - ROWS + 2;
  if (pd_top < 0) pd_top = 0;
  if (pd_top > OF_LAYERS - (ROWS - 1)) pd_top = OF_LAYERS - (ROWS - 1);
  char b[32];
  for (int r = 0; r < ROWS - 1 && pd_top + r < OF_LAYERS; r++) {
    int l = pd_top + r, y = y0 + 12 + r * rh, sel = l == pd_sel, on = PUB.role[l] != 0;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
    int n = 3; for (const char *p = on ? lane_rname(l) : "-"; *p; p++) b[n++] = *p; b[n] = 0;
    vg_text(b, 24, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : on ? TEXT2 : FAINT, VG_LEFT);
    if (l == pd_lane()) vg_circle(16, y + 10, 3, WARN);
    pd_name(1, l, b); vg_text(b, 190, y + 3, VG_SMALL, sel ? TEAL : on ? FOAM : FAINT, VG_LEFT);
    pd_name(0, l, b); vg_text(b, 340, y + 3, VG_SMALL, sel ? TEAL : on ? FOAM : FAINT, VG_LEFT);
  }
  /* the jack, live */
  vg_rect(0, 238, 480, 42, PANEL);
  vg_text("SWITCH", 10, 242, VG_SMALL, DIM, VG_LEFT);
  kv_text(pd_down ? "DOWN" : "UP", 10, pd_down ? TEAL : FOAM);
  vg_rect(120, 242, 1, 34, LINE);
  vg_text("EXPRESSION", 130, 242, VG_SMALL, DIM, VG_LEFT);
  if (pd_expr >= 0.0f) hbar(130, 262, 100, 6, pd_expr, TEAL, LINE); else vg_text("-", 130, 256, VG_MED, FAINT, VG_LEFT);
  vg_rect(240, 242, 1, 34, LINE);
  vg_text("NOW ON", 250, 242, VG_SMALL, DIM, VG_LEFT);
  char c[48]; pedal_caption(c);
  kv_text(c + 6, 250, FOAM);
  static const char *const F[6] = { "ALL AUTO", "WORKS ON", "", "", "", "" };
  c_softkeys(F, pd_pin ? 1 : -1);
}

#endif
