/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * The level test (tools/mklevels.sh, never in the firmware): every made sound played on its own, straight from its
 * voices (before the trim, the fader and the mix) – tonal ones C2 C3 C4 C5 C6, kits kick snare hat open-hat crash ride –
 * velocity 100, held 3 s of 4 s (a slow pad has reached itself); per note the peak and the loudest 100 ms RMS in dB, logged one line a sound.
 */
static float lv_buf[128];
static void lv_note(int note, int drum, float *pk, float *rm)
{
  for (int i = 0; i < OF_VOICES; i++) V[i].active = 0;
  for (int i = 0; i < OF_DVOICES; i++) DV[i].active = 0;
  of_layer *ly = &S.L[0];
  int gate = (int)(SR * 3.0f), total = (int)(SR * 4.0f), win = (int)(SR * 0.1f);
  voice_on(0, note, 100.0f / 127.0f, gate, 0);
  float p = 0.0f, best = 0.0f; double acc = 0.0; int wn = 0;
  for (int done = 0; done < total; done += 128) {
    for (int k = 0; k < 128; k++) lv_buf[k] = 0.0f;
    for (int i = 0; i < OF_VOICES; i++) {
      of_voice *v = &V[i]; if (!v->active) continue;
      if (v->gate >= 0 && !v->held) { v->gate -= 128; if (v->gate <= 0 && v->amp.stage && v->amp.stage != 3) { vd_env_gate(&v->amp, 0); vd_env_gate(&v->fenv, 0); } }
      switch (ly->patch.engine) {
      case E_ANALOG: an_render(v, &ly->patch.p.an, ly->feel, lv_buf, 128); break;
      case E_FM: fm_render(v, &ly->patch.p.fm, ly->feel, lv_buf, 128); break;
      case E_PHYS: pm_render(v, i, &ly->patch.p.pm, ly->feel, lv_buf, 128); break;
      case E_WAVE: wt_render(v, &ly->patch.p.wt, ly->feel, lv_buf, 128); break;
      case E_GRAIN: gr_render(v, &ly->patch.p.gr, lv_buf, 128); break;
      case E_REEL: me_render(v, &ly->patch.p.me, ly->feel, lv_buf, 128); break;
      default: v->active = 0;
      }
    }
    me_clock += 128;
    for (int i = 0; i < OF_DVOICES; i++) { of_dvoice *d = &DV[i]; if (!d->active) continue; for (int k = 0; k < 128 && d->active; k++) lv_buf[k] += drum_tick(d, &S.L[d->layer].patch.p.dr); }
    for (int k = 0; k < 128; k++) {
      float x = lv_buf[k], a = x < 0 ? -x : x; if (a > p) p = a;
      acc += (double)x * x; if (++wn == win) { float r = (float)(acc / wn); if (r > best) best = r; acc = 0.0; wn = 0; }
    }
  }
  (void)drum;
  *pk = p; *rm = vd_sqrt(best);
}
static int lv_db(float x) { return x > 1e-6f ? (int)(6.0206f * vd_log2(x) * 10.0f + (x > 0 ? 0.5f : -0.5f)) : -999; }
static void lv_put(char *b, int *n, const char *s) { while (*s) b[(*n)++] = *s++; }
static void lv_num(char *b, int *n, int v) { if (v < 0) { b[(*n)++] = '-'; v = -v; } char t[12]; vg_itoa(v / 10, t); lv_put(b, n, t); b[(*n)++] = '.'; b[(*n)++] = (char)('0' + v % 10); }
static void lv_run(void)
{
  static const uint8_t TON[5] = { 36, 48, 60, 72, 84 }, DRN[6] = { 36, 38, 42, 46, 49, 51 };
  of_layer *ly = &S.L[0];
  lay_pmul[0] = 1.0f; lay_at[0] = 0.0f;
  for (int p = 0; p < N_SOUND; p++) {
    if (!snd_ok(p)) continue;
    const of_patch *pt = snd_patch(p);
    if (pt->engine == E_SAMPLE) continue;
    ly->patch = *pt; ly->engine = pt->engine; ly->role = R_PAD;
    uint16_t rb = snd_roles(p); for (int r = 1; r < 16; r++) if (rb & RB(r)) { ly->role = (uint8_t)r; break; }
    for (int f = 0; f < F_COUNT; f++) ly->feel[f] = 0.5f;
    ly->level = 1.0f; ly->sustain = 0; ly->var = 0; ly->oct = 0;
    int drum = pt->engine == E_DRUM, nn = drum ? 6 : 5;
    char b[400]; int n = 0;
    lv_put(b, &n, "LV|"); { char t[8]; vg_itoa(p, t); lv_put(b, &n, t); } b[n++] = '|'; lv_put(b, &n, snd_name(p)); b[n++] = '|';
    { char t[8]; vg_itoa(pt->engine, t); lv_put(b, &n, t); } b[n++] = '|'; { char t[8]; vg_itoa(ly->role, t); lv_put(b, &n, t); }
    for (int i = 0; i < nn; i++) { float pk, rm; lv_note(drum ? DRN[i] : TON[i], drum, &pk, &rm); b[n++] = '|'; lv_num(b, &n, lv_db(pk)); b[n++] = '/'; lv_num(b, &n, lv_db(rm)); }
    b[n] = 0; vibe_log(b);
  }
  for (int i = 0; i < OF_VOICES; i++) V[i].active = 0;
  for (int i = 0; i < OF_DVOICES; i++) DV[i].active = 0;
}
