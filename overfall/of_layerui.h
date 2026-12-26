/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – a layer's own pages, and HOME's overviews.
 *
 * DATA push on the main page opens the selected layer's page 1: its sound alone as a scope and a spectrum, and four
 * knobs – VOL, INSTR (another sound for its role), TRANSPOSE (octaves), VARIATION (other notes from the same sound,
 * from the next bar). From there, and with K1-K6 anywhere: SOUND (K1; TAPE on an audio layer, TRACKER on a sample
 * layer), ENV (K2: SOUND at its envelope), LFO (K3, of_lfoui.h), ARP / GATE (K4), FX (K5: the layer's own pedalboard),
 * SEQ (K6, to come). SPACE and FEEL keep their F keys.
 *
 * SOUND: the engine's panel in rows of four – DATA picks the row, knobs 1-4 turn it, DATA push puts the knob 1
 * of the row back where the sound had it. ARP / GATE: F1 the arp on / off, F2 the gate on / off, F3 the next gate
 * pattern, F4 STEP > and F5 SET its 16 steps (the pads play, as everywhere – 29 Nov).
 *
 * HOME, pressed again and again: the controls of the page, every layer's scope, the mixer, and back.
 */
#ifndef OF_LAYERUI_H
#define OF_LAYERUI_H

static void hbar(int x, int y, int w, int h, float v, uint32_t on, uint32_t off);
static int pg_row;                      /* SOUND / ARP: the row DATA picks */
static int arp_row;
static int gt_cur;                                       /* GATE: the step F4 moves to, F5 sets (a device without pads) */
static int u_cue_en = 1;                /* (kept in "cue") */                /* MENU > CUE: SHIFT + DATA push cues a layer (with PRIVATE CUE) */

/* ---- shared -------------------------------------------------------------------------------------------------- */
static void lp_title(const char *page, int l)
{
  char b[48]; int n = 0;
  vg_text(page, 12, 31, VG_BOLD, FOAM, VG_LEFT);
  int x = 14 + vg_text_width(page, VG_BOLD) + 10;
  b[n++] = (char)('0' + (l + 1) / 10); b[n++] = (char)('0' + (l + 1) % 10); b[n++] = ' ';
  for (const char *q = lane_rname(l); *q; q++) b[n++] = *q;
  b[n++] = ' '; b[n++] = ' ';
  const char *snd = PUB.role[l] == R_AUDIO ? "AUDIO" : PUB.role[l] == R_INPUT ? "LIVE INPUT" : PUB.engine[l] == E_SAMPLE ? (PUB.kit[l] < KIT_MAX ? kit_name[PUB.kit[l]] : PUB.smp[l] < SM_MAX ? sm_name[PUB.smp[l]] : "SAMPLE")
                  : snd_ok(PUB.preset[l]) ? snd_name(PUB.preset[l]) : ENGINE_NAME[PUB.engine[l] % E_COUNT];
  for (const char *q = snd; *q && n < 44; q++) b[n++] = *q;
  b[n] = 0;
  vg_text(b, x, 31, VG_BOLD, ROLE_COLOUR[PUB.role[l] % R_COUNT], VG_LEFT);
}

static void sq_tab_reset(void);
static void fkeys(const char *const F[6], int lit)
{
  for (int i = 0; i < 6; i++) {
    int x = i * 80;
    vg_round(x + 3, 287, 74, 28, 4, (lit >> i) & 1 ? TEAL_D : PANEL2);
    fk_mark(i, F[i]);
    if (F[i] && F[i][0]) vg_text(F[i], x + 40, 293, VG_BOLD, (lit >> i) & 1 ? FOAM : DIM, VG_CENTER);
    else if (i < 4 && (u_kn >> i & 1)) of_text_fit(u_kn_txt[i], x + 40, 293, VG_BOLD, FAINT, VG_CENTER, 70);   /* (an empty key: the knob over it) */
  }
}

static void knobs4(const char *const K[4], const char *const Vv[4], int hl)
{
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 4; i++) {
    int x = i * 120;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    if (!K[i]) continue;
    kn_mark(i, K[i]);
    of_text_fit(K[i], x + 10, 241, VG_SMALL, (hl >> i) & 1 ? TEAL : DIM, VG_LEFT, 108);
    kv_text(Vv[i], x + 10, FOAM);
  }
}

static int u_on_layer_page(void) { return u_page == PG_LAYER || u_page == PG_SLICE || u_page == PG_SOUND || u_page == PG_ARP || u_page == PG_LFO || u_page == PG_BROWSE; }

/* the next sound that suits the layer's role (page 1 knob 2, main knob 2, MIDI learn) */
static int instr_ok(int l) { int role = PUB.role[l]; return role && role <= R_TAKE && (PUB.engine[l] != E_SAMPLE || PUB.kit[l] < KIT_MAX); }   /* (a pack instrument may go back to a synth) */
static void instr_set(int l, int c) { cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)c); ml_drop_sound(l, snd_patch(c)->engine); toast(snd_name(c)); }
/* the sounds that suit a role: the built-in ones, the INIT starts, then your own */
static int instr_fits(int c, int role)                 /* (a take: what any played lane may have, 24 Nov) */
{ return snd_ok(c) && (snd_roles(c) & (role == R_TAKE ? RB(R_BASS) | RB(R_CHORDS) | RB(R_PAD) | RB(R_LEAD) | RB(R_PLUCK) : RB(role))); }
/* REC on a lane (24 Nov): sing or play into IN 1 / IN 2, REC again stops on the bar line; the notes replace the
   lane's part. l < 0 (HOME): a new lane. An input lane: a new lane from its jack. Drums and audio: not here. */
static void lane_rec(int l)
{
  int st = CT.state;
  if (st == CT_REC || st == CT_COUNT || st == CT_WAIT) { if (u_page == PG_CATCH) return; cmd_send(C_CT_STOP, 0, 0, 0, 0.0f); return; }
  if (l >= 0 && PUB.role[l] == R_INPUT) { toast("USE REC ON SAMPLE OR TAKE TRACKS: ALREADY LIVE"); return; }   /* (26 Nov: no take from here) */
  else if (l >= 0 && PUB.smp[l] < SM_MAX && PUB.engine[l] != E_GRAIN) {   /* a SAMPLE lane (a loop too): the take is its sample (25 Nov) */
    c_target = l; c_new_lane = 0; c_smp = 1; c_lane_arm(); return;
  }
  else if (l >= 0 && PUB.role[l] == R_AUDIO) { toast("AN AUDIO TRACK: NOTHING TO REC INTO"); return; }
  else if (l >= 0 && (!PUB.role[l] || PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC || PUB.engine[l] == E_DRUM || (PUB.engine[l] == E_SAMPLE && PUB.kit[l] < KIT_MAX))) {
    toast("DRUMS: REC INTO A TRACK THAT PLAYS NOTES"); return;
  }
  if (l < 0) { int fr = 0; for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) fr = 1; if (!fr) { toast("ALL 16 TRACKS ARE IN USE"); return; } }
  c_target = l; c_new_lane = l < 0; c_smp = 0; c_odn = 0;
  c_lane_arm();
}

/* turning INSTRUMENT on the lane page: the list of what suits the lane shows while you turn (24 Nov) */
/* (29 Nov) the list stays while you listen – no timeout: turn to hear each, ENTER keeps it, RETURN puts back the sound
   you had (as it was, your edits too: SV_BACK, as PRESETS) */
static int u_ipop_l = -1, u_ipop_c, u_ipop_was, u_ipop_wk, u_ipop_back;
static int ipop_on(int l) { return u_ipop_l == l; }
static void ipop_open(int l)
{
  if (u_ipop_l == l) return;
  u_ipop_l = l; u_ipop_was = PUB.preset[l]; u_ipop_wk = PUB.pk[l];
  u_ipop_back = ul_for == l; if (u_ipop_back) { VIBE_ACQUIRE(); SV_BACK = UL.patch; }
}
static void ipop_keep(void) { if (u_ipop_l >= 0) toast("KEPT"); u_ipop_l = -1; }
static void ipop_back(void)
{
  int l = u_ipop_l; if (l < 0) return;
  if (PUB.role[l] == R_PERC && PUB.engine[l] != E_SAMPLE) cmd_send(C_PKIND, (uint8_t)l, (uint8_t)u_ipop_wk, 0, 0.0f);
  else if (u_ipop_back) { VIBE_RELEASE(); cmd_send(C_PATCH, (uint8_t)l, 0, 0, (float)u_ipop_was); }
  else cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)u_ipop_was);
  u_ipop_l = -1; toast("BACK: AS IT WAS");
}
static void instr_pick(int l, int c)                     /* TOUCH: that one in the INSTRUMENT list (30 Nov) */
{
  if (!instr_ok(l) || !ipop_on(l)) return;
  if (PUB.role[l] == R_PERC && PUB.engine[l] != E_SAMPLE) { if (c < 1 || c >= PK_COUNT) return; cmd_send(C_PKIND, (uint8_t)l, (uint8_t)c, 0, 0.0f); u_ipop_c = c; return; }
  if (c < 0 || c >= N_SOUND || !instr_fits(c, PUB.role[l])) return;
  u_ipop_c = c; cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)c); ml_drop_sound(l, snd_patch(c)->engine);
}
static void instr_step(int l, int d)
{
  if (!instr_ok(l)) { toast(PUB.role[l] == R_AUDIO ? "AN AUDIO TRACK: ITS SOUND IS ITS SAMPLE (K1)" : "A SAMPLE TRACK: ANOTHER SAMPLE WITH ADD (F1)"); return; }
  int role = PUB.role[l], cur = ipop_on(l) ? u_ipop_c : PUB.preset[l];   /* (turning fast: on from the one picked, not the one heard) */
  if (role == R_PERC && (PUB.engine[l] != E_SAMPLE)) {    /* PERC: the instrument in the kit (24 Nov; the kit: SOUNDS) */
    int k = ipop_on(l) ? u_ipop_c : PUB.pk[l]; if (k < 1 || k >= PK_COUNT) k = PK_SHAKER;
    k = (k - 1 + d + 6 * (PK_COUNT - 1)) % (PK_COUNT - 1) + 1;
    if (u_page == PG_LAYER) ipop_open(l);
    cmd_send(C_PKIND, (uint8_t)l, (uint8_t)k, 0, 0.0f);
    if (u_page == PG_LAYER) u_ipop_c = k;
    else toast(PK_UI[k]);
    return;
  }
  VIBE_ACQUIRE();
  for (int k = 1; k <= N_SOUND; k++) {
    int c = ((cur + d * k) % N_SOUND + N_SOUND) % N_SOUND;
    if (instr_fits(c, role)) {
      if (u_page == PG_LAYER) {                        /* the list says it: no toast over it */
        ipop_open(l); u_ipop_c = c;
        cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)c); ml_drop_sound(l, snd_patch(c)->engine);
      } else instr_set(l, c);
      return;
    }
  }
}
static void draw_ipop(int l)
{
  int role = PUB.role[l], cnt = 0, at = 0, perc = role == R_PERC && PUB.engine[l] != E_SAMPLE;
  if (perc) { cnt = PK_COUNT - 1; at = u_ipop_c - 1; }
  else for (int c = 0; c < N_SOUND; c++) if (instr_fits(c, role)) { if (c == u_ipop_c) at = cnt; cnt++; }
  if (!cnt) return;
  enum { ROWS = 6, RH = 25, Y0 = 77 };
  vg_rect(8, 50, 464, 184, PANEL);
  vg_text("INSTRUMENT", 16, 55, VG_SMALL, TEAL, VG_LEFT);
  { char b[16]; vg_itoa(at + 1, b); int n = (int)strlen(b); b[n++] = ' '; b[n++] = '/'; b[n++] = ' '; vg_itoa(cnt, b + n); vg_text(b, 464, 55, VG_SMALL, DIM, VG_RIGHT); }
  int top = at - ROWS / 2; if (top > cnt - ROWS) top = cnt - ROWS; if (top < 0) top = 0;
  if (perc) for (int k = 1; k < PK_COUNT; k++) {
    int r = k - 1 - top; if (r < 0 || r >= ROWS) continue;
    int y = Y0 + r * RH, sel = k == u_ipop_c;
    tz_add(10, y, 460, RH, TZ_INSTR, k);                 /* (TOUCH) */
    if (sel) { vg_rect(10, y, 460, RH - 1, PANEL2); vg_rect(10, y, 3, RH - 1, TEAL); }
    of_text_fit(PK_UI[k], 22, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT, 440);
  }
  else for (int c = 0, i = 0; c < N_SOUND; c++) {
    if (!instr_fits(c, role)) continue;
    int r = i++ - top; if (r < 0) continue; if (r >= ROWS) break;
    int y = Y0 + r * RH, sel = c == u_ipop_c;
    tz_add(10, y, 460, RH, TZ_INSTR, c);                 /* (TOUCH) */
    if (sel) { vg_rect(10, y, 460, RH - 1, PANEL2); vg_rect(10, y, 3, RH - 1, TEAL); }
    of_text_fit(snd_name(c), 22, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT, 440);
  }
  vg_text("PUSH: KEEP   RETURN: AS IT WAS", 250, 55, VG_SMALL, DIM, VG_CENTER);
  if (cnt > ROWS) { int h = ROWS * RH * ROWS / cnt, y = Y0 + ROWS * RH * top / cnt; vg_rect(467, Y0, 2, ROWS * RH, LINE); vg_rect(467, y, 2, h < 6 ? 6 : h, DIM); }
}
/* MIDI learn: a CC's 0..127 over the sounds that suit the role */
static void instr_abs(int l, float n)
{
  if (!instr_ok(l)) return;
  if (PUB.role[l] == R_PERC && PUB.engine[l] != E_SAMPLE) {   /* PERC: over its instruments */
    int k = 1 + (int)(n * (PK_COUNT - 1)); if (k >= PK_COUNT) k = PK_COUNT - 1;
    if (k != PUB.pk[l]) cmd_send(C_PKIND, (uint8_t)l, (uint8_t)k, 0, 0.0f);
    return;
  }
  int role = PUB.role[l], cnt = 0;
  for (int c = 0; c < N_SOUND; c++) if (instr_fits(c, role)) cnt++;
  if (!cnt) return;
  int want = (int)(n * cnt); if (want >= cnt) want = cnt - 1;
  for (int c = 0, i = 0; c < N_SOUND; c++) if (instr_fits(c, role)) { if (i++ == want) { if (c != PUB.preset[l]) instr_set(l, c); return; } }
}
static void var_set(int l, int v)
{
  if (!PUB.role[l] || PUB.role[l] >= R_TAKE) { toast("A TAKE, THE INPUT, AUDIO: THEIR NOTES ARE YOURS"); return; }
  if (v < 0) v = 0; if (v > OF_VARS) v = OF_VARS;
  if (ul_for == l) { UL.var = (uint8_t)v; ul_hold = vibe_frames() + (uint64_t)(SR * 0.4f); }
  cmd_send(C_VAR, (uint8_t)l, (uint8_t)v, 0, 0.0f);
}

/* SHIFT + DATA push: the selected layer in the headphones (MENU: HEADPHONES = PRIVATE CUE, CUE = ON) */
static void cue_toggle(void)
{
  int l = u_sel;
  if (!PUB.role[l]) return;
  if (!u_cue_en) { toast("CUE IS OFF: MENU > CUE"); return; }
  if (!PUB.cue_host) { toast("NO HEADPHONE OUTPUT ON THIS HOST"); return; }
  if (!PH_PRIVATE) { toast("HEADPHONES: SET PRIVATE CUE IN THE MENU"); return; }
  cmd_send(C_CUE, (uint8_t)l, (uint8_t)!PUB.cue[l], 0, 0.0f);
  toast(PUB.cue[l] ? "CUE OFF" : "CUE: IN THE HEADPHONES");
}

/* K1-K6: the layer's pages, from wherever the layer is in view */
static void open_fx(void);
static void br_open(void);
static int lpage_key(int id)
{
  int l = u_sel;
  if (id >= VB_K1 && id <= VB_K6 && u_song) { toast("PICK A TRACK FIRST (DATA)"); return 1; }   /* (25 Nov: the GROOVE has no lane pages – it went to the last lane) */
  if (!PUB.role[l]) return 0;
  int n, env;
  switch (id) {
  case VB_K1: case VB_K2:
    if (PUB.role[l] == R_AUDIO) { u_page = PG_LAYER; return 1; }   /* its sound is its sample: the SAMPLE page */
    if (PUB.engine[l] == E_SAMPLE) { u_page = PG_TRACKER; return 1; }
    if (PUB.role[l] == R_INPUT) { toast("AN INPUT HAS NO SOUND OF ITS OWN: ITS PEDALS ARE FX"); return 1; }
    ptab(PUB.engine[l], &n, &env);
    pg_row = id == VB_K2 ? env : 0;
    u_page = PG_SOUND; return 1;
  case VB_K3: u_page = PG_LFO; return 1;
  case VB_K4: if (PUB.role[l] == R_INPUT || PUB.role[l] == R_AUDIO) arp_row = 1; u_page = PG_ARP; return 1;
  case VB_K5: open_fx(); return 1;
  case VB_K6:
    if (PUB.role[l] == R_INPUT || PUB.role[l] == R_AUDIO) { toast("THE INPUT AND AUDIO HAVE NO NOTES"); return 1; }
    u_page = PG_SEQ; sq_tab_reset(); loop_hint(); return 1;
  default: return 0;
  }
}

/* ---- the spectrum: a 1024-point FFT of the watched layer -------------------------------------------------------- */
#define FFT_N 1024
#define SPEC_B 56
static float fft_re[FFT_N], fft_im[FFT_N], fft_cos[FFT_N / 2], fft_sin[FFT_N / 2], fft_win[FFT_N];
static float spec_db[SPEC_B], spec_pk[SPEC_B];
static int fft_ready;

static void fft_init(void)
{
  for (int i = 0; i < FFT_N / 2; i++) { fft_cos[i] = vd_sin((float)i / FFT_N + 0.25f); fft_sin[i] = -vd_sin((float)i / FFT_N); }
  for (int i = 0; i < FFT_N; i++) fft_win[i] = 0.5f - 0.5f * vd_sin((float)i / FFT_N + 0.25f);
  for (int b = 0; b < SPEC_B; b++) spec_db[b] = spec_pk[b] = -90.0f;
  fft_ready = 1;
}
static void fft_run(void)
{
  for (int i = 1, j = 0; i < FFT_N; i++) {
    int bit = FFT_N >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { float t = fft_re[i]; fft_re[i] = fft_re[j]; fft_re[j] = t; t = fft_im[i]; fft_im[i] = fft_im[j]; fft_im[j] = t; }
  }
  for (int len = 2; len <= FFT_N; len <<= 1) {
    int st = FFT_N / len;
    for (int i = 0; i < FFT_N; i += len)
      for (int k = 0; k < len / 2; k++) {
        float wr = fft_cos[k * st], wi = fft_sin[k * st];
        float *ar = &fft_re[i + k], *ai = &fft_im[i + k], *br = &fft_re[i + k + len / 2], *bi = &fft_im[i + k + len / 2];
        float tr = *br * wr - *bi * wi, ti = *br * wi + *bi * wr;
        *br = *ar - tr; *bi = *ai - ti; *ar += tr; *ai += ti;
      }
  }
}
static void spec_update(void)
{
  if (!fft_ready) fft_init();
  uint32_t w = wsc_w;
  VIBE_ACQUIRE();
  for (int i = 0; i < FFT_N; i++) { fft_re[i] = wsc[(w - FFT_N + i) % WSC_N] * fft_win[i]; fft_im[i] = 0.0f; }
  fft_run();
  float hz = SR / FFT_N;
  for (int b = 0; b < SPEC_B; b++) {
    float f0 = 30.0f * vd_exp2(b * 9.3f / SPEC_B), f1 = 30.0f * vd_exp2((b + 1) * 9.3f / SPEC_B);
    int k0 = (int)(f0 / hz), k1 = (int)(f1 / hz);
    if (k1 <= k0) k1 = k0 + 1;
    if (k1 > FFT_N / 2) k1 = FFT_N / 2;
    float m = 0.0f;
    for (int k = k0; k < k1; k++) { float p = fft_re[k] * fft_re[k] + fft_im[k] * fft_im[k]; if (p > m) m = p; }
    float db = 10.0f * vd_log2(m * (4.0f / (FFT_N * FFT_N)) + 1e-12f) * 0.30103f;
    spec_db[b] = db > spec_db[b] ? db : spec_db[b] - 1.2f;
    spec_pk[b] = db > spec_pk[b] ? db : spec_pk[b] - 0.25f;
  }
}

static void draw_scope_box(int x, int y, int w, int h, uint32_t col)
{
  vg_rect(x, y, w, h, WELL);
  vg_rect(x, y + h / 2, w, 1, LINE);
  uint32_t wp = wsc_w;
  VIBE_ACQUIRE();
  /* a still picture: start where the sound rises through zero */
  int span = w * 2, st = (int)wp - span - 600;
  for (int i = 0; i < 600; i++) { float a = wsc[(uint32_t)(st + i) % WSC_N], b = wsc[(uint32_t)(st + i + 1) % WSC_N]; if (a <= 0.0f && b > 0.0f) { st += i; break; } }
  int px = 0, py = y + h / 2;
  for (int i = 0; i < w; i++) {
    float v = wsc[(uint32_t)(st + i * 2) % WSC_N];
    int yy = y + h / 2 - (int)(vd_clamp(v * 1.5f, -1.0f, 1.0f) * (h / 2 - 3));
    if (i) vg_line(x + px, py, x + i, yy, 2, col);
    px = i; py = yy;
  }
  vg_text("SCOPE", x + 6, y + 4, VG_SMALL, FAINT, VG_LEFT);
}

static void draw_spec_box(int x, int y, int w, int h, uint32_t col)
{
  spec_update();
  vg_rect(x, y, w, h, WELL);
  for (int db = -12; db >= -72; db -= 12) { int yy = y + (int)((-db) / 84.0f * h); vg_rect(x, yy, w, 1, WELL); }
  float bw = (float)w / SPEC_B;
  for (int b = 0; b < SPEC_B; b++) {
    float n = vd_clamp((spec_db[b] + 84.0f) / 84.0f, 0.0f, 1.0f), pk = vd_clamp((spec_pk[b] + 84.0f) / 84.0f, 0.0f, 1.0f);
    int bx = x + (int)(b * bw), bww = (int)bw - 1; if (bww < 1) bww = 1;
    int hh = (int)(n * (h - 4));
    if (hh > 0) vg_rect(bx, y + h - hh, bww, hh, col);
    vg_rect(bx, y + h - (int)(pk * (h - 4)) - 1, bww, 2, FOAM);
  }
  static const int FQ[] = { 100, 1000, 10000 }; static const char *const FQN[] = { "100", "1k", "10k" };
  for (int i = 0; i < 3; i++) { int xx = x + (int)(vd_log2(FQ[i] / 30.0f) / 9.3f * w); vg_rect(xx, y + 18, 1, h - 18, LINE); vg_text(FQN[i], xx + 3, y + h - 14, VG_SMALL, FAINT, VG_LEFT); }
  vg_text("SPECTRUM", x + 6, y + 4, VG_SMALL, FAINT, VG_LEFT);
}

/* ---- page 1 ---------------------------------------------------------------------------------------------------- */
static int spg_lane(int l);
static int spg_event(const vibe_event *e);
static void draw_spg(void);
static int layer_event(const vibe_event *e)
{
  int l = u_sel;
  if (spg_lane(l) && spg_event(e)) return 1;            /* a sample lane: the SAMPLE page (of_trimui.h) */
  if (ipop_on(l)) {                                      /* the instrument list open: ENTER keeps, RETURN back; knob 1 turns; */
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) { ipop_keep(); return 1; }   /* the keys and */
    if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_RETURN) { ipop_back(); return 1; }   /* pads play it; anything else keeps it */
    if (!(e->type == VIBE_EV_ENCODER && e->id == VE_1) && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && e->type != VIBE_EV_KEY
        && !(e->type == VIBE_EV_BUTTON && (e->id == VB_SHIFT || !e->down))) u_ipop_l = -1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value; int d = t > 0 ? 1 : t < 0 ? -1 : 0;
    if (e->id == VE_DATA) return 0;                     /* (the layer, as on the main page) */
    if (ml_state == ML_PICK && e->id <= VE_4) { static const uint8_t P[4] = { MLP_INSTR, MLP_LEVEL, MLP_TRANS, MLP_VAR }; ml_pick(l, P[e->id]); return 1; }
    if (PUB.role[l] == R_INPUT) {                        /* an input lane: INPUT (the jack), VOLUME, TYPE; knob 4 shows what it hears */
      if (e->id == VE_1) { if (d) in_mode_step(l, d); return 1; }
      if (e->id == VE_2) { set_level(l, u_level[l] + t * 0.01f); return 1; }
      if (e->id == VE_3) { if (d) in_type_step(l, d); return 1; }
      return e->id <= VE_4;
    }
    if (e->id == VE_1) { if (d) instr_step(l, d); return 1; }   /* the instrument first, then how loud */
    if (e->id == VE_2) { set_level(l, u_level[l] + t * 0.01f); return 1; }
    if (e->id == VE_3) { if (!d) return 1; if (arp_drum_ui(l)) { toast("DRUMS AND KITS STAY WHERE THEY ARE"); return 1; } par_set(&P_OCT, l, par_get(&P_OCT, l) + d); return 1; }
    if (e->id == VE_4) { if (d) var_set(l, (ul_for == l ? UL.var : 0) + d); return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: if (PUB.role[l] == R_INPUT) { in_follow(l); return 1; } lpage_key(VB_K1); return 1;   /* (the input: FOLLOW, GATE, FX, SPACE, DRY) */
  case VB_F2: lpage_key(VB_K4); return 1;
  case VB_F3: lpage_key(VB_K5); return 1;
  case VB_F4: u_page = PG_SPACE; sp_room = 0; return 1;
  case VB_F5: if (PUB.role[l] == R_INPUT) { in_dry(l); return 1; } u_page = PG_FEEL; return 1;
  case VB_F6: if (PUB.role[l] == R_INPUT) return 1; if (PUB.engine[l] == E_SAMPLE) { sb_open_for(l); return 1; } br_open(); return 1;   /* SOUNDS: every sound, by mood, kind and style; a sample track: SAMPLES, the card's and the stick's */
  case VB_DATA_PUSH: if (u_shift) { cue_toggle(); return 1; } if (PUB.role[l] == R_AUDIO) return 0;   /* (its SOUND is this page: the next one) */
    if (PUB.role[l] == R_INPUT) open_fx(); else lpage_key(VB_K1); return 1;
  default: return 0;
  }
}

static void draw_layer(void)
{
  int l = u_sel;
  if (spg_lane(l)) { draw_spg(); return; }
  lp_title("TRACK", l);
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  if (!PUB.role[l]) { vg_text("AN EMPTY SLOT", 240, 130, VG_BOLD, FAINT, VG_CENTER); return; }
  draw_scope_box(8, 50, 228, 182, col);
  draw_spec_box(244, 50, 228, 182, col);
  if (ipop_on(l)) draw_ipop(l);
  char a[16], b[24], c[16], d[16];
  float g = u_level[l] * u_level[l] * 1.4f;
  if (u_level[l] <= 0.001f) { a[0] = '-'; a[1] = 'I'; a[2] = 'N'; a[3] = 'F'; a[4] = 0; }
  else { vg_ftoa(of_db(g), 1, a); int n = (int)strlen(a); a[n] = ' '; a[n + 1] = 'd'; a[n + 2] = 'B'; a[n + 3] = 0; }
  { int perc = PUB.role[l] == R_PERC && PUB.engine[l] != E_SAMPLE;
    const char *s = perc ? PK_UI[(ipop_on(l) ? u_ipop_c : PUB.pk[l]) % PK_COUNT] : PUB.kit[l] < KIT_MAX ? kit_name[PUB.kit[l]] : ipop_on(l) ? snd_name(u_ipop_c) : instr_ok(l) && snd_ok(PUB.preset[l]) ? snd_name(PUB.preset[l]) : "-"; int n = 0; while (*s && n < 23) b[n++] = *s++; b[n] = 0; }
  if (arp_drum_ui(l)) { c[0] = '-'; c[1] = 0; } else par_text(&P_OCT, par_get(&P_OCT, l), c);
  { int v = ul_for == l ? UL.var : 0; if (PUB.role[l] >= R_TAKE) { d[0] = '-'; d[1] = 0; } else if (!v) { const char *s = "ORIGINAL"; int n = 0; while (*s) d[n++] = *s++; d[n] = 0; } else { d[0] = 'V'; d[1] = 'A'; d[2] = 'R'; d[3] = ' '; vg_itoa(v, d + 4); } }
  static const char *const K[4] = { "INSTRUMENT", "VOLUME", "TRANSPOSE", "VARIATION" }, *const KI[4] = { "INPUT", "VOLUME", "TYPE", "HEARS" };
  if (PUB.role[l] == R_INPUT) {                          /* an input lane: the jack, how loud, its type, the note it hears */
    const of_livepub *ic = in_pub(l); int md = ic->mode;
    { const char *q = md == 0 ? "IN 1" : md == 1 ? "IN 2" : "IN 1+2"; int n = 0; while (*q) b[n++] = *q++; b[n] = 0; }
    { const char *q = IN_TYPE[u_in_type[md == 1] % 3]; int n = 0; while (*q) c[n++] = *q++; c[n] = 0; }
    if (ic->heard > 0) { int n = 0; for (const char *q = NOTE_NAME[ic->heard % 12]; *q; q++) d[n++] = *q; d[n++] = (char)('0' + (ic->heard / 12 - 1) % 10); d[n] = 0; }
    else { d[0] = '-'; d[1] = 0; }
  }
  const char *Vv[4] = { b, a, c, d };
  knobs4(PUB.role[l] == R_INPUT ? KI : K, Vv, 0);
  static const char *const F[6] = { "SOUND", "ARP/GATE", "FX", "SPACE", "FEEL", "SOUNDS" }, *const FI[6] = { "FOLLOW", "GATE", "FX", "SPACE", "DRY", 0 },
    *const FS[6] = { "SOUND", "ARP/GATE", "FX", "SPACE", "FEEL", "SAMPLES" };
  fkeys(PUB.role[l] == R_INPUT ? FI : PUB.engine[l] == E_SAMPLE ? FS : F, PUB.role[l] == R_INPUT ? (in_pub(l)->follow ? 1 : 0) | (in_pub(l)->dry ? 16 : 0) : 0);
}

/* drums, kits, slices: no transposing, no arp */
static int arp_drum_ui(int l)
{
  int r = PUB.role[l];
  if (r == R_DRUMS || r == R_PERC || PUB.engine[l] == E_DRUM) return 1;
  if (PUB.engine[l] == E_SAMPLE && PUB.kit[l] < KIT_MAX) return 1;
  return r == R_AUDIO || r == R_INPUT;
}

/* PHYS: another model – the settings only the old one used go back to the new model's own (its first sound's) */
static void pm_model_defaults(int l)
{
  int m = UL.patch.p.pm.type;
  const pm_patch *d = 0;
  for (int i = 0; i < N_PRESET; i++) if (PRESET[i].patch.engine == E_PHYS && PRESET[i].patch.p.pm.type == m) { d = &PRESET[i].patch.p.pm; break; }
  if (!d) return;
  int n; const of_prow *R = ptab(E_PHYS, &n, 0);
  for (int r = 0; r < n; r++) for (int k = 0; k < 4; k++) {
    const of_par *p = &R[r].p[k];
    if (!p->name) continue;
    if (p->off == LO(patch.p.pm.body)) par_set(p, l, d->body);
    else if (p->off == LO(patch.p.pm.detune)) par_set(p, l, d->detune);
    else if (p->off == LO(patch.p.pm.vib)) par_set(p, l, d->vib);
    else if (p->off == LO(patch.p.pm.decay)) par_set(p, l, d->decay);
  }
  for (int i = 0; i < ML_N; ) {                         /* and the CCs learned onto what this model doesn't use */
    const of_par *q = ML[i].param == MLP_PAR && ML[i].layer == l ? par_of(ML[i].pid) : 0;
    if (q && (ML[i].pid >> 8) == E_PHYS && q->off != LO(tie) && q->off != LO(lglide_b) && !par_shown(q, l)) ml_clear(i); else i++;   /* (TIE, GLIDE: by VOICES, not the model – kept) */
  }
}

/* ---- SOUND ----------------------------------------------------------------------------------------------------- */
/* ---- SAVE: the layer's sound as one of your own (F5 on SOUND) ------------------------------------------------------ */
static int sv_open, sv_slot, sv_cur;
static char sv_name[14];
static const char SV_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+#&";

static void us_save_file(void) { vibe_store_write("sounds", US, sizeof US); }
static void us_load_file(void)
{
  if (vibe_store_read("sounds", US, sizeof US) != (int)sizeof US) { memset(US, 0, sizeof US); return; }
  for (int k = 0; k < N_USOUND; k++) { US[k].name[13] = 0; if (US[k].patch.engine >= E_COUNT) US[k].used = 0; }
  VIBE_RELEASE();
}

/* a new sound's name: SYNTH and its slot's number – it follows the slot until a letter is changed */
static int sv_auto;
static void sv_auto_name(void)
{
  const char *a = "SYNTH"; int n = 0;
  while (*a) sv_name[n++] = *a++;
  sv_name[n++] = (char)('0' + (sv_slot + 1) / 10); sv_name[n++] = (char)('0' + (sv_slot + 1) % 10);
  while (n < 13) sv_name[n++] = ' ';
  sv_name[13] = 0;
  sv_auto = 1;
}

static void sv_begin(int l)
{
  sv_auto = 0;
  int p = PUB.preset[l];
  sv_slot = -1;
  if (p >= SND_USER && p < SND_GEN && snd_ok(p)) { sv_slot = p - SND_USER; memcpy(sv_name, US[sv_slot].name, sizeof sv_name); }
  else {
    for (int k = 0; k < N_USOUND; k++) if (!US[k].used) { sv_slot = k; break; }
    if (sv_slot < 0) sv_slot = 0;
    sv_auto_name();                                      /* SYNTH01, SYNTH02 ...: ready to save as it is */
  }
  for (int n = (int)strlen(sv_name); n < 13; n++) sv_name[n] = ' ';
  sv_name[13] = 0;
  sv_cur = 0; sv_open = 1;
}

static void sv_commit(int l)
{
  if (ul_for != l) { toast("A MOMENT: THE SOUND IS STILL ON ITS WAY"); return; }
  of_usound *u = &US[sv_slot % N_USOUND];
  char nm[14]; memcpy(nm, sv_name, sizeof nm);
  for (int n = 12; n >= 0 && nm[n] == ' '; n--) nm[n] = 0;   /* (no trailing spaces) */
  if (!nm[0]) { toast("A NAME FIRST"); return; }
  u->used = 0; VIBE_RELEASE();                           /* (written whole before it counts) */
  memcpy(u->name, nm, sizeof u->name);
  u->patch = UL.patch;
  u->roles = (uint16_t)(UL.patch.engine == E_DRUM ? (RB(R_DRUMS) | RB(R_PERC)) : RB_MELODY);
  VIBE_RELEASE();
  u->used = 1;
  us_save_file();
  cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)(SND_USER + sv_slot));   /* the layer is that sound now */
  sv_open = 0;
  toast("SAVED: IN INSTR ON EVERY TRACK IT SUITS");
}

static int sv_event(const vibe_event *e)
{
  int l = u_sel;
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_1 || e->id == VE_DATA) { sv_cur += d; if (sv_cur < 0) sv_cur = 0; if (sv_cur > 12) sv_cur = 12; }
    else if (e->id == VE_2) {
      const char *q = SV_CH; int n = (int)sizeof SV_CH - 1, i = 0;
      while (i < n && q[i] != sv_name[sv_cur]) i++;
      sv_name[sv_cur] = q[((i + d) % n + n) % n];
      sv_auto = 0;                                       /* (your name now: it stays) */
    } else if (e->id == VE_3) { sv_slot = ((sv_slot + d) % N_USOUND + N_USOUND) % N_USOUND; if (sv_auto) sv_auto_name(); }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return e->type == VIBE_EV_PAD;
  switch (e->id) {
  case VB_ENTER: case VB_DATA_PUSH:
    if (u_shift) {                                       /* SHIFT + ENTER, twice: the slot emptied */
      static uint64_t armed;
      if (!US[sv_slot].used) return 1;
      if (vibe_frames() - armed < (uint64_t)(SR * 2.0f)) { US[sv_slot].used = 0; us_save_file(); armed = 0; toast("THE SOUND IS DELETED"); }
      else { armed = vibe_frames(); toast("SHIFT + PUSH AGAIN: DELETE THIS SOUND"); }
      return 1;
    }
    sv_commit(l); return 1;
  case VB_F6: case VB_RETURN: sv_open = 0; return 1;   /* (BACK: F6, the way out on the right – 25 Nov) */
  default: return 1;
  }
}

static void draw_save(void)
{
  vg_round(20, 50, 440, 186, 8, PANEL2);
  vg_text("SAVE THE SOUND", 36, 58, VG_BOLD, FOAM, VG_LEFT);
  vg_text("PUSH: SAVE   RETURN: BACK", 444, 60, VG_SMALL, DIM, VG_RIGHT);
  /* the name, a box per letter, the cursor's lit */
  for (int i = 0; i < 13; i++) {
    int x = 36 + i * 31, y = 86;
    vg_round(x, y, 28, 38, 3, i == sv_cur ? TEAL : WELL);
    char c[2] = { sv_name[i] == ' ' ? '_' : sv_name[i], 0 };
    vg_text(c, x + 14, y + 8, VG_BIG, i == sv_cur ? BG : (sv_name[i] == ' ' ? LINE : FOAM), VG_CENTER);
  }
  /* the slot */
  char b[32]; b[0] = 'S'; b[1] = 'L'; b[2] = 'O'; b[3] = 'T'; b[4] = ' '; vg_itoa(sv_slot + 1, b + 5);
  vg_text(b, 36, 142, VG_MED, TEXT2, VG_LEFT);
  vg_text(US[sv_slot].used ? US[sv_slot].name : "EMPTY", 120, 142, VG_MED, US[sv_slot].used ? WARN : DIM, VG_LEFT);
  if (US[sv_slot].used) vg_text("SAVING REPLACES IT", 444, 142, VG_SMALL, WARN, VG_RIGHT);
  of_text_fit("KNOB 1 / DATA: WHICH LETTER  2: THE CHARACTER  3: THE SLOT", 240, 174, VG_SMALL, DIM, VG_CENTER, 428);
  of_text_fit("IN INSTR ON EVERY TRACK IT SUITS  -  SHIFT + PUSH TWICE: DELETE", 240, 194, VG_SMALL, FAINT, VG_CENTER, 428);
  const char *K[4] = { "LETTER", "CHARACTER", "SLOT", 0 };
  static char v1[4], v2[4], v3[4];
  vg_itoa(sv_cur + 1, v1); v2[0] = sv_name[sv_cur] == ' ' ? '_' : sv_name[sv_cur]; v2[1] = 0; vg_itoa(sv_slot + 1, v3);
  const char *Vv[4] = { v1, v2, v3, 0 };
  knobs4(K, Vv, 0x7);
  static const char *const F[6] = { 0, 0, 0, 0, 0, "BACK" };
  fkeys(F, 0);
}

/* SHIFT + F5 on SOUND: a plain start of another kind (INIT ANALOG, FM, WAVE, PHYS, GRAIN) */
static void sv_init_next(int l)
{
  if (!instr_ok(l)) return;
  int drums = PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC;
  int first = -1, next = -1, cur = PUB.preset[l];
  for (int i = 0; i < N_PRESET; i++) {
    if (!(PRESET[i].roles & RB_INIT) || !(PRESET[i].roles & RB(PUB.role[l]))) continue;
    if (first < 0) first = i;
    if (i > cur && next < 0) next = i;
  }
  if (drums && first >= 0) next = first;
  int c = next >= 0 ? next : first;
  if (c >= 0) instr_set(l, c);
}

/* ---- PRESETS (F3) and RANDOM (F4) on the SOUND page (22 Nov) -------------------------------------------------------
   PRESETS: the hundred (of_design.h) by group; DATA goes through them and you hear each (play while you turn); PUSH or
   F6 keeps it, RETURN puts your sound back as it was. RANDOM: every knob of the sound rolled, within what sounds. */
static int ps_on, ps_sel, ps_was;
#define PS_ROWS (N_DSN + N_DSN_GROUP)
static int ps_item(int row)                               /* the row's sound (0..N_DSN-1), or -1 - group for a group's name */
{
  for (int g = N_DSN_GROUP - 1; g >= 0; g--) { int at = DSN_AT[g] + g; if (row == at) return -1 - g; if (row > at) return row - g - 1; }
  return -1;
}
static void ps_open(int l)
{
  if (!instr_ok(l) || PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC || ul_for != l) { toast("PRESETS: FOR A SYNTH TRACK"); return; }
  VIBE_ACQUIRE(); SV_BACK = UL.patch; ps_was = PUB.preset[l];
  ps_sel = 1;
  for (int r = 0; r < PS_ROWS; r++) if (ps_item(r) >= 0 && SND_DSN + ps_item(r) == PUB.preset[l]) ps_sel = r;
  ps_on = 1;
}
static void ps_close(int l, int keep)
{
  ps_on = 0;
  if (keep) { ml_drop_sound(l, snd_patch(PUB.preset[l])->engine); toast(snd_name(PUB.preset[l])); return; }
  VIBE_RELEASE(); cmd_send(C_PATCH, (uint8_t)l, 0, 0, (float)ps_was); toast("YOUR SOUND, AS IT WAS");
}
static int ps_event(const vibe_event *e)
{
  int l = u_sel;
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1)) {
    int d = e->value > 0 ? 1 : -1, r = ps_sel + d;
    while (r >= 0 && r < PS_ROWS && ps_item(r) < 0) r += d;
    if (r >= 0 && r < PS_ROWS) { ps_sel = r; cmd_send(C_PRESET, (uint8_t)l, 0, 0, (float)(SND_DSN + ps_item(r))); }   /* (heard as you go) */
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) return 1;
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (e->id == VB_DATA_PUSH || e->id == VB_ENTER || e->id == VB_F6 || e->id == VB_F3) { if (PUB.preset[l] >= SND_DSN) ps_close(l, 1); else ps_on = 0; return 1; }
  if (e->id == VB_RETURN || e->id == VB_F5) { ps_close(l, 0); return 1; }   /* BACK: F5, KEEP: F6 (25 Nov) */
  return 1;
}
static void draw_presets(void)
{
  int l = u_sel;
  vg_round(4, 48, 472, 232, 6, PANEL);
  const int rows = 9, rh = 24, y0 = 54;
  static int top;
  if (ps_sel - 1 < top) top = ps_sel - 1 < 0 ? 0 : ps_sel - 1;
  if (ps_sel >= top + rows) top = ps_sel - rows + 1;
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  for (int r = 0; r < rows && top + r < PS_ROWS; r++) {
    int row = top + r, i = ps_item(row), y = y0 + r * rh, sel = row == ps_sel;
    if (i < 0) { if (row) vg_rect(10, y + 2, 460, 1, LINE); vg_text(DSN_GROUP[-1 - i], 16, y + 7, VG_SMALL, TEAL, VG_LEFT); continue; }
    int on = PUB.preset[l] == SND_DSN + i;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, col); }
    vg_text(DSN[i].name, 32, y + (sel ? 1 : 4), OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    vg_text(DSN[i].patch.engine == E_FM ? "FM" : "ANALOG", 462, y + 6, VG_SMALL, sel ? TEXT2 : DIM, VG_RIGHT);
    if (on) vg_circle(20.0f, y + rh / 2.0f, 4.0f, col);
  }
  { int h = rows * rh * rows / PS_ROWS, y = y0 + rows * rh * top / PS_ROWS; vg_rect(477, y0, 2, rows * rh, LINE); vg_rect(477, y, 2, h, DIM); }
  static const char *const F[6] = { 0, 0, 0, 0, "BACK", "KEEP" };   /* (F3, PUSH, ENTER keep it too) */
  fkeys(F, 0);
}

/* RANDOM: each knob of the sound rolled – by what it is, so it stays playable (short attacks mostly, the filter open
   enough, little noise, glide now and then; FM ratios on whole numbers) */
static int sv_has(const char *a, const char *b) { for (; *a; a++) { const char *p = a, *q = b; while (*q && *p == *q) { p++; q++; } if (!*q) return 1; } return 0; }
static void sv_random(int l)
{
  int n, env; const of_prow *R = ptab(PUB.engine[l], &n, &env);
  if (!R || PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC) { toast("RANDOM: FOR A SYNTH TRACK"); return; }
  uint32_t r = (uint32_t)vibe_frames() * 2654435761u ^ 0x9E3779B9u;
  int fm = PUB.engine[l] == E_FM;
  for (int row = 0; row < n; row++) for (int k = 0; k < 4; k++) {
    const of_par *p = &R[row].p[k];
    if (!p->name || p->ty == PT_FEEL || !par_shown(p, l)) continue;
    float u = of_rf(&r); const char *nm = p->name, *t = R[row].title;
    if (p->names == WAVE_N) { par_set(p, l, (float)of_ri(&r, 4)); continue; }
    if (p->names == ALGO_N) { par_set(p, l, (float)of_ri(&r, 4)); continue; }
    if (p->names == VOICES_N) continue;                 /* (how many notes: yours to say, not a dice's) */
    if (sv_has(nm, "TUNE")) { static const float TU[] = { 0, 0, 12, -12, 7, 5, 0.07f, 19, 24 }; par_set(p, l, TU[of_ri(&r, 9)]); continue; }
    if (fm && sv_has(t, "RATIOS")) { static const float RA[] = { 0.5f, 1, 1, 2, 2, 3, 4, 5, 7 }; par_set(p, l, k == 0 ? (u < 0.7f ? 1.0f : 2.0f) : RA[of_ri(&r, 9)]); continue; }
    if (fm && sv_has(t, "LEVELS")) u = k == 0 ? 0.85f + 0.15f * u : u * 0.8f;
    else if (sv_has(nm, "ATTACK")) u = sv_has(t, "AMP") ? u * u * u * 0.7f : u * u * 0.8f;
    else if (sv_has(nm, "RELEASE")) u = 0.15f + u * u * 0.6f;
    else if (sv_has(nm, "DECAY")) u = 0.1f + u * 0.7f;
    else if (sv_has(nm, "CUTOFF")) u = 0.4f + 0.55f * u;
    else if (sv_has(nm, "RES")) u *= 0.7f;
    else if (sv_has(nm, "DRIVE")) u = u * u * 0.6f;
    else if (sv_has(nm, "NOISE")) u = u * u * u * 0.5f;
    else if (sv_has(nm, "GLIDE")) u = u < 0.7f ? 0.0f : (u - 0.7f) * 0.8f;
    else if (sv_has(nm, "DETUNE")) u *= 0.6f;
    else if (sv_has(nm, "ENV > CUT")) u *= 0.6f;
    else if (sv_has(nm, "FEEDBACK")) u = u * u * 0.6f;
    par_set(p, l, par_from(p, u));
  }
  toast("RANDOM: F4 AGAIN FOR ANOTHER, F5 SAVES IT");
}


static int sound_event(const vibe_event *e)
{
  if (sv_open) return sv_event(e);
  if (ps_on) return ps_event(e);
  int l = u_sel, n, env;
  const of_prow *R = ptab(PUB.engine[l], &n, &env);
  if (!R) { if (PUB.role[l]) u_page = PG_LAYER; return 0; }   /* (a layer just added isn't published yet: stay) */
  if (pg_row >= n) pg_row = n - 1;
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { pg_row += wl(e->value > 0 ? 1 : -1); if (pg_row < 0) pg_row = 0; if (pg_row >= n) pg_row = n - 1; return 1; }
    if (e->id <= VE_4) {
      const of_par *p = &R[pg_row].p[e->id];
      if (!par_shown(p, l)) return 1;
      if (ml_state == ML_PICK) { ml_pick_par(l, (PUB.engine[l] << 8) | (pg_row << 2) | e->id); return 1; }
      int was = ul_for == l ? UL.patch.p.pm.type : -1;
      par_turn(p, l, e->value, u_shift);
      sv_k = e->id; sv_k_t = vibe_frames();
      if (PUB.engine[l] == E_PHYS && p->off == LO(patch.p.pm.type) && ul_for == l && UL.patch.p.pm.type != was) pm_model_defaults(l);
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_DATA_PUSH:                                     /* (the next page: the one rule in vibe_on_event, 27 Nov) */
    if (u_shift) { cue_toggle(); return 1; }
    return 0;
  case VB_F6:
    if (!u_shift) { u_page = PG_LAYER; return 1; }
    if (snd_ok(PUB.preset[l])) {                         /* SHIFT + F6: the page as the sound had it */
      of_layer t; memset(&t, 0, sizeof t); t.patch = *snd_patch(PUB.preset[l]);
      for (int k = 0; k < 4; k++) {
        const of_par *p = &R[pg_row].p[k];
        if (!p->name || p->ty == PT_FEEL) continue;
        const uint8_t *f = (const uint8_t *)&t + p->off;
        float v; uint16_t w;
        if (p->ty == PT_F) memcpy(&v, f, 4); else if (p->ty == PT_U16) { memcpy(&w, f, 2); v = (float)w; } else v = p->ty == PT_U8 ? (float)*f : (float)*(const int8_t *)f;
        par_set(p, l, v);
      }
      toast("THIS PAGE AS THE SOUND HAD IT");
    }
    return 1;
  case VB_F1: lpage_key(VB_K4); return 1;
  case VB_F2: open_fx(); return 1;
  case VB_F5: if (u_shift) sv_init_next(l); else sv_begin(l); return 1;   /* SAVE; SHIFT: a plain start (INIT) */
  case VB_F3: ps_open(l); return 1;                     /* PRESETS */
  case VB_F4: sv_random(l); return 1;                   /* RANDOM */
  default: return 0;
  }
}

/* a knob as on the panel: a 270 degree track and the value on it */
static void big_knob(int cx, int cy, int r, float v, uint32_t on)
{
  if (of_vf_on && cx % 120 == 60 && cx < 480) vf_encoder(VE_1 + cx / 120, cx - 60, cy - r - 20, 120, 2 * r + 60);   /* FOCUS: a knob */
  const int N = 36;
  float a0 = 0.375f, span = 0.75f;                        /* (turns: from lower left round to lower right) */
  for (int i = 0; i < N; i++) {
    float t0 = a0 + span * i / N, t1 = a0 + span * (i + 1) / N;
    int lit = (float)(i + 1) / N <= v + 0.001f;
    vg_line(cx + r * vd_sin(t0 + 0.25f), cy + r * vd_sin(t0), cx + r * vd_sin(t1 + 0.25f), cy + r * vd_sin(t1), 4.0f, lit ? on : LINE);
  }
  float t = a0 + span * vd_clamp(v, 0.0f, 1.0f);
  vg_line(cx, cy, cx + (r - 8) * vd_sin(t + 0.25f), cy + (r - 8) * vd_sin(t), 3.0f, FOAM);
  vg_circle(cx, cy, 5, PANEL2);
}

/* SOUND: one page of four settings at a time, big; DATA or < > turn the pages */

/* ---- the envelope, drawn: ATTACK, DECAY / LENGTH / RING, SUSTAIN, RELEASE as one shape, VELOCITY as its softer
 * copies; each knob's part of the shape in the knob's colour (the sound pages whose knobs make a note's shape) ---- */
enum { EV_A, EV_D, EV_S, EV_R, EV_LEN, EV_RING, EV_VEL, EV_N };
static const uint32_t EV_PAL[5][EV_N] = {    /* (the usual set, and the looks' for colour-blind eyes) */
  { 0x3DDC84, 0xF2A33A, 0x5B8CFF, 0xFF4F5E, 0xF2A33A, 0xF2A33A, 0xB07CFF },
  { 0xFFF3A0, 0xFFA820, 0x4A7CFF, 0xC83C10, 0xFFA820, 0xFFA820, 0x9FE0FF },
  { 0xFFF3A0, 0xFFA820, 0x4A7CFF, 0xC83C10, 0xFFA820, 0xFFA820, 0x9FE0FF },
  { 0x3DDC84, 0xFFB9A0, 0x2F6FD0, 0xFF2E3C, 0xFFB9A0, 0xFFB9A0, 0x9040E0 },
  { 0xFFFFFF, 0xC4C4C4, 0x8A8A8A, 0xE4E4E4, 0xC4C4C4, 0xC4C4C4, 0x6C6C6C } };
#define EV_COL (EV_PAL[TH->cb])
static int ev_kind(const char *n)
{
  static const char *const N[EV_N] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "LENGTH", "RING", "VELOCITY" };
  for (int i = 0; i < EV_N; i++) if (!strcmp(n, N[i])) return i;
  return -1;
}
static int env_row(const of_prow *row)
{
  for (int k = 0; k < 4; k++) { int c = row->p[k].name ? ev_kind(row->p[k].name) : -1; if (c == EV_A || c == EV_R || c == EV_RING) return 1; }
  return 0;
}
/* one stretch of the shape: from level a to b over w pixels, exp: a curve (decays), else straight */
static void ev_seg(float *x, float w, float a, float b, int exp, uint32_t col, float scale, int ghost, int Y0, int H)
{
  if (w < 1.0f) { *x += w; return; }
  int n = (int)(w / 3.0f) + 1;
  float px = *x, py = a;
  for (int i = 1; i <= n; i++) {
    float u = (float)i / n, lv = exp ? b + (a - b) * vd_exp2(-u * 6.0f) * (1.0f - u * 0.02f) : a + (b - a) * u;
    if (exp && i == n) lv = b + (a - b) * 0.015f;
    float nx = *x + w * u;
    if (!ghost) for (int xx = (int)px; xx < (int)nx; xx++) { float lh = (py + (lv - py) * (xx - px) / (nx - px + 0.001f)) * H * scale; vg_rect_a(xx, Y0 + H - (int)lh, 1, (int)lh, col, 0.14f); }
    vg_line(px, Y0 + H - py * H * scale, nx, Y0 + H - lv * H * scale, ghost ? 1.0f : 2.5f, ghost ? EV_COL[EV_VEL] : col);
    px = nx; py = lv;
  }
  *x += w;
}
static void draw_env_view(const of_prow *row, int l, int X0, int Y0, int W, int H)
{
  float v[EV_N] = { 0.002f, -1.0f, -1.0f, 0.05f, -1.0f, -1.0f, -1.0f }, mx[EV_N] = { 0.002f, 0, 0, 0.05f, 0, 0, 0 };
  for (int k = 0; k < 4; k++) {
    const of_par *p = &row->p[k]; if (!p->name || !par_shown(p, l)) continue;
    int c = ev_kind(p->name); if (c < 0) continue;
    v[c] = par_get(p, l); mx[c] = p->hi;
  }
  /* the widths: a square root of the time, one scale for the page (the shape moves only with its own knob) */
  float hold = (v[EV_LEN] >= 0.0f && v[EV_LEN] > 0.05f) || v[EV_RING] >= 0.0f ? 0.0f : 80.0f;   /* the key held: a stretch of its own */
  float sum = vd_sqrt(mx[EV_A]) + vd_sqrt(mx[EV_R]) + (mx[EV_D] > 0 ? vd_sqrt(mx[EV_D]) : 0) + (mx[EV_LEN] > 0 ? vd_sqrt(mx[EV_LEN]) : 0) + (mx[EV_RING] > 0 ? vd_sqrt(mx[EV_RING]) : 0);
  float k = (W - 80.0f) / (sum > 0.01f ? sum : 1.0f);
  vg_rect(X0, Y0 + H, W, 1, LINE);
  int nv = v[EV_VEL] > 0.5f ? 3 : 1;                     /* VELOCITY on: softer notes, smaller shapes */
  for (int g = nv - 1; g >= 0; g--) {
    float sc = g == 0 ? 1.0f : g == 1 ? 0.62f : 0.32f, x = (float)X0, lv = 1.0f, ku = 0.0f;
    int gh = g > 0;
    ev_seg(&x, k * vd_sqrt(v[EV_A]), 0.0f, 1.0f, 0, EV_COL[EV_A], sc, gh, Y0, H);
    if (v[EV_D] >= 0.0f) { float su = v[EV_S] >= 0.0f ? v[EV_S] : 0.0f; ev_seg(&x, k * vd_sqrt(v[EV_D]), 1.0f, su, 1, EV_COL[EV_D], sc, gh, Y0, H); lv = su; }
    if (v[EV_RING] >= 0.0f) { ev_seg(&x, k * vd_sqrt(v[EV_RING]), 1.0f, 0.08f, 1, EV_COL[EV_RING], sc, gh, Y0, H); lv = 0.08f; }
    if (v[EV_LEN] > 0.05f) { float t = v[EV_LEN] - v[EV_A]; ev_seg(&x, k * vd_sqrt(t > 0.0f ? t : 0.0f), 1.0f, 1.0f, 0, EV_COL[EV_LEN], sc, gh, Y0, H); }
    if (hold > 0.0f) ev_seg(&x, hold, lv, lv, 0, v[EV_S] >= 0.0f ? EV_COL[EV_S] : EV_COL[EV_LEN], sc, gh, Y0, H);
    ku = x;
    ev_seg(&x, k * vd_sqrt(v[EV_R]), lv, 0.0f, 1, EV_COL[EV_R], sc, gh, Y0, H);
    if (!gh) {                                           /* where the key goes up */
      for (int y = Y0; y < Y0 + H; y += 6) vg_rect((int)ku, y, 1, 3, FAINT);
      vg_text(v[EV_LEN] > 0.05f ? "TAPE ENDS" : "KEY UP", (int)ku + 4, Y0 - 2, VG_SMALL, FAINT, VG_LEFT);
    }
  }
}


/* ---- the SOUND page's drawing (22 Nov): what you make, drawn as you turn – the oscillators as their waves and the wave
   they make together, the filter as its curve, the mix as what each knob does, FM as its operators wired, the envelopes
   as their shape. A key held makes it move: the filter sweeps with its envelope, a dot runs along the note's shape.
   The part the knob just turned moves is lit. -------------------------------------------------------------------------- */
static uint32_t sv_mix(uint32_t a, uint32_t b, float t)
{
  int r = (int)(((a >> 16) & 255) * (1.0f - t) + ((b >> 16) & 255) * t), g = (int)(((a >> 8) & 255) * (1.0f - t) + ((b >> 8) & 255) * t), c = (int)((a & 255) * (1.0f - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | c);
}
static void sv_glow(float x0, float y0, float x1, float y1, float w, uint32_t c)   /* a line with a soft halo */
{
  vg_line(x0, y0, x1, y1, w + 5.0f, sv_mix(BG, c, 0.22f));
  vg_line(x0, y0, x1, y1, w + 2.0f, sv_mix(BG, c, 0.5f));
  vg_line(x0, y0, x1, y1, w, c);
}
/* a glowing line through n points: the halo of all of it first, then the line (no beads where pieces meet) */
static void sv_poly(const float *x, const float *y, int n, float w, uint32_t c)
{
  for (int pass = 0; pass < 3; pass++) {
    float ww = pass == 0 ? w + 5.0f : pass == 1 ? w + 2.0f : w; uint32_t cc = pass == 0 ? sv_mix(BG, c, 0.22f) : pass == 1 ? sv_mix(BG, c, 0.5f) : c;
    for (int i = 1; i < n; i++) vg_line(x[i - 1], y[i - 1], x[i], y[i], ww, cc);
  }
}
static float sv_px[512], sv_py[512];
static float sv_wave(int w, float ph)
{
  ph -= (float)(int)ph; if (ph < 0.0f) ph += 1.0f;
  switch (w) {
  case 0: return 2.0f * ph - 1.0f;
  case 1: return ph < 0.5f ? 0.8f : -0.8f;
  case 2: return ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
  case 3: return vd_sin(ph);
  default: return 0.0f;                                  /* (4: none – the noise alone) */
  }
}
static float sv_secs(uint64_t t) { return (float)(vibe_frames() - t) / SR; }
static int sv_lit(int k) { return sv_k == k && vibe_frames() - sv_k_t < (uint64_t)(SR * 2.5f); }
/* the note's level on an A-D-S-R (seconds), from the key held / let go – live, as the voice has it */
static float sv_env(float a, float d, float su, float r)
{
  if (sv_lane != u_sel || (!sv_held && !sv_off_t)) return -1.0f;
  if (sv_held) { float t = sv_secs(sv_on_t); if (t < a) return t / a; t -= a; return su + (1.0f - su) * vd_exp2(-t / (d * 0.18f + 0.001f)); }
  float t = sv_secs(sv_off_t), lv = su; if (t > r * 1.2f + 0.05f) return -1.0f;
  return lv * vd_exp2(-t / (r * 0.18f + 0.001f));
}
static void sv_card(int x, int y, int w, int h, int lit, uint32_t col)
{
  vg_round(x, y, w, h, 6, WELL);
  if (lit) { vg_frame(x, y, w, h, 2, col); }
  for (int gx = x + 12; gx < x + w - 4; gx += 16) for (int gy = y + 12; gy < y + h - 4; gy += 16) vg_rect(gx, gy, 1, 1, LINE);   /* (a dot grid) */
}
/* a wave across a box: one-pole low-pass at `cut` (of the drawn wave's Nyquist), filled under, glowing */
static void sv_wave_box(int x, int y, int w, int h, int w1, int w2, float mix2, float ratio, float drift, float noise, float cut, uint32_t col)
{
  static float ys[480];
  int n = w < 480 ? w : 480; float lp = 0.0f, a = vd_clamp(cut, 0.02f, 1.0f);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
    float ph = 2.0f * i / n;
    float v = sv_wave(w1, ph) * (1.0f - mix2 * 0.5f) + sv_wave(w2, ph * ratio + drift) * mix2 * 0.75f;
    if (noise > 0.0f) { uint32_t q = (uint32_t)(i * 2654435761u) ^ (uint32_t)(vibe_frames() >> 11) * 40503u; v += noise * ((float)((q >> 8) & 1023) / 512.0f - 1.0f) * 0.6f; }
    lp += (v - lp) * a; ys[i] = lp;
  }
  float mx = 0.25f; for (int i = 0; i < n; i++) { float m = ys[i] < 0 ? -ys[i] : ys[i]; if (m > mx) mx = m; }
  float k = (h * 0.42f) / mx; int cy = y + h / 2;
  for (int i = 0; i < n; i += 2) { int yy = cy - (int)(ys[i] * k); if (yy < cy) vg_rect_a(x + i, yy, 2, cy - yy, col, 0.16f); else vg_rect_a(x + i, cy, 2, yy - cy, col, 0.16f); }
  vg_rect(x, cy, w, 1, LINE);
  int m = 0; for (int i = 0; i < n && m < 512; i += 2, m++) { sv_px[m] = (float)(x + i); sv_py[m] = cy - ys[i] * k; }
  sv_poly(sv_px, sv_py, m, 2.0f, col);
}

/* OSCILLATORS (analog): a card for each, and the wave they make together */
static void sv_osc(int l, int X0, int Y0, int W, int H, uint32_t col)
{
  const an_patch *p = &UL.patch.p.an; (void)l;
  int cw = 132;
  float ratio = vd_exp2(p->tune2 / 12.0f), drift = (float)(vibe_frames() % (uint64_t)(SR * 60)) / SR * p->detune * 0.05f;
  for (int o = 0; o < 2; o++) {
    int x = X0 + o * (cw + 8), lit = sv_lit(o) || (o == 1 && sv_lit(3));
    sv_card(x, Y0, cw, H, lit, col);
    sv_wave_box(x + 8, Y0 + 22, cw - 16, H - 30, o ? p->wave2 : p->wave1, 0, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, lit ? FOAM : col);
    char t[24] = "OSC 1  "; t[4] = (char)('1' + o); int n = 7;
    for (const char *q = WAVE_N[(o ? p->wave2 : p->wave1) & 3]; *q; q++) t[n++] = *q; t[n] = 0;
    vg_text(t, x + 8, Y0 + 4, VG_SMALL, lit ? FOAM : DIM, VG_LEFT);
  }
  int x = X0 + 2 * (cw + 8);
  sv_card(x, Y0, W - 2 * (cw + 8), H, sv_lit(2) || sv_lit(3), col);
  vg_text("TOGETHER", x + 8, Y0 + 4, VG_SMALL, DIM, VG_LEFT);
  float cut = vd_clamp(p->cutoff / 6000.0f, 0.02f, 1.0f);
  sv_wave_box(x + 8, Y0 + 22, W - 2 * (cw + 8) - 16, H - 30, p->wave1, p->wave2, vd_maxf(p->mix2, 0.5f), ratio, drift, p->noise, cut, FOAM);
}

/* the filter: its curve over the frequencies (log, 30 Hz – 19 kHz), the live spectrum under it; a key held: the sweep */
static void sv_filter(int l, int X0, int Y0, int W, int H, float cut, float res, float drive, uint32_t col)
{
  (void)l;
  sv_card(X0, Y0, W, H, 0, col);
  spec_update();
  float bw = (float)W / SPEC_B;
  for (int b = 0; b < SPEC_B; b++) {                     /* the sound now, faint */
    float n = vd_clamp((spec_db[b] + 84.0f) / 84.0f, 0.0f, 1.0f); int hh = (int)(n * (H - 8));
    if (hh > 2) vg_rect_a(X0 + (int)(b * bw) + 1, Y0 + H - hh, (int)bw - 2, hh, col, 0.18f);
  }
  static const int FQ[] = { 100, 1000, 10000 }; static const char *const FQN[] = { "100", "1k", "10k" };
  for (int i = 0; i < 3; i++) { int xx = X0 + (int)(vd_log2(FQ[i] / 30.0f) / 9.3f * W); for (int y = Y0 + 4; y < Y0 + H; y += 6) vg_rect(xx, y, 1, 2, LINE); vg_text(FQN[i], xx + 3, Y0 + H - 14, VG_SMALL, FAINT, VG_LEFT); }
  const an_patch *ap = &UL.patch.p.an;
  float live = -1.0f;
  if (PUB.engine[u_sel] == E_ANALOG && ap->env_amt > 0.01f) { float e = sv_env(ap->fa, ap->fd, ap->fs, ap->fr); if (e >= 0.0f) live = cut * vd_exp2(ap->env_amt * e); }
  float Q = 0.6f + res * 9.0f;
  for (int pass = 0; pass < (live > 0.0f ? 2 : 1); pass++) {
    float fc = pass ? vd_minf(live, 19000.0f) : cut;
    int m = 0;
    uint32_t c = pass ? FOAM : sv_mix(col, WARN, drive * 0.8f);
    float th = 2.0f + drive * 2.5f;
    for (int i = 0; i <= W && m < 512; i += 2) {
      float f = 30.0f * vd_exp2(9.3f * i / W), r = f / fc, a = 1.0f - r * r, bq = r / Q;
      float db = -10.0f * vd_log2(a * a + bq * bq + 1e-9f) * 0.30103f;
      float y = Y0 + 16 + (24.0f - vd_clamp(db, -48.0f, 24.0f)) / 72.0f * (H - 20);
      if (!pass) vg_rect_a(X0 + i, (int)y, 2, Y0 + H - (int)y, c, 0.13f);
      sv_px[m] = (float)(X0 + i); sv_py[m] = y; m++;
    }
    sv_poly(sv_px, sv_py, m, th - pass, c);
    /* the cutoff's dot, on the curve's peak */
    float dx = X0 + vd_log2(fc / 30.0f) / 9.3f * W, pk = Q > 1.0f ? 20.0f * vd_log2(Q) * 0.30103f : 0.0f;
    float dy = Y0 + 16 + (24.0f - vd_clamp(pk, -48.0f, 24.0f)) / 72.0f * (H - 20);
    if (dx >= X0 && dx <= X0 + W) {
      int lit = sv_lit(0) || sv_lit(1);
      vg_circle(dx, dy, lit ? 9.0f : 7.0f, sv_mix(BG, pass ? FOAM : c, 0.4f)); vg_circle(dx, dy, lit ? 5.0f : 4.0f, pass ? FOAM : lit ? FOAM : c);
      if (!pass) { char b[12]; float hz = fc; if (hz >= 1000.0f) { int t = (int)(hz / 100.0f + 0.5f); vg_itoa(t / 10, b); int n = (int)strlen(b); b[n++] = '.'; b[n++] = (char)('0' + t % 10); b[n++] = 'k'; b[n] = 0; } else vg_itoa((int)hz, b);
        vg_text(b, (int)dx + (dx > X0 + W - 60 ? -10 : 10), (int)dy - 18, VG_SMALL, FOAM, dx > X0 + W - 60 ? VG_RIGHT : VG_LEFT); }
    }
  }
  if (PUB.engine[u_sel] == E_ANALOG && ap->env_amt > 0.01f) {   /* ENV > CUT: how far a note lifts it */
    float x0 = X0 + vd_log2(cut / 30.0f) / 9.3f * W, x1 = X0 + vd_log2(vd_minf(cut * vd_exp2(ap->env_amt), 19000.0f) / 30.0f) / 9.3f * W, y = Y0 + 26.0f;
    uint32_t c = sv_lit(3) ? FOAM : WARN;
    for (float xx = x0; xx < x1 - 8; xx += 8) vg_line(xx, y, vd_minf(xx + 4, x1 - 8), y, 2.0f, c);
    vg_tri(x1 - 9, y - 5, x1 - 9, y + 5, x1, y, c);
  }
  vg_text(live > 0.0f ? "FILTER  SWEEPING" : "FILTER", X0 + 8, Y0 + 4, VG_SMALL, live > 0.0f ? FOAM : DIM, VG_LEFT);
}

/* CHARACTER (analog): what each knob does, over it – DETUNE two waves drifting apart, the noise, the glide, TONE's tilt */
static void sv_char(const of_prow *row, int l, int X0, int Y0, int W, int H, uint32_t col)
{
  const an_patch *p = &UL.patch.p.an;
  int tw = W / 4;
  for (int k = 0; k < 4; k++) {
    int x = X0 + k * tw + 3, w = tw - 6, lit = sv_lit(k);
    sv_card(x, Y0, w, H, lit, col);
    uint32_t c = lit ? FOAM : col;
    if (k == 0) {                                        /* DETUNE: the two, drifting – as far apart as the cents */
      float dr = (float)(vibe_frames() % (uint64_t)(SR * 60)) / SR * p->detune * 0.03f;
      sv_wave_box(x + 6, Y0 + 10, w - 12, H - 20, p->wave1, 4, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, sv_mix(BG, c, 0.55f));
      if (p->detune > 0.5f) { float o = vd_sin(dr) * (w - 12) * 0.08f * (p->detune / 50.0f + 0.2f);
        sv_wave_box(x + 6 + (int)o, Y0 + 10, w - 12 - 8, H - 20, p->wave2, 4, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, FOAM); }
    }
    else if (k == 1) sv_wave_box(x + 6, Y0 + 10, w - 12, H - 20, 4, 4, 0.0f, 1.0f, 0.0f, p->noise * 2.0f, 1.0f, c);
    else if (k == 2) {                                   /* GLIDE: one note to the next, as long as it takes */
      int x0 = x + 12, x1 = x + w - 12, y0 = Y0 + H - 18, y1 = Y0 + 18;
      float g = vd_clamp(p->glide, 0.0f, 1.0f); int m = 0;
      for (int i = 0; i <= 40; i++) { float u = i / 40.0f, uu = u < 0.2f ? 0.0f : (u - 0.2f) / 0.8f, k2 = g < 0.01f ? 1.0f : 1.0f - vd_exp2(-uu * 5.0f / (g * 3.0f + 0.05f));
        sv_px[m] = x0 + (x1 - x0) * u; sv_py[m] = y0 + (y1 - y0) * (u < 0.2f ? 0.0f : k2); m++; }
      sv_poly(sv_px, sv_py, m, 2.0f, c);
      vg_circle((float)x0, (float)y0, 4.0f, c); vg_circle((float)x1, (float)y1, 4.0f, c);
    } else {                                             /* VOICES: notes stacked (CHORDS) or one at a time */
      int v = (int)par_get(&row->p[3], l), r = PUB.role[l], chords = v == 1 || (v == 0 && r != R_BASS && r != R_LEAD && r != R_TAKE);
      int bx = x + 14, bw2 = w - 28;
      if (chords) for (int q = 0; q < 3; q++) { int y = Y0 + H - 22 - q * 18; vg_round(bx + q * 6, y, bw2 - q * 12, 11, 5, sv_mix(WELL, c, 0.85f - q * 0.15f)); }
      else for (int q = 0; q < 3; q++) { int y = Y0 + H - 22 - q * 18, xx = bx + q * (bw2 / 3); vg_round(xx, y, bw2 / 3 - 4, 11, 5, q == 2 ? c : sv_mix(WELL, c, 0.25f)); }
      vg_text(chords ? "CHORDS" : "ONE NOTE", x + w / 2, Y0 + 6, VG_SMALL, lit ? FOAM : DIM, VG_CENTER);
    }
  }
}

/* FM: the four operators in their algorithm – a box each, as bright as its level, its ratio in it; wired to the output */
static void sv_fm(int X0, int Y0, int W, int H, uint32_t col, int opk)
{
  const fm_patch *p = &UL.patch.p.fm;
  sv_card(X0, Y0, W, H, opk < 0 && sv_lit(0), col);
  /* where each operator sits (column, row) per algorithm: the sound goes left to right, into OUT */
  static const int8_t POS[4][4][2] = { { {3,1},{2,1},{1,1},{0,1} }, { {3,0},{2,0},{3,2},{2,2} }, { {3,1},{2,0},{2,1},{2,2} }, { {3,0},{3,1},{3,2},{2,1} } };
  static const int8_t TO[4][4] = { { -1, 0, 1, 2 }, { -1, 0, -1, 2 }, { -1, 0, 0, 0 }, { -1, -1, -1, 0 } };   /* (whom it modulates; -1: OUT) */
  int a = p->algo & 3, bw = 78, bh = 20, ox = X0 + W - 34;
  float live = sv_held && sv_lane == u_sel ? 0.5f + 0.5f * vd_sin((float)(vibe_frames() % 24000) / 24000.0f) : 0.0f;
  int bx[4], by[4];
  for (int o = 0; o < 4; o++) { bx[o] = X0 + 24 + POS[a][o][0] * 96; by[o] = Y0 + 16 + POS[a][o][1] * 25; }
  for (int o = 0; o < 4; o++) {                           /* the wires: to whom it modulates, the carriers to OUT */
    float x0 = (float)(bx[o] + bw), y0 = by[o] + bh / 2.0f;
    if (a == 3 && o == 3) { for (int c = 0; c < 3; c++) sv_glow(x0, y0, (float)bx[c], by[c] + bh / 2.0f, 2.0f, col); continue; }
    int t = TO[a][o];
    if (t >= 0) sv_glow(x0, y0, (float)bx[t], by[t] + bh / 2.0f, 2.0f, col);
    else sv_glow(x0, y0, (float)ox, y0, 2.0f, sv_mix(col, FOAM, live));
  }
  vg_rect(ox, Y0 + 14, 3, H - 26, sv_mix(col, FOAM, live)); vg_text("OUT", ox + 8, Y0 + H / 2 - 7, VG_SMALL, DIM, VG_LEFT);
  /* FEEDBACK: a loop over operator 4, as thick as it is */
  if (p->feedback > 0.02f) { float r = 10.0f, cx = bx[3] + bw / 2.0f, cy = (float)by[3]; for (int i = 0; i < 14; i++) { float t0 = 0.5f + i / 14.0f * 0.5f, t1 = 0.5f + (i + 1) / 14.0f * 0.5f; vg_line(cx + r * vd_sin(t0 + 0.25f), cy + r * vd_sin(t0), cx + r * vd_sin(t1 + 0.25f), cy + r * vd_sin(t1), 1.0f + p->feedback * 3.0f, opk < 0 && sv_lit(1) ? FOAM : WARN); } }
  for (int o = 0; o < 4; o++) {
    float lv = vd_clamp(p->level[o], 0.0f, 1.0f);
    int lit = opk >= 0 && o == opk && sv_lit(o);
    vg_round(bx[o] - 2, by[o] - 2, bw + 4, bh + 4, 6, lit ? FOAM : sv_mix(BG, col, 0.3f + 0.5f * live * (TO[a][o] < 0)));
    vg_round(bx[o], by[o], bw, bh, 5, WELL);
    vg_round(bx[o], by[o], 4 + (int)((bw - 4) * lv), bh, 5, sv_mix(WELL, col, 0.35f + 0.5f * lv));   /* (its level, as a bar in it) */
    char t[16] = "OP1 x"; t[2] = (char)('1' + o); int n = 5; float r = p->ratio[o]; int r100 = (int)(r * 100.0f + 0.5f);
    vg_itoa(r100 / 100, t + n); n = (int)strlen(t); t[n++] = '.'; t[n++] = (char)('0' + r100 / 10 % 10); t[n++] = (char)('0' + r100 % 10); t[n] = 0;
    vg_text(t, bx[o] + bw / 2, by[o] + 3, VG_SMALL, FOAM, VG_CENTER);
  }
  vg_text(ALGO_N[a], X0 + 8, Y0 + 4, VG_SMALL, opk < 0 && sv_lit(0) ? FOAM : DIM, VG_LEFT);
}
/* FM's DECAYS / SUSTAINS: each operator's own envelope, side by side */
static void sv_fm_envs(int X0, int Y0, int W, int H, uint32_t col)
{
  const fm_patch *p = &UL.patch.p.fm;
  int tw = W / 4;
  for (int o = 0; o < 4; o++) {
    int x = X0 + o * tw + 3, w = tw - 6, lit = sv_lit(o);
    sv_card(x, Y0, w, H, lit, col);
    uint32_t c = lit ? FOAM : col;
    float a = vd_sqrt(vd_maxf(p->attack, 0.001f)), d = vd_sqrt(vd_maxf(p->decay[o], 0.01f)), su = vd_clamp(p->sustain[o], 0.0f, 1.0f), r = vd_sqrt(vd_maxf(p->release, 0.01f));
    float k = (w - 20 - 16.0f) / (a + d + r + 0.001f) * 0.75f, x0 = x + 8.0f, yb = Y0 + H - 10.0f, ht = H - 30.0f; int m = 0;
    sv_px[m] = x0; sv_py[m] = yb; m++;
    sv_px[m] = x0 + k * a; sv_py[m] = yb - ht; m++;
    for (int i = 1; i <= 12; i++) { float u = i / 12.0f; sv_px[m] = x0 + k * a + k * d * u; sv_py[m] = yb - ht * (su + (1.0f - su) * vd_exp2(-u * 6.0f)); m++; }
    sv_px[m] = sv_px[m - 1] + 16.0f; sv_py[m] = yb - ht * su; m++;
    for (int i = 1; i <= 12; i++) { float u = i / 12.0f; sv_px[m] = sv_px[m - 1] + k * r / 12.0f; sv_py[m] = yb - ht * su * vd_exp2(-u * 6.0f); m++; }
    for (int i = 1; i < m; i++) { float y0 = sv_py[i - 1]; for (int xx = (int)sv_px[i - 1]; xx < (int)sv_px[i]; xx++) vg_rect_a(xx, (int)y0, 1, (int)(yb - y0), c, 0.14f); }
    sv_poly(sv_px, sv_py, m, 2.0f, c);
    char t[6] = "OP 1"; t[3] = (char)('1' + o); vg_text(t, x + 6, Y0 + 4, VG_SMALL, lit ? FOAM : DIM, VG_LEFT);
  }
}

/* the envelope's live dot: where the note is on its shape now (the same widths as draw_env_view) */
static void sv_env_dot(const of_prow *row, int l, int X0, int Y0, int W, int H)
{
  float v[EV_N] = { 0.002f, -1.0f, -1.0f, 0.05f, -1.0f, -1.0f, -1.0f }, mx[EV_N] = { 0.002f, 0, 0, 0.05f, 0, 0, 0 };
  for (int k = 0; k < 4; k++) { const of_par *p = &row->p[k]; if (!p->name || !par_shown(p, l)) continue; int c = ev_kind(p->name); if (c < 0) continue; v[c] = par_get(p, l); mx[c] = p->hi; }
  if (v[EV_D] < 0.0f || v[EV_S] < 0.0f || v[EV_LEN] >= 0.0f || v[EV_RING] >= 0.0f) return;   /* (an A-D-S-R) */
  float sum = vd_sqrt(mx[EV_A]) + vd_sqrt(mx[EV_R]) + vd_sqrt(mx[EV_D]);
  float k = (W - 80.0f) / (sum > 0.01f ? sum : 1.0f), xa = X0 + k * vd_sqrt(v[EV_A]), xd = xa + k * vd_sqrt(v[EV_D]), xh = xd + 80.0f, xr = xh + k * vd_sqrt(v[EV_R]);
  if (sv_lane != l || (!sv_held && !sv_off_t)) return;
  float x, lv;
  if (sv_held) {
    float t = sv_secs(sv_on_t);
    if (t < v[EV_A]) { float u = t / v[EV_A]; x = X0 + (xa - X0) * u; lv = u; }
    else if (t < v[EV_A] + v[EV_D] * 1.2f) { float u = (t - v[EV_A]) / (v[EV_D] * 1.2f); x = xa + (xd - xa) * u; lv = v[EV_S] + (1.0f - v[EV_S]) * vd_exp2(-u * 6.0f); }
    else { float u = vd_minf((t - v[EV_A] - v[EV_D] * 1.2f) / 3.0f, 1.0f); x = xd + (xh - xd) * u; lv = v[EV_S]; }
  } else {
    float t = sv_secs(sv_off_t), u = t / (v[EV_R] * 1.2f + 0.01f); if (u > 1.0f) return;
    x = xh + (xr - xh) * u; lv = v[EV_S] * vd_exp2(-u * 6.0f);
  }
  float y = Y0 + H - lv * H;
  vg_circle(x, y, 10.0f, sv_mix(BG, FOAM, 0.25f)); vg_circle(x, y, 6.0f, sv_mix(BG, FOAM, 0.6f)); vg_circle(x, y, 3.5f, FOAM);
}

/* the page's drawing: by what is on it */
static int sv_view(const of_prow *row, int l, int X0, int Y0, int W, int H)
{
  uint32_t col = ROLE_COLOUR[PUB.role[l] % R_COUNT];
  if (ul_for != l) return 0;
  int eng = PUB.engine[l];
  if (eng == E_ANALOG && row->p[0].names == WAVE_N) { sv_osc(l, X0, Y0, W, H, col); return 1; }
  if (eng == E_ANALOG && row->p[0].off == LO(patch.p.an.cutoff)) { const an_patch *p = &UL.patch.p.an; sv_filter(l, X0, Y0, W, H, p->cutoff, p->res, p->drive, col); return 1; }
  if (eng == E_ANALOG && row->p[0].off == LO(patch.p.an.detune)) { sv_char(row, l, X0, Y0, W, H, col); return 1; }
  if (eng == E_FM && row->p[0].names == ALGO_N) { sv_fm(X0, Y0, W, H, col, -1); return 1; }
  if (eng == E_FM && (row->p[0].off == LO(patch.p.fm.ratio[0]) || row->p[0].off == LO(patch.p.fm.level[0]))) { sv_fm(X0, Y0, W, H, col, sv_k >= 0 && sv_k < 4 ? sv_k : 0); return 1; }
  if (eng == E_FM && (row->p[0].off == LO(patch.p.fm.decay[0]) || row->p[0].off == LO(patch.p.fm.sustain[0]))) { sv_fm_envs(X0, Y0, W, H, col); return 1; }
  return 0;
}

static void draw_sound(void)
{
  int l = u_sel, n, env;
  const of_prow *R = ptab(PUB.engine[l], &n, &env);
  lp_title("SOUND", l);
  if (!R) return;
  if (pg_row >= n) pg_row = n - 1;
  { char b[8]; vg_itoa(pg_row + 1, b); int k = (int)strlen(b); b[k++] = '/'; vg_itoa(n, b + k); vg_text(b, 472, 31, VG_BOLD, DIM, VG_RIGHT); }
  if (lt_ok(l)) {                                        /* the map: the sound's parts in order, this page lit */
    int gap = 10, w = (464 - gap * (n - 1)) / n, x = 8;    /* (every part the same width: they always fit) */
    for (int r = 0; r < n; r++) {
      int sel = r == pg_row;
      if (r) vg_tri(x - 8.0f, 56.0f, x - 8.0f, 64.0f, x - 3.0f, 60.0f, sel || r - 1 == pg_row ? TEAL : LINE);
      vg_round(x, 51, w, 18, 9, sel ? TEAL : PANEL2); tz_add(x - 4, 44, w + 8, 26, TZ_SNDPG, r);   /* (TOUCH) */
      of_text_fit(R[r].title, x + w / 2, 53, VG_SMALL, sel ? BG : DIM, VG_CENTER, w - 8);
      x += w + gap;
    }
  }
  /* the pages as tabs (none when the layer's tabs show them) */
  int tw = 472 / n;
  for (int r = 0; r < n && !lt_ok(l); r++) {
    int x = 4 + r * tw, sel = r == pg_row;
    vg_round(x + 1, 48, tw - 2, 20, 4, sel ? TEAL : PANEL2); tz_add(x, 44, tw, 26, TZ_SNDPG, r);   /* (TOUCH) */
    of_text_fit(R[r].title, x + tw / 2, 49, VG_BOLD, sel ? BG : (r == env ? WARN : DIM), VG_CENTER, tw - 6);
  }
  /* the page: four big knobs, over knobs 1-4 */
  vg_round(4, 74, 472, 206, 6, PANEL);
  int envp = env_row(&R[pg_row]);
  if (envp || sv_view(&R[pg_row], l, 12, 80, 456, 90)) {   /* a drawing of the page, the knobs under it */
    if (envp) { draw_env_view(&R[pg_row], l, 14, 92, 452, 74); sv_env_dot(&R[pg_row], l, 14, 92, 452, 74); }
    for (int k = 0; k < 4; k++) {
      const of_par *p = &R[pg_row].p[k];
      int cx = k * 120 + 60;
      if (k) vg_rect(k * 120, 176, 1, 96, LINE);
      if (of_vf_on) vf_encoder(VE_1 + k, k * 120, 172, 120, 108);
      if (!par_shown(p, l)) continue;
      float v = par_get(p, l); int c = envp ? ev_kind(p->name) : -1;
      uint32_t col = c >= 0 ? EV_COL[c] : sv_lit(k) ? FOAM : TEAL;
      char b[20]; par_text(p, v, b);
      vg_text(par_label(p, l), cx, 176, VG_MED, col, VG_CENTER);
      of_text_fit(b, cx, 198, VG_BIG, FOAM, VG_CENTER, 112);
      vg_round(cx - 46, 236, 92, 6, 3, LINE);
      vg_round(cx - 46, 236, 4 + (int)(88 * vd_clamp(par_norm(p, v), 0.0f, 1.0f)), 6, 3, col);
      char kn[8] = "KNOB "; kn[5] = (char)('1' + k); kn[6] = 0;
      vg_text(kn, cx, 252, VG_SMALL, FAINT, VG_CENTER);
    }
  } else
  for (int k = 0; k < 4; k++) {
    const of_par *p = &R[pg_row].p[k];
    int cx = k * 120 + 60;
    if (k) vg_rect(k * 120, 84, 1, 186, LINE);
    if (!par_shown(p, l)) continue;
    float v = par_get(p, l);
    char b[20]; par_text(p, v, b);
    vg_text(par_label(p, l), cx, 84, VG_MED, TEXT2, VG_CENTER);
    big_knob(cx, 156, 38, par_norm(p, v), pg_row == env ? WARN : TEAL);
    vg_text(b, cx, 214, VG_BIG, FOAM, VG_CENTER);
    char kn[8] = "KNOB "; kn[5] = (char)('1' + k); kn[6] = 0;
    vg_text(kn, cx, 252, VG_SMALL, FAINT, VG_CENTER);
  }
  static const char *const F[6] = { "ARP/GATE", "FX", "PRESETS", "RANDOM", "SAVE", "TRACK" };
  if (ps_on) draw_presets(); else fkeys(F, 0);
  if (sv_open) draw_save();
}

/* ---- ARP / GATE ------------------------------------------------------------------------------------------------ */
/* a layer's first ARP or GATE: its settings to start from (else every one of them would be 0) */
static void arp_ui_defaults(int l)
{
  if (ul_for != l || UL.arp_len > 0.0f || UL.gt_len) return;
  static const of_par PAT = { "PAT", LO(gt_pat), PT_U16, UN_NUM, 0.0f, 65535.0f, 0 };
  par_set(&PR_ARP[0].p[0], l, AM_UP); par_set(&PR_ARP[0].p[1], l, AR_16); par_set(&PR_ARP[0].p[2], l, 1.0f); par_set(&PR_ARP[0].p[3], l, 0.6f);
  par_set(&PR_ARP[1].p[0], l, GR_16); par_set(&PR_ARP[1].p[1], l, 1.0f); par_set(&PR_ARP[1].p[2], l, 0.2f); par_set(&PR_ARP[1].p[3], l, 16.0f);
  par_set(&PAT, l, (float)GT_PAT[2]);
}
static int arp_event(const vibe_event *e)
{
  int l = u_sel;
  if (!PUB.role[l]) return 0;
  int noarp = arp_drum_ui(l);
  arp_ui_defaults(l);
  if (e->type == VIBE_EV_BUTTON && e->down && arp_row == 1 && e->id == VB_F4) { gt_cur = (gt_cur + (u_shift ? 15 : 1)) % 16; return 1; }   /* STEP >: the cursor (SHIFT: back) – without pads, 24 Nov */
  if (e->type == VIBE_EV_BUTTON && arp_row == 1 && e->id == VB_F5) {   /* the gate's steps: F5 SET the cursor's (the pads play, 29 Nov) */
    int k = gt_cur;
    if (!e->down || k >= 16) return 1;
    uint16_t pat = (uint16_t)par_get(&(of_par){ "", LO(gt_pat), PT_U16, UN_NUM, 0, 65535, 0 }, l);
    pat ^= (uint16_t)(1u << k);
    of_par pp = { "PAT", LO(gt_pat), PT_U16, UN_NUM, 0.0f, 65535.0f, 0 };
    par_set(&pp, l, (float)pat);
    if (ul_for == l && !UL.gt_on) { of_par on = { "ON", LO(gt_on), PT_U8, UN_NUM, 0, 1, 0 }; par_set(&on, l, 1.0f); }
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { arp_row = wl(e->value > 0 ? 1 : -1) > 0 ? 1 : 0; if (noarp) arp_row = 1; return 1; }
    if (e->id <= VE_4) {
      const of_par *p = &PR_ARP[arp_row].p[e->id];
      if (ml_state == ML_PICK) { ml_pick_par(l, (PTAB_ARP << 8) | (arp_row << 2) | e->id); return 1; }
      par_turn(p, l, e->value, u_shift);
      sv_k = e->id; sv_k_t = vibe_frames();
      return 1;
    }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  of_par aon = { "ARP", LO(arp_on), PT_U8, UN_NUM, 0, 1, 0 }, gon = { "GATE", LO(gt_on), PT_U8, UN_NUM, 0, 1, 0 };
  switch (e->id) {
  case VB_F1:
    if (noarp) { toast("DRUMS, KITS, AUDIO: NO ARP (THE GATE WORKS)"); return 1; }
    par_set(&aon, l, ul_for == l && UL.arp_on ? 0.0f : 1.0f); toast(ul_for == l && UL.arp_on ? "ARP ON" : "ARP OFF"); arp_row = 0; return 1;
  case VB_F2: par_set(&gon, l, ul_for == l && UL.gt_on ? 0.0f : 1.0f); toast(ul_for == l && UL.gt_on ? "GATE ON" : "GATE OFF"); arp_row = 1; return 1;
  case VB_F3: {
    static int pi;
    pi = (pi + 1) % GT_PATS;
    of_par pp = { "PAT", LO(gt_pat), PT_U16, UN_NUM, 0.0f, 65535.0f, 0 };
    par_set(&pp, l, (float)GT_PAT[pi]);
    if (ul_for == l && !UL.gt_on) par_set(&gon, l, 1.0f);
    toast(GT_PAT_NAME[pi]); arp_row = 1; return 1; }
  case VB_DATA_PUSH: if (u_shift) { cue_toggle(); return 1; } return 0;   /* (a push pages; ENTER: on / off – 27 Nov) */
  /* Mk1: F1 ARP, F2 GATE */
  case VB_ENTER: if (noarp) par_set(&gon, l, ul_for == l && UL.gt_on ? 0.0f : 1.0f); else par_set(arp_row ? &gon : &aon, l, ul_for == l && (arp_row ? UL.gt_on : UL.arp_on) ? 0.0f : 1.0f); return 1;
  case VB_F6: u_page = PG_LAYER; return 1;
  default: return 0;
  }
}

/* ARP / GATE: two pages (DATA, or F1 / F2 switch one on and go there), four big knobs each; GATE shows its steps */
static void draw_arp(void)
{
  int l = u_sel;
  lp_title("ARP / GATE", l);
  int ok = ul_for == l, noarp = arp_drum_ui(l);
  static const char *const TAB[2] = { "ARP", "GATE" };
  for (int r = 0; r < 2 && !lt_ok(l); r++) {
    int x = 4 + r * 236, sel = r == arp_row, on = ok && (r ? UL.gt_on : UL.arp_on);
    vg_round(x + 1, 48, 234, 20, 4, sel ? TEAL : PANEL2);
    char b[24]; int n = 0; for (const char *q = TAB[r]; *q; q++) b[n++] = *q;
    const char *st = r == 0 && noarp ? "  -  NOT HERE" : on ? "  ON" : "  OFF"; for (const char *q = st; *q; q++) b[n++] = *q; b[n] = 0;
    vg_text(b, x + 118, 51, VG_BOLD, sel ? BG : on ? TEAL : DIM, VG_CENTER);
  }
  int gate = arp_row == 1, on = ok && (gate ? UL.gt_on : UL.arp_on);
  vg_round(4, 74, 472, 206, 6, PANEL);
  int cy = gate ? 124 : 156, rr = gate ? 28 : 38, vy = gate ? 158 : 214;
  for (int k = 0; k < 4; k++) {
    const of_par *p = &PR_ARP[arp_row].p[k];
    int cx = k * 120 + 60;
    if (k) vg_rect(k * 120, 84, 1, gate ? 96 : 186, LINE);
    float v = ok ? par_get(p, l) : p->lo;
    char b[20]; par_text(p, v, b);
    vg_text(p->name, cx, 80, VG_MED, TEXT2, VG_CENTER);
    big_knob(cx, cy, rr, par_norm(p, v), on ? TEAL : TEAL_D);
    vg_text(b, cx, vy, VG_BIG, on ? FOAM : TEXT2, VG_CENTER);
  }
  if (gate && ok) {                                      /* the steps, as the pads have them; the one playing lit */
    int len = UL.gt_len < 4 ? 16 : UL.gt_len;
    float iv = GR_STEPS[UL.gt_rate % GR_COUNT];
    int now = PUB.step >= 0 ? (int)(PUB.step / iv) % len : -1;
    for (int k = 0; k < 16; k++) {
      int x = 12 + k * 29, y = 196;
      int open = (UL.gt_pat >> k) & 1, in = k < len;
      vg_round(x, y, 25, 54, 4, !in ? WELL : open ? (UL.gt_on ? TEAL : TEAL_D) : LINE);
      if (k == now && UL.gt_on) vg_rect(x, y + 58, 25, 4, FOAM);
      if (k == gt_cur) vg_frame(x - 2, y - 2, 29, 58, 2, WARN);   /* (F4 / F5's step) */
      if (k % 4 == 0) { char t[4]; vg_itoa(k + 1, t); vg_text(t, x + 2, y - 15, VG_SMALL, FAINT, VG_LEFT); }
    }
  }
  if (!gate && noarp) vg_text("DRUMS, KITS, AUDIO: NO ARP - THE GATE WORKS ON EVERY TRACK", 240, 256, VG_SMALL, WARN, VG_CENTER);
  static const char *const F[6] = { "ARP", "GATE", "PATTERN", 0, 0, "TRACK" }, *const FG[6] = { "ARP", "GATE", "PATTERN", "STEP >", "SET", "TRACK" };   /* (lit: on) */
  fkeys(gate ? FG : F, ok ? (UL.arp_on ? 1 : 0) | (UL.gt_on ? 2 : 0) : 0);
}

/* ---- FX: the layer's own pedalboard (LIVE's board page) ----------------------------------------------------------- */
static void open_fx(void)
{
  int l = u_sel;
  if (!PUB.role[l]) return;
  if (PUB.role[l] == R_INPUT) { u_bt = -1; live_open(); u_pick = -1; u_pedal_sel = 0; u_page = PG_LIVE; return; }
  if (ul_for == l) { u_lboard_n[l] = UL.board_n > OF_PEDALS ? OF_PEDALS : UL.board_n; memcpy(u_lboard[l], UL.board, sizeof u_lboard[l]); }
  u_bt = l; u_pedal_sel = 0; u_fx_back = PG_LAYER; u_page = PG_LIVE;
}

/* ---- HOME: every layer's scope, the mixer ----------------------------------------------------------------------- */
/* HOME's second page: the scope of every layer that is there – the empty ones left out, the rest as big as fits */
static void draw_scopes_all(void)
{
  vg_rect(0, 0, 480, 320, BG);
  vg_text("SCOPES", 8, 5, VG_BOLD, TEAL, VG_LEFT);
  vg_text("HOME: THE MIXER", 472, 5, VG_SMALL, DIM, VG_RIGHT);
  int list[OF_LAYERS], n = active_list(list);
  if (!n) { vg_text("NO TRACKS", 240, 150, VG_BIG, FAINT, VG_CENTER); return; }
  /* the grid: one column up to 3 layers, then two, three, four */
  static const uint8_t COLS[OF_LAYERS + 1] = { 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4 };
  int cols = COLS[n], rows = (n + cols - 1) / cols;
  int cw = 480 / cols, ch = 294 / rows;
  uint32_t w = lsc_w;
  lb_live = 64;                                          /* (3 Dec: the engine works out the bars while these are drawn) */
  VIBE_ACQUIRE();
  #define SCB 16                                          /* the bars a cell: 8 bands, one between each two */
  static float sm[OF_LAYERS][SCB], pk[OF_LAYERS][SCB]; static uint8_t pkt[OF_LAYERS][SCB];
  for (int j = 0; j < n; j++) {
    int i = list[j];
    int cx = (j % cols) * cw, cy = 26 + (j / cols) * ch;
    int sel = i == u_sel;
    uint32_t col = PUB.mute[i] ? FAINT : ROLE_COLOUR[PUB.role[i] % R_COUNT];
    uint32_t base = sel ? SELBG : PANEL2;
    /* the cell: a soft fall from its colour into the dark, a border in the track's colour when it is the one picked */
    if (sel) vg_round(cx + 1, cy + 1, cw - 2, ch - 2, 6, sv_mix(col, BG, 0.45f));
    vg_round(cx + 2, cy + 2, cw - 4, ch - 4, 5, base);
    for (int g = 0; g < 6; g++) { int gy = cy + 2 + (ch - 4) * g / 6, gh = (ch - 4) / 6 + 1; vg_rect(cx + 4, gy, cw - 8, gh, sv_mix(base, BG, g * 0.12f)); }
    int top = cy + 22, bot = cy + ch - 8, mid = (top + bot) / 2, amp = (bot - top) / 2;
    int x0 = cx + 8, ww = cw - 16;
    for (int g = 1; g < 4; g++) vg_rect(x0, top + (bot - top) * g / 4, ww, 1, sv_mix(base, LINE, 0.35f));   /* (a fine grid) */
    /* the bars: behind, in the track's colour, soft; a peak that hangs a moment, then falls */
    float bw = (float)ww / SCB;
    for (int k = 0; k < SCB; k++) {
      int b0 = k / 2, b1 = (k + 1) / 2 < LB_N ? (k + 1) / 2 : LB_N - 1;
      float v = (lband[i][b0] + lband[i][b1]) * (0.5f / 255.0f) * 72.0f - 72.0f;   /* dB */
      v = (v + 42.0f) / 42.0f; v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
      v = PUB.mute[i] ? 0.0f : v * vd_sqrt(v);          /* (the top 42 dB, curved: the quiet ones low, the loud ones up) */
      sm[i][k] = v > sm[i][k] ? v : sm[i][k] * 0.86f;
      if (sm[i][k] >= pk[i][k]) { pk[i][k] = sm[i][k]; pkt[i][k] = 18; } else if (pkt[i][k]) pkt[i][k]--; else pk[i][k] -= 0.012f;
      int bx = x0 + (int)(k * bw) + 1, bwi = (int)bw - 2; if (bwi < 1) bwi = 1;
      int hh = (int)(sm[i][k] * (bot - top));
      if (hh > 2) {
        vg_round(bx, bot - hh, bwi, hh, bwi > 6 ? 2 : 1, sv_mix(col, base, 0.78f));
        vg_rect(bx, bot - hh, bwi, hh > 6 ? 3 : 1, sv_mix(col, base, 0.55f));   /* (a lighter top) */
      }
      if (pk[i][k] > 0.03f) vg_rect(bx, bot - (int)(pk[i][k] * (bot - top)) - 2, bwi, 2, sv_mix(col, base, 0.3f));
    }
    /* the wave, over it: a glow, then the line */
    vg_rect(x0, mid, ww, 1, sv_mix(base, LINE, 0.6f));
    int big = ch >= 90;
    for (int pass = 0; pass < (big ? 3 : 2); pass++) {
      int th = big ? (pass == 0 ? 6 : pass == 1 ? 3 : 2) : (pass == 0 ? 3 : 1);
      uint32_t c = pass == 0 ? sv_mix(col, base, 0.82f) : (big && pass == 1) ? sv_mix(col, base, 0.5f) : col;
      int px = 0, py = mid;
      for (int k = 0; k <= ww; k++) {
        int idx = k * (LSC_N - 1) / (ww ? ww : 1);
        int v = lsc[i][(w - LSC_N + idx) % LSC_N];
        int yy = mid - v * amp / 127;
        if (k) vg_line(x0 + px, py, x0 + k, yy, th, c);
        px = k; py = yy;
      }
    }
    /* its name on a small dark plate */
    char b[16]; b[0] = (char)('0' + (i + 1) / 10); b[1] = (char)('0' + (i + 1) % 10); b[2] = ' '; b[3] = 0;
    { int k = 3; for (const char *q = lane_rname(i); *q && k < 12; q++) b[k++] = *q; b[k] = 0; }
    int tw = vg_text_width(b, big ? VG_BOLD : VG_SMALL);
    vg_round(cx + 5, cy + 4, tw + 8, big ? 18 : 14, 4, sv_mix(base, BG, 0.6f));
    vg_rect(cx + 5, cy + 6, 2, big ? 14 : 10, col);
    vg_text(b, cx + 10, cy + 6, big ? VG_BOLD : VG_SMALL, col, VG_LEFT);
    if (PUB.mute[i]) vg_text("M", cx + cw - 10, cy + 6, VG_BOLD, WARN, VG_RIGHT);
  }
  #undef SCB
}

/* HOME's third page: a fader for every layer that is there, across the whole screen. DATA picks a lane, DATA push
 * snaps onto it (drawn wider, DATA is its level), push again: all lanes. Knobs 2-4: pump, energy, width. */
static int mx_focus;                     /* 1: snapped onto the selected lane */

/* the meter: a column of LEDs – green to -12 dB, amber to -3 dB, red above – with a peak that holds a moment and a
 * clip LED on top that stays lit for two seconds */
static float vu_hold[OF_LAYERS] = { [0 ... OF_LAYERS - 1] = -100.0f };   /* (nothing held yet) */
static uint64_t vu_hold_t[OF_LAYERS], vu_clip_t[OF_LAYERS];
static void vu_leds(int i, int x, int y, int w, int h, int focus)
{
  static const uint32_t ON[3] = { 0x35D46A, 0xF2B233, 0xFF3B3B }, OFF[3] = { 0x0F2A18, 0x2E2410, 0x351212 };
  const float DB0 = -48.0f;
  int muted = PUB.mute[i];
  float mv = vd_clamp(PUB.meter[i], 0.0f, 1.0f);
  float db = mv > 0.0f ? of_db(mv) : -100.0f;
  uint64_t now = vibe_frames();
  if (db >= vu_hold[i] || now > vu_hold_t[i]) {
    if (db >= vu_hold[i]) { vu_hold[i] = db; vu_hold_t[i] = now + (uint64_t)(SR * 1.2f); }
    else vu_hold[i] = vd_maxf(db, vu_hold[i] - 1.5f);         /* then it falls */
  }
  if (mv >= 0.98f) vu_clip_t[i] = now + (uint64_t)(SR * 2.0f);
  int clip = now < vu_clip_t[i];
  int ch = focus ? 8 : 6;                                    /* the clip LED */
  vg_round(x, y, w, ch, 2, clip && !muted ? ON[2] : OFF[2]);
  y += ch + 3; h -= ch + 3;
  int n = focus ? 24 : 20, seg = h / n, gap = seg > 5 ? 2 : 1;
  int top = y + h - n * seg;
  for (int k = 0; k < n; k++) {
    float lo = DB0 + (0.0f - DB0) * k / n;                    /* the dB this LED lights at */
    int c = lo >= -3.0f ? 2 : lo >= -12.0f ? 1 : 0;
    int lit = db >= lo, hold = !lit && vu_hold[i] >= lo && vu_hold[i] < lo + (0.0f - DB0) / n;
    uint32_t col = lit || hold ? (muted ? FAINT : ON[c]) : OFF[c];
    int yy = top + (n - 1 - k) * seg;
    vg_rect(x, yy, w, seg - gap, col);
  }
}

static void mx_lane(int i, int x, int w, int focus)
{
  int sel = i == u_sel;
  uint32_t col = ROLE_COLOUR[PUB.role[i] % R_COUNT];
  vg_round(x + 1, 26, w - 2, 254, 4, focus ? SELBG : sel ? SELBG : PANEL2);
  if (sel) vg_rect(x + 1, 26, w - 2, 3, focus ? FOAM : TEAL);
  int cx = x + w / 2;
  char b[16]; b[0] = (char)('0' + (i + 1) / 10); b[1] = (char)('0' + (i + 1) % 10); b[2] = 0;
  vg_text(b, cx, 32, VG_SMALL, sel ? FOAM : DIM, VG_CENTER);
  { const char *nm = lane_rname(i); char r[12]; int k = 0;
    int maxc = w >= 48 ? 8 : 3; while (nm[k] && k < maxc) { r[k] = nm[k]; k++; } r[k] = 0;
    vg_text(r, cx, 47, focus ? VG_BOLD : VG_SMALL, PUB.mute[i] ? FAINT : col, VG_CENTER); }
  /* the fader, its scale (focus), the meter beside it */
  int ty = 68, th = focus ? 150 : 158;
  int fw = focus ? 10 : (w >= 40 ? 6 : 3);
  int fx = cx - (focus ? 30 : w >= 40 ? 10 : 6);
  vg_rect(fx - fw / 2, ty, fw, th, LINE);
  if (focus) {                                           /* dB marks: 0, -6, -12, -24, -48 */
    static const int DB[5] = { 0, -6, -12, -24, -48 };
    for (int k = 0; k < 5; k++) {
      float lv = vd_sqrt(vd_exp2(DB[k] / 6.0206f) / 1.4f);
      int y = ty + th - (int)(vd_clamp(lv, 0.0f, 1.0f) * th);
      vg_rect(fx + 10, y, 8, 1, DIM);
      char t[6]; vg_itoa(DB[k], t); vg_text(t, fx + 22, y - 7, VG_SMALL, DIM, VG_LEFT);
    }
  }
  int mx = focus ? cx + 30 : cx + (w >= 40 ? 6 : 3), mwid = focus ? 16 : w >= 40 ? 10 : 5;
  vu_leds(i, mx, ty, mwid, th, focus);
  int fy = ty + th - (int)(vd_clamp(u_level[i], 0.0f, 1.0f) * th);
  int capw = focus ? 34 : w >= 40 ? 20 : 12;
  vg_round(fx - capw / 2, fy - 5, capw, 10, 2, sel ? FOAM : TEXT2);
  if (focus) vg_rect(fx - capw / 2 + 3, fy, capw - 6, 1, BG);
  /* the level in dB */
  char a[12];
  if (u_level[i] <= 0.001f) { a[0] = '-'; a[1] = 'I'; a[2] = 'N'; a[3] = 'F'; a[4] = 0; }
  else vg_ftoa(of_db(u_level[i] * u_level[i] * 1.4f), focus ? 1 : 0, a);
  if (focus) { int n = (int)strlen(a); a[n++] = ' '; a[n++] = 'd'; a[n++] = 'B'; a[n] = 0; }
  if (focus || w >= 34) vg_text(a, cx, ty + th + 6, focus ? VG_BIG : VG_SMALL, sel ? FOAM : TEXT2, VG_CENTER);
  /* mute, solo */
  int bw = focus ? 60 : (w - 8) / 2 < 26 ? (w - 8) / 2 : 26, by = 256;
  vg_round(cx - bw - 1, by, bw, 18, 3, PUB.mute[i] ? WARN : LINE);
  vg_text("M", cx - bw / 2 - 1, by + 2, VG_SMALL, PUB.mute[i] ? BG : DIM, VG_CENTER);
  vg_round(cx + 1, by, bw, 18, 3, PUB.solo[i] ? TEAL : LINE);
  vg_text("S", cx + 1 + bw / 2, by + 2, VG_SMALL, PUB.solo[i] ? BG : DIM, VG_CENTER);
}

static void lane_db(int li, char *a);   /* (of_ui.h) */
static void draw_mixer(void)
{
  vg_rect(0, 0, 480, 320, BG);
  { static const char *const H[5] = { "MIXER:", "K1 MUTE", "K2 SOLO", "DATA: TRACK", "KNOBS: LEVELS" };   /* spread over the top (the knobs: below) */
    int w[5], sum = 0; for (int i = 0; i < 5; i++) { w[i] = vg_text_width(H[i], VG_BOLD); sum += w[i]; }
    int gap = (464 - sum) / 4, x = 8;                   /* even gaps, edge to edge */
    for (int i = 0; i < 5; i++) { vg_text(H[i], x, 3, VG_BOLD, i ? DIM : TEAL, VG_LEFT); x += w[i] + gap; } }
  int list[OF_LAYERS], n = active_list(list);
  if (!n) { vg_text("NO TRACKS", 240, 150, VG_BIG, FAINT, VG_CENTER); mx_focus = 0; return; }
  int fsel = -1; for (int j = 0; j < n; j++) if (list[j] == u_sel) fsel = j;
  if (fsel < 0) mx_focus = 0;
  if (mx_focus && n > 1) {                               /* the snapped lane wide, the others share the rest */
    int fw = 200, ow = (480 - fw) / (n - 1), x = 0;
    for (int j = 0; j < n; j++) { int w = j == fsel ? fw : ow; if (j == n - 1) w = 480 - x; mx_lane(list[j], x, w, j == fsel); x += w; }
  } else {
    int x = 0;
    for (int j = 0; j < n; j++) { int w = j == n - 1 ? 480 - x : 480 / n; mx_lane(list[j], x, w, mx_focus); x += w; }
  }
  char a[16], c[16], d[16], e4[16];
  int l = u_sel;
  lane_db(l, a);
  vg_itoa((int)(u_pump[l] * 100.0f + 0.5f), c); vg_itoa((int)(u_energy[l] * 100.0f + 0.5f), d); vg_itoa((int)(PUB.width[l] * 100.0f + 0.5f), e4);
  vg_rect(0, 282, 480, 38, PANEL);
  static const char *const K0[4] = { "VOL", "PUMP", "ENERGY", "WIDTH" }, *const KS[4] = { "COMP (ALL)", "", "", "" };
  const char *const *K = u_shift ? KS : K0;
  if (!has_kick()) c[0] = 0;                             /* (6 Dec: no kick, no PUMP) */
  if (u_shift) { vg_itoa((int)(MC_AMT * 100.0f + 0.5f), a); { int k = (int)strlen(a); a[k] = ' '; a[k + 1] = '%'; a[k + 2] = 0; } c[0] = d[0] = e4[0] = 0; }   /* (7 Dec: SHIFT – the bus's COMP, 50 % as always) */
  const char *Vv[4] = { a, c, d, e4 };
  for (int i = 0; i < 4; i++) { int x = i * 120; if (!*Vv[i]) continue; vg_text(K[i], x + 10, 285, VG_SMALL, DIM, VG_LEFT); vg_text(Vv[i], x + 10, 299, VG_BOLD, FOAM, VG_LEFT); }
}

static int mixer_event(const vibe_event *e)
{
  int l = u_sel;
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_DATA_PUSH)) return 1;   /* (no push: DATA picks the lane, knobs 1-4 its VOL, PUMP, ENERGY, WIDTH) */
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_K1 || e->id == VB_K2)) {   /* K1 MUTE, K2 SOLO the lane picked (for a device without pads) */
    if (e->down && PUB.role[l]) {
      if (e->id == VB_K1) { u_mute[l] = !u_mute[l]; cmd_send(C_MUTE, (uint8_t)l, u_mute[l], 0, 0.0f); toast(u_mute[l] ? "MUTED" : "UNMUTED"); }
      else { u_solo[l] = !u_solo[l]; cmd_send(C_SOLO, (uint8_t)l, u_solo[l], 0, 0.0f); toast(u_solo[l] ? "SOLO" : "SOLO OFF"); }
    }
    return 1;
  }
  if (e->type != VIBE_EV_ENCODER) return 0;
  float t = e->value;
  if (e->id == VE_DATA) {
    int list[OF_LAYERS], n = active_list(list), at = 0;
    for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
    at += wl(t > 0 ? 1 : -1); if (at < 0) at = 0; if (at >= n) at = n - 1; if (n) u_sel = list[at];
    return 1;
  }
  if (!PUB.role[l]) return 1;
  if (u_shift && e->id == VE_1) {                       /* (7 Dec) SHIFT + knob 1: COMP, the master bus's glue – the band's, not the track's */
    MC_AMT = vd_clamp(MC_AMT + t * 0.01f, 0.0f, 1.0f); return 1; }
  if (u_shift && e->id >= VE_2 && e->id <= VE_4) return 1;
  if (e->id == VE_1) set_level(l, u_level[l] + t * 0.01f);
  else if (e->id == VE_2) { if (has_kick()) set_pump(l, u_pump[l] + t * 0.01f); }
  else if (e->id == VE_3) set_energy(l, u_energy[l] + t * 0.01f);
  else if (e->id == VE_4) u_width_set(l, t);
  else return 0;
  return 1;
}

#endif
