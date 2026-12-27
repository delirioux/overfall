/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – shared types, the session state and the hand-over between the two flows.
 *
 * Flows: the control flow (vibe_on_event, vibe_on_draw) and the audio flow (vibe_on_audio) may run at the same time.
 *   control -> audio: commands through one single-writer/single-reader ring (cmd_*).
 *   audio -> control: values of 32 bits or less, each with one writer (the "pub" fields), read by the display.
 *   The session itself (layers, parts, patches) is owned by the audio flow after vibe_on_init.
 */
#ifndef OF_CORE_H
#define OF_CORE_H
#include "vibe.h"
#include "vibe_dsp.h"

/* the few libc functions the SDK provides (README: "Available from the SDK") */
typedef __SIZE_TYPE__ of_size_t;
void *memset(void *d, int c, of_size_t n);
void *memcpy(void *d, const void *s, of_size_t n);
of_size_t strlen(const char *s);
int strcmp(const char *a, const char *b);

#define OF_LAYERS      16
#define OF_VOICES      64      /* synth voices, shared by all layers */
#define OF_DVOICES     16      /* drum voices, their own pool */
#define OF_STEPS       16      /* steps per bar */
#define OF_BARS        4       /* bars of the chord progression and of a generated part */
#define OF_MAXBARS     16      /* the longest part (a caught take) */
/* METER (per groove): a bar is g_bl sixteenths – 16 in 4/4, 12 in 3/4 and 6/8, 20 in 5/4, 14 in 7/8, 24 in 12/8.
 * OF_STEPS stays the 4/4 bar (arrays are sized by it; the composer writes another METER on its own frame, of_comp.h);
 * the sequencer runs on g_bl */
enum { MT_44, MT_34, MT_68, MT_128, MT_54, MT_78, MT_58A, MT_58B, MT_88A, MT_88B, MT_78B, MT_78C, MT_COUNT };   /* (25 Nov: the odd groupings – new ones at the end, a stored METER stays) */
static const uint8_t MT_BL[MT_COUNT] = { 16, 12, 12, 24, 20, 14, 10, 10, 16, 16, 14, 14 };
static const char *const MT_NAME[MT_COUNT] = { "4/4", "3/4", "6/8", "12/8", "5/4", "7/8", "5/8 2+3", "5/8 3+2", "8/8 3+3+2", "8/8 3+2+3", "7/8 3+2+2", "7/8 2+3+2" };
static const char *const MT_WHAT[MT_COUNT] = { "FOUR BEATS: EVERYTHING FROM DISCO TO TECHNO", "THREE BEATS: THE WALTZ",
                                               "TWO BEATS OF THREE EIGHTHS: A ROLLING SIX", "FOUR BEATS OF THREE EIGHTHS: SLOW BLUES, A SHUFFLE",
                                               "FIVE BEATS: THREE AND TWO", "SEVEN EIGHTHS: TWO, TWO AND THREE",
                                               "FIVE EIGHTHS: TWO AND THREE", "FIVE EIGHTHS: THREE AND TWO",
                                               "EIGHT EIGHTHS: THREE, THREE AND TWO", "EIGHT EIGHTHS: THREE, TWO AND THREE",
                                               "SEVEN EIGHTHS: THREE, TWO AND TWO", "SEVEN EIGHTHS: TWO, THREE AND TWO" };
/* the beats in a bar (sixteenths from the bar line): where the count-in clicks, where a note is "on the beat" */
static const uint32_t MT_BEATS[MT_COUNT] = { 0x1111u, 0x111u, 0x41u, 0x41041u, 0x11111u, 0x111u, 0x11u, 0x41u, 0x1041u, 0x441u, 0x441u, 0x411u };
static int g_bl = 16, g_meter;           /* the bar now, in sixteenths; its METER (the audio flow sets them) */
static int mt_beat(int s) { return (MT_BEATS[g_meter % MT_COUNT] >> (s % 32)) & 1; }
/* a METER counted in eighths (beats of two and three: 6/8, 12/8, 7/8, 5/8, 8/8) */
static int mt_eighths(int m) { return m == MT_68 || m == MT_128 || m == MT_78 || m >= MT_58A; }
/* the bar's last beat, in sixteenths (4/4: 4; 6/8, 12/8, 7/8 2+2+3: 6; 5/8 3+2: 4 …) */
static int mt_lastbeat(void) { int bl = MT_BL[g_meter % MT_COUNT], at = 0; for (int s = 1; s < bl && s < 32; s++) if (mt_beat(s)) at = s; return bl - at; }
#define OF_CYCLE       (g_bl * OF_MAXBARS)   /* the sequencer's loop, in steps (sixteen bars) */
#define OF_POLY        4       /* notes per step per layer */
#define OF_VARS        64      /* VARIATION: the part as made (0) and 64 others from the same sound */
#define OF_SUB         16      /* control-rate sub-block (samples) */

/* ---- roles and engines ---------------------------------------------------------------------------------------- */
enum of_role { R_NONE, R_DRUMS, R_BASS, R_CHORDS, R_PAD, R_LEAD, R_PLUCK, R_PERC, R_TEXTURE, R_TAKE, R_INPUT, R_AUDIO, R_COUNT };
enum of_engine { E_NONE, E_ANALOG, E_FM, E_DRUM, E_SAMPLE, E_PHYS, E_WAVE, E_GRAIN, E_REEL, E_COUNT };

static const char *const ROLE_NAME[R_COUNT] = { "", "DRUMS", "BASS", "CHORDS", "PAD", "LEAD", "PLUCK", "PERC", "SFX", "TAKE", "INPUT", "AUDIO" };
static const char *const ENGINE_NAME[E_COUNT] = { "", "ANALOG", "FM", "DRUM", "SAMPLE", "PHYS", "WAVE", "GRAIN", "REELTAPE" };
#define ENGINE_LABEL(role, eng) ((role) == R_INPUT ? "AUDIO IN" : (role) == R_AUDIO ? "TAPE" : ENGINE_NAME[(eng) % E_COUNT])
/* the pads light in role colours; the screen stays teal */
/* (a set for each way of seeing colour – the look worn picks it, ROLE_COLOUR in of_ui.h: the usual one, and the looks DEUTAN,
 * PROTAN, TRITAN and GREY, chosen so that any two roles stay apart as those eyes see them; GREY by brightness alone) */
static const uint32_t ROLE_PAL[5][R_COUNT] = {
  { 0x000000, 0xF08A3C, 0xE5484D, 0x1FB8C9, 0x9B7BF0, 0xF0C84A, 0x5FD38D, 0xF07B4A, 0x5B8DEF, 0xF07BB8, 0xE8F4F2, 0x6FE3D2 },
  { 0x000000, 0xFFB329, 0xCB3F08, 0x1FB8C9, 0x0AE4FF, 0x6ADDA3, 0x72A96F, 0xFF8400, 0x578DED, 0xB95190, 0xE8F4F2, 0xE4FE83 },
  { 0x000000, 0xF28D40, 0xE25F7D, 0x1FB8C9, 0x2D98FE, 0xFFFF97, 0x72D8A2, 0xEC6B12, 0x4E6CD4, 0x81D6FD, 0xE8F4F2, 0xE4D41B },
  { 0x000000, 0xF3861D, 0xDC3E37, 0x1FB8C9, 0xCAC7C2, 0x65F1AF, 0x7F801B, 0xF7A18D, 0xA992DA, 0xB741BE, 0xE8F4F2, 0x4D8BAE },
  { 0x000000, 0xFFFFFF, 0x6C6C6C, 0xD2D2D2, 0x989898, 0xE8E8E8, 0xB4B4B4, 0xC4C4C4, 0x7A7A7A, 0xA6A6A6, 0xF4F4F4, 0x8A8A8A } };

/* ---- feel: per layer, 0..1 ------------------------------------------------------------------------------------- */
enum of_feel { F_ENERGY, F_DENSITY, F_SWING, F_GROOVE, F_BRIGHT, F_MOOD, F_COMPLEX, F_COUNT };

/* ---- patches -------------------------------------------------------------------------------------------------- */
typedef struct {
  uint8_t wave1, wave2;          /* 0 saw, 1 square, 2 triangle, 3 sine */
  float tune2, detune, mix2;     /* semitones, cents, 0..1 */
  float noise;                   /* 0..1 */
  float cutoff, res, env_amt;    /* Hz, 0..1, octaves */
  float fa, fd, fs, fr;          /* filter envelope (s, s, 0..1, s) */
  float aa, ad, as, ar;          /* amp envelope */
  float drive;                   /* 0..1 */
  float glide;                   /* s */
} an_patch;

typedef struct {
  uint8_t algo;                  /* 0: 4>3>2>1  1: (2>1)+(4>3)  2: (2+3+4)>1  3: 4>(1,2,3) */
  float ratio[4], level[4];      /* op 1 is the main carrier */
  float decay[4], sustain[4];    /* per-op envelope: decay s, sustain 0..1 */
  float feedback;                /* op 4 self-modulation */
  float attack, release;         /* amp */
  float vel_bright;              /* velocity -> modulation depth */
} fm_patch;

typedef struct {
  float tune;                    /* semitones for the whole kit */
  float kick_decay, kick_punch;  /* s, 0..1 */
  float snare_tone, snare_snap;  /* 0..1 */
  float hat_decay, hat_tone;     /* s, 0..1 */
  float drive;
  uint8_t kick_kind, snare_kind, hat_kind;   /* KK_*, SK_*, HK_* (0: as before 1.0 – old sessions keep their zeros) */
} dr_patch;
enum { KK_ROUND, KK_909, KK_808, KK_ACOUSTIC, KK_HARD, KK_LOFI, KK_CONCERT, KK_N };
enum { SK_CLASSIC, SK_909, SK_808, SK_BRUSH, SK_CRACK, SK_ACOUSTIC, SK_MARCH, SK_N };
enum { HK_NOISE, HK_METAL, HK_DARK, HK_ACOUSTIC, HK_N };

/* PHYSICAL: a modelled instrument */
enum { PM_STRING, PM_BLOWN, PM_MARIMBA, PM_VIBES, PM_BELL, PM_KALIMBA,
       PM_RAIN, PM_DROPS, PM_FALLS, PM_THUNDER,   /* nature (SFX): rain, droplets, a waterfall, rolling thunder */
       PM_SLEIGH, PM_HANDBELL, PM_CHURCH, PM_CELESTA,   /* Christmas: struck metal, as the bars and bells */
       PM_EGTR, PM_DGTR, PM_SCRATCH, PM_COUNT };   /* NU-METAL (24 Nov): an electric guitar clean and through an amp, a turntable scratch */
static inline int pm_str(int t) { return t == PM_STRING || t == PM_EGTR || t == PM_DGTR; }   /* (the plucked strings) */
#define PM_NATURE PM_RAIN                 /* nature's models: one voice a layer, it goes on while held */
static inline int pm_nature(int t) { return t >= PM_RAIN && t <= PM_THUNDER; }
typedef struct {
  uint8_t type;
  float decay;                   /* s: how long it rings */
  float bright;                  /* 0..1: the loop filter / the upper modes */
  float body;                    /* 0..1: the string's box */
  float hard;                    /* 0..1: the pick / mallet / breath noise */
  float detune;                  /* the upper modes off their ratios, % */
  float release;                 /* s */
  float vib;                     /* vibrato (blown) / the vibraphone's fans */
} pm_patch;

/* WAVETABLE */
typedef struct {
  uint8_t table;                 /* of_engines.h WT_NAME */
  float pos, pos_env, pos_decay; /* the frame 0..1, the envelope's push and its time */
  float lfo_rate, lfo_pos;       /* Hz (in turns per second), its depth on the position */
  float detune;                  /* cents of the second oscillator, 0 = one */
  float cutoff, res, env_amt;    /* the filter, the envelope on it (octaves) */
  float aa, ad, as, ar;          /* the amp */
} wt_patch;

/* REELTAPE: a tape per key, as the 1960s tape keyboards – a few simple knobs */
enum { ME_STRINGS, ME_FLUTE, ME_CHOIR, ME_BRASS, ME_N };
typedef struct {
  uint8_t tape;                  /* ME_*: what is on the tapes */
  float tone;                    /* 0..1: dark .. bright */
  float wobble;                  /* 0..1: wow and flutter of the tape */
  float age;                     /* 0..1: a worn tape – hiss, duller, a level that drifts */
  float attack;                  /* s */
  float length;                  /* s: how long a tape runs (a real one: 8 s); 0 = for ever */
  float release;                 /* s */
  uint8_t vel;                   /* 1: the keys play loud and soft; 0: every key the same, as the real ones */
} me_patch;

/* GRAIN: a cloud of short grains from a source – one of Overfall's own, or a sample */
typedef struct {
  uint8_t src;                   /* 0 voices, 1 glass, 2 breath (made at start); 3 = the sample smp */
  uint8_t smp;
  float size;                    /* s: a grain's length */
  float density;                 /* grains a second */
  float spray;                   /* 0..1: how far around the position they are taken */
  float pos, scan;               /* where in the source (0..1), how fast that moves (turns a second) */
  float detune;                  /* cents of random pitch per grain */
  float aa, ar;                  /* the cloud's attack and release */
  float root;                    /* a sample's own pitch (MIDI), 0 = unknown */
} gr_patch;

/* a pedal on a board: its type, on, four values (of_live.h names them) */
typedef struct { uint8_t type, on, mode, spare; float p[4]; } of_pedal_cfg;   /* mode (24 Nov, from the padding: same size): AUTOTUNE 1 = CHROMATIC */
/* LFO (K3, of_lfo.h): a wave that moves one thing – the level, the place, the pitch or a SOUND setting */
enum { LFD_NONE, LFD_LEVEL, LFD_PAN, LFD_PITCH, LFD_SOUND, LFD_COUNT };
enum { LFS_SINE, LFS_TRI, LFS_UP, LFS_DOWN, LFS_SQUARE, LFS_SH, LFS_DRIFT, LFS_COUNT };
#define LF_NSYNC 8                       /* in time: 1/16, 1/8, 1/4, 1/2, 1, 2, 4, 8 bars */
typedef struct {
  uint8_t on, shape, sync, dest;         /* sync: 1 = rate is a LF_NSYNC index, in time; 0 = Hz */
  float rate, depth;                     /* index or Hz; -1..1 */
  uint16_t pid, off;                     /* LFD_SOUND: the setting (SOUND's id: engine << 8 | row << 2 | knob), its place */
  uint8_t log, _r[3];                    /* LFD_SOUND: 1 = it moves in octaves (a frequency) */
  float lo, hi;                          /* LFD_SOUND: its range */
} of_lfo;
#define OF_PEDALS 10                    /* the pedals one board holds (the kinds: of_live.h PD_COUNT) – saved, keep it */

/* a sample as an instrument: one sample across the keys (PLAY) or a hit at its own pitch (HIT) */
enum { SM_HIT, SM_PLAY, SM_KIT, SM_MULTI, SM_SLICE };   /* KIT, MULTI, SLICE: smp is a kit (of_samples.h) */
typedef struct {
  uint8_t smp, mode;              /* the sample (of_samples.h), SM_* */
  float root;                     /* the note the sample sounds at (PLAY) */
} sm_patch;

typedef struct {
  uint8_t engine;
  union { an_patch an; fm_patch fm; dr_patch dr; sm_patch sm; pm_patch pm; wt_patch wt; gr_patch gr; me_patch me;
          uint8_t room[124]; } p;          /* room: frozen for 1.0 – an engine may grow into it, the size stays */
} of_patch;

/* ---- parts ---------------------------------------------------------------------------------------------------- */
/* a part's grid (RATE): its own steps per 4/4 bar – each step its own note(s); the sequencer still counts sixteenths,
 * a step off that grid sounds between them, where it falls */
enum { RT_16, RT_8, RT_8T, RT_16T, RT_5, RT_32, RT_COUNT };
static const uint8_t RT_SPB[RT_COUNT] = { 16, 8, 12, 24, 20, 32 };
static const char *const RT_NAME[RT_COUNT] = { "1/16", "1/8", "1/8T", "1/16T", "QUINT", "1/32" };
static const char *const RT_WHAT[RT_COUNT] = { "SIXTEENTHS: FOUR TO A BEAT", "EIGHTHS: TWO TO A BEAT", "EIGHTH TRIPLETS: THREE TO A BEAT",
                                               "SIXTEENTH TRIPLETS: SIX TO A BEAT", "QUINTUPLETS: FIVE TO A BEAT", "THIRTY-SECONDS: EIGHT TO A BEAT" };
#define RT_STEPS_MAX 256                 /* the part's steps (OF_STEPS * OF_MAXBARS): a finer grid, fewer bars */
typedef struct {
  uint8_t n;                     /* notes this step (0 = rest) */
  uint8_t note[OF_POLY];
  uint8_t vel;                   /* 1..127 */
  uint8_t len;                   /* in 1/4 steps (4 = one 16th) */
  uint8_t hand : 1;              /* 1 = a hand edit: kept when the part evolves */
  uint8_t roll : 3;              /* ROLL (4 Dec): the step's hits, 0 one, 1..4 = x2 x3 x4 x6, evenly inside the step (ROLL_N) */
  uint8_t      : 4;
} of_step;                       /* (still 8 bytes: hand and roll share the byte hand had, an older save reads roll 0) */
static const uint8_t ROLL_N[5] = { 1, 2, 3, 4, 6 };
static const char *const ROLL_NAME[5] = { "OFF", "X2", "X3", "X4", "X6" };

typedef struct {
  uint8_t role, engine;
  uint8_t mute, solo;
  float level, pan, pump, rev;   /* level 0..1 (fader), pan -1..1, pump 0..1, reverb send 0..1 */
  float width, dly;              /* stereo ensemble 0..1, delay send 0..1 */
  float feel[F_COUNT];
  uint16_t preset;              /* the sound (of_synth.h snd_*): built-in, yours, the library's */
  of_patch patch;
  uint8_t bars;                  /* the part's length: 4 for generated parts, 4/8/16 for takes */
  of_step part[OF_STEPS * OF_MAXBARS];
  uint32_t seed;
  uint8_t au;                    /* R_AUDIO: its slot in the audio pool */
  uint8_t bar0;                  /* R_AUDIO: the bar of the cycle the take started on */
  uint8_t smp_src, smp;          /* R_AUDIO: 1 = it plays sample smp as a loop (else a CATCH take) */
  uint16_t loop_steps;           /* R_AUDIO from a sample: the loop's length in steps */
  float loop_bpm;                /* R_AUDIO from a sample: the loop's own tempo */
  float expr_cut;                /* the expression pedal: 0 = full, 1 = silent (0 after a reset: full) */
  uint8_t sustain;               /* the sustain pedal is down on this layer */
  float feel_t[F_COUNT];         /* where a feel control is going (FEEL glides to the next bar) */
  uint8_t feel_pend;
  uint8_t cue;                   /* heard in the headphones (PHONES), even while muted in the mix */
  /* R_AUDIO, the TAPE page: how the take or the loop is played */
  int8_t tp_pitch;               /* semitones */
  uint8_t tp_keep;               /* 1 = the pitch stays when the tempo changes (else varispeed) */
  int8_t tp_speed;               /* -1 half, 0 as recorded, 1 double */
  uint8_t tp_rev, tp_chop;       /* reverse; chop: 0 off, 1 shuffle, 2 stutter, 3 reverse slices */
  float tp_cut, tp_res;          /* the filter: 0.5 open, below low-pass, above high-pass */
  uint8_t pb;                    /* its pedalboard state (of_live.h pbs), 0 = none */
  /* E_SAMPLE, the TRACKER page: the tracker's tricks */
  float am_bits, am_rate;        /* 0 = clean .. 1 = 2 bits / a 32nd of the rate */
  uint8_t am_arp;                /* 0 off, 1 0-4-7, 2 0-3-7, 3 0-7-12, 4 0-12 */
  float am_slide;                /* 0 off .. 1 a slow slide from the last note */
  uint8_t am_pp;                 /* ping-pong while a note is held */
  uint8_t am_retrig;             /* 0 off, 1 every 16th, 2 every 32nd */
  /* Siren Space (of_space.h) */
  float sp_az, sp_dist, sp_h;    /* degrees (-180..180, 0 front), 0 close .. 1 far, -1 below .. +1 above */
  uint8_t sp_move, sp_bars;      /* MV_*, a turn in 1/2/4/8/16 bars, or 1/2, 1/4, 1/8 bar (of_space.h SP_BARS) */
  float sp_depth;                /* how far it sways / flies */
  uint8_t board_n;
  of_pedal_cfg board[OF_PEDALS]; /* its own pedalboard (FX, K5) */
  /* the layer page */
  int8_t oct;                    /* TRANSPOSE: octaves, -3..3 (not on drums and kits) */
  uint8_t var;                   /* VARIATION: 0 = the part as made; others: other notes from the same sound */
  /* ARP / GATE (K4) */
  uint8_t arp_on, arp_mode, arp_rate, arp_oct;   /* AM_*, AR_* (of_arp.h), 1..4 octaves */
  float arp_len;                 /* a note's length, 0.1..1 of the step */
  uint8_t gt_on, gt_rate, gt_len;/* the trance gate: on, GR_*, the pattern's steps (4..16) */
  uint16_t gt_pat;               /* bit k: step k open */
  float gt_depth, gt_smooth;     /* how far a closed step goes down 0..1; 0 hard .. 1 soft */
  /* TAPE: the loop points (the wheel): where it starts and how long it is, in steps; 0 long = the whole loop */
  uint16_t tp_lstart, tp_llen;             /* bits: feel controls on their way */
  of_lfo lfo[2];                 /* LFO (K3): two per layer */
  uint8_t swing8;                /* SWING's eighths: the and of each beat swung toward the triplet (it travels with the layer, into patterns) */
  uint8_t comp;                  /* LC_*: the composer writes along (AUTO) or only when asked (WRITE on SEQ) */
  uint8_t hum;                   /* HUMANIZE 0..100: each note a little early or late, a little softer or harder */
  uint8_t trim[8];               /* TRIM, a CATCH take: where it starts and ends in it (two uint32, samples from the take's
                                    start; 0 = the end): the cut start falls on the downbeat */
  uint8_t once;                  /* PLAYS: 0 every pass; 1 once at every section's start; 2 + SC_*: once when that section
                                    starts; (FIRE: once from the next bar, any time) – its bars, then silent */
  uint8_t rate;                  /* RT_*: the part's grid – its steps per bar (0 = 1/16, sixteen) */
  uint8_t xfade;                 /* SEGUE: 1 fades out over its pattern, 2 fades in (only while patterns play) */
  uint8_t ans_src, ans_mode, ans_when, ans_len;   /* COMPOSER ANSWERS (of_answer.h): what it listens to (255: what you play
                                    on any other layer), AM2_*, 0 in turn / 1 behind, 1-2-4 bars */
  int8_t ans_shift;              /* its notes moved within the key, in scale steps (0, 2 a third, 4 a fifth, 7 an octave, -7) */
  /* TAPE's STRETCH (K2): the 90s sampler's time-stretch – slices read at their own speed, so the pitch stays */
  int8_t st_x;                   /* -2..6: 1/2x, 3/4x, as recorded (0), 1.5x, 2x, 3x, 4x, 6x, 8x longer */
  uint8_t st_grain;              /* a slice, ms (0 = 30) */
  uint8_t st_smooth;             /* 0 a hard cut (the buzz) .. 100 slices crossfaded */
  uint8_t st_bits;               /* 0 full, 1 12-bit at half the rate, 2 8-bit at a quarter */
  uint8_t voices;                /* VOICES (22 Nov): 0 as the part has it (bass, lead, take: one note), 1 CHORDS, 2 ONE NOTE */
  uint8_t pkind;                 /* PK_* (24 Nov): what a PERCUSSION lane plays – 0 as the style has it (shakers, rims, toms; congas,
                                    claves, a tambourine where the style wants them), else CONGAS, CLAVES, COWBELL, TAMBOURINE, TOMS */
  uint8_t lglide_b[4];           /* GLIDE (25 Nov) for FM, WAVE and PHYS (analog has its own): s, a float kept as bytes (0 = off; the spare's
                                    place, so no padding moves) – read with memcpy (ly_glide) */
  uint8_t tie;                   /* TIE (26 Nov): 1 = a note the next chord shares sounds on, not struck again (pads: the composer's
                                    choice); 0 = every chord struck whole, as before */
  uint8_t tie_set;               /* 1 = TIE chosen once (by the composer or by you): GENERATE keeps it */
  uint8_t byhand;                /* PLAYS BY HAND (28 Nov): a sample lane plays only from the keys and pads – no loop, no steps */
  uint8_t spare[32];             /* frozen for 1.0: new settings come out of here (zero = as before), the size stays */
} of_layer;
/* a real number (not NaN, not infinite), by its bits: the build's -ffast-math may take x == x for always true */
static inline int of_real(const void *f) { uint32_t u; memcpy(&u, f, 4); return (u & 0x7F800000u) != 0x7F800000u; }
static inline float ly_glide(const of_layer *ly) { float g; memcpy(&g, ly->lglide_b, 4); return of_real(ly->lglide_b) && g > 0.0f && g < 4.0f ? g : 0.0f; }
/* a grid's steps in a bar of the METER (a grid that doesn't divide the bar – triplets in 7/8 – : sixteenths) */
static int rt_spb(int rate) { int r = RT_SPB[rate % RT_COUNT] * g_bl; return r % OF_STEPS ? g_bl : r / OF_STEPS; }
static int rt_fits(int rate) { return (RT_SPB[rate % RT_COUNT] * g_bl) % OF_STEPS == 0; }
static int rt_maxbars(int spb) { int b = OF_MAXBARS; while (b > 1 && b * spb > RT_STEPS_MAX) b /= 2; return b; }
static int ly_spb(const of_layer *ly) { return rt_spb(ly->rate); }
/* the longest part on the layer's grid: 16 bars, fewer where its steps would not fit */
static int ly_maxbars(const of_layer *ly) { return rt_maxbars(ly_spb(ly)); }

/* a part from one grid onto another (RATE): every step where it falls in time, the nearest step of the new grid (two
 * on one: the first keeps it); lengths kept in time; the bars as many as fit */
static void rt_convert(of_layer *ly, int to)
{
  static of_step tmp[RT_STEPS_MAX];
  int from = ly->rate % RT_COUNT; to %= RT_COUNT;
  if (from == to || rt_spb(from) == rt_spb(to)) { ly->rate = (uint8_t)to; return; }
  int fs = rt_spb(from), ts = rt_spb(to), bars = ly->bars ? ly->bars : OF_BARS;
  int maxb = rt_maxbars(ts); if (bars > maxb) bars = maxb;
  memset(tmp, 0, sizeof tmp);
  for (int b = 0; b < bars; b++) for (int j = 0; j < fs; j++) {
    const of_step *src = &ly->part[(b * fs + j) % RT_STEPS_MAX];
    int k = (j * ts * 2 + fs) / (fs * 2); if (k >= ts) continue;     /* (the nearest; past the bar's end: left out) */
    of_step *dst = &tmp[b * ts + k];
    if (dst->n) continue;
    *dst = *src;
    if (src->n) { int l = (src->len * ts + fs / 2) / fs; dst->len = (uint8_t)(l < 1 ? 1 : l > 255 ? 255 : l); }
  }
  for (int t = 0; t < bars * ts; t++) if (!tmp[t].n) { tmp[t].hand = 0; tmp[t].roll = 0; }
  memcpy(ly->part, tmp, sizeof tmp);
  ly->bars = (uint8_t)bars; ly->rate = (uint8_t)to;
}


/* a part from one METER onto another: bar by bar, the steps that still fit (a longer bar: the rest empty) */
static void mt_relayout(of_layer *ly, int old_bl, int new_bl)
{
  static of_step tmp[RT_STEPS_MAX];
  int r = RT_SPB[ly->rate % RT_COUNT];
  int os = (r * old_bl) % OF_STEPS ? old_bl : r * old_bl / OF_STEPS;
  int ns = (r * new_bl) % OF_STEPS ? new_bl : r * new_bl / OF_STEPS;
  if (os == ns) return;
  int bars = ly->bars ? ly->bars : OF_BARS, mb = rt_maxbars(ns); if (bars > mb) bars = mb;
  memset(tmp, 0, sizeof tmp);
  for (int b = 0; b < bars; b++) for (int j = 0; j < ns && j < os; j++) if (b * os + j < RT_STEPS_MAX) tmp[b * ns + j] = ly->part[b * os + j];
  memcpy(ly->part, tmp, sizeof tmp);
  ly->bars = (uint8_t)bars;
}


/* ---- harmony -------------------------------------------------------------------------------------------------- */
enum of_scale { S_IONIAN, S_DORIAN, S_PHRYGIAN, S_LYDIAN, S_MIXOLYDIAN, S_AEOLIAN, S_HARMMINOR,
                S_LOCRIAN, S_MELMINOR, S_PHRYGDOM, S_HARMMAJOR, S_DBLHARM, S_HUNGMINOR, S_COUNT };
#define S_CURATED S_LOCRIAN              /* the scales before it are the everyday ones */
static const char *const SCALE_NAME[S_COUNT] = { "MAJOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD", "MINOR", "HARM MIN",
                                                    "LOCRIAN", "MEL MIN", "PHR DOM", "HARM MAJ", "DBL HARM", "HUNG MIN" };
/* the order a knob turns through them: what people use first – major, minor, then the modes and the rest, the rare ones
 * last (the numbers above stay: saved files keep theirs) */
static const uint8_t SCALE_ORDER[S_COUNT] = { S_IONIAN, S_AEOLIAN, S_DORIAN, S_MIXOLYDIAN, S_HARMMINOR, S_LYDIAN, S_PHRYGIAN,
                                              S_MELMINOR, S_LOCRIAN, S_PHRYGDOM, S_HARMMAJOR, S_HUNGMINOR, S_DBLHARM };
static inline int scale_pos(int s) { int i = 0; while (i < S_COUNT && SCALE_ORDER[i] != s) i++; return i % S_COUNT; }   /* (where it sits in that order) */
static inline int scale_step(int s, int d)
{
  int i = 0; while (i < S_COUNT && SCALE_ORDER[i] != s) i++;
  return SCALE_ORDER[((i % S_COUNT) + d % S_COUNT + S_COUNT) % S_COUNT];
}
/* Krumhansl-Kessler key profiles (CATCH and FOLLOW) */
static const float KRUM_MAJ[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
static const float KRUM_MIN[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
static const int8_t SCALE[S_COUNT][7] = {
  { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 },
  { 0, 2, 4, 5, 7, 9, 10 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 },
  { 0, 1, 3, 5, 6, 8, 10 }, { 0, 2, 3, 5, 7, 9, 11 }, { 0, 1, 4, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 8, 11 },
  { 0, 1, 4, 5, 7, 8, 11 }, { 0, 2, 3, 6, 7, 8, 11 },
};
/* a chord's kind and extension (chord colour) */
enum { CQ_AUTO, CQ_MAJ, CQ_MIN, CQ_DOM, CQ_DIM, CQ_SUS, CQ_COUNT };
enum { CE_AUTO, CE_TRIAD, CE_7, CE_9, CE_11, CE_13, CE_ADD9, CE_COUNT };
/* the GROOVE's CHORDS knob (S.h.sevenths): 0 TRIADS, 1 7THS, 2 9THS, 3 11THS, 4 13THS – each as far up as the chord
   takes it in its scale: no ninth over a flat ninth, an eleventh only where it is the minor's or the sharp eleventh,
   a thirteenth only where it is the major sixth; a diminished chord stays a seventh */
/* which bars may wear a seventh, a ninth or more (24 Nov: not every chord – that is exotic): in every four, one (the
 * second or the fourth, by the chords themselves), now and then both; the rest plain. The same answer on both sides. */
static inline int ext_bar_ok(const volatile uint8_t *prog, int bar)
{
  int g = bar & ~3, p = bar & 3;
  unsigned h = (unsigned)(prog[g % 16] % 7) * 31u + (unsigned)(prog[(g + 1) % 16] % 7) * 17u
             + (unsigned)(prog[(g + 2) % 16] % 7) * 7u + (unsigned)(prog[(g + 3) % 16] % 7) * 3u + (unsigned)g;
  int first = (h & 1) ? 3 : 1, both = h % 3 == 0;
  return p == first || (both && p == 4 - first);
}
#define CH_LV_N 5
static const char *const CH_LV_NAME[CH_LV_N] = { "TRIADS", "7THS", "9THS", "11THS", "13THS" };
static int ext_up(int deg, int lv, const int8_t *sc)
{
  int d = ((deg % 7) + 7) % 7, r = sc[d];
#define IV(k) (((sc[(d + (k)) % 7] - r) % 12 + 12) % 12)
  int third = IV(2), fifth = IV(4), sev = IV(6), ninth = IV(1), elev = IV(3), thir = IV(5);
#undef IV
  if (lv < 2 || fifth == 6 || ninth != 2) return CE_7;
  int dom = third == 4 && sev == 10;
  if (lv >= 4 && thir == 9) return CE_13;
  if (lv >= 3 && ((third == 3 && elev == 5) || (third == 4 && !dom && elev == 6))) return CE_11;
  return CE_9;
}
enum { HT_POP = 1, HT_CINE = 2, HT_JPOP = 4, HT_JAZZ = 8, HT_HOUSE = 16, HT_LATIN = 32, HT_SYNTH = 64, HT_DARK = 128 };
static const char *const CQ_NAME[CQ_COUNT] = { "AS THE KEY", "MAJOR", "MINOR", "DOMINANT", "DIMINISHED", "SUS4" };
static const char *const CE_NAME[CE_COUNT] = { "AUTO", "TRIAD", "7TH", "9TH", "11TH", "13TH", "ADD9" };
static const char *const HC_NAME[3] = { "DIATONIC", "A LITTLE", "RICH" };
/* CHORD COLOUR is an amount, 0-100 %: kept as 0x80 | the percent (a session from before has 0, 1, 2: 0 %, 30 %, 80 %) */
static int hc_pct(uint8_t v) { if (v & 0x80) { int p = v & 0x7F; return p > 100 ? 100 : p; } return v == 0 ? 0 : v == 1 ? 30 : 80; }
static uint8_t hc_set(int pct) { return (uint8_t)(0x80 | (pct < 0 ? 0 : pct > 100 ? 100 : pct)); }
static int hc_level(int pct) { return pct <= 0 ? 0 : pct < 70 ? 1 : 2; }   /* (which pools the chords come from) */
static const char *const NOTE_NAME[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };

typedef struct {
  uint8_t root;                  /* 0..11 */
  uint8_t scale;                 /* enum of_scale */
  uint8_t prog[OF_MAXBARS];      /* scale degree of each bar's chord */
  uint8_t plen;                  /* the progression's bars: 4, 8 or 16 (0 = 4) */
  uint8_t user;                  /* 1: the progression is the player's (CHORDS): nothing rewrites it */
  uint8_t sevenths;              /* the CHORDS knob: 0 triads, 1 sevenths, 2 ninths, 3 elevenths, 4 thirteenths (CH_LV_*) */
  uint8_t style1;                /* the style it was made in, + 1 (0: none; 255: a rolled groove; 254: MANUAL) – the GROOVE lane shows it
                                    (out of the padding before bpm: the size stays) */
  uint8_t comp;                  /* which composition it is (1..255, 0: not known): a pattern of another one brings its tempo */
  uint8_t meter1;                /* a pattern's METER, MT_* + 1 (0: the session's) – out of the padding before bpm too */
  float bpm;
} of_harmony;
_Static_assert(sizeof(of_harmony) == 28, "of_harmony's size is frozen (saved files)");
static int prog_len(const of_harmony *h) { return h->plen == 8 || h->plen == 16 ? h->plen : 4; }

/* ---- the session: owned by the audio flow after init ----------------------------------------------------------- */
typedef struct {
  of_layer L[OF_LAYERS];
  of_harmony h;
  uint32_t seed;
  uint32_t cycles;               /* 4-bar cycles played */
  /* the song form (of_song.h): sections one after the other, or a loop that evolves */
  uint8_t form;                  /* enum of_form; FORM_LOOP = no sections */
  uint8_t nsec, sec;             /* the sections, the one playing */
  uint8_t sec_type[16], sec_len[16];   /* the kind, the length in bars */
  uint8_t sec_bar;               /* bars played of the current section */
  uint8_t progs[3][OF_BARS];     /* the verse's, the chorus's, the bridge's chords */
  uint8_t root0, keychg, jump;   /* the home key, a key change on the last chorus, a jump asked for */
  uint8_t dstyle, bstyle, style; /* NEW SONG (of_style.h): how the drums and the bass play (DS_* / BS_*, 0 = as ever), the style */
  uint8_t composer;              /* CM_*: what the composer may do – 0 EVOLVES (as before), SONG (the sections only), HOLDS (nothing) */
  uint8_t own_n, own_type[16], own_len[16];   /* YOURS: NEW SONG's sections, kept so FORM can come back to them */
  /* chord colour (of_comp.h): a bar's chord beyond the scale – hx its root above the key + 1 (0: the scale's degree),
     hq its kind (CQ_*, low 4 bits; 0: as the scale has it) and its extension (CE_*, high 4 bits; 0: as SEVENTHS says);
     pcx/pcq the same for the sections' progressions; hcolour CHORD COLOUR (0 diatonic, 1 a little, 2 rich); htags the
     kinds of colour that fit the style (HT_*) */
  uint8_t hx[OF_MAXBARS], hq[OF_MAXBARS], pcx[3][OF_BARS], pcq[3][OF_BARS], hcolour, htags;
  uint8_t ptc[16][8];            /* a pattern's chord colour: four chords' hx then hq (of_pattern.h; PT_N patterns) */
  uint8_t meter;                 /* MT_*: the groove's bar (0 = 4/4) */
  uint8_t mvol;                  /* the master volume, as far down as it is: 0.5 dB a step (0 = full, as before; 200 = off) */
  char name[14];                /* the groove's name (the NAME page; 0: none – it shows its style), out of the spare bytes */
  uint8_t arc_on, arc_len, arc_peak;   /* ARC (23 Nov): a song COMPOSE made – its sections kept; LENGTH 0 short 1 medium 2 long; PEAK 0..100 (0 as 50) */
  uint8_t free;                  /* FREE (28 Nov): no chord progression – one chord, the key's; the pads, NOTE in semitones */
  uint8_t spare[16];            /* frozen for 1.0: new settings come out of here (zero = as before), the size stays */
} of_session;

static of_session S;

/* ---- patterns and the song (of_pattern.h): whole snapshots of the band, chained into a song ---------------------- */
/* A pattern is everything the layers are – parts, sounds, mix, feel, Siren Space, pedalboards, ARP / GATE, TAPE – with
 * the chords and the song section it was caught in; the tempo stays the session's. The audio flow is the only writer
 * (C_PAT); the control flow reads them to draw and to save. */
#define PT_N 16                          /* patterns: one per pad */
#define SG_N 64                          /* slots in the song */
typedef struct {
  uint8_t used, bars;                    /* bars: 1, 2, 4, 8 or 16 */
  uint8_t sect;                          /* the song section it was caught in (SC_*), 255 = none (a loop) */
  uint8_t _r;                            /* low bits: its chords' stride (1, or 2: each held two bars); 0x80: the composer's */
  of_harmony h;
  of_layer L[OF_LAYERS];
} of_pat;
typedef struct { uint8_t pat, reps; } of_slot;
typedef struct { uint8_t n, loop, _r[2]; of_slot s[SG_N]; } of_songc;
static of_pat PT[PT_N];
static of_songc SG = { 0, 1, { 0, 0 }, { { 0, 1 } } };
enum { PT_FREE, PT_HOLD, PT_SONG };      /* the composer writes / one pattern loops / the song runs its slots */
enum { PO_SAVE, PO_CLEAR, PO_CUE, PO_LEN, PO_SLOT_PAT, PO_SLOT_REPS, PO_INSERT, PO_DELETE, PO_SONG, PO_STOP, PO_FREE, PO_LOOP, PO_KEEP, PO_LOCATE, PO_LOOPSEC, PO_SEGUE, PO_TEMPO };
enum { AM2_ECHO, AM2_REVERSE, AM2_CONTINUE, AM2_CANON, AM2_COUNT };   /* COMPOSER ANSWERS: how it answers */

/* ---- control -> audio: commands -------------------------------------------------------------------------------- */
enum of_cmd { C_NOTE_ON, C_NOTE_OFF, C_LEVEL, C_PAN, C_PUMP, C_FEEL, C_MUTE, C_SOLO, C_PLAY, C_NEW, C_ALL_OFF,
              C_CT_ARM, C_CT_STOP, C_CT_CANCEL, C_TAKE_MAKE, C_TAKE_NOTE, C_TAKE_KILL, C_SEED_KEY, C_SEED_PROG, C_RESEED,
              C_TEMPO, C_SWING, C_LIVE, C_MONITOR, C_BOARD_CLEAR, C_PEDAL_PUT, C_PEDAL_PARAM, C_FOLLOW, C_AUDIO_MAKE, C_SAMPLE_MAKE, C_PREVIEW, C_MIDI_RAW, C_CLK_PULSE, C_SUSTAIN, C_EXPR, C_BEND, C_MOD, C_AT, C_CUE, C_CTL_RESET, C_SOUND_OFF, C_NOTES_OFF, C_SEND, C_TAPE, C_TB_CLEAR, C_TB_PUT, C_TB_PARAM, C_RESAMPLE, C_TRACKER, C_FORM, C_NEXTSEC, C_KEYCHG, C_PRESET, C_SPACE, C_SESSION, C_PARAM, C_WATCH, C_VAR, C_PAT, C_REC, C_STEP, C_LAYER_ADD, C_PROG, C_LFO, C_KIT_SOUND, C_TMPL, C_EXPORT, C_DF, C_COMPOSER, C_WRITE, C_LCOMP, C_TRIM, C_ONCE, C_FIRE, C_RATE, C_METER, C_BYHAND, C_ANSWER, C_UNDO, C_MASTER, C_DEMO_KIT, C_GNAME, C_KEY, C_PATCH, C_ARC, C_SCALE, C_TAKE_INTO, C_TAKE_UNDO, C_PKIND, C_GX, C_FREE, C_SPAD, C_SPHAND, C_SXP, C_STYLE, C_SLICE_LAY, C_BEAT };
enum { CM_EVOLVES, CM_SONG, CM_HOLDS, CM_OFF, CM_COUNT };   /* OFF (MANUAL's): nothing by itself – no sections, no variation,
                                                               no fills; only what you play, and a WRITE you ask for */
static const char *const CM_NAME[CM_COUNT] = { "EVOLVES", "FORM ONLY", "HOLDS", "OFF" };
/* a layer's own: AUTO – the composer writes along as COMPOSER says; ON REQUEST – its notes stay until WRITE (SEQ's tab) */
enum { LC_AUTO, LC_REQUEST, LC_ANSWER, LC_COUNT };
static const char *const LC_NAME[LC_COUNT] = { "AUTO", "ON REQUEST", "ANSWERS" };
enum { LF_ON, LF_SHAPE, LF_SYNC, LF_RATE, LF_DEPTH, LF_DEST, LF_OFF, LF_LO, LF_HI, LF_PID };   /* C_LFO: a = which LFO, b = the field */
enum { PO2_SET, PO2_LEN, PO2_SEV, PO2_LOCK, PO2_NEW, PO2_COPY, PO2_COL, PO2_COLOUR };   /* C_PROG: a = which; b = the bar; f = the value */
enum { AS_AUTO, AS_INIT, AS_ARP, AS_GATE, AS_SPARSE, AS_BUSY, AS_ANSWER, AS_CONGAS, AS_CLAVES, AS_COWBELL, AS_TAMB, AS_TOMS };   /* C_LAYER_ADD: how the new layer plays */
enum { PK_AUTO, PK_CONGAS, PK_CLAVES, PK_COWBELL, PK_TAMB, PK_TOMS, PK_SHAKER, PK_COUNT };   /* (SHAKER, 24 Nov: shakers and rims, chosen) */
static const char *const PK_UI[PK_COUNT] = { "AS THE STYLE", "CONGAS", "CLAVES", "COWBELL", "TAMBOURINE", "TOMS", "SHAKERS & RIMS" };
typedef struct { uint8_t type, layer, a, b; float f; uint32_t heard; uint8_t hk; } of_cmdmsg;   /* heard / hk: the frame you heard as you touched it (3 Dec, REC) */
#define CMD_N 256
static of_cmdmsg cmd_q[CMD_N];
static volatile uint32_t cmd_w, cmd_r;

static uint32_t cmd_heard; static uint8_t cmd_hk;  /* the event being handled: the frame that was audible (vibe_event_heard), known */
static int8_t cmd_yours = -1;          /* (6 Dec) the lane last edited by hand (a step, a take into it): its turn to ON REQUEST is said */
static void cmd_send(uint8_t type, uint8_t layer, uint8_t a, uint8_t b, float f)   /* control flow only */
{
  if (type == C_STEP || type == C_TAKE_INTO) cmd_yours = (int8_t)layer;
  uint32_t w = cmd_w;
  if (w - cmd_r >= CMD_N) return;                 /* full: dropped */
  of_cmdmsg *m = &cmd_q[w % CMD_N];
  m->type = type; m->layer = layer; m->a = a; m->b = b; m->f = f; m->heard = cmd_heard; m->hk = cmd_hk;
  VIBE_RELEASE();
  cmd_w = w + 1;
}

/* ---- audio -> control: published values (one writer each: the audio flow) ------------------------------------- */
typedef struct {
  volatile uint32_t gen;                 /* bumps when the session's layer set changed (NEW) */
  volatile uint8_t role[OF_LAYERS], engine[OF_LAYERS];
  volatile uint8_t mute[OF_LAYERS], solo[OF_LAYERS];
  volatile uint16_t bar_mask[OF_LAYERS]; /* steps with notes in the current bar */
  volatile uint8_t bar_lo[OF_LAYERS][16], bar_hi[OF_LAYERS][16];   /* (27 Dec) each step's lowest and highest note, for HOME's
                                            lanes; on drums bar_lo is the rows: 1 the kick, 2 the snare, 4 the hats */
  volatile float meter[OF_LAYERS];       /* layer peak 0..1 */
  volatile float level[OF_LAYERS], pan[OF_LAYERS], pump[OF_LAYERS], energy[OF_LAYERS];
  volatile float rev[OF_LAYERS], dly[OF_LAYERS];   /* the sends (26 Nov: for the DAW) */
  volatile uint8_t hits[OF_LAYERS];     /* counts each lane's notes as they start (the pads flash on them, 26 Nov) */
  volatile uint8_t fb_cut;              /* counts the FEEDBACK guard's catches (a toast) */
  volatile uint8_t root, scale, chord_deg, next_deg, seventh, mvol;
  volatile uint8_t chord_bar, next_bar, hx[OF_MAXBARS], hq[OF_MAXBARS], hcolour;   /* the chords' colour, for the screen */
  volatile int32_t step;                 /* 0..OF_CYCLE-1, -1 stopped */
  volatile float bpm;
  volatile float swing;                   /* the master swing, 0..1 */
  volatile uint8_t playing;
  volatile float peak_l, peak_r, corr;
  volatile float load;                   /* estimated processing load 0..1 */
  volatile uint8_t voices;
  volatile uint16_t preset[OF_LAYERS];   /* the sound (snd_*) */
  volatile uint8_t au_free;               /* free slots for audio takes */
  volatile uint8_t smp[OF_LAYERS];        /* the sample a layer plays, 255 = none */
  volatile uint8_t kit[OF_LAYERS];        /* the kit a layer plays, 255 = none */
  volatile float feel[OF_LAYERS][F_COUNT];     /* the feel now ... */
  volatile float feel_to[OF_LAYERS][F_COUNT];
  volatile uint8_t once[OF_LAYERS], once_on[OF_LAYERS];   /* PLAYS, and a once-layer playing its bars now (2: waiting for the bar) */
  volatile uint8_t hum[OF_LAYERS];               /* HUMANIZE, per layer (FEEL's eighth) */  /* ... and where it goes (the same when it is there) */
  volatile uint8_t lead;
  volatile uint8_t form, sec_type, sec_next, sec_bar, sec_len;
  volatile uint8_t own_n;                 /* S.own_n: YOURS can be picked under FORM */
  volatile uint8_t arc_on, arc_len, arc_peak, keychg;   /* ARC: S.arc_*, S.keychg */   /* the song form, for the top bar */
  volatile uint8_t composer;              /* S.composer, for the screen */
  volatile uint16_t arr;
  volatile float sp_az[OF_LAYERS], sp_dist[OF_LAYERS], sp_h[OF_LAYERS];   /* Siren Space: where each layer is now */
  volatile float spb_az[OF_LAYERS], spb_dist[OF_LAYERS], spb_h[OF_LAYERS], spb_depth[OF_LAYERS];   /* ... and its settings */
  volatile uint8_t spb_move[OF_LAYERS], spb_bars[OF_LAYERS];
  volatile float width[OF_LAYERS];        /* the ensemble's width per layer */                  /* the roles playing in this section (all when LOOP) */
  volatile uint8_t cue[OF_LAYERS];        /* the layers in the headphones */
  volatile uint32_t sess_ack;              /* the last C_SESSION step the audio flow has done (its b + a * 256) */
  /* patterns and the song */
  volatile uint8_t pt_mode;               /* PT_FREE, PT_HOLD, PT_SONG */
  volatile uint8_t mt, bl;                /* METER (MT_*), its bar in sixteenths */
  volatile uint8_t sec_loop;              /* LOOP: the section or pattern goes round */
  volatile uint8_t style1;                /* the groove's (or the pattern's) style + 1, as S.h.style1 */
  volatile uint8_t style;                 /* S.style: the style GENERATE follows (KEY page's STYLE, 29 Nov) */
  volatile uint8_t dstyle, bstyle;        /* S.dstyle, S.bstyle: BEAT and BASS LINE (the GENERATE page's knob 4, 2 Dec) */
  volatile char gname[14];                /* the groove's name, as S.name (empty: none) */
  volatile uint8_t rate[OF_LAYERS];       /* (6 Dec) each lane's grid (RT_*): SWING shown where it swings */
  volatile uint8_t comp[OF_LAYERS];       /* each lane: LC_AUTO (the composer's), LC_REQUEST (yours), LC_ANSWER */
  volatile uint8_t pk[OF_LAYERS];         /* a PERC lane: the instrument in the kit it plays (PK_*, never AUTO: the style's own) */
  volatile uint8_t an_bars[OF_LAYERS];   /* COMPOSER ANSWERS: how long the answer playing now is */
  volatile uint8_t an_idle;              /* COMPOSER ANSWERS: counts notes played to it with the band stopped (they wait for PLAY) */
  volatile uint8_t gx_sw, gx_state;
  volatile uint8_t free;                /* FREE (28 Nov) */      /* XFADE into a loaded groove (27 Nov): swaps done; 0 idle, 1 out, 2 in */
  volatile uint8_t segue_ok;              /* a SEGUE was made (1) or there was no room (2): the control flow says so */
  volatile uint8_t ud_back, ud_fwd;       /* UNDO (of_undo.h): steps that can be undone, redone */
  volatile uint8_t ud_what;               /* the command the last UNDO / REDO took back or brought back (C_*) */
  volatile uint32_t ud_seq;               /* bumps on every UNDO / REDO: the control flow takes the layers' settings again */
  volatile uint8_t paused;                /* STOP once: PLAY goes on from here (0: PLAY starts from the top) */
  volatile int8_t pt_cur, pt_cue;         /* the pattern playing, the one waiting for the next bar line (-1 none) */
  volatile uint8_t pt_bar, pt_len;        /* the bar within the pattern, its bars */
  volatile uint8_t pt_dirty;              /* (3 Dec) what plays is not what the pattern has: changed, not saved */
  volatile uint8_t sg_slot, sg_rep;       /* the slot playing, its pass (0-based) */
  volatile uint8_t df_on;                 /* DROP / FILL: drums 1, bass 2, band 4 out (or waiting); latched 8, 16, 32 */
  volatile uint8_t df_cut, df_build;      /* LIVE (23 Nov): the drum parts out (KICK 1, SNARE 2, HATS 4, PERC 8; asked: << 4); a build-up on */
  volatile uint8_t df_left, df_end;       /* the build-up's beats to go, this one counted (0: none); bumps when one ends on its 1 (it wraps: compare, never order) */
  volatile uint16_t lv_out;               /* LIVE: the lanes faded out (or fading) */
  volatile uint8_t mv_now, mv_end;        /* (27 Dec) LIVE's song move running (DF_INTER …, 0: none); END done: bumps (compare) */
  volatile uint8_t pt_ended;              /* bumps when the song came to its end and stopped the band */
  volatile uint32_t pt_seq;               /* bumps when a pattern came in (the control flow refreshes its copies) */
  volatile uint8_t hand[OF_LAYERS];       /* HAND PLAY: bars the layer's own part still rests (0: it plays) */
  volatile float lfo_v[OF_LAYERS][2];      /* LFO: where each wave is now (-1..1), for the page */
  volatile int8_t rec_layer;              /* REC: the layer being recorded (-1 none) */
  volatile uint8_t rec_state, rec_count, rec_pass, rec_bars, rec_undo;
  volatile uint8_t rec_startband;          /* bumps when REC started the band (the control flow's PLAY follows) */   /* 0 off, 1 count-in, 2 recording; bars left; the pass; its length; undo ready */
  volatile uint8_t prog[OF_MAXBARS], plen, puser;   /* the chord progression (degrees), its bars, the player's or not */
  volatile uint8_t cue_host;              /* 1 = this host has a headphone signal of its own */                  /* who leads the tempo: 0 Overfall, 1 MIDI / DAW, 2 CLK IN */
} of_pub;
static of_pub PUB;
/* a lane's kind on screen (25 Nov): a loop from a sample or an imported WAV is a SAMPLE lane, a take stays AUDIO;
   a loop cut at its hits is SLICES (29 Nov) */
static int kit_slice(int k);                              /* (of_samples.h) */
static const char *lane_rname(int l)
{
  int r = PUB.role[l % OF_LAYERS] % R_COUNT;
  if (PUB.engine[l % OF_LAYERS] == E_SAMPLE && kit_slice(PUB.kit[l % OF_LAYERS])) return "SLICES";
  if (r == R_AUDIO && PUB.smp[l % OF_LAYERS] != 255 && PUB.engine[l % OF_LAYERS] != E_GRAIN) return "SAMPLE";
  return ROLE_NAME[r];
}

/* the layer page: the watched layer as the audio flow has it (seqlock: odd while it writes), its sound and spectrum */
static of_layer WL;
static volatile uint32_t wl_seq;
static volatile int8_t wl_layer = -1;
#define WSC_N 2048
static volatile float wsc[WSC_N];                /* the watched layer's sound, mono */
static volatile uint32_t wsc_w;
/* HOME: every layer's scope, small (one point every LSC_DIV samples) */
#define LSC_N 128
#define LSC_DIV 4
static volatile int8_t lsc[OF_LAYERS][LSC_N];
static volatile uint32_t lsc_w;
/* the SCOPES' bars (3 Dec): per track 8 bands, 0..255 = -72..0 dB – worked out only while the scopes are on the screen
   (the UI sets lb_live each frame it draws them; the engine counts it down per block) */
#define LB_N 8
static volatile uint8_t lband[OF_LAYERS][LB_N];
static volatile int lb_live;

/* phase scope: the audio flow writes points, the display reads the newest ones */
#define SCOPE_N 512
static volatile int8_t scope_l[SCOPE_N], scope_r[SCOPE_N];
static volatile uint32_t scope_w;

/* ---- the starting groove's settings: written by the control flow (the MENU page), read by comp_new ---------------- */
typedef struct {
  int32_t tempo_min, tempo_max;          /* BPM */
  int32_t key;                           /* -1 any, 0..11 */
  int32_t mood;                          /* -1 any, 0 dark, 1 bright */
  int32_t form;                          /* enum of_form */
  int32_t keychg;                        /* 1 = the last chorus goes up a step */
  int32_t all_scales;                    /* 1 = the rarer scales too */
  int32_t autostart;                     /* 1 = the band starts by itself; 0 = it waits for PLAY (keys and pads play) */
} of_settings;
/* ---- HAND PLAY (MENU > HAND PLAY, of_handui.h): what the band does when you play a layer yourself ---------------- */
enum { HB_BAR, HB_PHRASE, HB_SECTION };          /* the part comes back at: a bar line, a 4-bar line, a section / pattern */
enum { HR_OFF, HR_SOFTER, HR_REST };             /* the other melody layers while you play */
typedef struct {
  uint8_t rest;                          /* bars the layer's own part stays out after your last note (0: it plays along) */
  uint8_t back;                          /* HB_* */
  uint8_t fade;                          /* 1: the part comes back softly over its first bar */
  uint8_t drums;                         /* 1: pads on a drum layer play along with its pattern */
  uint8_t room;                          /* HR_* */
  uint8_t midi;                          /* 1: notes from MIDI / the DAW play along (only the keys and pads take over) */
} of_handset;
static volatile of_handset HS = { 2, HB_BAR, 1, 0, HR_OFF, 0 };
/* ---- REC (MENU > REC, of_recui.h): notes played into the selected layer's part, on the SEQ page ------------------- */
enum { RM_OVERDUB, RM_REPLACE, RM_CLEAN };        /* add to the part / the steps you play over / an empty part */
typedef struct {
  uint8_t mode;                          /* RM_* */
  uint8_t quant;                         /* 0: 1/16 (the part's grid), 1: 1/8, 2: 1/4 */
  uint8_t len;                           /* bars: 0 = the part's own length, else 1, 2, 4, 8, 16 */
  uint8_t count;                         /* bars of count-in: 0, 1, 2 */
  uint8_t loop;                          /* 1: round and round, each pass adding (UNDO: the last pass) */
} of_recset;
static volatile of_recset RCS = { RM_OVERDUB, 0, 0, 1, 1 };
enum { RO_STOP, RO_START, RO_UNDO, RO_CLEAR };   /* C_REC */
/* ---- METRONOME (MENU > METRONOME, 19 Dec; kept on the device as "metro"): the click; before REC it is RCS.count ------ */
enum { MR_OFF, MR_REC, MR_ALWAYS };      /* while it runs: never; while notes are recorded and no drums play; always */
typedef struct { uint8_t pre, run, vol; } of_metro;   /* bars before PLAY (0, 1, 2); MR_*; the click's volume, % (100: as it always was) */
static volatile of_metro ME = { 0, MR_REC, 100 };
static volatile float ME_G = 0.25f;      /* the volume as a gain (worked out once: THE DEMO's clicks stay bit for bit) */
static void me_gain(void) { ME_G = 0.25f * ((float)ME.vol / 100.0f); }
enum { SO_SET, SO_CLEAR, SO_ADD, SO_DEL, SO_VEL, SO_LEN, SO_COPY, SO_CLRBAR, SO_ROLL };   /* (SO_ROLL, 4 Dec: f = 0..4) */   /* C_STEP (25 Nov, EDIT: a note in or out of a step, its velocity / length; a bar copied / cleared: a = the bar) */
static volatile uint8_t PH_PRIVATE;    /* the control flow's: 1 = previews, the click and cued layers only in the headphones */
static volatile of_settings SET = { 80, 126, -1, -1, 1, 0, 0, 0 };   /* (KEY CHANGE off until asked for) */

/* ---- small helpers -------------------------------------------------------------------------------------------- */
static inline uint32_t of_rng(uint32_t *s) { uint32_t x = *s ? *s : 0x9E3779B9u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x; return x; }
static inline float of_rf(uint32_t *s) { return (of_rng(s) >> 8) * (1.0f / 16777216.0f); }            /* 0..1 */
static inline int of_ri(uint32_t *s, int n) { return (int)(of_rf(s) * n) % (n > 0 ? n : 1); }          /* 0..n-1 */
static inline float of_lerp(float a, float b, float t) { return a + (b - a) * t; }
/* e^x, exact where a decay's coefficient lives (x just below 0): vd_exp2 is off by about 1e-4 there, and a coefficient
   used every sample turns that into a decay of its own (the bars and bells died in 1.6 s whatever DECAY said) */
static inline float of_pole(float x) { return x > -0.02f ? 1.0f + x * (1.0f + x * (0.5f + x * 0.16666667f)) : vd_exp2(x * 1.4426950f); }
static inline float of_db(float g) { return g <= 0.00001f ? -99.0f : 6.0206f * vd_log2(g); }

#endif
