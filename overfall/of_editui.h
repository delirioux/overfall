/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – EDIT (25 Nov, F2 on HOME with a lane picked): a lane's bar on the pads, the way the easy grooveboxes do it
 * (Circuit, Elektron, the TR's, OP-Z) – the 16 pads are the 16 steps.
 *   PAD tapped           the step on / off (a melody: the last note you played; drums: the instrument the keys picked)
 *   PAD held + KEYS      that step plays those notes (several: a chord); drums: that instrument too
 *   PAD held + KNOB 1-4  the step's NOTE (in the key), OCTAVE, LENGTH, VELOCITY
 *   KEYS (no pad held)   play – a melody: the next note a tap puts in; drums: which instrument the pads show
 *   < > / DATA / KNOB 1  the bar      KNOB 2 (drums)  the instrument
 *   F1 COPY the bar onto the next   F3 CLEAR the bar   F4 UNDO   F6 DONE (RETURN too)
 * Steps are written with C_STEP (SO_*); what you set is yours – the composer leaves the lane alone (as SEQ). */
#ifndef OF_EDITUI_H
#define OF_EDITUI_H

static int ed_hold = -1, ed_step = -1, ed_used, ed_keyn, ed_dk;   /* the pad held, its step, changed while held, keys in it; the drum */
static uint8_t ed_kd[128];                                         /* drums: the note a key started (its release) */

static int ed_ok(int l) { return PUB.role[l] && PUB.role[l] < R_TAKE; }
static void ed_open(void) { ed_hold = -1; sq_half = 0; if (sq_bar >= sq_bars(u_sel)) sq_bar = 0; u_page = PG_EDIT; loop_hint(); }
static int ed_dnote(int l) { int n = sq_dn_n(l); if (ed_dk >= n) ed_dk = 0; return sq_dn_at(l, ed_dk); }
static of_step *ed_ul(int l, int step) { return ul_for == l && step >= 0 && step < RT_STEPS_MAX ? &UL.part[step] : 0; }
static void ed_touch(void) { ul_hold = vibe_frames() + (uint64_t)(SR * 0.3f); }
static void ed_roll(int l, of_step *st, int v);
static int ed_has(const of_step *st, int nt) { if (!st) return 0; for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] == nt) return 1; return 0; }
static int ed_inkey(int n) { int pc = ((n - PUB.root) % 12 + 12) % 12; for (int k = 0; k < 7; k++) if (SCALE[PUB.scale % S_COUNT][k] == pc) return 1; return 0; }
static int ed_move(int n, int d) { if (PUB.free) { n += d; return n < 0 ? 0 : n > 127 ? 127 : n; } for (int i = 0; i < 12; i++) { n += d; if (n < 0 || n > 127) return n - d; if (ed_inkey(n)) return n; } return n; }

static void ed_add(int l, int step, int nt, int vel, int len)
{
  cmd_send(C_STEP, (uint8_t)l, (uint8_t)step, SO_ADD, (float)(nt | vel << 8 | len << 16));
  of_step *st = ed_ul(l, step);
  if (st && !ed_has(st, nt) && st->n < OF_POLY) { if (!st->n) { st->vel = (uint8_t)vel; st->len = (uint8_t)len; } st->note[st->n++] = (uint8_t)nt; st->hand = 1; }
  ed_touch();
}
static void ed_del(int l, int step, int nt)
{
  cmd_send(C_STEP, (uint8_t)l, (uint8_t)step, SO_DEL, (float)nt);
  of_step *st = ed_ul(l, step);
  if (st) { int j = 0; for (int k = 0; k < st->n && k < OF_POLY; k++) if (st->note[k] != nt) st->note[j++] = st->note[k]; st->n = (uint8_t)j; }
  ed_touch();
}
static void ed_clear(int l, int step)
{
  cmd_send(C_STEP, (uint8_t)l, (uint8_t)step, SO_CLEAR, 0.0f);
  of_step *st = ed_ul(l, step); if (st) { st->n = 0; st->hand = 1; st->roll = 0; }
  ed_touch();
}
static void ed_toggle(int l, int step)
{
  of_step *st = ed_ul(l, step);
  if (sq_drum(l)) { int dn = ed_dnote(l); if (ed_has(st, dn)) ed_del(l, step, dn); else ed_add(l, step, dn, 100, 3); return; }
  if (st && st->n) ed_clear(l, step); else ed_add(l, step, sq_pen_note(l), 100, 3);
}
/* the held step's notes moved: d scale steps (NOTE) or d octaves (OCTAVE) */
static void ed_roll(int l, of_step *st, int v)          /* ROLL (4 Dec): the held step's hits, OFF X2 X3 X4 X6 */
{
  if (v < 0) v = 0; if (v > 4) v = 4;
  st->roll = (uint8_t)v; cmd_send(C_STEP, (uint8_t)l, (uint8_t)ed_step, SO_ROLL, (float)v); ed_touch();
}
static void ed_shift(int l, int step, int d, int oct)
{
  of_step *st = ed_ul(l, step);
  if (!st) return;
  if (!st->n) { ed_add(l, step, sq_pen_note(l), 100, 3); return; }
  uint8_t nn[OF_POLY]; int n = st->n > OF_POLY ? OF_POLY : st->n, vel = st->vel ? st->vel : 100, len = st->len ? st->len : 3;
  for (int k = 0; k < n; k++) { int v = oct ? st->note[k] + 12 * d : ed_move(st->note[k], d); nn[k] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v); }
  ed_clear(l, step);
  for (int k = 0; k < n; k++) ed_add(l, step, nn[k], vel, len);
  sq_heard(l, nn[0]);
  layer_note(nn[0], 1, vel / 127.0f); layer_note(nn[0], 0, 0.0f);   /* (heard as it moves) */
}

static int edit_event(const vibe_event *e)
{
  int l = u_sel;
  if (!ed_ok(l)) { u_page = PG_MAIN; return 0; }
  int dr = sq_drum(l), bars = sq_bars(l);
  if (sq_bar >= bars) sq_bar = bars - 1;
  if (sq_bar < 0) sq_bar = 0;
  if (e->type == VIBE_EV_PAD) {
    int p = e->id; if (p >= 16) return 1;
    if (e->down) { int step = sq_padstep(l, p); if (ed_hold < 0 && step >= 0) { ed_hold = p; ed_step = step; ed_used = 0; ed_keyn = 0; } return 1; }
    if (p != ed_hold) return 1;
    ed_hold = -1;
    if (!ed_used && ed_step >= 0) ed_toggle(l, ed_step);   /* a tap: on / off */
    return 1;
  }
  if (e->type == VIBE_EV_NOTE) {
    int nt = e->id & 127;
    float vel = e->value > 0.0f ? e->value : 0.8f;
    if (dr) {                                              /* drums: a key picks the instrument (and plays it) */
      if (e->down) {
        int n = sq_dn_n(l), k = sq_dkl(l, nt); if (k < 0) k = ((nt - 48) % n + n) % n;
        ed_dk = k; int dn = sq_dn_at(l, k); ed_kd[nt] = (uint8_t)dn;
        layer_note(dn, 1, vel);
        if (ed_hold >= 0 && !ed_has(ed_ul(l, ed_step), dn)) { ed_add(l, ed_step, dn, (int)(vel * 127.0f), 3); ed_used = 1; }
      } else layer_note(ed_kd[nt] ? ed_kd[nt] : nt, 0, 0.0f);
      return 1;
    }
    if (e->down) {
      sq_heard(l, nt);
      if (ed_hold >= 0) {                                  /* held step + keys: its notes (a chord if several) */
        if (!ed_keyn) ed_clear(l, ed_step);
        ed_add(l, ed_step, nt, (int)vd_clamp(vel * 127.0f, 1.0f, 127.0f), 3); ed_keyn++; ed_used = 1;
      }
    }
    layer_note(nt, e->down, vel);
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (ed_hold >= 0) {                                    /* the held step's own */
      of_step *st = ed_ul(l, ed_step);
      ed_used = 1;
      if (e->id == VE_1 && !dr) ed_shift(l, ed_step, d, 0);
      else if (e->id == VE_2 && !dr) ed_shift(l, ed_step, d, 1);
      else if (e->id == VE_2 && dr && st && st->n) ed_roll(l, st, st->roll + d);   /* ROLL (4 Dec) */
      else if (e->id == VE_3 && st && st->n) { int v = st->len + d * 4; if (v < 1) v = 1; if (v > 64) v = 64; st->len = (uint8_t)v; cmd_send(C_STEP, (uint8_t)l, (uint8_t)ed_step, SO_LEN, (float)v); ed_touch(); }
      else if (e->id == VE_4 && st && st->n) { int v = st->vel + d * 8; if (v < 1) v = 1; if (v > 127) v = 127; st->vel = (uint8_t)v; cmd_send(C_STEP, (uint8_t)l, (uint8_t)ed_step, SO_VEL, (float)v); ed_touch(); }
      return 1;
    }
    if (e->id == VE_DATA) {                              /* (10 Dec: as < > did – a finer grid: half bars first; the Mk1 has no < >) */
      int pp = sq_pp(l); d = wl(d) > 0 ? 1 : -1;
      if (pp > 1) { int h = sq_half + d; if (h >= 0 && h < pp) { sq_half = h; return 1; } }
      sq_bar = (sq_bar + d + bars) % bars; sq_half = d < 0 && pp > 1 ? pp - 1 : 0; return 1; }
    if (e->id == VE_1) { sq_bar = (sq_bar + d + bars) % bars; sq_half = 0; return 1; }
    if (e->id == VE_2 && dr) { int n = sq_dn_n(l); ed_dk = (ed_dk + d + n) % n; return 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON) return 0;
  if (e->id == VB_SHIFT || e->id == VB_PLAY || e->id == VB_STOP || e->id == VB_REC || e->id == VB_HOME || e->id == VB_MENU) return 0;
  if ((e->id == VB_LEFT || e->id == VB_RIGHT) && u_shift) return 0;   /* Mk1: SHIFT + STOP / REC */   /* (SHIFT + < >: UNDO / REDO, as everywhere) */
  if (!e->down) return 1;
  switch (e->id) {
  case VB_LEFT: case VB_RIGHT: {                         /* Mk1: DATA, KNOB 1 */
    int pp = sq_pp(l), d = e->id == VB_RIGHT ? 1 : -1;      /* (a finer grid: half bars first) */
    if (pp > 1) { int h = sq_half + d; if (h >= 0 && h < pp) { sq_half = h; return 1; } }
    sq_bar = (sq_bar + d + bars) % bars; sq_half = d < 0 && pp > 1 ? pp - 1 : 0; return 1; }
  case VB_F1:
    if (sq_bar + 1 >= bars) { toast("THE LAST BAR: NOTHING AFTER IT"); return 1; }
    cmd_send(C_STEP, (uint8_t)l, (uint8_t)sq_bar, SO_COPY, (float)(sq_bar + 1));
    if (ul_for == l) { int spb = sq_spb(l); for (int k = 0; k < spb; k++) { int a = sq_bar * spb + k, b = a + spb; if (b < RT_STEPS_MAX) UL.part[b] = UL.part[a]; } ed_touch(); }
    sq_bar++; sq_half = 0; toast("COPIED ONTO THE NEXT BAR");
    return 1;
  case VB_F3:
    cmd_send(C_STEP, (uint8_t)l, (uint8_t)sq_bar, SO_CLRBAR, 0.0f);
    if (ul_for == l) { int spb = sq_spb(l); for (int k = 0; k < spb; k++) { int a = sq_bar * spb + k; if (a < RT_STEPS_MAX) UL.part[a].n = 0; } ed_touch(); }
    toast("THE BAR CLEARED (F4: UNDO)");
    return 1;
  case VB_F2: if (ed_hold >= 0) { of_step *st = ed_ul(l, ed_step); ed_used = 1; if (st && st->n) ed_roll(l, st, (st->roll + 1) % 5); else toast("ROLL: A STEP WITH A NOTE"); } return 1;
  case VB_F4: ud_ask(0); return 1;
  case VB_F6: case VB_RETURN: ed_hold = -1; u_page = PG_MAIN; return 1;
  default: return 1;
  }
}

static void edit_leds(void)
{
  int l = u_sel, bars = sq_bars(l), spb = sq_spb(l), per = sq_per(l), dr = sq_drum(l), dn = dr ? ed_dnote(l) : -1;
  int now = PUB.step >= 0 ? (PUB.step * spb / g_bl) % (bars * spb) : -1;
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  for (int p = 0; p < 16; p++) {
    int step = sq_padstep(l, p);
    if (step < 0) { vibe_led_pad(p, 0, 0.0f); continue; }
    const of_step *st = ed_ul(l, step);
    int has = dr ? ed_has(st, dn) : st && st->n;
    uint32_t c = col; float lv = has ? 0.75f : 0.0f;
    if (p == ed_hold) { c = WARN; lv = 1.0f; }
    else if (step == now) { c = has ? FOAM : TEAL; lv = has ? 1.0f : 0.35f; }
    else if (now >= 0 && (now % spb) % per == p && !has) { c = TEAL; lv = 0.15f; }
    vibe_led_pad(p, c, lv);
  }
}

static void draw_edit(void)
{
  int l = u_sel;
  if (!ed_ok(l)) return;
  lp_title("EDIT", l);
  int bars = sq_bars(l), spb = sq_spb(l), pp = sq_pp(l), per = sq_per(l), dr = sq_drum(l);
  if (sq_bar >= bars) sq_bar = bars - 1;
  { char b[24]; int n = 0; for (const char *q = "BAR "; *q; q++) b[n++] = *q; vg_itoa(sq_bar + 1, b + n); n = (int)strlen(b); b[n++] = '/'; vg_itoa(bars, b + n);
    if (pp > 1) { n = (int)strlen(b); b[n++] = ' '; b[n++] = sq_half ? 'B' : 'A'; b[n] = 0; }
    vg_text(b, 472, 31, VG_BOLD, TEAL, VG_RIGHT); }
  int X0 = 90, W = 384, Y0 = 50, H = 168, b0 = sq_bar * spb + (sq_half % pp) * per, cols = per;
  float cw = (float)W / cols;
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  int now = PUB.step >= 0 ? (PUB.step * spb / g_bl) % (bars * spb) : -1;
  vg_rect(X0, Y0, W, H, WELL);
  /* the steps: the beats a little brighter, the held one marked, where it plays */
  for (int c = 0; c < cols; c++) {
    int x = X0 + (int)(c * cw), s = b0 + c;
    if (mt_beat((int)((float)(s % spb) * g_bl / spb + 0.5f)) && (int)((float)(s % spb) * g_bl / spb * 1000) % 1000 == 0) vg_rect(x, Y0, 1, H, DIM); else vg_rect(x, Y0, 1, H, LINE);
    if (ed_hold >= 0 && s == ed_step) vg_rect_a(x, Y0, (int)cw, H, WARN, 0.25f);
    if (s == now) vg_rect_a(x, Y0, (int)cw, H, FOAM, 0.12f);
  }
  if (dr) {                                                /* drums: a row per instrument, the picked one lit */
    int n = sq_dn_n(l), dn = ed_dnote(l);
    float rh = (float)H / n;
    for (int k = 0; k < n; k++) {
      int y = Y0 + (int)(k * rh), sel = k == ed_dk, nt = sq_dn_at(l, k);
      if (sel) vg_rect_a(X0, y, W, (int)rh, TEAL, 0.12f);
      if (rh >= 10 || sel) of_text_fit(sq_dn_name(l, k), X0 - 6, y + (int)rh / 2 - 7, VG_SMALL, sel ? FOAM : DIM, VG_RIGHT, 80);
      for (int c = 0; c < cols; c++) {
        const of_step *st = ed_ul(l, b0 + c);
        if (!ed_has(st, nt)) continue;
        int x = X0 + (int)(c * cw) + 2, w = (int)cw - 4, h = (int)rh - 2; if (h < 2) h = 2;
        float a = st->vel / 127.0f;
        int nr = ROLL_N[st->roll <= 4 ? st->roll : 0];
        if (nr > 1 && !(PUB.role[l] == R_DRUMS && (nt == 35 || nt == 36)) && w >= nr * 3) {   /* a ROLL: its hits */
          for (int r = 0; r < nr; r++) { int x0 = x + r * w / nr, x1 = x + (r + 1) * w / nr - 1; vg_rect(x0, y + 1, x1 - x0, h, nt == dn ? col : ((col & 0xFEFEFE) >> 1)); }
        } else vg_rect(x, y + 1, w, h, nt == dn ? col : ((col & 0xFEFEFE) >> 1));
        if (a < 0.9f && h > 3) vg_rect_a(x, y + 1, w, (int)(h * (1.0f - a)), WELL, 0.6f);
      }
    }
  } else {                                                 /* a melody: a little piano roll of the bar */
    int lo = 127, hi = 0, pen = sq_pen_note(l);
    for (int c = 0; c < cols; c++) { const of_step *st = ed_ul(l, b0 + c); if (st) for (int k = 0; k < st->n && k < OF_POLY; k++) { if (st->note[k] < lo) lo = st->note[k]; if (st->note[k] > hi) hi = st->note[k]; } }
    if (pen < lo) lo = pen; if (pen > hi) hi = pen;
    if (hi - lo < 12) { int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
    lo -= 1; hi += 1; if (lo < 0) lo = 0; if (hi > 127) hi = 127;
    float rh = (float)H / (hi - lo + 1);
    for (int n = lo; n <= hi; n++) {
      int y = Y0 + H - (int)((n - lo + 1) * rh);
      if (!ed_inkey(n)) vg_rect_a(X0, y, W, (int)rh > 0 ? (int)rh : 1, BG, 0.35f);   /* (out of the key: darker) */
      if (n % 12 == PUB.root % 12 && rh >= 5) { char t[6]; const char *q = NOTE_NAME[n % 12]; int k = 0; while (*q) t[k++] = *q++; vg_itoa(n / 12 - 1, t + k); vg_text(t, X0 - 6, y + (int)rh / 2 - 7, VG_SMALL, FAINT, VG_RIGHT); }
    }
    for (int c = 0; c < cols; c++) {
      const of_step *st = ed_ul(l, b0 + c);
      if (!st) continue;
      for (int k = 0; k < st->n && k < OF_POLY; k++) {
        int n = st->note[k]; if (n < lo || n > hi) continue;
        int x = X0 + (int)(c * cw) + 1, y = Y0 + H - (int)((n - lo + 1) * rh);
        int w = (int)((st->len + 1) / 4.0f * cw) - 2; if (w < 3) w = 3; if (x + w > X0 + W) w = X0 + W - x;
        int h = (int)rh - 1; if (h < 3) h = 3;
        vg_rect(x, y, w, h, st->hand ? col : ((col & 0xFEFEFE) >> 1));
        { int nr = ROLL_N[st->roll <= 4 ? st->roll : 0]; for (int r = 1; r < nr; r++) vg_rect(x + (int)(r * cw / nr), y, 1, h, WELL); }   /* a ROLL: its hits */
      }
    }
    int y = Y0 + H - (int)((pen - lo + 1) * rh);           /* the note a tap puts in */
    vg_rect(X0 - 4, y, 3, (int)rh > 1 ? (int)rh : 1, WARN);
  }
  /* the knobs: the held step's, else the bar (and the drum) */
  static char kv[4][16];
  const char *K[4] = { 0, 0, 0, 0 }, *Vv[4] = { kv[0], kv[1], kv[2], kv[3] };
  for (int k = 0; k < 4; k++) kv[k][0] = 0;
  const of_step *st = ed_hold >= 0 ? ed_ul(l, ed_step) : 0;
  if (ed_hold >= 0) {
    if (!dr) {
      K[0] = "NOTE"; K[1] = "OCTAVE";
      if (st && st->n) { const char *q = NOTE_NAME[st->note[0] % 12]; int n = 0; while (*q) kv[0][n++] = *q++; vg_itoa(st->note[0] / 12 - 1, kv[0] + n);
        if (st->n > 1) { n = (int)strlen(kv[0]); kv[0][n++] = ' '; kv[0][n++] = '+'; vg_itoa(st->n - 1, kv[0] + n); }
        vg_itoa(st->note[0] / 12 - 1, kv[1]); }
      else { md_cpy(kv[0], "-"); md_cpy(kv[1], "-"); }
    } else { K[0] = "INSTRUMENT"; md_cpy(kv[0], sq_dn_name(l, ed_dk)); K[1] = "ROLL"; md_cpy(kv[1], st && st->n ? ROLL_NAME[st->roll <= 4 ? st->roll : 0] : "-"); }
    K[2] = "LENGTH"; K[3] = "VELOCITY";
    if (st && st->n) { int s = (st->len + 1) / 4; vg_itoa(s ? s : 1, kv[2]); int n = (int)strlen(kv[2]); const char *q = s > 1 ? " STEPS" : " STEP"; while (*q) kv[2][n++] = *q++; kv[2][n] = 0; vg_itoa(st->vel, kv[3]); }
    else { md_cpy(kv[2], "-"); md_cpy(kv[3], "-"); }
  } else {
    K[0] = "BAR"; vg_itoa(sq_bar + 1, kv[0]);
    if (dr) { K[1] = "INSTRUMENT"; md_cpy(kv[1], sq_dn_name(l, ed_dk)); }
    else { K[1] = "TAP PUTS IN"; { int p = sq_pen_note(l); const char *q = NOTE_NAME[p % 12]; int n = 0; while (*q) kv[1][n++] = *q++; vg_itoa(p / 12 - 1, kv[1] + n); } }
  }
  knobs4(K, Vv, ed_hold >= 0 ? 0xF : 0x3);
  const char *F[6] = { "COPY", ed_hold >= 0 ? "ROLL" : 0, "CLEAR", "UNDO", 0, "DONE" };
  fkeys(F, 0);
  if (ed_hold < 0) of_text_fit(dr ? "TAP A PAD: ON / OFF  -  A KEY PICKS THE DRUM  -  HOLD A PAD: ITS STEP" : "TAP A PAD: ON / OFF  -  HOLD IT + KEYS: ITS NOTES, + KNOBS: NOTE, LENGTH",
                           240, 221, VG_SMALL, FAINT, VG_CENTER, 470);
}

#endif
