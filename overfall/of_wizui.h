/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – STEP BY STEP: a groove set up step by step. STYLE -> TEMPO & KEY -> LAYERS (parts and sounds) -> CHORDS
 * -> DONE (build it). Every step starts filled in from the style: DATA push or F6 goes on, F5 goes back, RETURN leaves.
 * (25 Nov: templates of your own are gone – a "tmpl" file left on the device is not read.)
 */
#ifndef OF_WIZUI_H
#define OF_WIZUI_H
static void ch_name_in(int deg, int seventh, int root, int scale, char *out);   /* (of_ui.h) */

enum { WZ_STYLE, WZ_TEMPO, WZ_FORM, WZ_LAYERS, WZ_CHORDS, WZ_DONE, WZ_N };
static const char *const WZ_TAB[WZ_N] = { "STYLE", "TEMPO", "FORM", "TRACKS", "CHORDS", "DONE" };
static of_tmpl WZ;
static uint16_t wz_alt[TP_LAYERS];       /* a pack sound's stand-in when the pack is not there */
static int wz_step, wz_sel, wz_top, wz_row, wz_sec, wz_bar, wz_style_sel;
static uint64_t wz_armed;


/* a sound by its name: built-in, the library's, or "@NAME" the pack's */
static uint16_t wz_find(const char *nm)
{
  if (!nm) return TP_NONE;
  if (nm[0] == '@') {
    for (int k = 0; k < PK_N; k++) { const char *a = PK[k].folder, *b = nm + 1; while (*a && *a == *b) { a++; b++; } if (!*a && !*b) return (uint16_t)(TP_PACK | k); }
    return TP_NONE;
  }
  for (int i = 0; i < N_SOUND; i++) {
    if (!snd_ok(i)) continue;
    const char *a = snd_name(i), *b = nm; while (*a && *a == *b) { a++; b++; }
    if (!*a && !*b) return (uint16_t)i;
  }
  return TP_NONE;
}
/* (15 Dec) EPIC SCORE and SCI-FI: no choir and no voices – soft, wide instruments only */
static int st_voice_ok(int style, int k)
{
  if (style != ST_SCORE && style != ST_SCIFI) return 1;
  static const char *const NO[5] = { "CHOIR", "VOX", "VOICE", "AAH", "OOH" };
  const char *nm = snd_name(k);
  for (int w = 0; w < 5; w++) for (const char *p = nm; *p; p++) { const char *a = p, *b = NO[w]; while (*b && *a == *b) { a++; b++; } if (!*b) return 0; }
  return 1;
}
static const char *wz_snd_name(uint16_t c) { return c == TP_NONE ? "ANY" : (c & TP_PACK) ? PK[(c & 0xFF) % PK_N].folder : snd_name(c); }

static uint32_t wz_rng = 0x2545F491u;
static float wz_warm(int k);
static int wz_ri(int n) { wz_rng = wz_rng * 1664525u + 1013904223u; return n > 0 ? (int)((wz_rng >> 8) % (uint32_t)n) : 0; }

static void wz_form(int form)
{
  WZ.form = (uint8_t)form; WZ.nsec = 0;
  if (form == FORM_LOOP || form == FORM_AUTO || form >= FORM_CUSTOM) return;
  for (int i = 0; i < FORM_MAX && FORMS[form][i].bars; i++) { WZ.sec_type[i] = FORMS[form][i].t; WZ.sec_len[i] = FORMS[form][i].bars; WZ.nsec++; }
}
static void wz_roll(void)
{
  int L = WZ.plen == 8 || WZ.plen == 16 ? WZ.plen : 4;
  uint32_t r = (uint32_t)vibe_frames() * 2654435761u ^ (uint32_t)wz_ri(1 << 30);
  for (int i = 0; i < L; i += 4) prog_roll(&r, &WZ.prog[i], i ? &WZ.prog[i - 4] : 0, 0, 0);   /* (the wizard's: the scale's own; the style adds its colour) */
}

/* the list's row -> the style: the styles in order, SURPRISE ME last (it keeps its number, 15, in sessions) */
/* the STYLE list's order (27 Dec): by kind – the styles keep their numbers (sessions, templates), only the list
   shows them grouped; SURPRISE ME last */
static const uint8_t WZ_ORDER[ST_COUNT] = {
  ST_HOUSE, ST_TECHHOUSE, ST_DEEP, ST_DISCO, ST_EURO, ST_TRANCE, ST_MELODIC, ST_AMBIENT, ST_OLDSKOOL, ST_DNB, ST_TRAP,   /* DANCE */
  ST_80S, ST_SYNTHWAVE, ST_COSMIC, ST_LOFI, ST_DOWNTEMPO,                                                         /* SYNTH & POP */
  ST_SLOWHAND, ST_NUMETAL, ST_NUBALLAD,                                                                          /* ROCK */
  ST_JAZZ, ST_LOUNGE, ST_BIGBAND, ST_LATIN, ST_BOSSA,                                                            /* JAZZ & LATIN */
  ST_CHAMBER, ST_FANFARE, ST_SCORE, ST_SCIFI, ST_CALM, ST_GLASS,                                                 /* CINEMATIC & CALM */
  ST_SURPRISE };
static const uint8_t WZ_GSTART[5] = { 0, 11, 16, 19, 24 };   /* where each kind starts in WZ_ORDER */
static const char *const WZ_GNAME[5] = { "DANCE", "SYNTH & POP", "ROCK", "JAZZ & LATIN", "CINEMATIC & CALM" };
static int wz_group(int i) { int g = 0; while (g < 4 && i >= WZ_GSTART[g + 1]) g++; return g; }
static int wz_disp(int i) { return i >= 0 && i < ST_COUNT ? WZ_ORDER[i] : ST_SURPRISE; }
/* the draft from a style (ST_SURPRISE – everything rolled) */
static void wz_from_style(int st)
{
  memset(&WZ, 0, sizeof WZ);
  for (int i = 0; i < TP_LAYERS; i++) { WZ.snd[i] = TP_NONE; wz_alt[i] = TP_NONE; }
  wz_rng ^= (uint32_t)vibe_frames();
  WZ.style = (uint8_t)st; WZ.key = -1; WZ.plen = 4;
  if (st_real(st)) {
    const of_sty *s = &STY[st];
    WZ.bpm = (float)(int)(s->bpm + 0.5f); WZ.swing = s->swing; WZ.scale = s->scales[wz_ri(3)]; WZ.sevenths = s->sevenths; WZ.keychg = s->keychg;
    WZ.dstyle = s->dstyle; WZ.bstyle = s->bstyle;
    WZ.energy = s->energy; WZ.density = s->density; WZ.complexity = s->complexity; WZ.bright = s->bright;
    wz_form(s->form);
    for (int i = 0; i < 7 && s->lay[i].role; i++) {
      WZ.role[WZ.nl] = s->lay[i].role; WZ.snd[WZ.nl] = wz_find(s->lay[i].snd); wz_alt[WZ.nl] = wz_find(s->lay[i].alt);
      WZ.nl++;
    }
  } else {                                               /* SURPRISE */
    static const uint8_t SC[6] = { S_IONIAN, S_DORIAN, S_AEOLIAN, S_MIXOLYDIAN, S_PHRYGIAN, S_LYDIAN };
    WZ.bpm = (float)(80 + wz_ri(60)); WZ.swing = wz_ri(3) ? 0.0f : 0.25f; WZ.scale = SC[wz_ri(6)]; WZ.sevenths = (uint8_t)wz_ri(2);
    WZ.energy = 0.3f + wz_ri(50) / 100.0f; WZ.density = 0.3f + wz_ri(45) / 100.0f; WZ.complexity = 0.25f + wz_ri(50) / 100.0f; WZ.bright = 0.35f + wz_ri(35) / 100.0f;
    WZ.dstyle = (uint8_t)wz_ri(8); WZ.bstyle = (uint8_t)wz_ri(7);
    wz_form(FORM_POP + wz_ri(5));
    static const uint8_t RL[6] = { R_DRUMS, R_BASS, R_CHORDS, R_PAD, R_LEAD, R_PLUCK };
    for (int i = 0; i < 6; i++) if (i < 2 || wz_ri(10) < 7) {
      int role = RL[i], c[N_SOUND], n = 0;
      for (int k = 0; k < N_SOUND; k++) if (snd_ok(k) && (snd_roles(k) & RB(role)) && !(snd_roles(k) & RB_DESIGN) && !(k < N_PRESET && (PRESET[k].roles & (RB_INIT | RB_STYLE)))) c[n++] = k;
      int pk = n ? c[0] : -1;                             /* (warm ones far more likely – 3 Dec) */
      if (n) { float tot = 0.0f; for (int k = 0; k < n; k++) tot += wz_warm(c[k]); float x = tot * (float)wz_ri(10000) / 10000.0f;
        for (int k = 0; k < n; k++) { x -= wz_warm(c[k]); if (x <= 0.0f) { pk = c[k]; break; } } }
      WZ.role[WZ.nl] = (uint8_t)role; WZ.snd[WZ.nl] = pk >= 0 ? (uint16_t)pk : TP_NONE; WZ.nl++;
    }
  }
  wz_roll();
}

static void wz_open(void)
{
  wz_step = WZ_STYLE; wz_armed = 0; wz_row = 0; wz_sec = 0; wz_bar = 0;
  if (!WZ.nl) wz_from_style(wz_style_sel < ST_COUNT ? wz_disp(wz_style_sel) : 0);
  u_page = PG_WIZ;
}

/* the entries on STYLE: the styles, then SURPRISE */
static int wz_style_n(void) { return ST_COUNT; }
static void wz_pick_style(int i)
{
  wz_style_sel = i;
  wz_from_style(wz_disp(i));
}

/* the sounds a part can have, in the order the SOUNDS page has them: pack, then the style's, then the rest */
/* (3 Dec) warm before harsh: a preset by its name (snd_warmth), a library sound by its mood and family */
static float wz_warm(int k)
{
  if (k < N_PRESET) return snd_warmth(k);
  unsigned m; int f; uint16_t r; br_tags(k, &m, &f, &r);
  if ((m & (MB(MD_BRIGHT) | MB(MD_HARD))) || f == FA_VOWEL || f == FA_DIGI || f == FA_SYNC || f == FA_GROWL) return 0.15f;
  if (m & (MB(MD_WARM) | MB(MD_DREAMY) | MB(MD_DARK))) return 6.0f;
  return 1.0f;
}
static int wz_snd_step(int role, uint16_t cur, int d)
{
  int drums = role == R_DRUMS || role == R_PERC;
  static uint16_t L[N_SOUND + PK_N]; int n = 0, at = -1;
  for (int k = 0; k < PK_N; k++) if ((pk_roles(k) & RB(role)) && ((PK[k].multi == 0) == drums)) L[n++] = (uint16_t)(TP_PACK | k);
  for (int pass = 0; pass < 2; pass++)
    for (int k = 0; k < N_SOUND; k++) {
      if (!snd_ok(k) || snd_xmas(k) || !(snd_roles(k) & RB(role)) || (k < N_PRESET && (PRESET[k].roles & RB_INIT)) || !st_voice_ok(WZ.style, k)) continue;
      if ((snd_patch(k)->engine == E_DRUM) != drums) continue;
      int fits = 1;
      if (st_real(WZ.style)) { unsigned m; int f; uint16_t r; br_tags(k, &m, &f, &r); fits = (m & STAG[WZ.style].moods) && (STAG[WZ.style].fams & FB(f)); }
      if (fits == !pass) L[n++] = (uint16_t)k;
    }
  if (!n) return cur;
  { int p0 = 0; while (p0 < n && (L[p0] & TP_PACK)) p0++;  /* (3 Dec) the sounds: warm first, harsh last (the packs before them) */
    int nf = 0; for (int i = p0; i < n; i++) { unsigned m; int f; uint16_t r; int fit = 1;
      if (st_real(WZ.style)) { br_tags(L[i], &m, &f, &r); fit = (m & STAG[WZ.style].moods) && (STAG[WZ.style].fams & FB(f)); }
      if (fit) nf = i + 1; }                              /* (the style's own sounds first, as before; within them by warmth) */
    for (int seg = 0; seg < 2; seg++) {
      int a0 = seg ? (nf > p0 ? nf : p0) : p0, a1 = seg ? n : (nf > p0 ? nf : p0);
      for (int i = a0 + 1; i < a1; i++) { uint16_t v = L[i]; float w = wz_warm(v); int j = i - 1; while (j >= a0 && wz_warm(L[j]) < w) { L[j + 1] = L[j]; j--; } L[j + 1] = v; }
    }
    if (cur == TP_NONE && d == 0) {                       /* a new track's sound: picked, warm ones far more likely */
      int a1 = nf > p0 ? nf : n; float tot = 0.0f; for (int i = p0; i < a1; i++) tot += wz_warm(L[i]);
      if (tot > 0.0f) { uint32_t rr = (uint32_t)vibe_frames() * 2654435761u + (uint32_t)role * 40503u; float x = of_rf(&rr) * tot;
        for (int i = p0; i < a1; i++) { x -= wz_warm(L[i]); if (x <= 0.0f) return L[i]; } }
    }
  }
  for (int i = 0; i < n; i++) if (L[i] == cur) at = i;
  at = at < 0 ? 0 : (at + d + n) % n;
  return L[at];
}

static void wz_build(void);
static void wz_build_go(int a) { (void)a; wz_build(); }
static uint8_t wz_keep_pats;             /* the demo's maker (of_mkdemo.h): part after part into one groove – no saving first, no clean-up */
static void wz_build(void)
{
  if (!wz_keep_pats) {
    if (gs_hold(wz_build_go, 0)) return;                 /* (the groove you had: saved first – 24 Nov: it was written over) */
    ss_cur = -1; gs_from_x = 0; gs_demo = 0; ui_groove_clean();   /* a new song: its own place at its first save (and THE DEMO's lock off) */
  }
  of_tmpl t = WZ;
  /* a pack sound without the pack: its stand-in, else the composer's pick */
  for (int i = 0; i < t.nl; i++) if (t.snd[i] != TP_NONE && (t.snd[i] & TP_PACK) && pk_state != 1) t.snd[i] = wz_alt[i];
  memcpy((void *)&TPL, &t, sizeof t);
  VIBE_RELEASE();
  uint64_t f = vibe_frames();
  cmd_send(C_TMPL, 0, (uint8_t)(f >> 3), (uint8_t)(f >> 11), wz_keep_pats ? 1.0f : 0.0f);   /* (f 1: the demo's maker – the patterns stay) */
  if (t.bpm > 0.0f) cmd_send(C_TEMPO, 0, 0, 0, t.bpm);
  /* the pack's sounds onto their layers, one after the other, once the layers are there */
  for (int i = 0; i < t.nl && i < OF_LAYERS; i++) if (t.snd[i] != TP_NONE && (t.snd[i] & TP_PACK)) pk_queue((t.snd[i] & 0xFF) % PK_N, i);
  u_sel = 0;
  toast("A NEW GROOVE");
  cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f); PUB.composer = CM_HOLDS;   /* (EVOLVE off: it stays as you hear it, F5 lets it vary) */
  if (!wz_keep_pats) {                                   /* STEP BY STEP (25 Nov): always a whole song – the style's form on an ARC, intro to outro */
    int sf = t.style < ST_COUNT ? STY[t.style].form : FORM_AUTO;
    cmd_send(C_ARC, 0, 0, 0, (float)(sf == FORM_LOOP ? FORM_AUTO : sf)); PUB.composer = CM_EVOLVES;
    toast("A WHOLE SONG, INTRO TO OUTRO: ITS ARC ON THE GROOVE TRACK");
  }
  u_gname_pend = 0;
  go_home();
  nm_open_after(t.style);                                /* its name now, the style's proposed (24 Nov: it was asked before the style) */
}

static int wiz_event(const vibe_event *e)
{
  int d = 0;
  if (e->type == VIBE_EV_ENCODER) d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
  /* the keys (25 Nov): the page's own from F1 on, BACK on F5, NEXT / BUILD on F6 – read here as the old places they were written for */
  vibe_event ev;
  if (e->type == VIBE_EV_BUTTON && e->id >= VB_F1 && e->id <= VB_F5) {
    int to = e->id == VB_F5 ? VB_F1 : e->id == VB_F1 ? (wz_step == WZ_TEMPO ? VB_F2 : VB_F3) : e->id == VB_F2 && wz_step != WZ_TEMPO ? VB_F4
           : -1;
    if (to < 0) return 1;
    ev = *e; ev.id = to; e = &ev;
  }
  int push = e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH);
  if (e->type == VIBE_EV_BUTTON && e->down) {
    if (e->id == VB_F1) {                               /* BACK (F5); on STYLE, the first: out, as RETURN (27 Dec – it did nothing) */
      if (wz_step == 0) { if (u_from_start) { u_from_start = 0; u_page = PG_START; } else u_page = PG_MENU; return 1; }
      wz_step--; if (wz_step == WZ_FORM) wz_step--; wz_armed = 0; return 1; }   /* (FORM: gone – a groove is a loop) */
    if (e->id == VB_F6 || (push && wz_step != WZ_DONE)) {
      if (wz_step == WZ_DONE) goto build;
      wz_step++; if (wz_step == WZ_FORM) wz_step++; wz_armed = 0; return 1;
    }
  }
  switch (wz_step) {
  case WZ_STYLE:
    if (e->type == VIBE_EV_ENCODER && (e->id == VE_DATA || e->id == VE_1) && d) {
      int n = wz_style_n(), i = wz_style_sel + (e->id == VE_DATA ? wl(d) : d); if (i < 0) i = 0; if (i >= n) i = n - 1;
      wz_pick_style(i); return 1;
    }
    return 0;
  case WZ_TEMPO:
    if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_F2) { WZ.meter = (uint8_t)((WZ.meter + (u_shift ? MT_COUNT - 1 : 1)) % MT_COUNT); toast(MT_WHAT[WZ.meter]); return 1; }   /* METER */
    if (e->type != VIBE_EV_ENCODER || !d) return 0;
    if (e->id == VE_1 || e->id == VE_DATA) { WZ.bpm = vd_clamp((float)(int)(WZ.bpm + 0.5f) + d, 40.0f, 240.0f); return 1; }
    if (e->id == VE_2) { int k = WZ.key + d; if (k < -1) k = 11; if (k > 11) k = -1; WZ.key = (int8_t)k; return 1; }
    if (e->id == VE_3) { WZ.scale = (uint8_t)scale_step(WZ.scale, d); return 1; }   /* (major, minor, then the rest) */
    if (e->id == VE_4) { WZ.swing = vd_clamp(WZ.swing + d * 0.01f, 0.0f, 0.8f); return 1; }
    return 0;
  case WZ_FORM:
    if (e->type == VIBE_EV_ENCODER && d) {
      if (e->id == VE_1) {                               /* a ready form: LOOP, POP, CLUB, HIP HOP, AMBIENT, JAM */
        static const uint8_t FS[6] = { FORM_LOOP, FORM_POP, FORM_CLUB, FORM_HIPHOP, FORM_AMBIENT, FORM_JAM };
        int at = 0; for (int i = 0; i < 6; i++) if (FS[i] == WZ.form) at = i;
        at = (at + d + 6) % 6; wz_form(FS[at]); wz_sec = 0; return 1;
      }
      if (e->id == VE_DATA) { if (WZ.nsec) { wz_sec += d; if (wz_sec < 0) wz_sec = 0; if (wz_sec >= WZ.nsec) wz_sec = WZ.nsec - 1; } return 1; }
      if (!WZ.nsec) return 1;
      if (e->id == VE_2) { WZ.sec_type[wz_sec] = (uint8_t)((WZ.sec_type[wz_sec] + d + SC_COUNT) % SC_COUNT); WZ.form = FORM_CUSTOM; return 1; }
      if (e->id == VE_3) { static const uint8_t BL[7] = { 2, 4, 8, 12, 16, 24, 32 }; int at = 2; for (int i = 0; i < 7; i++) if (BL[i] == WZ.sec_len[wz_sec]) at = i;
                           at += d; if (at < 0) at = 0; if (at > 6) at = 6; WZ.sec_len[wz_sec] = BL[at]; WZ.form = FORM_CUSTOM; return 1; }
      if (e->id == VE_4) { WZ.keychg = !WZ.keychg; return 1; }
      return 0;
    }
    if (e->type == VIBE_EV_BUTTON && e->down) {
      if (e->id == VB_F3) {                              /* INSERT: a copy of the section after it */
        if (!WZ.nsec) { WZ.nsec = 1; WZ.sec_type[0] = SC_VERSE; WZ.sec_len[0] = 8; WZ.form = FORM_CUSTOM; wz_sec = 0; return 1; }
        if (WZ.nsec >= 16) { toast("16 SECTIONS AT MOST"); return 1; }
        for (int i = WZ.nsec; i > wz_sec + 1; i--) { WZ.sec_type[i] = WZ.sec_type[i - 1]; WZ.sec_len[i] = WZ.sec_len[i - 1]; }
        WZ.sec_type[wz_sec + 1] = WZ.sec_type[wz_sec]; WZ.sec_len[wz_sec + 1] = WZ.sec_len[wz_sec]; WZ.nsec++; wz_sec++; WZ.form = FORM_CUSTOM;
        return 1;
      }
      if (e->id == VB_F4 && WZ.nsec) {                   /* DELETE */
        for (int i = wz_sec; i < WZ.nsec - 1; i++) { WZ.sec_type[i] = WZ.sec_type[i + 1]; WZ.sec_len[i] = WZ.sec_len[i + 1]; }
        WZ.nsec--; if (wz_sec >= WZ.nsec && wz_sec) wz_sec--; WZ.form = WZ.nsec ? FORM_CUSTOM : FORM_LOOP;
        return 1;
      }
    }
    return 0;
  case WZ_LAYERS:
    if (e->type == VIBE_EV_ENCODER && d) {
      if (e->id == VE_DATA) { if (WZ.nl) { wz_row += wl(d); if (wz_row < 0) wz_row = 0; if (wz_row >= WZ.nl) wz_row = WZ.nl - 1; } return 1; }
      if (e->id == VE_3) { WZ.dstyle = (uint8_t)((WZ.dstyle + d + DS_COUNT) % DS_COUNT); return 1; }   /* the beat */
      if (e->id == VE_4) { WZ.bstyle = (uint8_t)((WZ.bstyle + d + BS_COUNT) % BS_COUNT); return 1; }   /* the bass line */
      if (!WZ.nl) return 1;
      if (e->id == VE_1) { int r = WZ.role[wz_row] + d; if (r < R_DRUMS) r = R_TEXTURE; if (r > R_TEXTURE) r = R_DRUMS; WZ.role[wz_row] = (uint8_t)r; WZ.snd[wz_row] = wz_snd_step(r, TP_NONE, 0); wz_alt[wz_row] = TP_NONE; return 1; }
      if (e->id == VE_2) { WZ.snd[wz_row] = wz_snd_step(WZ.role[wz_row], WZ.snd[wz_row], d); wz_alt[wz_row] = TP_NONE; return 1; }
      return 0;
    }
    if (e->type == VIBE_EV_BUTTON && e->down) {
      if (e->id == VB_F3) {                              /* ADD a part */
        if (WZ.nl >= TP_LAYERS) { toast("12 PARTS AT MOST HERE (ADD MORE LATER)"); return 1; }
        WZ.role[WZ.nl] = R_PAD; WZ.snd[WZ.nl] = wz_snd_step(R_PAD, TP_NONE, 0); wz_alt[WZ.nl] = TP_NONE; wz_row = WZ.nl++; return 1;
      }
      if (e->id == VB_F4 && WZ.nl) {                     /* REMOVE it */
        for (int i = wz_row; i < WZ.nl - 1; i++) { WZ.role[i] = WZ.role[i + 1]; WZ.snd[i] = WZ.snd[i + 1]; wz_alt[i] = wz_alt[i + 1]; }
        WZ.nl--; if (wz_row >= WZ.nl && wz_row) wz_row--; return 1;
      }
    }
    return 0;
  case WZ_CHORDS: {
    int L = WZ.plen == 8 || WZ.plen == 16 ? WZ.plen : 4;
    if (e->type == VIBE_EV_ENCODER && d) {
      if (e->id == VE_DATA) { wz_bar += d; if (wz_bar < 0) wz_bar = 0; if (wz_bar >= L) wz_bar = L - 1; return 1; }
      if (e->id == VE_1) { int n = L == 4 ? (d > 0 ? 8 : 4) : L == 8 ? (d > 0 ? 16 : 4) : (d > 0 ? 16 : 8);
                           for (int i = L; i < n; i++) WZ.prog[i] = WZ.prog[i % L]; WZ.plen = (uint8_t)n; if (wz_bar >= n) wz_bar = n - 1; return 1; }
      if (e->id == VE_2) { WZ.prog[wz_bar] = (uint8_t)((WZ.prog[wz_bar] + d + 7) % 7); WZ.pmode = 1; return 1; }
      if (e->id == VE_3) { int v = WZ.sevenths + d; if (v < 0) v = 0; if (v >= CH_LV_N) v = CH_LV_N - 1; WZ.sevenths = (uint8_t)v; return 1; }   /* CHORDS: as the KEY page's (2 Dec) */
      if (e->id == VE_4) { WZ.pmode = !WZ.pmode; return 1; }
      return 0;
    }
    if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_F1) { wz_roll(); return 1; }   /* NEW (2 Dec: on F1, as its label – it was F3) */
    return 0; }
  case WZ_DONE:
    if (push) {
    build:
      if (wz_armed && vibe_frames() < wz_armed) { wz_armed = 0; wz_build(); return 1; }
      wz_armed = vibe_frames() + (uint64_t)(SR * 4.0f);
      toast("PUSH AGAIN: THIS REPLACES THE GROOVE");
      return 1;
    }
    return 0;
  }
  return 0;
}

/* ---- drawing ---------------------------------------------------------------------------------------------------- */
static int wz_kw = 120;                  /* a knob's column (the GROOVE's TEMPO tab: narrower, the meters beside) */
static void wz_knob(int k, const char *name, const char *val, float v, int hl)
{
  int cx = k * wz_kw + wz_kw / 2;
  kn_mark(k, name);
  if (k) vg_rect(k * wz_kw, 84, 1, 186, LINE);
  of_text_fit(name, cx, 82, VG_MED, TEXT2, VG_CENTER, wz_kw - 6);
  big_knob(cx, 150, 36, v, hl ? WARN : TEAL);
  of_text_fit(val, cx, 200, VG_BIG, FOAM, VG_CENTER, wz_kw - 6);
  char kn[8] = "KNOB "; kn[5] = (char)('1' + k); kn[6] = 0;
  vg_text(kn, cx, 246, VG_SMALL, FAINT, VG_CENTER);
}

static const char *wz_style_label(int i)
{
  return STYLE_NAME[wz_disp(i)];
}

static int wz_total_bars(void) { int b = 0; for (int i = 0; i < WZ.nsec; i++) b += WZ.sec_len[i]; return b; }

static void draw_wiz(void)
{
  vg_text("NEW GROOVE", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit(wz_step == WZ_DONE ? "PUSH TWICE: BUILD IT" : "PUSH / F6: NEXT  F5: BACK  RETURN: LEAVE", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 340);
  int tw = 472 / (WZ_N - 1);
  for (int i = 0, j = 0; i < WZ_N; i++) {
    if (i == WZ_FORM) continue;                          /* (no FORM step: every groove is a loop) */
    int x = 4 + j * tw, sel = i == wz_step;
    vg_round(x + 1, 48, tw - 2, 22, 4, sel ? TEAL : i < wz_step ? TEAL_D : PANEL2);
    char b[12]; b[0] = (char)('1' + j); b[1] = ' '; j++; int n = 2; for (const char *q = WZ_TAB[i]; *q; q++) b[n++] = *q; b[n] = 0;
    of_text_fit(b, x + tw / 2, 50, VG_BOLD, sel ? BG : i < wz_step ? FOAM : DIM, VG_CENTER, tw - 6);
  }
  vg_round(4, 74, 472, 206, 6, PANEL);
  char b[48];
  switch (wz_step) {
  case WZ_STYLE: {
    const int ROWS = 7, rh = 28, y0 = 78;
    int n = wz_style_n();
    if (wz_style_sel < wz_top) wz_top = wz_style_sel;
    if (wz_style_sel >= wz_top + ROWS) wz_top = wz_style_sel - ROWS + 1;
    for (int r = 0; r < ROWS && wz_top + r < n; r++) {
      int i = wz_top + r, y = y0 + r * rh, sel = i == wz_style_sel;
      if (sel) { vg_rect(6, y, 466, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
      vg_text(wz_style_label(i), 16, y + 2, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
      const char *what = "";
      char w[40];
      if (i < ST_COUNT && st_real(wz_disp(i))) {
        const of_sty *sy = &STY[wz_disp(i)];
        int k = 0; for (const char *g = WZ_GNAME[wz_group(i)]; *g; g++) w[k++] = *g;   /* its kind, then its tempo */
        w[k++] = ' '; w[k++] = '-'; w[k++] = ' ';
        vg_itoa((int)sy->bpm, w + k); k = (int)strlen(w);
        const char *q = " BPM"; while (*q) w[k++] = *q++;   /* (no FORM: every groove is a loop now) */
        w[k] = 0; what = w;
        if (r > 0 && i < ST_COUNT - 1 && wz_group(i) != wz_group(i - 1)) vg_rect(16, y - 1, 448, 1, TEAL_D);   /* (a new kind: a line) */
      } else if (i == ST_COUNT - 1) what = "EVERYTHING ROLLED";
      vg_text(what, 464, y + 5, VG_SMALL, DIM, VG_RIGHT);
    }
    if (n > ROWS) { int H = ROWS * rh; vg_rect(476, y0, 2, H, LINE); vg_rect(476, y0 + H * wz_top / n, 2, H * ROWS / n, TEAL); }
    static const char *const F[6] = { 0, 0, 0, 0, "BACK", "NEXT" };
    fkeys(F, 0);
    break; }
  case WZ_TEMPO: {
    char t[12], k[12], sw[12];
    vg_itoa((int)(WZ.bpm + 0.5f), t);
    if (WZ.key < 0) { k[0] = 'A'; k[1] = 'N'; k[2] = 'Y'; k[3] = 0; } else { const char *q = NOTE_NAME[WZ.key]; int n = 0; while (*q) k[n++] = *q++; k[n] = 0; }
    vg_itoa((int)(WZ.swing * 100.0f + 0.5f), sw); { int n = (int)strlen(sw); sw[n++] = ' '; sw[n++] = '%'; sw[n] = 0; }
    wz_knob(0, "TEMPO", t, (WZ.bpm - 40.0f) / 200.0f, 0);
    wz_knob(1, "KEY", k, (WZ.key + 1) / 12.0f, 0);
    wz_knob(2, "SCALE", SCALE_NAME[WZ.scale % S_COUNT], scale_pos(WZ.scale) / (float)(S_COUNT - 1), 0);
    wz_knob(3, "SWING", sw, WZ.swing / 0.8f, 0);
    static char mt[20]; { const char *q = strlen(MT_NAME[WZ.meter % MT_COUNT]) > 4 ? "" : "SIG ";   /* (TIME SIG, as on TEMPO & STYLE – 2 Dec) */ int n = 0; while (*q) mt[n++] = *q++;   /* (8/8 3+3+2: the name alone fits the key) */ for (q = MT_NAME[WZ.meter % MT_COUNT]; *q; q++) mt[n++] = *q; mt[n] = 0; }
    const char *F[6] = { mt, 0, 0, 0, "BACK", "NEXT" };
    fkeys(F, WZ.meter ? 2 : 0);
    break; }
  case WZ_FORM: {
    /* the sections as a strip, as long as they are */
    int tot = wz_total_bars();
    { int n = 0; const char *q = "FORM "; while (*q) b[n++] = *q++; for (q = FORM_NAME[WZ.form % FORM_COUNT]; *q; q++) b[n++] = *q; b[n] = 0;
      vg_text(b, 16, 80, VG_MED, FOAM, VG_LEFT); }
    if (!WZ.nsec) { vg_text("A LOOP: THE BAND EVOLVES ON ITS BARS, NO SECTIONS", 240, 150, VG_MED, DIM, VG_CENTER);
                    vg_text("KNOB 1: A READY FORM  F1: ADD A SECTION", 240, 176, VG_SMALL, FAINT, VG_CENTER); }
    else {
      int bpm = (int)WZ.bpm; int secs = bpm > 0 ? tot * 4 * 60 / bpm : 0;
      { char t[32]; vg_itoa(tot, t); int n = (int)strlen(t); const char *q = " BARS  "; while (*q) t[n++] = *q++;
        vg_itoa(secs / 60, t + n); n = (int)strlen(t); t[n++] = ':'; t[n++] = (char)('0' + secs % 60 / 10); t[n++] = (char)('0' + secs % 10); t[n] = 0;
        vg_text(t, 464, 82, VG_SMALL, DIM, VG_RIGHT); }
      int x = 12, W = 456;
      for (int i = 0; i < WZ.nsec; i++) {
        int w = W * WZ.sec_len[i] / (tot ? tot : 1); if (w < 6) w = 6;
        int sel = i == wz_sec;
        vg_round(x, 108, w - 2, 46, 3, sel ? TEAL : (WZ.sec_type[i] == SC_CHORUS || WZ.sec_type[i] == SC_DROP) ? TEAL_D : PANEL2);
        if (w > 30) { const char *nm = SECT_NAME[WZ.sec_type[i] % SC_COUNT]; char s2[4] = { nm[0], nm[1], 0, 0 }; of_text_fit(w > 56 ? nm : s2, x + (w - 2) / 2, 113, VG_SMALL, sel ? BG : TEXT2, VG_CENTER, w - 6); }
        x += w;
      }
      /* the selected one, big */
      int s = wz_sec < WZ.nsec ? wz_sec : 0;
      char t[32]; int n = 0; vg_itoa(s + 1, t); n = (int)strlen(t); t[n++] = ' '; for (const char *q = SECT_NAME[WZ.sec_type[s] % SC_COUNT]; *q; q++) t[n++] = *q;
      t[n++] = ' '; t[n++] = ' '; vg_itoa(WZ.sec_len[s], t + n); n = (int)strlen(t); const char *q = " BARS"; while (*q) t[n++] = *q++; t[n] = 0;
      vg_text(t, 240, 166, VG_BIG, FOAM, VG_CENTER);
      vg_text(WZ.keychg ? "THE LAST CHORUS GOES UP A STEP" : "NO KEY CHANGE", 240, 204, VG_SMALL, WZ.keychg ? WARN : DIM, VG_CENTER);
    }
    const char *K[4] = { "READY FORM", "SECTION", "BARS", "KEY CHANGE" };
    char v2[12] = "-", v3[8] = "-";
    if (WZ.nsec) { const char *q = SECT_NAME[WZ.sec_type[wz_sec] % SC_COUNT]; int n = 0; while (*q) v2[n++] = *q++; v2[n] = 0; vg_itoa(WZ.sec_len[wz_sec], v3); }
    const char *V[4] = { FORM_NAME[WZ.form % FORM_COUNT], v2, v3, WZ.keychg ? "ON" : "OFF" };
    knobs4(K, V, 0);
    static const char *const F[6] = { "INSERT", "DELETE", 0, 0, "BACK", "NEXT" };
    fkeys(F, 0);
    break; }
  case WZ_LAYERS: {
    const int ROWS = 6, rh = 26, y0 = 80;
    if (wz_row < wz_top) wz_top = wz_row;
    if (wz_row >= wz_top + ROWS) wz_top = wz_row - ROWS + 1;
    if (!WZ.nl) vg_text("NO PARTS: F1 ADDS ONE", 240, 150, VG_MED, DIM, VG_CENTER);
    for (int r = 0; r < ROWS && wz_top + r < WZ.nl; r++) {
      int i = wz_top + r, y = y0 + r * rh, sel = i == wz_row;
      if (sel) { vg_rect(6, y, 466, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, ROLE_COLOUR[WZ.role[i] % R_COUNT]); }
      char nb[4] = { (char)('0' + (i + 1) / 10), (char)('0' + (i + 1) % 10), 0, 0 };
      vg_text(nb, 16, y + 3, VG_SMALL, sel ? TEAL : FAINT, VG_LEFT);
      vg_text(ROLE_NAME[WZ.role[i] % R_COUNT], 44, y + 2, VG_MED, ROLE_COLOUR[WZ.role[i] % R_COUNT], VG_LEFT);
      uint16_t c = WZ.snd[i];
      int pack = c != TP_NONE && (c & TP_PACK);
      vg_text(wz_snd_name(c), 160, y + 2, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
      if (pack) vg_text(pk_state == 1 ? "PACK" : "NO PACK: A SYNTH", 464, y + 5, VG_SMALL, pk_state == 1 ? WARN : FAINT, VG_RIGHT);
    }
    const char *K[4] = { "PART", "SOUND", "BEAT", "BASS LINE" };
    const char *V[4] = { WZ.nl ? ROLE_NAME[WZ.role[wz_row] % R_COUNT] : "-", WZ.nl ? wz_snd_name(WZ.snd[wz_row]) : "-",
                         DS_NAME[WZ.dstyle % DS_COUNT], BS_NAME[WZ.bstyle % BS_COUNT] };
    knobs4(K, V, 0);
    static const char *const F[6] = { "ADD", "REMOVE", 0, 0, "BACK", "NEXT" };
    fkeys(F, 0);
    break; }
  case WZ_CHORDS: {
    int L = WZ.plen == 8 || WZ.plen == 16 ? WZ.plen : 4;
    int cols = L > 8 ? 8 : L, rows = (L + cols - 1) / cols;
    int bw = 464 / cols, bh = rows > 1 ? 66 : 120;
    for (int i = 0; i < L; i++) {
      int x = 8 + (i % cols) * bw, y = 82 + (i / cols) * (bh + 6), sel = i == wz_bar;
      vg_round(x, y, bw - 4, bh, 4, sel ? TEAL_D : PANEL2);
      if (sel) vg_rect(x, y + bh - 4, bw - 4, 4, TEAL);
      char cn[16]; ch_name_in(WZ.prog[i], WZ.sevenths, WZ.key < 0 ? 0 : WZ.key, WZ.scale, cn);
      of_text_fit(WZ.key < 0 ? ROMAN[WZ.prog[i] % 7] : cn, x + (bw - 4) / 2, y + bh / 2 - 14, rows > 1 ? VG_MED : VG_BIG, sel ? FOAM : TEXT2, VG_CENTER, bw - 8);
      if (WZ.key >= 0) vg_text(ROMAN[WZ.prog[i] % 7], x + (bw - 4) / 2, y + bh / 2 + 10, VG_SMALL, DIM, VG_CENTER);
    }
    if (WZ.key < 0) vg_text("THE KEY IS ROLLED AT THE START: THE CHORDS AS DEGREES", 240, 252, VG_SMALL, FAINT, VG_CENTER);
    char lv[8]; vg_itoa(L, lv);
    /* (2 Dec) the names they have after: BARS and LOCK as the CHORDS page's, CHORDS as the KEY page's, NEW as CHORDS' */
    const char *K[4] = { "BARS", "CHORD", "CHORDS", "LOCK" };
    const char *V[4] = { lv, ROMAN[WZ.prog[wz_bar] % 7], CH_LV_NAME[WZ.sevenths % CH_LV_N], WZ.pmode ? "ON: ONE FOR ALL" : "OFF" };
    knobs4(K, V, 0);
    static const char *const F[6] = { "NEW", 0, 0, 0, "BACK", "NEXT" };
    fkeys(F, 0);
    break; }
  case WZ_DONE: {
    int y = 82;
    const char *st = st_real(WZ.style) ? STYLE_NAME[WZ.style] : "SURPRISE";
    vg_text(st, 16, y, VG_BIG, TEAL, VG_LEFT); y += 34;
    char t[64]; int n = 0;
    vg_itoa((int)WZ.bpm, t); n = (int)strlen(t); { const char *q = " BPM   "; while (*q) t[n++] = *q++; }
    { const char *q = WZ.key < 0 ? "ANY KEY" : NOTE_NAME[WZ.key]; while (*q) t[n++] = *q++; t[n++] = ' '; }
    for (const char *q = SCALE_NAME[WZ.scale % S_COUNT]; *q; q++) t[n++] = *q;
    { const char *q = "   BEAT "; while (*q) t[n++] = *q++; for (q = DS_NAME[WZ.dstyle % DS_COUNT]; *q; q++) t[n++] = *q;
      q = " / BASS "; while (*q) t[n++] = *q++; for (q = BS_NAME[WZ.bstyle % BS_COUNT]; *q && n < 62; q++) t[n++] = *q; }
    t[n] = 0; of_text_fit(t, 16, y, VG_MED, FOAM, VG_LEFT, 450); y += 26;
    n = 0;
    if (WZ.nsec) { vg_itoa(WZ.nsec, t); n = (int)strlen(t); const char *q = " SECTIONS, "; while (*q) t[n++] = *q++; vg_itoa(wz_total_bars(), t + n); n = (int)strlen(t); q = " BARS"; while (*q) t[n++] = *q++; }
    else { const char *q = "A LOOP"; while (*q) t[n++] = *q++; }
    t[n] = 0; vg_text(t, 16, y, VG_MED, FOAM, VG_LEFT); y += 26;
    n = 0; { int L = WZ.plen == 8 || WZ.plen == 16 ? WZ.plen : 4; for (int i = 0; i < L && n < 56; i++) { const char *q = ROMAN[WZ.prog[i] % 7]; while (*q) t[n++] = *q++; if (i < L - 1) t[n++] = ' '; } }
    t[n] = 0; of_text_fit(t, 16, y, VG_MED, FOAM, VG_LEFT, 450); y += 26;
    n = 0; for (int i = 0; i < WZ.nl && n < 56; i++) { const char *q = ROLE_NAME[WZ.role[i] % R_COUNT]; while (*q && n < 60) t[n++] = *q++; if (i < WZ.nl - 1) { t[n++] = ','; t[n++] = ' '; } }
    t[n] = 0; of_text_fit(t, 16, y, VG_MED, FOAM, VG_LEFT, 450); y += 30;
    vg_text(wz_armed && vibe_frames() < wz_armed ? "PUSH AGAIN: THE GROOVE THAT PLAYS IS REPLACED" : "PUSH: BUILD IT", 240, 250, VG_BOLD, wz_armed && vibe_frames() < wz_armed ? WARN : TEAL, VG_CENTER);
    static const char *const F[6] = { 0, 0, 0, 0, "BACK", "BUILD" };
    fkeys(F, wz_armed && vibe_frames() < wz_armed ? 32 : 0);
    break; }
  }
}

#endif
