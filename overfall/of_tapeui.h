/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the TAPE page (SOUND, K1, on an audio layer): pitch apart from speed or with it, half or double speed,
 * reverse, chop (shuffle, stutter, reversed slices), a filter, and the layer's own pedalboard (PEDALS). Control flow.
 */
#ifndef OF_TAPEUI_H
#define OF_TAPEUI_H

typedef struct { int pitch, keep, speed, rev, chop; float cut, res; int sx, grain, smooth, bits; } of_tapeui;
static int u_tp_view;                   /* 0 TAPE (K1), 1 STRETCH (K2) */
static const char *const ST_NAME[9] = { "1/2 X", "3/4 X", "AS RECORDED", "1.5 X", "2 X", "3 X", "4 X", "6 X", "8 X" };
static const char *const BITS_NAME[3] = { "FULL", "12-BIT", "8-BIT" };
static of_tapeui u_tp[OF_LAYERS];
static const char *const CHOP_NAME[4] = { "OFF", "SHUFFLE", "STUTTER", "REV SLICES" };

static void tape_reset_ui(int l) { memset(&u_tp[l], 0, sizeof u_tp[l]); u_tp[l].cut = 0.5f; u_tp[l].res = 0.15f; u_tp[l].grain = 30; u_lboard_n[l] = 0; }
static void am_ui_new(int l);
static void trim_open(int l);   /* (of_trimui.h) */
static void tape_ui_new(int l) { tape_reset_ui(l); am_ui_new(l); }
static void tp_send(int l, int what, float v) { cmd_send(C_TAPE, (uint8_t)l, (uint8_t)what, 0, v); }

/* the loop points (the wheel): the loop's length in steps, as the watched layer has it */
static const of_par P_LSTART = { "START", LO(tp_lstart), PT_U16, UN_NUM, 0.0f, 4096.0f, 0 };
static const of_par P_LLEN = { "LENGTH", LO(tp_llen), PT_U16, UN_NUM, 0.0f, 4096.0f, 0 };
static int tape_len(int l)
{
  if (ul_for != l) return 0;
  return UL.smp_src ? (UL.loop_steps ? UL.loop_steps : 64) : (UL.bars ? UL.bars : OF_BARS) * g_bl;
}

static int tape_event(const vibe_event *e)
{
  int l = u_sel;
  of_tapeui *t = &u_tp[l];
  if (PUB.role[l] != R_AUDIO) { u_page = PG_MAIN; return 0; }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : (e->value < 0 ? -1 : 0);
    if (e->id == VE_DATA) {                             /* the wheel: where the loop starts; SHIFT: how long it is */
      int L = tape_len(l);
      if (!L || !d) return 1;
      int len = UL.tp_llen && UL.tp_llen < L ? UL.tp_llen : L, st = UL.tp_lstart;
      if (u_shift) {
        static const int LEN[] = { 1, 2, 4, 8, 16, 32, 64, 128, 256 };
        int i = 0; while (i < 9 && LEN[i] < len) i++;
        i += d; if (i < 0) i = 0;
        int nl = i >= 9 || LEN[i] >= L ? 0 : LEN[i];
        par_set(&P_LLEN, l, (float)nl);
        len = nl ? nl : L;
      } else {
        if (len >= L) { toast("THE WHOLE LOOP: SHIFT + DATA MAKES IT SHORTER"); return 1; }
        st += u_accel(e->value);
      }
      if (st < 0) st = 0; if (st > L - len) st = L - len;
      par_set(&P_LSTART, l, (float)st);
      return 1;
    }
    if (u_tp_view) {                                    /* STRETCH */
      if (!t->grain) t->grain = 30;
      if (e->id == VE_1 && d) { t->sx += d; if (t->sx < -2) t->sx = -2; if (t->sx > 6) t->sx = 6; tp_send(l, 7, (float)t->sx); }
      else if (e->id == VE_2 && d) { t->grain += d; if (t->grain < 5) t->grain = 5; if (t->grain > 80) t->grain = 80; tp_send(l, 8, (float)t->grain); }
      else if (e->id == VE_3 && d) { t->smooth += e->value * 2; if (t->smooth < 0) t->smooth = 0; if (t->smooth > 100) t->smooth = 100; tp_send(l, 9, (float)t->smooth); }
      else if (e->id == VE_4 && d) { t->bits += d; if (t->bits < 0) t->bits = 0; if (t->bits > 2) t->bits = 2; tp_send(l, 10, (float)t->bits); }
      else return 0;
      return 1;
    }
    if (e->id == VE_1 && d) { t->pitch += d; if (t->pitch < -24) t->pitch = -24; if (t->pitch > 24) t->pitch = 24; tp_send(l, 0, (float)t->pitch); }
    else if (e->id == VE_2 && d) { t->speed += d; if (t->speed < -1) t->speed = -1; if (t->speed > 1) t->speed = 1; tp_send(l, 2, (float)t->speed); }
    else if (e->id == VE_3) {                           /* stops at OPEN on the way across */
      float o = t->cut, n = vd_clamp(o + e->value * 0.01f, 0.0f, 1.0f);
      if ((o < 0.5f && n > 0.5f) || (o > 0.5f && n < 0.5f)) n = 0.5f;
      t->cut = n; tp_send(l, 5, t->cut);
    }
    else if (e->id == VE_4) { t->res = vd_clamp(t->res + e->value * 0.01f, 0.0f, 1.0f); tp_send(l, 6, t->res); }
    else return 0;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: t->keep = !t->keep; tp_send(l, 1, (float)t->keep); toast(t->keep ? "PITCH STAYS AT ANY TEMPO" : "VARISPEED: PITCH FOLLOWS TEMPO"); return 1;
  case VB_F2: t->rev = !t->rev; tp_send(l, 3, (float)t->rev); return 1;
  case VB_F3: t->chop = (t->chop + 1) % 4; tp_send(l, 4, (float)t->chop); toast(CHOP_NAME[t->chop]); return 1;
  case VB_F4: u_bt = l; u_pedal_sel = 0; u_page = PG_LIVE; return 1;
  case VB_F5: trim_open(l); return 1;
  case VB_F6:
    tape_reset_ui(l); u_lboard_n[l] = 0;
    for (int k = 0; k <= 10; k++) tp_send(l, k, k == 5 ? 0.5f : k == 6 ? 0.15f : k == 8 ? 30.0f : 0.0f);
    cmd_send(C_TB_CLEAR, (uint8_t)l, 0, 0, 0.0f);
    toast("TAPE RESET");
    return 1;
  default: return 0;
  }
}

static void tape_reel(int cx, int cy, int r, float ang, int on)
{
  vg_circle(cx, cy, r, 0x22323C);
  vg_circle(cx, cy, r - 6, 0x0E171D);
  for (int k = 0; k < 3; k++) {
    float a = ang + k / 3.0f;
    int x = cx + (int)(vd_sin(a + 0.25f) * (r - 10)), y = cy + (int)(vd_sin(a) * (r - 10));
    vg_line(cx, cy, x, y, 3, on ? TEAL : FAINT);
  }
  vg_circle(cx, cy, 6, FOAM);
}

static void draw_tape(void)
{
  int l = u_sel;
  const of_tapeui *t = &u_tp[l];
  char b[32];
  int tx = 12 + vg_text(u_tp_view ? "STRETCH" : "TAPE", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  vg_text(u_tp_view ? "K1 TAPE" : "K2 STRETCH", 470, 31, VG_SMALL, DIM, VG_RIGHT);
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int n = 3; const char *nm = PUB.smp[l] < SM_MAX ? sm_name[PUB.smp[l]] : "AUDIO TAKE"; for (const char *q = nm; *q && n < 28; q++) b[n++] = *q; b[n] = 0; }
  vg_text(b, tx, 31, VG_BOLD, TEAL, VG_LEFT);
  /* the reels turn with the band; backwards when reversed, at the speed it reads */
  vg_rect(0, 50, 480, 184, WELL);
  float spd = t->speed < 0 ? 0.5f : t->speed > 0 ? 2.0f : 1.0f;
  float ang = (PUB.step >= 0 ? PUB.step : 0) / 16.0f * spd * (t->rev ? -1.0f : 1.0f) / ST_X[t->sx + 2];
  ang -= (float)(int)ang; if (ang < 0) ang += 1.0f;
  tape_reel(150, 128, 56, ang, PUB.playing);
  tape_reel(330, 128, 56, ang * 0.8f, PUB.playing);
  vg_line(150, 184, 330, 184, 2, 0x5A4630);
  vg_round(214, 174, 52, 18, 3, LINE);
  /* the loop points: the whole loop, the part that plays */
  {
    int L = tape_len(l);
    if (L) {
      int len = UL.tp_llen && UL.tp_llen < L ? UL.tp_llen : L, st = UL.tp_lstart; if (st > L - len) st = L - len;
      vg_rect(20, 204, 440, 12, WELL);
      for (int k = 0; k <= L; k += 16) vg_rect(20 + k * 440 / L, 202, 1, 16, LINE);
      vg_rect(20 + st * 440 / L, 204, len * 440 / L > 2 ? len * 440 / L : 2, 12, len < L ? TEAL : TEAL_D);
      char lb[40]; int n = 0;
      const char *q = len < L ? "LOOP " : "THE WHOLE LOOP  (DATA: MOVE, SHIFT + DATA: LENGTH)"; while (*q) lb[n++] = *q++;
      if (len < L) { vg_itoa(len, lb + n); n = (int)strlen(lb); q = len == 1 ? " STEP FROM " : " STEPS FROM "; while (*q) lb[n++] = *q++; vg_itoa(st + 1, lb + n); n = (int)strlen(lb); }
      lb[n] = 0;
      vg_text(lb, 20, 220, VG_SMALL, len < L ? TEAL : FAINT, VG_LEFT);
    }
  }
  /* what is on */
  int y = 60;
  if (t->keep) { vg_text("PITCH KEPT", 470, y, VG_SMALL, TEAL, VG_RIGHT); y += 16; }
  if (t->rev) { vg_text("REVERSE", 470, y, VG_SMALL, TEAL, VG_RIGHT); y += 16; }
  if (t->chop) { vg_text(CHOP_NAME[t->chop], 470, y, VG_SMALL, TEAL, VG_RIGHT); y += 16; }
  if (t->sx) { char sb[24] = "STRETCH "; int n = 8; for (const char *q = ST_NAME[t->sx + 2]; *q; q++) sb[n++] = *q; sb[n] = 0; vg_text(sb, 470, y, VG_SMALL, TEAL, VG_RIGHT); y += 16; }
  if (t->bits) { vg_text(BITS_NAME[t->bits], 470, y, VG_SMALL, TEAL, VG_RIGHT); y += 16; }
  if (u_lboard_n[l]) { vg_itoa(u_lboard_n[l], b); int n = (int)strlen(b); const char *q = " PEDALS"; while (*q) b[n++] = *q++; b[n] = 0; vg_text(b, 470, y, VG_SMALL, TEAL, VG_RIGHT); }
  /* encoders */
  char v1[12], v3[16], v4[12];
  if (t->pitch > 0) { v1[0] = '+'; vg_itoa(t->pitch, v1 + 1); } else vg_itoa(t->pitch, v1);
  { int n = (int)strlen(v1); const char *q = " ST"; while (*q) v1[n++] = *q++; v1[n] = 0; }
  if (t->cut >= 0.48f && t->cut <= 0.52f) { const char *q = "OPEN"; int n = 0; while (*q) v3[n++] = *q++; v3[n] = 0; }
  else { int n = 0; const char *q = t->cut < 0.5f ? "LP " : "HP "; while (*q) v3[n++] = *q++; vg_itoa((int)(vd_absf(t->cut - 0.5f) * 200.0f), v3 + n); n = (int)strlen(v3); v3[n++] = '%'; v3[n] = 0; }
  if (t->cut >= 0.48f && t->cut <= 0.52f) { v4[0] = '-'; v4[1] = 0; }   /* FILTER OPEN: no filter, RES idle (29 Nov) */
  else { vg_itoa((int)(t->res * 100.0f + 0.5f), v4); int n = (int)strlen(v4); v4[n++] = ' '; v4[n++] = '%'; v4[n] = 0; }
  const char *K[4] = { "PITCH", "SPEED", "FILTER", "RES" };
  const char *Vv[4] = { v1, t->speed < 0 ? "HALF" : t->speed > 0 ? "DOUBLE" : "AS RECORDED", v3, v4 };
  if (u_tp_view) {
    static char g2[12], s3[12];
    vg_itoa(t->grain ? t->grain : 30, g2); { int n = (int)strlen(g2); const char *q = " MS"; while (*q) g2[n++] = *q++; g2[n] = 0; }
    if (!t->smooth) { const char *q = "HARD CUT"; int n = 0; while (*q) s3[n++] = *q++; s3[n] = 0; }
    else { vg_itoa(t->smooth, s3); int n = (int)strlen(s3); s3[n++] = ' '; s3[n++] = '%'; s3[n] = 0; }
    K[0] = "STRETCH"; K[1] = "GRAIN"; K[2] = "SMOOTH"; K[3] = "BITS";
    Vv[0] = ST_NAME[t->sx + 2]; Vv[1] = g2; Vv[2] = s3; Vv[3] = BITS_NAME[t->bits];
  }
  c_encoders(K, Vv);
  static const char *const F[6] = { "KEEP PITCH", "REVERSE", "CHOP", "PEDALS", "TRIM", "RESET" };
  for (int i = 0; i < 6; i++) {
    int x = i * 80, lit = (i == 0 && t->keep) || (i == 1 && t->rev) || (i == 2 && t->chop);
    vg_round(x + 3, 287, 74, 28, 4, lit ? TEAL_D : PANEL2);
    vg_text(F[i], x + 40, 293, VG_BOLD, lit ? FOAM : DIM, VG_CENTER);
  }
}

#endif
