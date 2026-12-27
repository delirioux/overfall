/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the sound library: the built-in sounds, a few hundred more made at start from a mood, a part and a kind
 * ("DARK MELODY SAW", "DREAMY PAD GLASS", "HARD BASS GROWL"), your own, and the pack's instruments – each tagged by
 * its mood, its kind and the parts it suits, so the SOUNDS page can find them by mood, kind and style.
 * Made once in vibe_on_init (before the audio runs), read-only after: both flows read it.
 */
#ifndef OF_LIB_H
#define OF_LIB_H

/* ---- tags ---------------------------------------------------------------------------------------------------- */
enum { MD_DARK, MD_WARM, MD_BRIGHT, MD_COLD, MD_DREAMY, MD_HARD, MD_COUNT };
static const char *const MOOD_NAME[MD_COUNT] = { "DARK", "WARM", "BRIGHT", "COLD", "DREAMY", "HARD" };
enum { FA_SAW, FA_SQUARE, FA_SOFT, FA_FM, FA_GLASS, FA_DIGI, FA_VOWEL, FA_SYNC, FA_GROWL, FA_ORGAN, FA_TAPE, FA_PLUCKED,
       FA_MALLET, FA_CLOUD, FA_PIANO, FA_STRINGS, FA_BRASS, FA_WIND, FA_DRUMS, FA_NATURE, FA_COUNT };
static const char *const FAM_NAME[FA_COUNT] = { "SAW", "SQUARE", "SOFT", "FM", "GLASS", "DIGI", "VOWEL", "SYNC", "GROWL",
                                                "ORGAN", "TAPE", "PLUCKED", "MALLET", "CLOUD", "PIANO", "STRINGS", "BRASS",
                                                "WIND", "DRUMS", "NATURE" };
#define MB(m) (1u << (m))
#define FB(f) (1u << (f))

/* the parts the made sounds are for, as their names say them */
enum { LR_BASS, LR_PAD, LR_MELODY, LR_KEYS, LR_PLUCK, LR_DRONE, LR_COUNT };
static const char *const LR_NAME[LR_COUNT] = { "BASS", "PAD", "MELODY", "KEYS", "PLUCK", "DRONE" };
static const uint16_t LR_ROLES[LR_COUNT] = { RB(R_BASS), RB(R_PAD) | RB(R_CHORDS), RB(R_LEAD), RB(R_CHORDS) | RB(R_PLUCK),
                                             RB(R_PLUCK) | RB(R_CHORDS), RB(R_TEXTURE) | RB(R_PAD) };

/* ---- styles: what moods and kinds a style likes (the SOUNDS page's filter, the NEW SONG walkthrough) ----------- */
enum { ST_HOUSE, ST_TECHHOUSE, ST_DEEP, ST_DISCO, ST_EURO, ST_TRANCE, ST_AMBIENT, ST_OLDSKOOL, ST_80S, ST_SYNTHWAVE,
       ST_LOFI, ST_LATIN, ST_JAZZ, ST_CHAMBER, ST_DNB,
       ST_SURPRISE,                      /* 15: NEW SONG's SURPRISE ME (kept in sessions and templates: it stays 15) */
       ST_BIGBAND, ST_FANFARE, ST_LOUNGE, ST_CALM, ST_COSMIC, ST_BOSSA, ST_DOWNTEMPO, ST_NUMETAL, ST_NUBALLAD, ST_TRAP, ST_MELODIC, ST_SCORE, ST_SCIFI, ST_GLASS, ST_SLOWHAND, ST_COUNT };   /* (SOFT GLASS, SLOW HAND ROCK: 27 Dec, last) */   /* (EPIC SCORE, SCI-FI: 14 Dec) */   /* (MELODIC EDM: 4 Dec) */   /* (TRAP: 4 Dec) */   /* (NU-METAL and its ballads: 24 Nov) */
static int st_real(int i) { return i >= 0 && i < ST_COUNT && i != ST_SURPRISE; }
static int st_voice_ok(int style, int k);   /* (of_wizui.h, 15 Dec: EPIC SCORE and SCI-FI take no choir or voices) */
static const char *const STYLE_NAME[ST_COUNT] = { "HOUSE", "TECH HOUSE", "DEEP HOUSE", "FRENCH DISCO", "EURODANCE", "TRANCE",
                                                  "AMBIENT TECHNO", "OLDSKOOL", "80S POP", "SYNTHWAVE", "LO-FI", "LATIN",
                                                  "JAZZ", "CHAMBER", "DRUM & BASS", "SURPRISE ME", "BIG BAND", "FANFARE", "LOUNGE", "AMBIENT", "COSMIC SYNTH", "BOSSA NOVA", "DOWNTEMPO", "NU-METAL", "NU-METAL BALLAD", "TRAP", "MELODIC EDM", "EPIC SCORE", "SCI-FI", "SOFT GLASS", "SLOW HAND ROCK" };
/* CHORD COLOUR per style: which coloured progressions fit (HT_*), and how much (0 diatonic, 1 a little, 2 rich) */
static const uint8_t ST_HTAGS[ST_COUNT] = {
  HT_HOUSE | HT_POP, HT_HOUSE | HT_DARK, HT_HOUSE | HT_JAZZ, HT_HOUSE | HT_JPOP | HT_POP, HT_POP | HT_JPOP | HT_CINE, HT_CINE | HT_POP,
  HT_HOUSE | HT_SYNTH, HT_HOUSE, HT_POP | HT_JPOP | HT_CINE, HT_SYNTH | HT_CINE | HT_POP, HT_JAZZ | HT_JPOP | HT_HOUSE, HT_LATIN,
  HT_JAZZ, HT_CINE, HT_DARK | HT_CINE, 0xFF, HT_JAZZ, HT_POP, HT_JAZZ | HT_HOUSE | HT_JPOP, HT_CINE | HT_SYNTH, HT_SYNTH | HT_CINE, HT_JAZZ | HT_LATIN, HT_JAZZ | HT_CINE | HT_HOUSE, HT_DARK | HT_CINE, HT_CINE | HT_DARK | HT_POP, HT_DARK | HT_POP, HT_POP | HT_CINE, HT_CINE | HT_DARK, HT_DARK | HT_CINE | HT_SYNTH, HT_CINE | HT_JPOP, HT_POP };
static const uint8_t ST_HCOL[ST_COUNT] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 2, 0, 1, 0, 1, 2, 1, 0, 0, 0, 0, 0, 1, 1, 0 };   /* RICH: jazz, big band, bossa */
typedef struct { uint8_t moods; uint32_t fams; } of_stag;
static const of_stag STAG[ST_COUNT] = {
  { MB(MD_WARM) | MB(MD_BRIGHT), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_FM) | FB(FA_ORGAN) | FB(FA_PIANO) | FB(FA_DRUMS) },
  { MB(MD_DARK) | MB(MD_HARD) | MB(MD_COLD), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_FM) | FB(FA_DIGI) | FB(FA_GROWL) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DREAMY) | MB(MD_DARK), FB(FA_SOFT) | FB(FA_FM) | FB(FA_ORGAN) | FB(FA_SAW) | FB(FA_PIANO) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_BRIGHT), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_VOWEL) | FB(FA_TAPE) | FB(FA_FM) | FB(FA_STRINGS) | FB(FA_BRASS) | FB(FA_DRUMS) },
  { MB(MD_BRIGHT) | MB(MD_HARD), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_FM) | FB(FA_DIGI) | FB(FA_PIANO) | FB(FA_DRUMS) },
  { MB(MD_BRIGHT) | MB(MD_COLD) | MB(MD_DREAMY), FB(FA_SAW) | FB(FA_SYNC) | FB(FA_GLASS) | FB(FA_DIGI) | FB(FA_DRUMS) },
  { MB(MD_DREAMY) | MB(MD_COLD) | MB(MD_DARK), FB(FA_SOFT) | FB(FA_GLASS) | FB(FA_VOWEL) | FB(FA_CLOUD) | FB(FA_TAPE) | FB(FA_SAW) | FB(FA_DRUMS) },
  { MB(MD_HARD) | MB(MD_COLD) | MB(MD_BRIGHT), FB(FA_SQUARE) | FB(FA_SAW) | FB(FA_DIGI) | FB(FA_SYNC) | FB(FA_GROWL) | FB(FA_DRUMS) },
  { MB(MD_BRIGHT) | MB(MD_WARM), FB(FA_FM) | FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_DIGI) | FB(FA_MALLET) | FB(FA_TAPE) | FB(FA_BRASS) | FB(FA_DRUMS) },
  { MB(MD_DARK) | MB(MD_WARM) | MB(MD_DREAMY), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_SOFT) | FB(FA_FM) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DREAMY) | MB(MD_DARK), FB(FA_SOFT) | FB(FA_FM) | FB(FA_TAPE) | FB(FA_PLUCKED) | FB(FA_MALLET) | FB(FA_PIANO) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_BRIGHT), FB(FA_PLUCKED) | FB(FA_MALLET) | FB(FA_FM) | FB(FA_ORGAN) | FB(FA_PIANO) | FB(FA_BRASS) | FB(FA_WIND) | FB(FA_STRINGS) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DARK), FB(FA_FM) | FB(FA_ORGAN) | FB(FA_PIANO) | FB(FA_BRASS) | FB(FA_WIND) | FB(FA_STRINGS) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DARK) | MB(MD_DREAMY), FB(FA_TAPE) | FB(FA_PLUCKED) | FB(FA_SOFT) | FB(FA_PIANO) | FB(FA_STRINGS) | FB(FA_WIND) | FB(FA_BRASS) },
  { MB(MD_DARK) | MB(MD_HARD) | MB(MD_COLD), FB(FA_SAW) | FB(FA_GROWL) | FB(FA_SQUARE) | FB(FA_GLASS) | FB(FA_VOWEL) | FB(FA_DRUMS) },
  { 0xFF, 0xFFFFFFFFu },                                                                                      /* (SURPRISE: anything) */
  { MB(MD_WARM) | MB(MD_BRIGHT) | MB(MD_HARD), FB(FA_BRASS) | FB(FA_FM) | FB(FA_PIANO) | FB(FA_ORGAN) | FB(FA_WIND) | FB(FA_TAPE) | FB(FA_DRUMS) },
  { MB(MD_BRIGHT) | MB(MD_WARM), FB(FA_BRASS) | FB(FA_WIND) | FB(FA_MALLET) | FB(FA_FM) | FB(FA_TAPE) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DARK) | MB(MD_DREAMY), FB(FA_FM) | FB(FA_PIANO) | FB(FA_BRASS) | FB(FA_WIND) | FB(FA_SOFT) | FB(FA_ORGAN) | FB(FA_DRUMS) },
  { MB(MD_DREAMY) | MB(MD_WARM) | MB(MD_COLD), FB(FA_SOFT) | FB(FA_GLASS) | FB(FA_CLOUD) | FB(FA_VOWEL) | FB(FA_TAPE) | FB(FA_SAW) | FB(FA_MALLET) },
  { MB(MD_BRIGHT) | MB(MD_DREAMY) | MB(MD_COLD) | MB(MD_WARM), FB(FA_SAW) | FB(FA_SQUARE) | FB(FA_SYNC) | FB(FA_BRASS) | FB(FA_STRINGS) | FB(FA_TAPE) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DREAMY), FB(FA_PLUCKED) | FB(FA_MALLET) | FB(FA_PIANO) | FB(FA_FM) | FB(FA_WIND) | FB(FA_SOFT) | FB(FA_DRUMS) },
  { MB(MD_WARM) | MB(MD_DREAMY), FB(FA_SOFT) | FB(FA_TAPE) | FB(FA_PIANO) | FB(FA_PLUCKED) | FB(FA_CLOUD) | FB(FA_WIND) | FB(FA_FM) | FB(FA_DRUMS) },   /* DOWNTEMPO */
  { MB(MD_DARK) | MB(MD_HARD), FB(FA_PLUCKED) | FB(FA_GROWL) | FB(FA_PIANO) | FB(FA_DIGI) | FB(FA_STRINGS) | FB(FA_TAPE) | FB(FA_DRUMS) },   /* NU-METAL */
  { MB(MD_DARK) | MB(MD_DREAMY), FB(FA_PIANO) | FB(FA_PLUCKED) | FB(FA_STRINGS) | FB(FA_SOFT) | FB(FA_FM) | FB(FA_DRUMS) },   /* NU-METAL BALLAD */
  { MB(MD_DARK) | MB(MD_WARM) | MB(MD_DREAMY), FB(FA_PIANO) | FB(FA_MALLET) | FB(FA_PLUCKED) | FB(FA_SOFT) | FB(FA_FM) | FB(FA_DRUMS) },   /* TRAP */
  { MB(MD_DREAMY) | MB(MD_WARM) | MB(MD_BRIGHT), FB(FA_SAW) | FB(FA_PIANO) | FB(FA_PLUCKED) | FB(FA_SOFT) | FB(FA_DRUMS) },   /* MELODIC EDM */
  { MB(MD_DARK) | MB(MD_WARM) | MB(MD_DREAMY), FB(FA_ORGAN) | FB(FA_STRINGS) | FB(FA_SOFT) | FB(FA_BRASS) | FB(FA_CLOUD) | FB(FA_DRUMS) },   /* EPIC SCORE */
  { MB(MD_DARK) | MB(MD_COLD) | MB(MD_DREAMY), FB(FA_BRASS) | FB(FA_GLASS) | FB(FA_SOFT) | FB(FA_CLOUD) | FB(FA_TAPE) },   /* SCI-FI: no drums; soft and wide (15 Dec: no SAW, no choir) */
  { MB(MD_WARM) | MB(MD_DREAMY), FB(FA_PIANO) | FB(FA_GLASS) | FB(FA_SOFT) | FB(FA_STRINGS) | FB(FA_MALLET) | FB(FA_CLOUD) },   /* SOFT GLASS: no drums, soft and glassy */
  { MB(MD_WARM) | MB(MD_BRIGHT), FB(FA_PLUCKED) | FB(FA_ORGAN) | FB(FA_PIANO) | FB(FA_STRINGS) | FB(FA_DRUMS) },   /* SLOW HAND ROCK: guitars, an organ, a soft kit */
};

/* ---- the made sounds ------------------------------------------------------------------------------------------ */
typedef struct { char name[24]; uint16_t roles; uint8_t mood, fam; of_patch patch; } of_gsnd;
#define N_GEN 240
static of_gsnd GEN[N_GEN];
static int gen_n;

/* the kinds each part is made in */
static const uint8_t LR_FAMS[LR_COUNT][8] = {
  { FA_SAW, FA_SQUARE, FA_SOFT, FA_FM, FA_GROWL, FA_PLUCKED, 255 },
  { FA_SAW, FA_SQUARE, FA_SOFT, FA_FM, FA_GLASS, FA_VOWEL, FA_TAPE, 255 },
  { FA_SAW, FA_SQUARE, FA_SOFT, FA_FM, FA_SYNC, FA_VOWEL, FA_TAPE, 255 },
  { FA_SAW, FA_SQUARE, FA_FM, FA_ORGAN, FA_DIGI, FA_TAPE, 255 },
  { FA_SAW, FA_SQUARE, FA_FM, FA_DIGI, FA_PLUCKED, FA_MALLET, 255 },
  { FA_SAW, FA_SOFT, FA_GLASS, FA_VOWEL, FA_TAPE, 255 },
};

/* a part's shape: the filter and the two envelopes, as an analog or wavetable sound has them */
typedef struct { float cut, res, env, fa, fd, fs, fr, aa, ad, as, ar, det, mix2, tune2, nz, drv, gl; } lib_shape;
static const lib_shape LR_SHAPE[LR_COUNT] = {
  {  520.0f, 0.25f, 2.0f, 0.001f, 0.25f, 0.10f, 0.10f, 0.001f, 0.30f, 0.80f, 0.08f,  0.0f, 0.40f, -12.0f, 0.00f, 0.20f, 0.0f },
  { 1400.0f, 0.15f, 0.8f, 0.80f,  1.50f, 0.60f, 1.20f, 0.70f,  1.00f, 0.80f, 1.40f, 12.0f, 0.50f,   0.0f, 0.02f, 0.00f, 0.0f },
  { 2400.0f, 0.30f, 1.4f, 0.002f, 0.35f, 0.40f, 0.20f, 0.005f, 0.30f, 0.75f, 0.25f,  7.0f, 0.45f,   0.0f, 0.00f, 0.05f, 0.03f },
  { 1600.0f, 0.20f, 1.8f, 0.001f, 0.45f, 0.20f, 0.30f, 0.003f, 0.60f, 0.50f, 0.35f,  6.0f, 0.45f,   0.0f, 0.00f, 0.00f, 0.0f },
  {  900.0f, 0.30f, 3.0f, 0.001f, 0.18f, 0.00f, 0.12f, 0.001f, 0.30f, 0.00f, 0.20f,  4.0f, 0.40f,  12.0f, 0.00f, 0.00f, 0.0f },
  {  800.0f, 0.35f, 0.5f, 2.00f,  3.00f, 0.60f, 2.00f, 2.00f,  2.00f, 0.80f, 3.00f, 20.0f, 0.50f,   7.0f, 0.10f, 0.00f, 0.0f },
};

static float lib_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* the mood on a shape */
static void lib_mood(lib_shape *s, int md, int lr)
{
  switch (md) {
  case MD_DARK:   s->cut *= 0.45f; s->res += 0.05f; s->env *= 0.7f; s->drv += 0.10f; s->ar *= 1.2f; break;
  case MD_WARM:   s->cut *= 0.75f; s->det *= 1.3f; s->res *= 0.7f; break;
  case MD_BRIGHT: s->cut *= 1.8f; s->res += 0.10f; s->env *= 1.2f; break;
  case MD_COLD:   s->cut *= 1.3f; s->det *= 0.3f; s->res += 0.15f; s->drv = 0.0f; break;
  case MD_DREAMY: if (lr != LR_BASS && lr != LR_PLUCK) { s->aa = s->aa * 3.0f + 0.2f; s->fa += 0.3f; } s->ar *= 2.0f; s->det *= 1.8f; s->cut *= 0.9f; break;
  case MD_HARD:   s->drv += 0.45f; s->res += 0.20f; s->fd *= 0.6f; s->cut *= 1.2f; s->env *= 1.3f; break;
  }
  s->cut = lib_clamp(s->cut, 60.0f, 12000.0f); s->res = lib_clamp(s->res, 0.0f, 0.85f); s->drv = lib_clamp(s->drv, 0.0f, 0.9f);
}

static of_patch lib_analog(const lib_shape *s, int w1, int w2)
{
  of_patch p; memset(&p, 0, sizeof p);
  p.engine = E_ANALOG;
  an_patch *a = &p.p.an;
  a->wave1 = (uint8_t)w1; a->wave2 = (uint8_t)w2; a->tune2 = s->tune2; a->detune = s->det; a->mix2 = s->mix2; a->noise = s->nz;
  a->cutoff = s->cut; a->res = s->res; a->env_amt = s->env;
  a->fa = s->fa; a->fd = s->fd; a->fs = s->fs; a->fr = s->fr; a->aa = s->aa; a->ad = s->ad; a->as = s->as; a->ar = s->ar;
  a->drive = s->drv; a->glide = s->gl;
  return p;
}

static of_patch lib_wave(const lib_shape *s, int table, int lr)
{
  of_patch p; memset(&p, 0, sizeof p);
  p.engine = E_WAVE;
  wt_patch *w = &p.p.wt;
  w->table = (uint8_t)table; w->pos = 0.3f; w->pos_env = lr == LR_PLUCK || lr == LR_KEYS ? 0.6f : 0.3f; w->pos_decay = 0.5f;
  w->lfo_rate = lr == LR_DRONE || lr == LR_PAD ? 0.15f : 0.3f; w->lfo_pos = 0.15f;
  w->detune = s->det; w->cutoff = s->cut * 1.4f; w->res = s->res; w->env_amt = s->env * 0.7f;
  w->aa = s->aa; w->ad = s->ad; w->as = s->as; w->ar = s->ar;
  if (w->cutoff > 12000.0f) w->cutoff = 12000.0f;
  return p;
}

static of_patch lib_fm(int lr, int md)
{
  /* from the built-in FM sounds of that part, then the mood */
  static const char *const BASE[LR_COUNT] = { "FM BASS", "FM PAD", "FM BRASS", "E PIANO", "FM PLUCK", "FM PAD" };
  of_patch p = PRESET[0].patch;
  for (int i = 0; i < N_PRESET; i++) { const char *a = PRESET[i].name, *b = BASE[lr]; while (*a && *a == *b) { a++; b++; } if (!*a && !*b) { p = PRESET[i].patch; break; } }
  fm_patch *f = &p.p.fm;
  float mod = 1.0f;
  switch (md) {
  case MD_DARK: mod = 0.55f; f->release *= 1.2f; break;
  case MD_WARM: mod = 0.8f; break;
  case MD_BRIGHT: mod = 1.4f; break;
  case MD_COLD: mod = 1.2f; f->ratio[1] = f->ratio[1] < 2.0f ? 3.5f : f->ratio[1]; break;
  case MD_DREAMY: f->attack = f->attack * 3.0f + (lr == LR_BASS || lr == LR_PLUCK ? 0.0f : 0.25f); f->release *= 2.0f; mod = 0.8f; break;
  case MD_HARD: mod = 1.5f; f->feedback = lib_clamp(f->feedback + 0.25f, 0.0f, 0.9f); break;
  }
  for (int k = 1; k < 4; k++) f->level[k] = lib_clamp(f->level[k] * mod, 0.0f, 1.0f);
  if (lr == LR_DRONE) { f->attack = f->attack < 1.2f ? 1.2f : f->attack; f->release *= 1.5f; }
  return p;
}

static of_patch lib_tape(int lr, int md)
{
  of_patch p; memset(&p, 0, sizeof p);
  p.engine = E_REEL;
  me_patch *m = &p.p.me;
  m->tape = (uint8_t)(lr == LR_MELODY ? ME_FLUTE : lr == LR_KEYS ? ME_BRASS : lr == LR_DRONE ? ME_CHOIR : ME_STRINGS);
  static const float TONE[MD_COUNT] = { 0.25f, 0.40f, 0.70f, 0.60f, 0.40f, 0.65f };
  static const float WOB[MD_COUNT]  = { 0.30f, 0.35f, 0.20f, 0.15f, 0.60f, 0.25f };
  static const float AGE[MD_COUNT]  = { 0.45f, 0.30f, 0.10f, 0.15f, 0.35f, 0.20f };
  m->tone = TONE[md]; m->wobble = WOB[md]; m->age = AGE[md];
  m->attack = md == MD_DREAMY ? 0.35f : md == MD_HARD ? 0.02f : 0.10f;
  m->length = 0.0f;   /* (18 Dec: AS HELD, as the REEL ones – at 8 s a long or tied chord fell silent until the next) */
  m->release = md == MD_DREAMY ? 0.5f : 0.15f;   /* (a real one stops as the key lets the tape go) */ m->vel = 1;
  return p;
}

static of_patch lib_phys(int lr, int fam, int md)
{
  of_patch p; memset(&p, 0, sizeof p);
  p.engine = E_PHYS;
  pm_patch *m = &p.p.pm;
  static const float BR[MD_COUNT] = { 0.30f, 0.45f, 0.75f, 0.70f, 0.50f, 0.80f };
  m->type = (uint8_t)(fam == FA_MALLET ? PM_MARIMBA : PM_STRING);
  m->decay = lr == LR_BASS ? 1.6f : fam == FA_MALLET ? 0.9f : 2.5f;
  if (md == MD_DREAMY) m->decay *= 1.6f;
  m->bright = BR[md]; m->body = lr == LR_BASS ? 0.8f : 0.5f; m->hard = md == MD_HARD ? 0.8f : md == MD_DARK ? 0.3f : 0.5f;
  m->detune = 0.0f; m->release = lr == LR_BASS ? 0.12f : 0.3f; m->vib = 0.0f;
  return p;
}

static void lib_init(void)
{
  gen_n = 0;
  for (int md = 0; md < MD_COUNT; md++)
    for (int lr = 0; lr < LR_COUNT; lr++)
      for (int k = 0; k < 8 && LR_FAMS[lr][k] != 255 && gen_n < N_GEN; k++) {
        int fam = LR_FAMS[lr][k];
        lib_shape s = LR_SHAPE[lr];
        lib_mood(&s, md, lr);
        of_patch p;
        switch (fam) {
        case FA_SAW:     p = lib_analog(&s, 0, lr == LR_BASS ? 1 : 0); break;
        case FA_SQUARE:  p = lib_analog(&s, 1, lr == LR_BASS ? 1 : 0); break;
        case FA_SOFT:    s.cut *= 0.8f; p = lib_analog(&s, 2, 3); break;
        case FA_FM:      p = lib_fm(lr, md); break;
        case FA_GLASS:   p = lib_wave(&s, 5, lr); break;
        case FA_DIGI:    p = lib_wave(&s, 3, lr); break;
        case FA_VOWEL:   p = lib_wave(&s, 2, lr); break;
        case FA_SYNC:    p = lib_wave(&s, 6, lr); break;
        case FA_GROWL:   p = lib_wave(&s, 7, lr); break;
        case FA_ORGAN:   s.as = 1.0f; s.ad = 0.1f; p = lib_wave(&s, 4, lr); break;
        case FA_TAPE:    p = lib_tape(lr, md); break;
        default:         p = lib_phys(lr, fam, md); break;
        }
        of_gsnd *g = &GEN[gen_n++];
        int n = 0;
        for (const char *q = MOOD_NAME[md]; *q; q++) g->name[n++] = *q;
        g->name[n++] = ' ';
        for (const char *q = LR_NAME[lr]; *q; q++) g->name[n++] = *q;
        g->name[n++] = ' ';
        for (const char *q = FAM_NAME[fam]; *q && n < 23; q++) g->name[n++] = *q;
        g->name[n] = 0;
        g->roles = LR_ROLES[lr]; g->mood = (uint8_t)md; g->fam = (uint8_t)fam; g->patch = p;
      }
}

/* a built-in sound's tags, from what it is */
static void lib_tag_preset(int i, int *mood, int *fam)
{
  const of_patch *p = &PRESET[i].patch;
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

#endif
