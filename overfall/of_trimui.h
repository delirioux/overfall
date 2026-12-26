/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – TRIM (F5 on TAPE and on a sample layer's page): what was recorded, cut to where it should start and end.
 * A sample (GRAB, RESAMPLE, a loaded WAV) is cut in place: its start and length move inside the whole recording, which
 * stays until the session is saved, so RESET brings it back. A CATCH take on an audio layer keeps its bars: the cut
 * start falls on the downbeat, after the end it is silent (C_TRIM, the layer's trim[]).
 *
 *   A, knob 2   the start      B, knob 3   the end      (SHIFT: a millisecond a click)
 *   knob 1      THRESHOLD: what counts as silence (dB)
 *   F1 AUTO CUT the silence off both ends   F2 PLAY (a sample)   F5 RESET   F6 / RETURN back
 * Control flow only.
 */
#ifndef OF_TRIMUI_H
#define OF_TRIMUI_H

#define TR_W 460
static struct {
  int l, kind, smp, back;                /* the layer, 0 a sample / 1 a take, the sample, the page to go back to */
  const int16_t *p; uint32_t n;          /* the whole recording */
  float rate;
  uint32_t a, b;                         /* the cut: from a to b, in samples of the whole */
  int16_t pk[TR_W][2];                   /* its outline: low and high per column */
  int16_t top;                           /* (29 Nov) the outline's loudest: drawn to the full height, a soft one too */
} TR;
static int tr_db = -42;                  /* THRESHOLD */

static void tr_top(void)                 /* the loudest; below -60 dB it is silence, not hiss blown up */
{
  int t = 0; for (int x = 0; x < TR_W; x++) { if (-TR.pk[x][0] > t) t = -TR.pk[x][0]; if (TR.pk[x][1] > t) t = TR.pk[x][1]; }
  TR.top = (int16_t)(t < 33 ? 32767 : t);
}
static void tr_outline(void)
{
  for (int x = 0; x < TR_W; x++) {
    uint32_t i0 = (uint32_t)((uint64_t)TR.n * x / TR_W), i1 = (uint32_t)((uint64_t)TR.n * (x + 1) / TR_W);
    int lo = 0, hi = 0;
    uint32_t stp = (i1 - i0) > 256 ? (i1 - i0) / 256 : 1;   /* (a long one: every so many samples) */
    for (uint32_t i = i0; i < i1 && i < TR.n; i += stp) { int v = TR.p[i]; if (v < lo) lo = v; if (v > hi) hi = v; }
    TR.pk[x][0] = (int16_t)lo; TR.pk[x][1] = (int16_t)hi;
  }
  tr_top();
}

/* the cut, where it plays */
static void tr_apply(void)
{
  if (TR.b <= TR.a + 64) TR.b = TR.a + 64;
  if (TR.b > TR.n) TR.b = TR.n;
  if (TR.kind == 0) {
    int i = TR.smp;
    of_smp *s = &SMP[i];
    s->len = 0; VIBE_RELEASE();                           /* (no voice reads past the new end while it moves) */
    s->off = tr_full_off[i] + TR.a;
    if (tr_full_le[i] > tr_full_ls[i] && tr_full_ls[i] >= TR.a && tr_full_le[i] <= TR.b) { s->ls = tr_full_ls[i] - TR.a; s->le = tr_full_le[i] - TR.a; }
    else s->ls = s->le = 0;
    VIBE_RELEASE();
    s->len = TR.b - TR.a; VIBE_RELEASE();
  } else {
    cmd_send(C_TRIM, (uint8_t)TR.l, 0, 0, (float)TR.a);
    cmd_send(C_TRIM, (uint8_t)TR.l, 1, 0, TR.b >= TR.n ? 0.0f : (float)TR.b);
  }
}

static int trim_load(int l)                       /* TR read for lane l (0: nothing to cut) */
{
  int smp = PUB.smp[l];
  memset(&TR, 0, sizeof TR);
  TR.l = l; TR.back = u_page;
  if (PUB.role[l] == R_AUDIO && smp >= SM_MAX) {           /* a CATCH take */
    if (ul_for != l) { toast("ONE MOMENT: THE TRACK IS BEING READ"); return 0; }
    const of_au *a = &AU[UL.au % AU_SLOTS];
    if (!a->used || a->lat < 0 || a->copied <= (uint32_t)a->lat + 64) { toast("NOTHING RECORDED TO TRIM"); return 0; }
    TR.kind = 1; TR.p = au_pool[UL.au % AU_SLOTS] + a->lat; TR.n = a->copied - (uint32_t)a->lat; TR.rate = a->rate;
    uint32_t ts, te; memcpy(&ts, UL.trim, 4); memcpy(&te, UL.trim + 4, 4);
    TR.a = ts < TR.n ? ts : 0; TR.b = te && te <= TR.n && te > TR.a ? te : TR.n;
  } else if (smp < (int)sm_n) {                            /* a sample */
    if (!tr_known[smp]) { tr_full_off[smp] = SMP[smp].off; tr_full_len[smp] = SMP[smp].len; tr_full_ls[smp] = SMP[smp].ls; tr_full_le[smp] = SMP[smp].le; tr_known[smp] = 1; }
    TR.kind = 0; TR.smp = smp; TR.p = sm_pool + tr_full_off[smp]; TR.n = tr_full_len[smp]; TR.rate = SMP[smp].rate;
    TR.a = SMP[smp].off - tr_full_off[smp]; TR.b = TR.a + SMP[smp].len;
  } else { toast(PUB.kit[l] < KIT_MAX ? "A KIT: ITS SAMPLES ARE CUT ALREADY" : "NOTHING RECORDED TO TRIM"); return 0; }
  if (TR.rate <= 0.0f) TR.rate = SR;
  return 1;
}
static int spg_lane(int l);
static void spg_show(int l);
static void trim_open(int l)
{
  if (spg_lane(l)) { spg_show(l); return; }             /* a SAMPLE lane: its own page does the cutting (26 Nov) */
  if (!trim_load(l)) return;
  tr_outline();
  u_page = PG_TRIM;
}

static void tr_auto(void)
{
  float th = vd_exp2(tr_db / 6.0206f) * 32768.0f;
  int64_t first = -1, last = -1;
  for (uint32_t i = 0; i < TR.n; i++) { int v = TR.p[i]; if (v > th || v < -th) { first = i; break; } }
  for (uint32_t i = TR.n; i-- > 0;) { int v = TR.p[i]; if (v > th || v < -th) { last = i; break; } }
  if (first < 0) { toast("ALL OF IT IS UNDER THE THRESHOLD"); return; }
  int64_t a = first - (int64_t)(TR.rate * 0.005f), b = last + (int64_t)(TR.rate * 0.030f);   /* a little air: 5 ms before, 30 ms after */
  TR.a = a < 0 ? 0 : (uint32_t)a; TR.b = b > (int64_t)TR.n ? TR.n : (uint32_t)b;
  tr_apply();
  toast("THE SILENCE IS CUT OFF");
}

static void tr_move(int which, float v)
{
  int d = v > 0 ? 1 : v < 0 ? -1 : 0;
  if (!d) return;
  int acc = u_accel(v); if (acc < 0) acc = -acc;
  int64_t stp = u_shift ? (int64_t)(TR.rate * 0.001f) : (int64_t)(TR.n / TR_W) * acc;
  if (stp < 1) stp = 1;
  int64_t x = (int64_t)(which ? TR.b : TR.a) + d * stp;
  if (which) { if (x < (int64_t)TR.a + 64) x = TR.a + 64; if (x > (int64_t)TR.n) x = TR.n; TR.b = (uint32_t)x; }
  else { if (x < 0) x = 0; if (x > (int64_t)TR.b - 64) x = (int64_t)TR.b - 64; TR.a = (uint32_t)x; }
  tr_apply();
}

static int trim_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_A || e->id == VE_2) { tr_move(0, e->value); return 1; }
    if (e->id == VE_B || e->id == VE_3) { tr_move(1, e->value); return 1; }
    if (e->id == VE_1) { tr_db += e->value > 0 ? 1 : e->value < 0 ? -1 : 0; if (tr_db < -72) tr_db = -72; if (tr_db > -6) tr_db = -6; return 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: tr_auto(); return 1;
  case VB_F2: if (TR.kind == 0) cmd_send(C_PREVIEW, (uint8_t)TR.smp, (uint8_t)TR.smp, 200, 1.0f); return 1;
  case VB_F5: TR.a = 0; TR.b = TR.n; tr_apply(); toast("THE WHOLE RECORDING AGAIN"); return 1;
  case VB_F6: case VB_RETURN: u_page = TR.back; return 1;
  default: return 0;
  }
}

static void tr_time(char *o, uint32_t smp)
{
  int ms = (int)(smp * 1000.0f / TR.rate + 0.5f);
  vg_itoa(ms / 1000, o); int n = (int)strlen(o); o[n++] = '.';
  o[n++] = (char)('0' + ms / 100 % 10); o[n++] = (char)('0' + ms / 10 % 10); o[n++] = (char)('0' + ms % 10); o[n++] = ' '; o[n++] = 'S'; o[n] = 0;
}

static void draw_trim(void)
{
  int l = TR.l;
  lp_title("TRIM", l);
  const int X0 = 10, Y0 = 54, H = 150, mid = Y0 + H / 2;
  vg_rect(X0, Y0, TR_W, H, WELL);
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  int xa = X0 + (int)((uint64_t)TR.a * TR_W / (TR.n ? TR.n : 1)), xb = X0 + (int)((uint64_t)TR.b * TR_W / (TR.n ? TR.n : 1));
  for (int x = 0; x < TR_W; x++) {
    int lo = TR.pk[x][0] * (H / 2 - 2) / (TR.top ? TR.top : 32767), hi = TR.pk[x][1] * (H / 2 - 2) / (TR.top ? TR.top : 32767);
    int in = X0 + x >= xa && X0 + x < xb;
    vg_rect(X0 + x, mid - hi, 1, hi - lo + 1, in ? col : LINE);
  }
  /* the threshold: what counts as silence */
  { int th = (int)(vd_exp2(tr_db / 6.0206f) * (H / 2 - 2)); if (th < 1) th = 1;
    for (int x = X0; x < X0 + TR_W; x += 8) { vg_rect(x, mid - th, 4, 1, WARN); vg_rect(x, mid + th, 4, 1, WARN); } }
  /* the cut: dimmed outside, the start and the end */
  vg_rect_a(X0, Y0, xa - X0, H, BG, 0.55f);
  vg_rect_a(xb, Y0, X0 + TR_W - xb, H, BG, 0.55f);
  vg_rect(xa, Y0, 2, H, FOAM); vg_rect(xb - 2, Y0, 2, H, FOAM);
  vg_text("A", xa + 4, Y0 + 2, VG_BOLD, FOAM, VG_LEFT);
  vg_text("B", xb - 4, Y0 + 2, VG_BOLD, FOAM, VG_RIGHT);
  /* what it is */
  char w[64]; int n = 0;
  const char *k = TR.kind ? "A CATCH TAKE: THE START FALLS ON THE DOWNBEAT" : "A SAMPLE: CUT IN PLACE (RESET BRINGS IT ALL BACK)";
  while (*k) w[n++] = *k++; w[n] = 0;
  of_text_fit(w, 240, Y0 + H + 8, VG_SMALL, DIM, VG_CENTER, 460);
  static char kv[4][16];
  vg_itoa(tr_db, kv[0]); { int m = (int)strlen(kv[0]); kv[0][m++] = ' '; kv[0][m++] = 'D'; kv[0][m++] = 'B'; kv[0][m] = 0; }
  tr_time(kv[1], TR.a); tr_time(kv[2], TR.b); tr_time(kv[3], TR.b - TR.a);
  const char *K[4] = { "THRESHOLD", "START (A)", "END (B)", "LENGTH" };
  const char *V[4] = { kv[0], kv[1], kv[2], kv[3] };
  knobs4(K, V, 0x7);
  const char *F[6] = { "AUTO CUT", TR.kind ? "" : "PLAY", "", "", "RESET", "BACK" };
  fkeys(F, 0);
}


/* ---- the SAMPLE page (26 Nov): a sample lane's own page, in place of LAYER – the sample always in view.
 *   A, B (knobs 3, 4)  where the cut will go – CUT (F4) makes it the sample and zooms onto it
 *   F1 REC (starts and stops)  F2 PLAY  F3 REVERSE  F4 CUT  F5 UNDO (the last CUT or REVERSE)  F6 OKAY (HOME; SOUND is K1)
 *   knob 1 VOLUME, knob 2 PLAYS; SHIFT: knob 1 TUNE, knob 2 THRESHOLD (what AUTO CUT, after REC, takes for silence),
 *   knob 3 PLAYS TUNE (PITCH ONLY / WITH SPEED) – encoders A, B: the cut (SHIFT: finer)
 * After REC it comes back here, the silence already cut off. The whole recording stays until the groove is saved. */
static struct { int l, smp, autocut; uint32_t v0, v1, ma, mb; int nu; struct { uint32_t a, b, v0, v1; int rev; } u[8]; } SPG = { -1, -1, 0 };
static int spg_dirty = 1;
static int spg_lane(int l)
{
  return l >= 0 && l < OF_LAYERS && PUB.role[l] && PUB.smp[l] < SM_MAX && (int)PUB.smp[l] < (int)sm_n
      && PUB.engine[l] != E_GRAIN && !(PUB.kit[l] < KIT_MAX) && PUB.role[l] != R_INPUT;
}
static int spg_rev(int l) { return PUB.role[l] == R_AUDIO ? u_tp[l].rev : u_am[l].rev; }
static void spg_set_rev(int l, int r)
{
  if (PUB.role[l] == R_AUDIO) { u_tp[l].rev = r; tp_send(l, 3, (float)r); } else { u_am[l].rev = r; am_send(l, 6, (float)r); }
}
static int spg_empty(void) { if (TR.n > 960) return 0; for (uint32_t i = 0; i < TR.n; i++) if (TR.p[i]) return 0; return 1; }
static void spg_load(int l)
{
  if (SPG.l == l && SPG.smp == PUB.smp[l] && TR.kind == 0 && TR.smp == PUB.smp[l]) return;
  if (!trim_load(l)) { SPG.l = -1; return; }
  int ac = SPG.autocut && SPG.l == -2;
  SPG.l = l; SPG.smp = PUB.smp[l]; SPG.nu = 0;
  if (ac) { tr_auto(); SPG.autocut = 0; }               /* (just recorded: the silence off both ends) */
  SPG.v0 = TR.a; SPG.v1 = TR.b; SPG.ma = TR.a; SPG.mb = TR.b; spg_dirty = 1;
}
static void spg_show(int l) { if (l >= 0 && l < OF_LAYERS) { u_sel = l; u_song = 0; } u_page = PG_LAYER; if (SPG.l != -2) SPG.l = -1; }
static void spg_after_rec(int l) { SPG.l = -2; SPG.autocut = 1; spg_show(l); }
static void spg_outline(void)
{
  uint32_t w = SPG.v1 > SPG.v0 ? SPG.v1 - SPG.v0 : 1;
  for (int x = 0; x < TR_W; x++) {
    uint32_t i0 = SPG.v0 + (uint32_t)((uint64_t)w * x / TR_W), i1 = SPG.v0 + (uint32_t)((uint64_t)w * (x + 1) / TR_W);
    if (i1 <= i0) i1 = i0 + 1;
    int lo = 0, hi = 0; uint32_t stp = (i1 - i0) > 256 ? (i1 - i0) / 256 : 1;
    for (uint32_t i = i0; i < i1 && i < TR.n; i += stp) { int v = TR.p[i]; if (v < lo) lo = v; if (v > hi) hi = v; }
    TR.pk[x][0] = (int16_t)lo; TR.pk[x][1] = (int16_t)hi;
  }
  tr_top();
  spg_dirty = 0;
}
static void spg_push(int l)
{
  if (SPG.nu == 8) { for (int i = 0; i < 7; i++) SPG.u[i] = SPG.u[i + 1]; SPG.nu = 7; }
  SPG.u[SPG.nu].a = TR.a; SPG.u[SPG.nu].b = TR.b; SPG.u[SPG.nu].v0 = SPG.v0; SPG.u[SPG.nu].v1 = SPG.v1; SPG.u[SPG.nu].rev = spg_rev(l); SPG.nu++;
}
static void spg_marker(int which, float v)
{
  int d = v > 0 ? 1 : v < 0 ? -1 : 0; if (!d) return;
  int acc = u_accel(v); if (acc < 0) acc = -acc;
  int64_t stp = u_shift ? (int64_t)(TR.rate * 0.001f) : (int64_t)((SPG.v1 - SPG.v0) / TR_W) * acc; if (stp < 1) stp = 1;
  int64_t x = (int64_t)(which ? SPG.mb : SPG.ma) + d * stp;
  if (which) { if (x < (int64_t)SPG.ma + 64) x = SPG.ma + 64; if (x > (int64_t)SPG.v1) x = SPG.v1; SPG.mb = (uint32_t)x; }
  else { if (x < (int64_t)SPG.v0) x = SPG.v0; if (x > (int64_t)SPG.mb - 64) x = (int64_t)SPG.mb - 64; SPG.ma = (uint32_t)x; }
}
/* SLICES (29 Nov): the lane's recording cut at its hits (as the SAMPLES browser's SLICED) – a new lane in its place:
   pad n, key n: slice n; its steps where they were in the loop, so it plays as recorded until you move them */
static void slices_make(int l)
{
  int idx = PUB.smp[l]; if (idx >= (int)sm_n) return;
  float sec = (float)SMP[idx].len / (SMP[idx].rate > 0.0f ? SMP[idx].rate : SR);
  float bar = 60.0f / (PUB.bpm > 20.0f ? PUB.bpm : 120.0f) * (PUB.bl ? PUB.bl : 16) / 4.0f, bars = sec / bar;
  int n = bars < 1.5f ? 0 : bars < 3.0f ? 1 : bars < 6.0f ? 2 : 3;   /* (1, 2, 4 or 8 bars: the nearest) */
  sb_loop_bars = n;
  int k = kit_slices(idx); if (k < 0) return;
  u_slices[l] = 0;
  cmd_send(C_TAKE_KILL, (uint8_t)l, 1, 0, 0.0f);
  cmd_send(C_SAMPLE_MAKE, (uint8_t)l, (uint8_t)k, 10, (float)(1 << n));
  u_lboard_n[l] = 0; tape_ui_new(l);
  go_home();
  { static char t[48] = "SLICES: "; int q = 8; vg_itoa(KIT[k].n, t + q); q = (int)strlen(t);
    const char *s = " PIECES ON THE PADS"; while (*s && q < 46) t[q++] = *s++; t[q] = 0; toast(t); }
}
static int spg_event(const vibe_event *e)
{
  int l = u_sel;
  spg_load(l); if (SPG.l != l) return 0;
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value;
    int au = PUB.role[l] == R_AUDIO;                     /* SHIFT (29 Nov): TUNE, and how – the sample's own pitch, the pads, keys and LOOP from it */
    if (e->id == VE_1 && u_shift && au) { int v = u_tp[l].pitch + (t > 0 ? 1 : t < 0 ? -1 : 0); if (v < -24) v = -24; if (v > 24) v = 24;
      u_tp[l].pitch = v; tp_send(l, 0, (float)v); return 1; }
    if (e->id == VE_3 && u_shift && au) { int on = t < 0; if (on == u_tp[l].keep) return 1;
      u_tp[l].keep = on; tp_send(l, 1, (float)on); toast(on ? "PITCH ONLY: AS LONG AS RECORDED" : "WITH SPEED: HIGHER IS FASTER, AS A TAPE"); return 1; }
    if (e->id == VE_1) { set_level(l, u_level[l] + t * 0.01f); return 1; }
    if (e->id == VE_2 && !u_shift) {                    /* PLAYS: LOOP, BY HAND (the keys and pads only, 28 Nov), ON STEPS (its SEQ, 29 Nov) */
      int on = (ul_for == l ? (int)UL.byhand : 0) + (t > 0 ? 1 : t < 0 ? -1 : 0); if (on < 0) on = 0; if (on > 2) on = 2;
      if (on == (int)UL.byhand && ul_for == l) return 1;
      cmd_send(C_SPHAND, (uint8_t)l, (uint8_t)on, 0, 0.0f); UL.byhand = (uint8_t)on;
      toast(on == 2 ? "ON STEPS: EACH STEP ON ITS SEQ PLAYS IT ONCE" : on ? "BY HAND: ONLY THE KEYS AND PADS PLAY IT" : "LOOP: IT PLAYS WITH THE PATTERN"); return 1;
    }
    if (e->id == VE_2) { tr_db += t > 0 ? 1 : t < 0 ? -1 : 0; if (tr_db < -72) tr_db = -72; if (tr_db > -6) tr_db = -6; return 1; }
    int rv = spg_rev(l);                                 /* (reversed: drawn mirrored – A is still the left one, where it starts) */
    if (e->id == VE_3 || e->id == VE_A) { spg_marker(rv, rv ? -t : t); return 1; }
    if (e->id == VE_4 || e->id == VE_B) { spg_marker(!rv, rv ? -t : t); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && u_shift && e->id == VB_F2) {   /* (SHIFT + F2 as ENTER: the Mk1 has no ENTER, 10 Dec) */
    vibe_event f = *e; f.id = VB_ENTER; u_shift = 0; int r = trim_event(&f); u_shift = 1; return r; }
  if (e->type == VIBE_EV_BUTTON && e->down && u_shift && e->id == VB_F1) { sb_open_for(l); return 1; }   /* SHIFT + F1 LOAD (22 Dec): a WAV from the card or the stick, onto this track */
  if (e->type != VIBE_EV_BUTTON || !e->down || u_shift) return 0;
  switch (e->id) {
  /* Mk1: SHIFT + F2 (above) */
  case VB_ENTER: spg_bank = !spg_bank; toast(spg_bank ? "PADS: ROBOT, RADIO, OCTAVE, CHOP, FORMANT" : "PADS: SPEED, STRETCH, REVERSE, GLITCH"); return 1;
  case VB_F1: lane_rec(l); return 1;
  case VB_F2: cmd_send(C_PREVIEW, (uint8_t)TR.smp, (uint8_t)TR.smp, 200, spg_rev(l) ? -1.0f : 1.0f); return 1;   /* (as it plays: reversed too) */
  case VB_F3: spg_push(l); spg_set_rev(l, !spg_rev(l)); toast(spg_rev(l) ? "REVERSED: FROM ITS END TO ITS START" : "FORWARD AGAIN"); return 1;
  case VB_F4:
    if (SPG.ma == TR.a && SPG.mb == TR.b) { toast("MOVE A AND B (KNOBS 3, 4) FIRST, THEN CUT"); return 1; }
    spg_push(l); TR.a = SPG.ma; TR.b = SPG.mb; tr_apply();
    SPG.v0 = TR.a; SPG.v1 = TR.b; spg_dirty = 1;          /* (zoomed onto it) */
    toast("CUT: THIS IS THE SAMPLE NOW"); return 1;
  case VB_F5:
    if (!SPG.nu) { toast("NOTHING TO UNDO"); return 1; }
    SPG.nu--; TR.a = SPG.u[SPG.nu].a; TR.b = SPG.u[SPG.nu].b; tr_apply();
    SPG.v0 = SPG.u[SPG.nu].v0; SPG.v1 = SPG.u[SPG.nu].v1; SPG.ma = TR.a; SPG.mb = TR.b; spg_dirty = 1;
    if (SPG.u[SPG.nu].rev != spg_rev(l)) spg_set_rev(l, SPG.u[SPG.nu].rev);
    toast("UNDONE"); return 1;
  case VB_F6: cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);    /* OKAY (SOUND: K1) – a SLICES lane: cut at its hits (29 Nov) */
    if (u_slices[l]) { if (spg_empty()) { toast("REC A LOOP FIRST"); return 1; } slices_make(l); return 1; }
    go_home(); toast("THE SAMPLE IS IN THE TRACK"); return 1;
  default: return 0;
  }
}
static void draw_spg(void)
{
  int l = u_sel;
  spg_load(l);
  char t[48]; int n = 0;
  if (SPG.l != l) { lp_title("SAMPLE", l); vg_text("READING...", 240, 140, VG_MED, DIM, VG_CENTER); return; }
  lp_title("SAMPLE", l);
  if (spg_dirty) spg_outline();
  const int X0 = 10, Y0 = 54, H = 140, mid = Y0 + H / 2;
  vg_rect(X0, Y0, TR_W, H, WELL);
  if (spg_empty()) {
    vg_text("EMPTY", 240, Y0 + 40, VG_BIG, DIM, VG_CENTER);
    vg_text("BOTH START AND STOP WITH REC", 240, Y0 + 80, VG_MED, TEXT2, VG_CENTER);
  } else {
    uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT], w = SPG.v1 > SPG.v0 ? SPG.v1 - SPG.v0 : 1;
    int rev = spg_rev(l);
    int xa = X0 + (int)((uint64_t)(SPG.ma - SPG.v0) * TR_W / w), xb = X0 + (int)((uint64_t)(SPG.mb - SPG.v0) * TR_W / w);
    int sa = X0 + (int)(((int64_t)TR.a - (int64_t)SPG.v0) * TR_W / (int64_t)w), sb = X0 + (int)(((int64_t)TR.b - (int64_t)SPG.v0) * TR_W / (int64_t)w);
    for (int x = 0; x < TR_W; x++) {
      int src = rev ? TR_W - 1 - x : x;                  /* (reversed: drawn as it plays) */
      int lo = TR.pk[src][0] * (H / 2 - 2) / (TR.top ? TR.top : 32767), hi = TR.pk[src][1] * (H / 2 - 2) / (TR.top ? TR.top : 32767);
      int xx = X0 + x, in = X0 + src >= sa && X0 + src < sb;
      vg_rect(xx, mid - hi, 1, hi - lo + 1, in ? col : LINE);
    }
    if (rev) { int t2 = xa; xa = X0 + X0 + TR_W - xb; xb = X0 + X0 + TR_W - t2; }
    vg_rect_a(X0, Y0, xa - X0, H, BG, 0.5f);
    vg_rect_a(xb, Y0, X0 + TR_W - xb, H, BG, 0.5f);
    vg_rect(xa, Y0, 2, H, FOAM); vg_rect(xb - 2, Y0, 2, H, FOAM);
    vg_text("A", xa + 4, Y0 + 2, VG_BOLD, FOAM, VG_LEFT); vg_text("B", xb - 4, Y0 + 2, VG_BOLD, FOAM, VG_RIGHT);
    if (rev) vg_text("REVERSED", X0 + TR_W - 4, Y0 + H - 16, VG_SMALL, TEAL, VG_RIGHT);
    if (PV.on && PV.smp == TR.smp) {                     /* PLAY: where it is (26 Nov) */
      int64_t at = (int64_t)TR.a + (int64_t)PV.pos;
      if (at >= (int64_t)SPG.v0 && at < (int64_t)SPG.v1) { int x = X0 + (int)((at - SPG.v0) * TR_W / (int64_t)w); if (rev) x = X0 + X0 + TR_W - x; vg_rect(x, Y0, 2, H, HOT); }
    }
  }
  /* its name and its length, on the title line */
  { const char *nm = sm_name[TR.smp % SM_MAX]; while (*nm && n < 20) t[n++] = *nm++; t[n++] = ' '; t[n++] = ' '; tr_time(t + n, TR.b - TR.a); }
  t[n + (int)strlen(t + n)] = 0;
  vg_text(t, 12, Y0 + H + 6, VG_SMALL, TEXT2, VG_LEFT);
  of_text_fit(spg_bank ? "PADS 2 (SHIFT+F2): ROBOT RADIO OCTAVE CHOP FORMANT" : "PADS 1 (SHIFT+F2): SPEED STRETCH REVERSE GLITCH", 468, Y0 + H + 6, VG_SMALL, DIM, VG_RIGHT, 250);
  static char kv[4][16];
  if (u_level[l] <= 0.001f) { kv[0][0] = '-'; kv[0][1] = 'I'; kv[0][2] = 'N'; kv[0][3] = 'F'; kv[0][4] = 0; }
  else { vg_ftoa(of_db(u_level[l] * u_level[l] * 1.4f), 1, kv[0]); int m = (int)strlen(kv[0]); kv[0][m] = ' '; kv[0][m + 1] = 'd'; kv[0][m + 2] = 'B'; kv[0][m + 3] = 0; }
  vg_itoa(tr_db, kv[1]); { int m = (int)strlen(kv[1]); kv[1][m++] = ' '; kv[1][m++] = 'D'; kv[1][m++] = 'B'; kv[1][m] = 0; }
  if (spg_rev(l)) { tr_time(kv[2], TR.n - SPG.mb); tr_time(kv[3], TR.n - SPG.ma); }   /* (from the end: where it starts now) */
  else { tr_time(kv[2], SPG.ma); tr_time(kv[3], SPG.mb); }
  const char *K[4] = { "VOLUME", u_shift ? "THRESHOLD" : "PLAYS", "START (A)", "END (B)" };
  const char *V[4] = { kv[0], u_shift ? kv[1] : (ul_for == l && UL.byhand ? (UL.byhand == 2 ? "ON STEPS" : "BY HAND") : "LOOP"), kv[2], kv[3] };
  static char tv[12];
  if (u_shift && PUB.role[l] == R_AUDIO) {                /* SHIFT: TUNE, PITCH ONLY / WITH SPEED (29 Nov) */
    int p = u_tp[l].pitch; if (p > 0) { tv[0] = '+'; vg_itoa(p, tv + 1); } else vg_itoa(p, tv);
    { int n = (int)strlen(tv); tv[n++] = ' '; tv[n++] = 'S'; tv[n++] = 'T'; tv[n] = 0; }
    K[0] = "TUNE"; V[0] = tv; K[2] = "PLAYS TUNE"; V[2] = u_tp[l].keep ? "PITCH ONLY" : "WITH SPEED";
  }
  knobs4(K, V, 0xF);
  const char *F[6] = { u_shift ? "LOAD" : "REC", "PLAY", "REVERSE", "CUT", "UNDO", "OKAY" };
  fkeys(F, 0);
}
#endif
