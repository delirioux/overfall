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
} TR;
static int tr_db = -42;                  /* THRESHOLD */

static void tr_outline(void)
{
  for (int x = 0; x < TR_W; x++) {
    uint32_t i0 = (uint32_t)((uint64_t)TR.n * x / TR_W), i1 = (uint32_t)((uint64_t)TR.n * (x + 1) / TR_W);
    int lo = 0, hi = 0;
    uint32_t stp = (i1 - i0) > 256 ? (i1 - i0) / 256 : 1;   /* (a long one: every so many samples) */
    for (uint32_t i = i0; i < i1 && i < TR.n; i += stp) { int v = TR.p[i]; if (v < lo) lo = v; if (v > hi) hi = v; }
    TR.pk[x][0] = (int16_t)lo; TR.pk[x][1] = (int16_t)hi;
  }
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

static void trim_open(int l)
{
  int smp = PUB.smp[l];
  memset(&TR, 0, sizeof TR);
  TR.l = l; TR.back = u_page;
  if (PUB.role[l] == R_AUDIO && smp >= SM_MAX) {           /* a CATCH take */
    if (ul_for != l) { toast("ONE MOMENT: THE LAYER IS BEING READ"); return; }
    const of_au *a = &AU[UL.au % AU_SLOTS];
    if (!a->used || a->copied <= (uint32_t)a->lat + 64) { toast("NOTHING RECORDED TO TRIM"); return; }
    TR.kind = 1; TR.p = au_pool[UL.au % AU_SLOTS] + a->lat; TR.n = a->copied - (uint32_t)a->lat; TR.rate = a->rate;
    uint32_t ts, te; memcpy(&ts, UL.trim, 4); memcpy(&te, UL.trim + 4, 4);
    TR.a = ts < TR.n ? ts : 0; TR.b = te && te <= TR.n && te > TR.a ? te : TR.n;
  } else if (smp < (int)sm_n) {                            /* a sample */
    if (!tr_known[smp]) { tr_full_off[smp] = SMP[smp].off; tr_full_len[smp] = SMP[smp].len; tr_full_ls[smp] = SMP[smp].ls; tr_full_le[smp] = SMP[smp].le; tr_known[smp] = 1; }
    TR.kind = 0; TR.smp = smp; TR.p = sm_pool + tr_full_off[smp]; TR.n = tr_full_len[smp]; TR.rate = SMP[smp].rate;
    TR.a = SMP[smp].off - tr_full_off[smp]; TR.b = TR.a + SMP[smp].len;
  } else { toast(PUB.kit[l] < KIT_MAX ? "A KIT: ITS SAMPLES ARE CUT ALREADY" : "NOTHING RECORDED TO TRIM"); return; }
  if (TR.rate <= 0.0f) TR.rate = SR;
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
    int lo = TR.pk[x][0] * (H / 2 - 2) / 32768, hi = TR.pk[x][1] * (H / 2 - 2) / 32768;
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

#endif
