/*
 * of_sliceui.h – the SLICES page (2 Dec): a SLICES track's cut and its slices, after its SAMPLE page.
 * The wave with its cuts; a pad (or a tap on the wave) picks a slice and plays it. Knob 1 SENSITIVITY and knob 2 CUT
 * (HITS, 8, 16, 32 equal) cut it again – its steps back where the hits are; knob 3 PITCH and knob 4 LEVEL are the picked
 * slice's own; F1 REVERSE it, F2 CHOKE (a slice stops the one before), F3 CHOP (the keys play the picked slice at pitch).
 */
#ifndef OF_SLICEUI_H
#define OF_SLICEUI_H

static uint8_t sl_sel[OF_LAYERS];                         /* the picked slice, per track */
static int sl_kit(int l) { return sl_track(l) ? PUB.kit[l] : -1; }

/* the wave, once per sample: its peaks over the page's width */
#define SLW 456
static int16_t sl_pk[SLW][2]; static int sl_pk_for = -1; static uint32_t sl_pk_len; static int16_t sl_top;
static void sl_peaks(int idx)
{
  const of_smp *sp = &SMP[idx];
  if (sl_pk_for == idx && sl_pk_len == sp->len) return;
  sl_pk_for = idx; sl_pk_len = sp->len; sl_top = 1;
  const int16_t *d = &sm_pool[sp->off];
  for (int x = 0; x < SLW; x++) {
    uint32_t a = (uint32_t)((uint64_t)sp->len * x / SLW), b = (uint32_t)((uint64_t)sp->len * (x + 1) / SLW);
    int lo = 0, hi = 0, st = (int)((b - a) / 64) + 1;
    for (uint32_t i = a; i < b; i += (uint32_t)st) { int v = d[i]; if (v < lo) lo = v; if (v > hi) hi = v; }
    sl_pk[x][0] = (int16_t)lo; sl_pk[x][1] = (int16_t)hi;
    if (-lo > sl_top) sl_top = (int16_t)(-lo > 32767 ? 32767 : -lo); if (hi > sl_top) sl_top = (int16_t)hi;
  }
}

/* cut again: the loop's bars as when it was made (the nearest of 1, 2, 4, 8 at this tempo), its steps laid anew */
static void sl_recut(int l)
{
  int k = sl_kit(l); if (k < 0 || !KIT[k].n) return;
  int idx = KIT[k].e[0].smp; if (idx >= (int)sm_n) return;
  float sec = (float)SMP[idx].len / (SMP[idx].rate > 0.0f ? SMP[idx].rate : SR);
  float bar = 60.0f / (PUB.bpm > 20.0f ? PUB.bpm : 120.0f) * (PUB.bl ? PUB.bl : 16) / 4.0f, bars = sec / bar;
  int lb = bars < 1.5f ? 1 : bars < 3.0f ? 2 : bars < 6.0f ? 4 : 8;
  kit_cut(k, idx, KIT[k].spare[KS_SENS], (int)KIT[k].spare[KS_CUT], lb * OF_STEPS);
  VIBE_RELEASE();
  if (sl_sel[l] >= KIT[k].n) sl_sel[l] = 0;
  cmd_send(C_SLICE_LAY, (uint8_t)l, (uint8_t)k, 0, (float)lb);
}

static int slice_event(const vibe_event *e)
{
  int l = u_sel, k = sl_kit(l);
  if (k < 0) return 0;
  of_kit *kt = &KIT[k];
  if (e->type == VIBE_EV_PAD) { if (e->down && e->id < kt->n) sl_sel[l] = (uint8_t)e->id; return 0; }   /* (it plays as well) */
  if (sl_sel[l] >= kt->n) sl_sel[l] = 0;
  of_kitent *en = &kt->e[sl_sel[l]];
  if (e->type == VIBE_EV_ENCODER && e->id >= VE_1 && e->id <= VE_4) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0; if (!d) return 1;
    if (e->id == VE_1) {                                  /* SENSITIVITY: finer or coarser (HITS only) */
      if (kt->spare[KS_CUT] >= 1.0f) { toast("SENSITIVITY: FOR CUT AT HITS"); return 1; }
      float s = vd_clamp(kt->spare[KS_SENS] + d * 0.05f, 0.0f, 1.0f); if (s == kt->spare[KS_SENS]) return 1;
      kt->spare[KS_SENS] = s; sl_recut(l);
    } else if (e->id == VE_2) {                           /* CUT: HITS, 8, 16, 32 */
      int c = (int)kt->spare[KS_CUT] + d; if (c < 0) c = 0; if (c > 3) c = 3; if (c == (int)kt->spare[KS_CUT]) return 1;
      kt->spare[KS_CUT] = (float)c; sl_recut(l);
    } else if (e->id == VE_3) {                           /* PITCH: the slice's, in semitones (-12: half speed) */
      float p = vd_clamp(en->root + d, 36.0f, 84.0f); en->root = p; VIBE_RELEASE();
    } else {                                              /* LEVEL: the slice's, in dB */
      int v = en->lvl + d; if (v < -24) v = -24; if (v > 6) v = 6; en->lvl = (int8_t)v; VIBE_RELEASE();
    }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: en->fl ^= 1; VIBE_RELEASE(); toast(en->fl & 1 ? "THIS SLICE: BACKWARDS" : "THIS SLICE: FORWARDS"); return 1;
  case VB_F2: kt->spare[KS_CHOKE] = kt->spare[KS_CHOKE] >= 0.5f ? 0.0f : 1.0f; VIBE_RELEASE();
    toast(kt->spare[KS_CHOKE] >= 0.5f ? "CHOKE: A SLICE STOPS THE ONE BEFORE" : "CHOKE OFF: SLICES RING OUT"); return 1;
  case VB_F3:
    if ((int)kt->spare[KS_CHOP] == sl_sel[l] + 1) { kt->spare[KS_CHOP] = 0.0f; toast("THE KEYS PLAY THE SLICES AGAIN"); }
    else { kt->spare[KS_CHOP] = (float)(sl_sel[l] + 1); toast("CHOP: THE KEYS PLAY THIS SLICE - MIDDLE C AS RECORDED"); }
    VIBE_RELEASE(); return 1;
  }
  return 0;
}

static void draw_slice(void)
{
  int l = u_sel, k = sl_kit(l);
  vg_round(4, 50, 472, 186, 6, PANEL);
  if (k < 0) { vg_text("NOT A SLICES TRACK", 240, 130, VG_BOLD, DIM, VG_CENTER); return; }
  of_kit *kt = &KIT[k];
  if (!kt->n || kt->e[0].smp >= sm_n) { vg_text("REC A LOOP ON ITS SAMPLE PAGE FIRST", 240, 130, VG_BOLD, DIM, VG_CENTER); return; }
  if (sl_sel[l] >= kt->n) sl_sel[l] = 0;
  int idx = kt->e[0].smp; sl_peaks(idx);
  uint32_t len = SMP[idx].len ? SMP[idx].len : 1;
  const int X = 12, Y = 58, H = 132;
  for (int i = 0; i < kt->n; i++) {                       /* the slices: their places, the picked one lit, a tap picks it */
    int x0 = X + (int)((uint64_t)kt->e[i].off * SLW / len), x1 = X + (int)((uint64_t)(kt->e[i].off + kt->e[i].len) * SLW / len);
    if (x1 <= x0) x1 = x0 + 1;
    uint32_t c = i == sl_sel[l] ? TEAL_D : (i & 1) ? PANEL2 : PANEL;
    vg_rect(x0, Y, x1 - x0, H, c);
    vg_rect(x0, Y, 1, H, i == sl_sel[l] ? TEAL : LINE);
    if (x1 - x0 >= 14) { char nb[4]; vg_itoa(i + 1, nb); vg_text(nb, x0 + 3, Y + 2, VG_SMALL, i == sl_sel[l] ? FOAM : FAINT, VG_LEFT); }
    if ((kt->e[i].fl & 1) && x1 - x0 >= 10) vg_text("R", x1 - 3, Y + H - 14, VG_SMALL, WARN, VG_RIGHT);
    tz_add(x0, Y, x1 - x0, H, TZ_SLICE, i);
  }
  for (int x = 0; x < SLW; x++) {
    int lo = sl_pk[x][0] * (H / 2 - 4) / sl_top, hi = sl_pk[x][1] * (H / 2 - 4) / sl_top;
    vg_rect(X + x, Y + H / 2 - hi, 1, hi - lo + 1, FOAM);
  }
  { char t[96]; int n = 0; const char *q;                  /* the picked slice, in words */
    #define SL_S(s) for (q = (s); *q && n < 90; q++) t[n++] = *q
    char nb[8]; SL_S("SLICE "); vg_itoa(sl_sel[l] + 1, nb); SL_S(nb); SL_S(" OF "); vg_itoa(kt->n, nb); SL_S(nb);
    if (kt->e[sl_sel[l]].fl & 1) SL_S("  BACKWARDS");
    if ((int)kt->spare[KS_CHOP] >= 1) { SL_S("  KEYS: SLICE "); vg_itoa((int)kt->spare[KS_CHOP], nb); SL_S(nb); }
    t[n] = 0; vg_text(t, 12, 198, VG_BOLD, TEXT2, VG_LEFT); }
  vg_text("A PAD: ITS SLICE", 468, 200, VG_SMALL, FAINT, VG_RIGHT);
  static const char *const CUT[4] = { "HITS", "8", "16", "32" };
  char v1[8], v3[8], v4[10]; int cut = (int)kt->spare[KS_CUT] & 3;
  if (cut) { v1[0] = 0; } else { vg_itoa((int)(kt->spare[KS_SENS] * 100.0f + 0.5f), v1); int q = (int)strlen(v1); v1[q] = ' '; v1[q + 1] = '%'; v1[q + 2] = 0; }
  { int p = (int)(kt->e[sl_sel[l]].root - 60.0f); if (p > 0) { v3[0] = '+'; vg_itoa(p, v3 + 1); } else vg_itoa(p, v3); int q = (int)strlen(v3); for (const char *s = " ST"; *s; s++) v3[q++] = *s; v3[q] = 0; }
  { int d = kt->e[sl_sel[l]].lvl; if (d > 0) { v4[0] = '+'; vg_itoa(d, v4 + 1); } else vg_itoa(d, v4); int q = (int)strlen(v4); for (const char *s = " dB"; *s; s++) v4[q++] = *s; v4[q] = 0; }
  const char *K[4] = { cut ? "" : "SENSITIVITY", "CUT", "PITCH", "LEVEL" }, *Vv[4] = { v1, CUT[cut], v3, v4 };
  knobs4(K, Vv, 0);
  static const char *const F[6] = { "REVERSE", "CHOKE", "CHOP", 0, 0, 0 };
  fkeys(F, ((kt->e[sl_sel[l]].fl & 1) ? 1 : 0) | (kt->spare[KS_CHOKE] >= 0.5f ? 2 : 0) | ((int)kt->spare[KS_CHOP] == sl_sel[l] + 1 ? 4 : 0));
}
#endif
