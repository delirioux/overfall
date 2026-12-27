/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – NEW SONG's styles and templates. A template is a whole song set up: tempo, key, scale and swing, the song
 * form, the layers and their sounds, the chords, how the drums and the bass play. The built-in ones are the styles
 * (from house to chamber music, a nod to the FM-1 firmwares before Overfall) (25 Nov: no templates of your own any more) ...
 * The control flow fills TPL and sends C_TMPL; the audio flow builds the session from it (comp_tmpl).
 */
#ifndef OF_STYLE_H
#define OF_STYLE_H

#define TP_LAYERS 12
typedef struct {
  uint8_t used, style;                   /* style: ST_* (ST_SURPRISE: rolled) */
  char name[14];
  float bpm, swing;
  int8_t key;                            /* 0..11, -1 = any */
  uint8_t scale, sevenths, plen;         /* plen: 4 / 8 / 16 */
  uint8_t pmode;                         /* 0: each section its own chords (the composer's), 1: one progression for all */
  uint8_t keychg, form, nsec;            /* form: FORM_* the sections came from (FORM_LOOP: none) */
  uint8_t prog[16], sec_type[16], sec_len[16];
  uint8_t nl, role[TP_LAYERS];
  uint16_t snd[TP_LAYERS];               /* a sound (snd_*), or TP_PACK | the pack's instrument */
  uint8_t dstyle, bstyle;
  float energy, density, complexity, bright;
  uint8_t meter;                         /* MT_*: the bar (0 = 4/4) */
  uint8_t spare[31];                     /* frozen for 1.0 */
} of_tmpl;
#define TP_PACK 0x8000
#define TP_NONE 0xFFFF

static volatile of_tmpl TPL;             /* the one to build: the control flow writes it, then sends C_TMPL */

/* ---- the styles ------------------------------------------------------------------------------------------------ */
typedef struct { uint8_t role; const char *snd, *alt; } of_slay;   /* alt: when the pack is not there ("@" = the pack) */
typedef struct {
  float bpm, swing; uint8_t scales[3]; uint8_t form, keychg, dstyle, bstyle, sevenths;
  float energy, density, complexity, bright;
  of_slay lay[7];
} of_sty;
#define S3(a, b, c) { a, b, c }
static const of_sty STY[ST_COUNT] = {
  /* HOUSE */
  { 124, 0.08f, S3(S_DORIAN, S_AEOLIAN, S_MIXOLYDIAN), FORM_CLUB, 0, DS_FOUR, BS_OFFBEAT, 1, 0.65f, 0.55f, 0.45f, 0.55f,
    { { R_DRUMS, "@CRISP KIT", "CLUB KIT" }, { R_BASS, "WARM BASS SAW", 0 }, { R_CHORDS, "@STEINWAY", "BRIGHT KEYS FM" },
      { R_PAD, "WARM PAD SAW", 0 }, { R_PERC, "TIGHT KIT", 0 } } },
  /* TECH HOUSE */
  { 126, 0.05f, S3(S_PHRYGIAN, S_AEOLIAN, S_DORIAN), FORM_CLUB, 0, DS_FOUR, BS_ROLL, 0, 0.70f, 0.60f, 0.40f, 0.45f,
    { { R_DRUMS, "@BOX KIT", "TECHNO KIT" }, { R_BASS, "DARK BASS FM", 0 }, { R_CHORDS, "HARD KEYS DIGI", 0 },
      { R_TEXTURE, "COLD DRONE GLASS", 0 }, { R_PERC, "TIGHT KIT", 0 } } },
  /* DEEP HOUSE */
  { 120, 0.18f, S3(S_DORIAN, S_AEOLIAN, S_DORIAN), FORM_CLUB, 0, DS_FOUR, BS_OFFBEAT, 1, 0.50f, 0.45f, 0.60f, 0.40f,
    { { R_DRUMS, "@CRISP KIT", "SOFT KIT" }, { R_BASS, "WARM BASS SOFT", 0 }, { R_CHORDS, "WARM KEYS FM", 0 },
      { R_PAD, "DREAMY PAD SOFT", 0 }, { R_PLUCK, "WARM PLUCK FM", 0 } } },
  /* FRENCH DISCO */
  { 118, 0.06f, S3(S_MIXOLYDIAN, S_DORIAN, S_IONIAN), FORM_POP, 0, DS_DISCO, BS_OCTAVE, 1, 0.70f, 0.65f, 0.50f, 0.60f,
    { { R_DRUMS, "@CRISP KIT", "DISCO KIT" }, { R_BASS, "WARM BASS SQUARE", 0 }, { R_CHORDS, "BRIGHT KEYS SAW", 0 },
      { R_LEAD, "WARM MELODY VOWEL", 0 }, { R_PAD, "@VIOLINS", "WARM PAD TAPE" } } },
  /* EURODANCE */
  { 136, 0.0f, S3(S_AEOLIAN, S_HARMMINOR, S_AEOLIAN), FORM_POP, 1, DS_FOUR, BS_OCTAVE, 0, 0.80f, 0.60f, 0.35f, 0.70f,
    { { R_DRUMS, "TIGHT KIT", 0 }, { R_BASS, "HARD BASS SAW", 0 }, { R_CHORDS, "@STEINWAY", "BRIGHT KEYS SQUARE" },
      { R_LEAD, "BRIGHT MELODY SAW", 0 }, { R_PAD, "BRIGHT PAD SAW", 0 } } },
  /* TRANCE */
  { 138, 0.0f, S3(S_AEOLIAN, S_HARMMINOR, S_PHRYGIAN), FORM_CLUB, 0, DS_FOUR, BS_ROLL, 0, 0.80f, 0.60f, 0.40f, 0.70f,
    { { R_DRUMS, "CLUB KIT", 0 }, { R_BASS, "COLD BASS SAW", 0 }, { R_PLUCK, "BRIGHT PLUCK DIGI", 0 },
      { R_PAD, "TRANCE ANTHEM", 0 }, { R_LEAD, "SUPERSAW LEAD", 0 } } },
  /* AMBIENT TECHNO */
  { 118, 0.0f, S3(S_DORIAN, S_AEOLIAN, S_LYDIAN), FORM_AMBIENT, 0, DS_SPARSE, BS_SUSTAIN, 1, 0.40f, 0.35f, 0.50f, 0.40f,
    { { R_DRUMS, "BOOM KIT", 0 }, { R_BASS, "DARK BASS SOFT", 0 }, { R_PAD, "DREAMY PAD GLASS", 0 },
      { R_TEXTURE, "COLD DRONE VOWEL", 0 }, { R_PLUCK, "COLD PLUCK DIGI", 0 }, { R_PAD, "@CELLOS", "DREAMY PAD TAPE" } } },
  /* OLDSKOOL */
  { 125, 0.0f, S3(S_HARMMINOR, S_PHRYGIAN, S_AEOLIAN), FORM_CLUB, 0, DS_BREAK, BS_OCTAVE, 0, 0.70f, 0.70f, 0.70f, 0.60f,
    { { R_DRUMS, "LO-FI KIT", 0 }, { R_BASS, "ACID LINE", 0 }, { R_LEAD, "HOOVER", 0 },
      { R_CHORDS, "RAVE STAB", 0 }, { R_PAD, "BRIGHT PAD VOWEL", 0 }, { R_PLUCK, "HARD PLUCK SQUARE", 0 } } },
  /* 80S POP */
  { 108, 0.0f, S3(S_IONIAN, S_MIXOLYDIAN, S_AEOLIAN), FORM_POP, 1, DS_80S, BS_OCTAVE, 0, 0.60f, 0.55f, 0.45f, 0.60f,
    { { R_DRUMS, "@GATED KIT", "SESSION DRUMS" }, { R_BASS, "BRIGHT BASS FM", 0 }, { R_CHORDS, "DX ELECTRIC", 0 },
      { R_PAD, "WARM PAD SAW", 0 }, { R_LEAD, "WARM MELODY SQUARE", 0 }, { R_PLUCK, "BRIGHT PLUCK MALLET", 0 } } },
  /* SYNTHWAVE */
  { 100, 0.0f, S3(S_AEOLIAN, S_DORIAN, S_AEOLIAN), FORM_POP, 0, DS_80S, BS_ROLL, 0, 0.55f, 0.50f, 0.40f, 0.45f,
    { { R_DRUMS, "@GATED KIT", "BOOM KIT" }, { R_BASS, "DARK BASS SAW", 0 }, { R_PAD, "JUNO PAD", 0 },
      { R_LEAD, "MIAMI LEAD", 0 }, { R_CHORDS, "DARK KEYS SQUARE", 0 } } },
  /* LO-FI */
  { 84, 0.35f, S3(S_DORIAN, S_IONIAN, S_AEOLIAN), FORM_HIPHOP, 0, DS_BREAK, BS_AUTO, 1, 0.35f, 0.45f, 0.60f, 0.30f,
    { { R_DRUMS, "@BOX KIT", "LO-FI KIT" }, { R_BASS, "@UPRIGHT BASS", "WARM BASS SOFT" }, { R_CHORDS, "@UPRIGHT", "WARM KEYS FM" },
      { R_TEXTURE, "DREAMY DRONE TAPE", 0 }, { R_PLUCK, "WARM PLUCK PLUCKED", 0 } } },
  /* LATIN */
  { 100, 0.0f, S3(S_IONIAN, S_AEOLIAN, S_HARMMINOR), FORM_POP, 0, DS_LATIN, BS_TUMBAO, 0, 0.65f, 0.60f, 0.55f, 0.55f,
    { { R_DRUMS, "@LATIN PERC", "DISCO KIT" }, { R_BASS, "@UPRIGHT BASS", "WARM BASS PLUCKED" }, { R_CHORDS, "@UPRIGHT", "WARM KEYS FM" },
      { R_LEAD, "@TRUMPET", "FM BRASS" }, { R_PLUCK, "NYLON", 0 } } },
  /* JAZZ */
  { 120, 0.45f, S3(S_DORIAN, S_IONIAN, S_MIXOLYDIAN), FORM_POP, 0, DS_SWING, BS_WALK, 1, 0.45f, 0.40f, 0.75f, 0.45f,
    { { R_DRUMS, "JAZZ BRUSHES", 0 }, { R_BASS, "@UPRIGHT BASS", "WARM BASS PLUCKED" }, { R_CHORDS, "@STEINWAY", "E PIANO" },
      { R_LEAD, "@TENOR SAX", "WARM MELODY FM" } } },
  /* CHAMBER */
  { 76, 0.0f, S3(S_HARMMINOR, S_AEOLIAN, S_IONIAN), FORM_AMBIENT, 0, DS_AUTO, BS_SUSTAIN, 0, 0.35f, 0.35f, 0.60f, 0.40f,
    { { R_CHORDS, "@STEINWAY", "WARM KEYS TAPE" }, { R_PAD, "@VIOLINS", "REEL STRINGS" }, { R_BASS, "@CELLOS", "DARK BASS SOFT" },
      { R_LEAD, "@FLUTE", "FLUTE" }, { R_PLUCK, "@HARP", "HARP" } } },
  /* DRUM & BASS */
  { 172, 0.0f, S3(S_AEOLIAN, S_PHRYGIAN, S_AEOLIAN), FORM_CLUB, 0, DS_DNB, BS_SUSTAIN, 0, 0.80f, 0.70f, 0.50f, 0.45f,
    { { R_DRUMS, "@CRISP KIT", "TECHNO KIT" }, { R_BASS, "REESE", 0 }, { R_PAD, "DARK PAD GLASS", 0 },
      { R_TEXTURE, "COLD DRONE VOWEL", 0 }, { R_CHORDS, "COLD KEYS DIGI", 0 } } },
  /* (SURPRISE: rolled, not a style) */
  { 0 },
  /* BIG BAND: heavy jazz, swung hard, a walking bass, the horns */
  { 150, 0.50f, S3(S_MIXOLYDIAN, S_DORIAN, S_IONIAN), FORM_POP, 1, DS_SWING, BS_WALK, 1, 0.75f, 0.60f, 0.75f, 0.60f,
    { { R_DRUMS, "BIG BAND KIT", 0 }, { R_BASS, "@UPRIGHT BASS", "WARM BASS PLUCKED" }, { R_CHORDS, "@STEINWAY", "E PIANO" },
      { R_CHORDS, "FM BRASS", 0 }, { R_LEAD, "@TENOR SAX", "REEL BRASS" }, { R_PAD, "REEL BRASS", 0 } } },
  /* FANFARE: a street band, a march */
  { 112, 0.0f, S3(S_IONIAN, S_MIXOLYDIAN, S_IONIAN), FORM_POP, 1, DS_MARCH, BS_OOMPAH, 0, 0.75f, 0.60f, 0.45f, 0.65f,
    { { R_DRUMS, "MARCHING KIT", 0 }, { R_BASS, "FM BASS", 0 }, { R_CHORDS, "REEL BRASS", 0 },
      { R_LEAD, "@TRUMPET", "FM BRASS" } } },              /* (no bells: the composer never picks them) */
  /* LOUNGE: Paris deep house with jazz in it – a soft swung four, a walking upright, Rhodes, a muted trumpet */
  { 122, 0.22f, S3(S_DORIAN, S_MIXOLYDIAN, S_DORIAN), FORM_CLUB, 0, DS_FOUR, BS_WALK, 1, 0.50f, 0.50f, 0.65f, 0.40f,
    { { R_DRUMS, "@CRISP KIT", "SOFT KIT" }, { R_BASS, "@UPRIGHT BASS", "WARM BASS PLUCKED" }, { R_CHORDS, "E PIANO", 0 },
      { R_LEAD, "@TRUMPET", "FM BRASS" }, { R_PERC, "LOUNGE KIT", 0 }, { R_PAD, "DREAMY PAD SOFT", 0 } } },
  /* AMBIENT: no beat, slow chords, long tails – air, a drone under it, a harp far away */
  { 68, 0.0f, S3(S_LYDIAN, S_IONIAN, S_DORIAN), FORM_AMBIENT, 0, DS_SPARSE, BS_SUSTAIN, 1, 0.15f, 0.20f, 0.35f, 0.35f,
    { { R_PAD, "HALO PAD", 0 }, { R_PAD, "CLOUD PAD", 0 }, { R_BASS, "DEEP DRONE", 0 },
      { R_PLUCK, "HARP", 0 }, { R_TEXTURE, "AIR", 0 }, { R_PAD, "REEL CHOIR", 0 } } },
  /* COSMIC SYNTH: a brass lead that swells, a string machine, the sequencer running, a rhythm box */
  { 104, 0.0f, S3(S_AEOLIAN, S_DORIAN, S_IONIAN), FORM_POP, 1, DS_FOUR, BS_ROLL, 0, 0.55f, 0.55f, 0.45f, 0.55f,
    { { R_DRUMS, "RHYTHM BOX", 0 }, { R_BASS, "MOOG ROUND", 0 }, { R_PAD, "STRING MACHINE", 0 },
      { R_LEAD, "CS BRASS", 0 }, { R_PLUCK, "BRIGHT PLUCK SQUARE", 0 }, { R_CHORDS, "CS BRASS", 0 } } },
  /* BOSSA NOVA: brushes, nylon and vibes */
  { 96, 0.10f, S3(S_DORIAN, S_IONIAN, S_LYDIAN), FORM_POP, 0, DS_BOSSA, BS_BOSSA, 1, 0.40f, 0.45f, 0.70f, 0.45f,
    { { R_DRUMS, "LOUNGE KIT", 0 }, { R_BASS, "@UPRIGHT BASS", "WARM BASS PLUCKED" }, { R_CHORDS, "NYLON", 0 },
      { R_PAD, "VIBES", 0 }, { R_LEAD, "FLUTE", 0 }, { R_CHORDS, "E PIANO", 0 } } },
  /* DOWNTEMPO: wide and slow – a soft broken beat, warm pads, tines, a breathy flute far off (22 Nov) */
  { 88, 0.12f, S3(S_DORIAN, S_AEOLIAN, S_LYDIAN), FORM_LOOP, 0, DS_BREAK, BS_SUSTAIN, 1, 0.35f, 0.40f, 0.55f, 0.40f,
    { { R_DRUMS, "FEATHER KIT", 0 }, { R_BASS, "SUEDE BASS", 0 }, { R_PAD, "WARM BLANKET", 0 },
      { R_CHORDS, "TINE PIANO", 0 }, { R_PLUCK, "NYLON PLUCK", 0 }, { R_TEXTURE, "MORNING MIST", 0 }, { R_LEAD, "BREATHY FLUTE", 0 } } },
  /* NU-METAL: drop-tuned power chords on a riff the bass and the kick lock to, a clean guitar for the verses, a piano
     hook, a string machine, the DJ's scratches – a song: soft verses, heavy choruses (24 Nov) */
  { 100, 0.0f, S3(S_AEOLIAN, S_PHRYGIAN, S_AEOLIAN), FORM_POP, 0, DS_METAL, BS_RIFF, 0, 0.85f, 0.60f, 0.45f, 0.50f,
    { { R_DRUMS, "METAL KIT", 0 }, { R_BASS, "DIRTY BASS", 0 }, { R_CHORDS, "DIST GUITAR", 0 },
      { R_PLUCK, "CLEAN GUITAR", 0 }, { R_LEAD, "GRAND PIANO", 0 }, { R_PAD, "STRING MACHINE", 0 }, { R_TEXTURE, "SCRATCHES", 0 } } },
  /* NU-METAL BALLAD: the slow ones – a grand, a clean guitar picking, strings, half time; the amp guitars held open */
  { 70, 0.0f, S3(S_AEOLIAN, S_DORIAN, S_AEOLIAN), FORM_POP, 0, DS_METAL, BS_RIFF, 0, 0.45f, 0.40f, 0.40f, 0.45f,
    { { R_DRUMS, "METAL KIT", 0 }, { R_BASS, "PICK BASS", 0 }, { R_CHORDS, "GRAND PIANO", 0 },
      { R_PLUCK, "CLEAN GUITAR", 0 }, { R_PAD, "REEL STRINGS", 0 }, { R_CHORDS, "DIST GUITAR", 0 } } },
  /* TRAP (4 Dec): half time at 140, the hats in sixteenths with rolls, an 808 on the kick that slides, a dark warm pad,
     an electric piano, a kalimba's figure, a soft lead – the trap beat pop took up around 2017 */
  { 140, 0.0f, S3(S_AEOLIAN, S_PHRYGIAN, S_HARMMINOR), FORM_POP, 0, DS_TRAP, BS_808, 0, 0.60f, 0.55f, 0.45f, 0.40f,
    { { R_DRUMS, "TRAP KIT", 0 }, { R_BASS, "808 BASS", 0 }, { R_PAD, "WARM PAD", 0 },
      { R_CHORDS, "E PIANO", 0 }, { R_PLUCK, "KALIMBA", 0 }, { R_LEAD, "SOFT LEAD", 0 } } },
  /* MELODIC EDM (4 Dec): slow and heavy at 90 (a stomp on every beat), minor and wistful – a pan flute's melody, a grand
     piano, a supersaw pad that pumps hard, a pluck, a sub; intro, build and drop */
  { 90, 0.0f, S3(S_AEOLIAN, S_AEOLIAN, S_HARMMINOR), FORM_CLUB, 0, DS_FOUR, BS_SUSTAIN, 0, 0.70f, 0.50f, 0.35f, 0.55f,
    { { R_DRUMS, "CLUB KIT", 0 }, { R_BASS, "SUB BASS", 0 }, { R_CHORDS, "GRAND PIANO", 0 },
      { R_PAD, "TRANCE ANTHEM", 0 }, { R_LEAD, "PAN FLUTE", 0 }, { R_PLUCK, "PLUCK", 0 } } },
  /* EPIC SCORE (14 Dec): the big film score – a church organ holding wide chords, strings and a choir behind it, an
     ostinato running in eighths, a sub under it all, and only a deep boom now and then for drums */
  { 72, 0.0f, S3(S_AEOLIAN, S_DORIAN, S_AEOLIAN), FORM_AMBIENT, 0, DS_SCORE, BS_SUSTAIN, 0, 0.45f, 0.30f, 0.30f, 0.22f,
    { { R_CHORDS, "DARK KEYS ORGAN", 0 }, { R_PAD, "DARK PAD SOFT", 0 }, { R_PAD, "SILK STRINGS", 0 }, { R_PLUCK, "REEL STRINGS", 0 },
      { R_BASS, "PURE SUB", 0 }, { R_DRUMS, "BOOM KIT", 0 } } },   /* (14 Dec: darker sounds, an octave lower at the start) */
  /* SCI-FI (14 Dec): slow and mysterious, a rainy neon city at night – no drums; brass swelling slowly on dark minor
     chords, a cold glass pad, a drone, a sub, and an arpeggio drifting far off in eighths with long echoes */
  /* (15 Dec, more of that film: 60 BPM, a slow brass lead singing on top – gliding, with vibrato –, rain falling,
     everything far away in a huge room) */
  { 60, 0.0f, S3(S_AEOLIAN, S_PHRYGIAN, S_DORIAN), FORM_AMBIENT, 0, DS_SPARSE, BS_SUSTAIN, 1, 0.30f, 0.25f, 0.35f, 0.28f,
    { { R_CHORDS, "CS BRASS", 0 }, { R_LEAD, "SOFT LEAD", 0 }, { R_PAD, "DARK PAD GLASS", 0 }, { R_PLUCK, "SYNTHWAVE ARP", 0 },
      { R_TEXTURE, "COLD DRONE GLASS", 0 }, { R_BASS, "PURE SUB", 0 }, { R_TEXTURE, "RAIN", 0 } } },
  /* SOFT GLASS (27 Dec): very calm, no drums, no percussion – slow soft chords on a piano, a soft pad and strings, glass
     overtones (a celesta, a glass pad, glass dust) and a deep drone under it */
  { 64, 0.0f, S3(S_IONIAN, S_LYDIAN, S_AEOLIAN), FORM_AMBIENT, 0, DS_SPARSE, BS_SUSTAIN, 1, 0.10f, 0.16f, 0.30f, 0.35f,
    { { R_CHORDS, "GRAND PIANO", 0 }, { R_PAD, "SOFT PAD", 0 }, { R_PAD, "GLASS PAD", 0 }, { R_PLUCK, "CELESTA", 0 },
      { R_TEXTURE, "GLASS DUST", 0 }, { R_BASS, "DEEP DRONE", 0 }, { R_PAD, "REEL STRINGS", 0 } } },
  /* SLOW HAND ROCK (27 Dec): a warm 70s rock ballad, unhurried – guitars picking and strumming, an organ held under them,
     a soft kit on a slow backbeat, a round bass, a singing lead guitar */
  { 72, 0.0f, S3(S_IONIAN, S_MIXOLYDIAN, S_IONIAN), FORM_POP, 0, DS_80S, BS_SUSTAIN, 0, 0.40f, 0.35f, 0.35f, 0.45f,
    { { R_DRUMS, "SOFT KIT", 0 }, { R_BASS, "PICK BASS", 0 }, { R_CHORDS, "NYLON", 0 }, { R_PLUCK, "CLEAN GUITAR", 0 },
      { R_PAD, "ORGAN", 0 }, { R_LEAD, "LEAD GUITAR", 0 } } },
};
static float sty_feel(int f) { const of_sty *t = &STY[S.style % ST_COUNT]; return f == F_ENERGY ? t->energy : t->density; }   /* what the style asks (bass_more) */

/* ---- the audio flow: a session from TPL -------------------------------------------------------------------------- */
static void comp_tmpl(uint32_t seed)
{
  of_tmpl t; memcpy(&t, (const void *)&TPL, sizeof t);
  memset(&S, 0, sizeof S);
  S.seed = seed;
  uint32_t r = seed * 747796405u + 2891336453u;
  float base[F_COUNT];
  base[F_ENERGY] = vd_clamp(t.energy, 0.0f, 1.0f); base[F_DENSITY] = vd_clamp(t.density, 0.0f, 1.0f);
  base[F_SWING] = vd_clamp(t.swing, 0.0f, 1.0f); base[F_GROOVE] = 0.5f; base[F_BRIGHT] = vd_clamp(t.bright, 0.0f, 1.0f);
  base[F_MOOD] = t.scale == S_IONIAN || t.scale == S_LYDIAN || t.scale == S_MIXOLYDIAN ? 0.7f : 0.3f;
  base[F_COMPLEX] = vd_clamp(t.complexity, 0.0f, 1.0f);
  S.h.root = (uint8_t)(t.key >= 0 && t.key < 12 ? t.key : of_ri(&r, 12));
  S.h.scale = t.scale % S_COUNT;
  int L = t.plen == 8 || t.plen == 16 ? t.plen : 4;
  for (int i = 0; i < OF_MAXBARS; i++) S.h.prog[i] = t.prog[i % L] % 7;
  S.h.plen = (uint8_t)L; S.h.user = t.pmode ? 1 : 0; S.h.sevenths = t.sevenths < CH_LV_N ? t.sevenths : CH_LV_N - 1;   /* (CHORDS: TRIADS .. 13THS, as the KEY page's – 2 Dec) */
  S.h.bpm = vd_clamp(t.bpm, 40.0f, 240.0f);
  S.meter = (uint8_t)(t.meter % MT_COUNT); g_meter = S.meter; g_bl = MT_BL[g_meter];   /* METER */
  S.dstyle = t.dstyle; S.bstyle = t.bstyle; S.style = t.style;
  int n = t.nl > TP_LAYERS ? TP_LAYERS : t.nl;
  S.h.style1 = (uint8_t)(n && t.style < ST_COUNT ? t.style + 1 : 0);   /* (an empty groove: no style to show) */
  if (n && S.composer == CM_OFF) S.composer = CM_EVOLVES;   /* (MANUAL switched it off: a composed song has it on again) */
  S.h.comp = (uint8_t)(1 + (r >> 9) % 255u);              /* a composition of its own (patterns from another bring their tempo) */
  for (int i = 0; i < n && i < OF_LAYERS; i++) {
    int role = t.role[i];
    if (!role || role >= R_TAKE) continue;
    layer_setup(i, role, &r, base);
    int c = t.snd[i];
    if (c != TP_NONE && !(c & TP_PACK) && snd_ok(c) && ((snd_patch(c)->engine == E_DRUM) == (role == R_DRUMS || role == R_PERC))) {
      S.L[i].preset = (uint16_t)c; S.L[i].patch = *snd_patch(c); S.L[i].engine = S.L[i].patch.engine;
    }                                                      /* (a pack sound: the control flow loads it onto the layer next) */
    if (role != R_DRUMS && role != R_PERC) S.L[i].feel[F_SWING] *= 0.6f;
    if (t.style == ST_DOWNTEMPO) {                         /* DOWNTEMPO: wide, a long room, hardly pumping */
      of_layer *ly = &S.L[i];
      if (ly->pump > 0.08f) ly->pump = 0.08f;
      if (role != R_DRUMS && role != R_BASS) { if (ly->rev < 0.45f) ly->rev = 0.45f; if (ly->width < 0.6f) ly->width = 0.6f; }
      if (role == R_LEAD || role == R_PLUCK) { if (ly->dly < 0.25f) ly->dly = 0.25f; }
    }
    if (t.style == ST_NUMETAL || t.style == ST_NUBALLAD) {   /* NU-METAL: no pumping; the amp guitars wide and close, the rest in a room */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f;
      if (role == R_CHORDS && nm_amp(ly)) { ly->width = 0.85f; if (ly->rev > 0.12f) ly->rev = 0.12f; ly->dly = 0.0f; }
      else if (role == R_PLUCK) { if (ly->dly < 0.22f) ly->dly = 0.22f; if (ly->rev < 0.30f) ly->rev = 0.30f; }
      else if (role != R_DRUMS && role != R_BASS) { if (ly->rev < (t.style == ST_NUBALLAD ? 0.40f : 0.25f)) ly->rev = t.style == ST_NUBALLAD ? 0.40f : 0.25f; }
    }
    if (t.style == ST_TRAP) {                              /* TRAP: no pumping (the 808 is the low end), the bass dry and centred */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f;
      if (role == R_BASS) { ly->rev = 0.0f; ly->dly = 0.0f; ly->width = 0.0f; ly->level *= 0.75f; }   /* (the 808 carries the low end: 2.5 dB of room) */
      else if (role != R_DRUMS && ly->rev < 0.30f) ly->rev = 0.30f;
    }
    if (t.style == ST_MELODIC) {                           /* MELODIC EDM: the pad pumps hard, the melody and the piano in a big room */
      of_layer *ly = &S.L[i];
      if (role == R_PAD) { if (ly->pump < 0.55f) ly->pump = 0.55f; if (ly->width < 0.7f) ly->width = 0.7f; }
      else if (role == R_LEAD || role == R_CHORDS || role == R_PLUCK) { if (ly->rev < 0.35f) ly->rev = 0.35f; if (role == R_LEAD && ly->dly < 0.20f) ly->dly = 0.20f; }
    }
    if (t.style == ST_CALM) {                              /* AMBIENT: far away, no pumping */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f; if (ly->rev < 0.55f) ly->rev = 0.55f; if (ly->dly < 0.25f) ly->dly = 0.25f; if (ly->width < 0.6f && role != R_BASS) ly->width = 0.6f;
    }
    if (t.style == ST_SCORE) {                             /* EPIC SCORE: wide and far, the ostinato in eighths, no pumping */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f;
      if (role != R_BASS && role != R_DRUMS) { if (ly->width < 0.85f) ly->width = 0.85f; if (ly->rev < 0.50f) ly->rev = 0.50f; }
      if (role == R_PLUCK) { ly->arp_on = 1; ly->arp_mode = 2; ly->arp_rate = 1; ly->arp_oct = 2; ly->arp_len = 0.6f; }   /* AM_UPDOWN, AR_8 */
      if (role == R_CHORDS || role == R_PAD || role == R_PLUCK) ly->oct = -1;   /* low and dark to begin with (TRANSPOSE -1; up by hand) */
      if (role == R_CHORDS || role == R_PAD || role == R_BASS) { ly->tie = 1; ly->tie_set = 1; }   /* TIE: long chords hold on */
    }
    if (t.style == ST_GLASS) {                             /* SOFT GLASS (27 Dec): the pads far under the piano and the glass, wide */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f;
      if (role == R_PAD) { ly->level *= 0.45f; if (ly->width < 0.8f) ly->width = 0.8f; }
      if (role == R_TEXTURE) ly->level *= 0.7f;
      if (role == R_CHORDS) ly->level *= 0.65f;            /* (the chords softer too – the celesta's glass on top) */
      if (role != R_BASS && ly->rev < 0.45f) ly->rev = 0.45f;
    }
    if (t.style == ST_SCIFI) {                             /* SCI-FI: a big dark room, the arpeggio far off in eighths with long echoes */
      of_layer *ly = &S.L[i]; ly->pump = 0.0f;
      if (role != R_BASS) { if (ly->width < 0.85f) ly->width = 0.85f; if (ly->rev < 0.70f) ly->rev = 0.70f; }
      if (role == R_PLUCK) { ly->arp_on = 1; ly->arp_mode = 2; ly->arp_rate = 1; ly->arp_oct = 2; ly->arp_len = 0.5f; if (ly->dly < 0.45f) ly->dly = 0.45f; }   /* AM_UPDOWN, AR_8; far back */
      if (role == R_LEAD) {                              /* the singing brass lead: slow glides, a slow wide vibrato, long echoes */
        float g = 0.18f; memcpy(ly->lglide_b, &g, 4); if (ly->patch.engine == E_ANALOG) ly->patch.p.an.glide = g;   /* (GLIDE: an analog sound has its own) */
        of_lfo *o = &ly->lfo[0]; memset(o, 0, sizeof *o); o->on = 1; o->shape = LFS_SINE; o->rate = 5.2f; o->dest = LFD_PITCH; o->depth = 0.016f;
        if (ly->dly < 0.35f) ly->dly = 0.35f; ly->tie = 1; ly->tie_set = 1;
      }
      if (role == R_TEXTURE) ly->width = 1.0f;          /* the drone and the rain: all around */
      { /* (15 Dec) the tracks' levels matched by measure (each track's loudness in the mix, the CHORDS the reference): the
           LEAD 2 dB under the chords (a soft one; 15 Dec: 4 dB down, no fright), the BASS level with them, the PAD 3 dB under, the ARP far (10 dB under) but heard,
           the drone and the rain 12–13 dB under – a bed, not a wall */
        static const float LV[R_COUNT] = { [R_CHORDS] = 0.55f, [R_LEAD] = 0.81f, [R_PAD] = 0.55f, [R_PLUCK] = 0.65f, [R_BASS] = 0.74f };
        if (LV[role] > 0.0f) ly->level = LV[role];
        if (role == R_TEXTURE) ly->level = (snd_ok(ly->preset) && !strcmp(snd_name(ly->preset), "RAIN")) ? 0.20f : 0.30f;   /* (the rain, a drone: a whisper, about 20 dB under the chords – 15 Dec) */
      }
      if (role == R_CHORDS && ly->dly < 0.20f) ly->dly = 0.20f;
      if (role == R_CHORDS || role == R_PAD || role == R_TEXTURE || role == R_BASS) { ly->tie = 1; ly->tie_set = 1; }   /* TIE: long chords hold on */
    }
    if (t.style == ST_COSMIC) {                            /* COSMIC SYNTH: the sequencer on the pluck, the hall on the brass */
      of_layer *ly = &S.L[i];
      if (role == R_PLUCK) { ly->arp_on = 1; ly->arp_mode = 2; ly->arp_rate = 3;   /* AM_UPDOWN, AR_16 (of_arp.h, after this: checked there) */ ly->arp_oct = 2; ly->arp_len = 0.5f; }
      if (role == R_LEAD || role == R_PAD) { if (ly->rev < 0.45f) ly->rev = 0.45f; if (ly->dly < 0.20f) ly->dly = 0.20f; }
    }
  }
  /* the form: your sections, or a loop */
  S.root0 = S.h.root; S.keychg = t.keychg ? 1 : 0;
  S.htags = ST_HTAGS[S.style % ST_COUNT]; S.hcolour = hc_set(hc_pct(ST_HCOL[S.style % ST_COUNT]));   /* CHORD COLOUR: the style's */
  if (!t.pmode && L == 4) prog_roll(&r, S.h.prog, 0, S.hx, S.hq);   /* EACH ITS OWN: the composer's, from the style's own chords */
  else if (hc_pct(S.hcolour) >= 70) prog_rich(&r, S.h.prog, S.hq, OF_BARS);   /* RICH: your chords with their sevenths and ninths */
  else prog_ext(&r, S.h.prog, S.hx, S.hq, L);           /* (the style's rule: lo-fi never a plain triad) */
  memcpy(S.progs[0], S.h.prog, OF_BARS); memcpy(S.pcx[0], S.hx, OF_BARS); memcpy(S.pcq[0], S.hq, OF_BARS);
  prog_roll(&r, S.progs[1], S.progs[0], S.pcx[1], S.pcq[1]); prog_roll(&r, S.progs[2], S.progs[1], S.pcx[2], S.pcq[2]);   /* the chorus's, the bridge's */
  if (!t.pmode && L == 4) prog_take(0);                  /* (two bars a chord where the style holds them) */
  S.form = FORM_LOOP; S.nsec = 0; S.sec = 0; S.keychg = 0; S.arc_on = 0;   /* (a groove is a loop: COMPOSE A SONG makes a song) */
  comp_grids(&r);
  for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role) gen_layer(i);
  if (S.form != FORM_LOOP) song_harmony();
}

#endif
