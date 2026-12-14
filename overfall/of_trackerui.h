/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the TRACKER page (SOUND, K1, on a sample layer): the tracker's tricks – fewer bits, a lower rate, the
 * arpeggio (0xy), the slide from the last note, ping-pong while a key is held, retrigger on 16ths or 32nds. Control.
 */
#ifndef OF_TRACKERUI_H
#define OF_TRACKERUI_H

typedef struct { float bits, rate, slide; int arp, pp, retrig, rev; } of_amui;
static of_amui u_am[OF_LAYERS];
static const char *const ARP_NAME[5] = { "OFF", "0 4 7", "0 3 7", "0 7 12", "0 12" };
static const char *const RTG_NAME[3] = { "OFF", "1/16", "1/32" };

static void am_ui_new(int l) { memset(&u_am[l], 0, sizeof u_am[l]); }
static void am_send(int l, int what, float v) { cmd_send(C_TRACKER, (uint8_t)l, (uint8_t)what, 0, v); }

/* the steps, tracker-style: the wheel walks them, DATA push plays the one under the cursor */
static int tk_cur;
static int tk_off_n; static uint8_t tk_off_note[OF_POLY]; static uint64_t tk_off_at; static int tk_off_l;
static void tk_note_name(int nt, char *o) { const char *nm = NOTE_NAME[nt % 12]; int n = 0; o[n++] = nm[0]; o[n++] = nm[1] ? nm[1] : '-'; o[n++] = (char)('0' + (nt / 12 - 1 + 10) % 10); o[n] = 0; }
static void tk_work(void)
{
  if (tk_off_n && vibe_frames() >= tk_off_at) { for (int k = 0; k < tk_off_n; k++) cmd_send(C_NOTE_OFF, (uint8_t)tk_off_l, tk_off_note[k], 0, 0.0f); tk_off_n = 0; }
}
static void tk_play(int l)
{
  if (ul_for != l) return;
  int L = (UL.bars ? UL.bars : OF_BARS) * ly_spb(&UL);
  const of_step *st = &UL.part[tk_cur % L];
  tk_work(); tk_off_at = 0; tk_work();
  for (int k = 0; k < st->n && k < OF_POLY; k++) { cmd_send(C_NOTE_ON, (uint8_t)l, st->note[k], st->vel ? st->vel : 100, 0.0f); tk_off_note[k] = st->note[k]; }
  tk_off_n = st->n; tk_off_l = l; tk_off_at = vibe_frames() + (uint64_t)(SR * 0.25f);
}
static void draw_tk_steps(int l)
{
  vg_rect(286, 50, 190, 184, WELL);
  if (ul_for != l) return;
  int spb = ly_spb(&UL), L = (UL.bars ? UL.bars : OF_BARS) * spb;   /* (the layer's own grid) */
  if (L > RT_STEPS_MAX) L = RT_STEPS_MAX;
  if (tk_cur >= L) tk_cur = L - 1;
  int now = PUB.step >= 0 ? (PUB.step * spb / g_bl) % L : -1;
  for (int r = 0; r < 9; r++) {
    int i = tk_cur - 4 + r, y = 54 + r * 20;
    if (i < 0 || i >= L) continue;
    if (i == tk_cur) vg_rect(286, y - 2, 190, 19, SELBG);
    if (i == now) vg_rect(286, y - 2, 3, 19, FOAM);
    char b[40]; int n = 0;
    b[n++] = (char)('0' + (i / spb + 1) / 10); b[n++] = (char)('0' + (i / spb + 1) % 10); b[n++] = '.'; b[n++] = (char)('0' + (i % spb + 1) / 10); b[n++] = (char)('0' + (i % spb + 1) % 10); b[n] = 0;
    vg_text(b, 294, y, VG_SMALL, i % (spb / 4 ? spb / 4 : 1) ? FAINT : DIM, VG_LEFT);
    const of_step *st = &UL.part[i];
    if (!st->n) { vg_text("---", 340, y, VG_SMALL, FAINT, VG_LEFT); continue; }
    char nb[8]; tk_note_name(st->note[0], nb);
    vg_text(nb, 340, y, VG_SMALL, i == tk_cur ? FOAM : TEXT2, VG_LEFT);
    if (st->n > 1) { char cb[4] = { '+', (char)('0' + st->n - 1), 0, 0 }; vg_text(cb, 372, y, VG_SMALL, DIM, VG_LEFT); }
    vg_itoa(st->vel, b); vg_text(b, 400, y, VG_SMALL, TEAL, VG_LEFT);
    vg_itoa(st->len, b); vg_text(b, 440, y, VG_SMALL, FAINT, VG_LEFT);
  }
}

static int tracker_event(const vibe_event *e)
{
  int l = u_sel;
  of_amui *a = &u_am[l];
  if (PUB.engine[l] != E_SAMPLE) { u_page = PG_MAIN; return 0; }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : (e->value < 0 ? -1 : 0);
    if (e->id == VE_DATA) { tk_cur += wl(u_accel(e->value)); if (tk_cur < 0) tk_cur = 0; return 1; }   /* the steps */
    if (e->id == VE_1) { a->bits = vd_clamp(a->bits + e->value * 0.01f, 0.0f, 1.0f); am_send(l, 0, a->bits); }
    else if (e->id == VE_2) { a->rate = vd_clamp(a->rate + e->value * 0.01f, 0.0f, 1.0f); am_send(l, 1, a->rate); }
    else if (e->id == VE_3 && d) { a->arp += d; if (a->arp < 0) a->arp = 0; if (a->arp > 4) a->arp = 4; am_send(l, 2, (float)a->arp); }
    else if (e->id == VE_4) { a->slide = vd_clamp(a->slide + e->value * 0.01f, 0.0f, 1.0f); am_send(l, 3, a->slide); }
    else return 0;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: a->pp = !a->pp; am_send(l, 4, (float)a->pp); toast(a->pp ? "PING-PONG WHILE HELD" : "PING-PONG OFF"); return 1;
  case VB_F3: a->rev = !a->rev; am_send(l, 6, (float)a->rev); toast(a->rev ? "REVERSED: FROM ITS END TO ITS START" : "FORWARD AGAIN"); return 1;
  case VB_F2: a->retrig = (a->retrig + 1) % 3; am_send(l, 5, (float)a->retrig); toast(a->retrig ? (a->retrig == 1 ? "RETRIGGER 1/16" : "RETRIGGER 1/32") : "RETRIGGER OFF"); return 1;
  case VB_F5: trim_open(l); return 1;
  case VB_F6: memset(a, 0, sizeof *a); for (int k = 0; k < 7; k++) am_send(l, k, 0.0f); toast("CLEAN AGAIN"); return 1;
  case VB_F4: case VB_ENTER: tk_play(l); return 1;     /* (F4: the Mk1 has no ENTER, 10 Dec) */                  /* (a push pages – 27 Nov) */
  default: return 0;
  }
}

static void draw_tracker(void)
{
  int l = u_sel;
  const of_amui *a = &u_am[l];
  char b[32];
  int tx = 12 + vg_text("TRACKER", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int n = 3; const char *nm = PUB.kit[l] < KIT_MAX ? kit_name[PUB.kit[l]] : PUB.smp[l] < SM_MAX ? sm_name[PUB.smp[l]] : "SAMPLE";
    for (const char *q = nm; *q && n < 28; q++) b[n++] = *q; b[n] = 0; }
  vg_text(b, tx, 31, VG_BOLD, TEAL, VG_LEFT);
  /* a stair-stepped wave: what the bits and the rate do to it */
  vg_rect(0, 50, 480, 184, WELL);
  int steps = 2 + (int)((1.0f - a->bits) * 30.0f), hold = 1 + (int)(a->rate * 15.0f);
  int px = 20, py = 140;
  float held = 0.0f;
  for (int x = 0; x < 250; x++) {
    float ph = x / 250.0f * 2.0f;
    if (x % (hold * 2) == 0) held = vd_sin(ph);
    float y = held;
    if (a->bits > 0.01f) y = (float)(int)(y * steps + (y >= 0 ? 0.5f : -0.5f)) / steps;
    int yy = 140 - (int)(y * 60.0f);
    if (x) vg_line(px, py, 20 + x, yy, 2, TEAL);
    px = 20 + x; py = yy;
  }
  int y = 210, xx = 20;
  if (a->arp) { xx += vg_text("ARP ", xx, y, VG_SMALL, DIM, VG_LEFT); xx += vg_text(ARP_NAME[a->arp], xx, y, VG_SMALL, TEAL, VG_LEFT) + 12; }
  if (a->pp) xx += vg_text("PING-PONG", xx, y, VG_SMALL, TEAL, VG_LEFT) + 12;
  if (a->rev) xx += vg_text("REVERSE", xx, y, VG_SMALL, TEAL, VG_LEFT) + 12;
  if (a->retrig) { xx += vg_text("RETRIG ", xx, y, VG_SMALL, DIM, VG_LEFT); vg_text(RTG_NAME[a->retrig], xx, y, VG_SMALL, TEAL, VG_LEFT); }
  draw_tk_steps(l);
  char v1[12], v2[12], v4[12];
  vg_itoa(16 - (int)(a->bits * 14.0f + 0.5f), v1); { int n = (int)strlen(v1); const char *q = " BIT"; while (*q) v1[n++] = *q++; v1[n] = 0; }
  if (a->rate < 0.01f) { v2[0] = 'F'; v2[1] = 'U'; v2[2] = 'L'; v2[3] = 'L'; v2[4] = 0; }
  else { v2[0] = '1'; v2[1] = '/'; vg_itoa((int)(vd_exp2(a->rate * 5.0f) + 0.5f), v2 + 2); }
  if (a->slide < 0.01f) { v4[0] = 'O'; v4[1] = 'F'; v4[2] = 'F'; v4[3] = 0; }
  else { vg_itoa((int)(20.0f + a->slide * 500.0f), v4); int n = (int)strlen(v4); v4[n++] = ' '; v4[n++] = 'm'; v4[n++] = 's'; v4[n] = 0; }
  const char *K[4] = { "BITS", "RATE", "ARP", "SLIDE" };
  const char *Vv[4] = { v1, v2, ARP_NAME[a->arp], v4 };
  c_encoders(K, Vv);
  static const char *const F[6] = { "PING-PONG", "RETRIG", "REVERSE", "PLAY", "TRIM", "RESET" };
  for (int i = 0; i < 6; i++) {
    int x = i * 80, lit = (i == 0 && a->pp) || (i == 1 && a->retrig);
    vg_round(x + 3, 287, 74, 28, 4, lit ? TEAL_D : PANEL2);
    vg_text(F[i], x + 40, 293, VG_BOLD, lit ? FOAM : DIM, VG_CENTER);
    fk_mark(i, F[i]);                                    /* (14 Dec: its own F-keys – they stepped the knobs over them) */
  }
}

#endif
