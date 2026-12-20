/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SOUNDS page (LAYER F6): every sound in one list – built-in, the library's made ones, your own, the
 * pack's – found by MOOD (knob 1), KIND (knob 2), STYLE (knob 3) and the PART it is for (knob 4). DATA walks the list
 * and the layer plays each sound at once (a pack sound loads on DATA push); DATA push keeps it, RETURN puts back the
 * one it had. F1: a random one that fits, F2: every filter off.
 */
#ifndef OF_BROWSE_H
#define OF_BROWSE_H

#define BR_MAX (N_SOUND + PK_N)
static uint16_t br_list[BR_MAX];
static int br_n, br_sel, br_top, br_dirty = 1;
static int br_mood = -1, br_fam = -1, br_style = -1, br_any_part;   /* -1 = ANY */
static int br_was = -1, br_was_kit = -1, br_layer = -1;              /* what the layer had (RETURN) */

/* the pack's tags: its kind, the moods it fits, the parts it suits */
static const uint8_t PK_FAM[PK_N] = { FA_PIANO, FA_PIANO, FA_BRASS, FA_BRASS, FA_BRASS, FA_STRINGS, FA_STRINGS, FA_WIND, FA_WIND,
                                      FA_WIND, FA_PLUCKED, FA_PLUCKED, FA_DRUMS, FA_DRUMS, FA_DRUMS, FA_DRUMS };
static const uint8_t PK_MOODS[PK_N] = {
  MB(MD_BRIGHT) | MB(MD_WARM) | MB(MD_COLD), MB(MD_WARM) | MB(MD_DARK) | MB(MD_DREAMY), MB(MD_BRIGHT) | MB(MD_HARD) | MB(MD_WARM),
  MB(MD_WARM) | MB(MD_DARK), MB(MD_WARM) | MB(MD_DARK) | MB(MD_DREAMY), MB(MD_WARM) | MB(MD_DREAMY) | MB(MD_BRIGHT),
  MB(MD_DARK) | MB(MD_WARM) | MB(MD_DREAMY), MB(MD_BRIGHT) | MB(MD_DREAMY) | MB(MD_COLD), MB(MD_WARM) | MB(MD_DARK),
  MB(MD_WARM) | MB(MD_DARK), MB(MD_DREAMY) | MB(MD_BRIGHT) | MB(MD_COLD), MB(MD_WARM) | MB(MD_DARK),
  MB(MD_BRIGHT) | MB(MD_HARD), MB(MD_HARD) | MB(MD_BRIGHT) | MB(MD_DARK), MB(MD_WARM) | MB(MD_DARK) | MB(MD_DREAMY), MB(MD_WARM) | MB(MD_BRIGHT) };
static uint16_t pk_roles(int i)
{
  switch (PK[i].role) {
  case R_DRUMS: case R_PERC: return RB(R_DRUMS) | RB(R_PERC);
  case R_BASS: return RB(R_BASS);
  case R_LEAD: return RB(R_LEAD) | RB(R_CHORDS) | RB(R_PAD);
  case R_PAD: return RB(R_PAD) | RB(R_CHORDS) | RB(R_LEAD) | RB(R_TEXTURE);
  default: return RB(R_CHORDS) | RB(R_PLUCK) | RB(R_PAD) | RB(R_LEAD);
  }
}

/* a user's sound: tagged from what it is */
static void br_tag_patch(const of_patch *p, int *mood, int *fam)
{
  float cut = 1500.0f;
  switch (p->engine) {
  case E_ANALOG: *fam = p->p.an.wave1 == 1 ? FA_SQUARE : p->p.an.wave1 >= 2 ? FA_SOFT : FA_SAW; cut = p->p.an.cutoff; break;
  case E_FM: *fam = FA_FM; break;
  case E_DRUM: *fam = FA_DRUMS; break;
  case E_PHYS: *fam = pm_nature(p->p.pm.type) ? FA_NATURE : pm_str(p->p.pm.type) ? FA_PLUCKED : p->p.pm.type == PM_SCRATCH ? FA_TAPE : p->p.pm.type == PM_BLOWN ? FA_WIND : FA_MALLET; break;
  case E_WAVE: { static const uint8_t T[8] = { FA_SAW, FA_SQUARE, FA_VOWEL, FA_DIGI, FA_ORGAN, FA_GLASS, FA_SYNC, FA_GROWL }; *fam = T[p->p.wt.table & 7]; cut = p->p.wt.cutoff; break; }
  case E_GRAIN: *fam = FA_CLOUD; break;
  case E_REEL: *fam = FA_TAPE; break;
  default: *fam = FA_SAW; break;
  }
  *mood = cut < 800.0f ? MD_DARK : cut > 2500.0f ? MD_BRIGHT : MD_WARM;
}

/* an entry's tags: moods (a mask), its kind, the parts it suits */
static void br_tags(int e, unsigned *moods, int *fam, uint16_t *roles)
{
  if (e >= N_SOUND) { int k = e - N_SOUND; *moods = PK_MOODS[k]; *fam = PK_FAM[k]; *roles = pk_roles(k); return; }
  int md = MD_WARM;
  if (e < N_PRESET) lib_tag_preset(e, &md, fam);
  else if (e < SND_GEN) br_tag_patch(&US[e - SND_USER].patch, &md, fam);
  else if (e >= SND_DSN) br_tag_patch(snd_patch(e), &md, fam);   /* (the SOUND page's PRESETS: by their patch) */
  else { md = GEN[e - SND_GEN].mood; *fam = GEN[e - SND_GEN].fam; }
  *moods = MB(md); *roles = snd_roles(e);
}
static const char *br_name(int e) { return e >= N_SOUND ? PK[e - N_SOUND].folder : snd_name(e); }

static void br_build(void)
{
  int l = u_sel, role = PUB.role[l];
  int drums = role == R_DRUMS || role == R_PERC;
  br_n = 0;
  for (int e = 0; e < N_SOUND + PK_N; e++) {
    if (e < N_SOUND && (!snd_ok(e) || snd_xmas(e) || (e < N_PRESET && (PRESET[e].roles & RB_INIT)))) continue;   /* (no Christmas sounds) */
    unsigned moods; int fam; uint16_t roles;
    br_tags(e, &moods, &fam, &roles);
    if ((fam == FA_DRUMS) != drums) continue;                      /* drums for drums, notes for notes */
    if (!br_any_part && !(roles & RB(role))) continue;
    if (br_mood >= 0 && !(moods & MB(br_mood))) continue;
    if (br_fam >= 0 && fam != br_fam) continue;
    if (br_style >= 0 && (!(moods & STAG[br_style].moods) || !(STAG[br_style].fams & FB(fam)) || !st_voice_ok(br_style, e))) continue;
    br_list[br_n++] = (uint16_t)e;
  }
  /* where the layer's sound is in it */
  int cur = PUB.kit[l] < KIT_MAX ? -1 : PUB.preset[l];
  br_sel = 0;
  for (int i = 0; i < br_n; i++) if (br_list[i] == cur || (cur < 0 && br_list[i] >= N_SOUND && pk_kit_of(br_list[i] - N_SOUND) == PUB.kit[l])) { br_sel = i; break; }
  br_dirty = 0;
}

static void br_open(void)
{
  int l = u_sel;
  if (!PUB.role[l] || PUB.role[l] >= R_TAKE) { toast("A TAKE, THE INPUT, AUDIO: THEIR SOUND IS NOT A PRESET"); return; }
  br_layer = l; br_was = PUB.preset[l]; br_was_kit = PUB.kit[l] < KIT_MAX ? PUB.kit[l] : -1;
  br_dirty = 1;
  u_page = PG_BROWSE;
}

/* the highlighted one on the layer: a synth sound at once, a pack sound on push */
static void br_try(int push)
{
  if (!br_n) return;
  int e = br_list[br_sel], l = u_sel;
  if (e < N_SOUND) { if (PUB.preset[l] != e || PUB.kit[l] < KIT_MAX) instr_set(l, e); }
  else if (push) pk_request(e - N_SOUND, l, 0);
}

static void br_back(int keep)
{
  int l = br_layer;
  if (!keep && l >= 0 && l == u_sel) {
    if (br_was_kit >= 0) cmd_send(C_KIT_SOUND, (uint8_t)l, (uint8_t)br_was_kit, 0, 0.0f);
    else if (snd_ok(br_was)) instr_set(l, br_was);
  }
  br_layer = -1;
  u_page = PG_LAYER;
}

static int browse_event(const vibe_event *e)
{
  if (br_layer != u_sel) { br_back(1); return 0; }
  if (br_dirty) br_build();
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    switch (e->id) {
    case VE_DATA: {
      int n = br_sel + wl(u_accel(e->value));         /* (the direction once: d times it went forward both ways) */ if (n < 0) n = 0; if (n >= br_n) n = br_n - 1;
      if (n != br_sel && n >= 0) { br_sel = n; br_try(0); }
      return 1; }
    case VE_1: br_mood += d; if (br_mood < -1) br_mood = MD_COUNT - 1; if (br_mood >= MD_COUNT) br_mood = -1; br_dirty = 1; return 1;
    case VE_2: br_fam += d; if (br_fam < -1) br_fam = FA_COUNT - 1; if (br_fam >= FA_COUNT) br_fam = -1; br_dirty = 1; return 1;
    case VE_3: br_style += d; if (br_style == ST_SURPRISE) br_style += d; if (br_style < -1) br_style = ST_COUNT - 1; if (br_style >= ST_COUNT) br_style = -1; br_dirty = 1; return 1;
    case VE_4: br_any_part = !br_any_part; br_dirty = 1; return 1;
    default: return 0;
    }
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_DATA_PUSH: case VB_ENTER:
    if (u_shift && e->id == VB_DATA_PUSH) { cue_toggle(); return 1; }
    br_try(1); br_back(1); return 1;
  case VB_RETURN: br_back(0); return 1;
  case VB_F1:                                             /* a random one that fits */
    if (br_n > 1) { static uint32_t r = 0x51ED27u; r = r * 1664525u + 1013904223u; br_sel = (int)((r >> 8) % (uint32_t)br_n); br_try(0); }
    return 1;
  case VB_F2: br_mood = br_fam = br_style = -1; br_any_part = 0; br_dirty = 1; return 1;
  case VB_F6: br_back(1); return 1;
  default: return 0;
  }
}

static void draw_browse(void)
{
  int l = u_sel;
  if (br_dirty) br_build();
  lp_title("SOUNDS", l);
  { char b[16]; vg_itoa(br_n, b); int n = (int)strlen(b); const char *q = " FOUND"; while (*q) b[n++] = *q++; b[n] = 0;
    vg_text(b, 472, 31, VG_SMALL, DIM, VG_RIGHT); }
  /* the filters, over knobs 1-4 */
  static const char *const FN[4] = { "MOOD", "KIND", "STYLE", "FOR" };
  for (int k = 0; k < 4; k++) {
    int x = k * 120 + 4, on;
    const char *v;
    switch (k) {
    case 0: on = br_mood >= 0; v = on ? MOOD_NAME[br_mood] : "ANY"; break;
    case 1: on = br_fam >= 0; v = on ? FAM_NAME[br_fam] : "ANY"; break;
    case 2: on = br_style >= 0; v = on ? STYLE_NAME[br_style] : "ANY"; break;
    default: on = !br_any_part; v = on ? lane_rname(l) : "ANY PART"; break;
    }
    vg_round(x, 48, 114, 38, 4, on ? TEAL_D : PANEL2);
    vg_text(FN[k], x + 6, 49, VG_SMALL, on ? TEAL : DIM, VG_LEFT);
    of_text_fit(v, x + 6, 65, VG_BOLD, on ? FOAM : TEXT2, VG_LEFT, 104);
  }
  /* the list */
  const int ROWS = 7, rh = 27, y0 = 92;
  vg_round(4, y0 - 2, 472, ROWS * rh + 4, 4, PANEL);
  if (!br_n) { vg_text("NOTHING FITS: TURN A KNOB BACK, OR F2", 240, y0 + 80, VG_MED, DIM, VG_CENTER); }
  if (br_sel < br_top) br_top = br_sel;
  if (br_sel >= br_top + ROWS) br_top = br_sel - ROWS + 1;
  if (br_top > br_n - ROWS) br_top = br_n - ROWS < 0 ? 0 : br_n - ROWS;
  for (int r = 0; r < ROWS && br_top + r < br_n; r++) {
    int i = br_top + r, e = br_list[i], y = y0 + r * rh, sel = i == br_sel;
    if (sel) { vg_rect(6, y, 466, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    unsigned moods; int fam; uint16_t roles;
    br_tags(e, &moods, &fam, &roles);
    int pack = e >= N_SOUND, user = e >= SND_USER && e < SND_GEN;
    vg_text(br_name(e), 16, y + 2, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    char t[40]; int n = 0;
    const char *src = pack ? (pk_state == 1 ? "PACK  " : "PACK (NOT FOUND)  ") : user ? "YOURS  " : "";
    for (const char *q = src; *q; q++) t[n++] = *q;
    for (const char *q = FAM_NAME[fam]; *q && n < 38; q++) t[n++] = *q;
    t[n] = 0;
    vg_text(t, 464, y + 5, VG_SMALL, pack ? (pk_state == 1 ? WARN : FAINT) : user ? TEAL : DIM, VG_RIGHT);
  }
  if (br_n > ROWS) { int H = ROWS * rh; vg_rect(476, y0, 2, H, LINE); vg_rect(476, y0 + H * br_top / br_n, 2, H * ROWS / br_n < 6 ? 6 : H * ROWS / br_n, TEAL); }
  static const char *const F[6] = { "RANDOM", "ALL", 0, 0, 0, "KEEP" };
  fkeys(F, 0);
}

#endif
