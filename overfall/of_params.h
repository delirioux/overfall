/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the layer's parameters as the pages show them: SOUND (K1, per engine, rows of four; ENV, K2, is its
 * envelope row), ARP / GATE (K4), and page 1's TRANSPOSE. A parameter is a field of the layer (an offset into of_layer
 * and its type) with a range and a unit; the control flow keeps a copy of the watched layer (UL, from WL) and sends
 * a change as C_PARAM. TONE is the layer's BRIGHT feel (as CC 74), on the engines whose tone takes it (6 Dec: not the
 * drum kit's or the grains' – there its place is empty, so a learned knob's number stays).
 * A parameter's number (pid: its table and place) is what MIDI learn keeps.
 */
#ifndef OF_PARAMS_H
#define OF_PARAMS_H

enum { PT_F, PT_U8, PT_I8, PT_U16, PT_FEEL = 9 };
enum { UN_PCT, UN_HZ, UN_S, UN_ST, UN_CT, UN_X, UN_ENUM, UN_NUM, UN_OCT, UN_BI, UN_P };   /* UN_BI: -1..1 as %; UN_P: a value that is a % already */
typedef struct { const char *name; uint16_t off; uint8_t ty, unit; float lo, hi; const char *const *names; } of_par;
typedef struct { const char *title; of_par p[4]; } of_prow;

#define LO(f) ((uint16_t)offsetof(of_layer, f))
#define FV(nm, f, u, a, b) { nm, LO(f), PT_F, u, a, b, 0 }
#define EN(nm, f, ty, a, b, N) { nm, LO(f), ty, UN_ENUM, a, b, N }
#define NU(nm, f, ty, a, b) { nm, LO(f), ty, UN_NUM, a, b, 0 }
#define TONE { "TONE", 0, PT_FEEL, UN_PCT, 0.0f, 1.0f, 0 }
#define NOPAR { 0, 0, 0, 0, 0.0f, 0.0f, 0 }
_Static_assert(sizeof(of_layer) < 4096, "C_PARAM sends a 12-bit offset");

static const char *const VOICES_N[3] = { "AS THE PART", "CHORDS", "ONE NOTE" };
static const char *const WAVE_N[4] = { "SAW", "SQUARE", "TRIANGLE", "SINE" };
static const char *const KICK_N[KK_N] = { "ROUND", "909", "808", "ACOUSTIC", "HARD", "LO-FI", "CONCERT" };
static const char *const SNARE_N[SK_N] = { "CLASSIC", "909", "808", "BRUSH", "CRACK", "ACOUSTIC", "MARCHING" };
static const char *const HAT_N[HK_N] = { "NOISE", "METAL", "DARK", "ACOUSTIC" };
static const char *const ALGO_N[4] = { "4>3>2>1", "2>1 + 4>3", "2+3+4>1", "4>1,2,3" };
static const char *const PMT_N[PM_COUNT] = { "STRING", "BLOWN", "MARIMBA", "VIBES", "BELL", "KALIMBA", "RAIN", "DROPS", "WATERFALL", "THUNDER",
                                                   "SLEIGH", "HANDBELL", "CHURCH", "CELESTA", "E-GUITAR", "AMP GUITAR", "SCRATCH" };
static const char *const GSRC_N[4] = { "VOICES", "GLASS", "BREATH", "SAMPLE" };
static const char *const ONOFF_N[2] = { "OFF", "ON" };

static const of_prow PR_AN[] = {
  /* (22 Nov: in the order the sound goes – the oscillators, their character, the filter, its envelope, the amp's) */
  { "OSC",        { EN("WAVE 1", patch.p.an.wave1, PT_U8, 0, 3, WAVE_N), EN("WAVE 2", patch.p.an.wave2, PT_U8, 0, 3, WAVE_N), FV("BLEND", patch.p.an.mix2, UN_PCT, 0.0f, 1.0f), FV("TUNE 2", patch.p.an.tune2, UN_ST, -24.0f, 24.0f) } },
  { "CHARACTER",  { FV("DETUNE", patch.p.an.detune, UN_CT, 0.0f, 50.0f), FV("NOISE", patch.p.an.noise, UN_PCT, 0.0f, 1.0f), FV("GLIDE", patch.p.an.glide, UN_S, 0.0f, 1.0f), EN("VOICES", voices, PT_U8, 0, 2, VOICES_N) } },
  { "FILTER",     { FV("CUTOFF", patch.p.an.cutoff, UN_HZ, 40.0f, 18000.0f), FV("RES", patch.p.an.res, UN_PCT, 0.0f, 1.0f), FV("DRIVE", patch.p.an.drive, UN_PCT, 0.0f, 1.0f), FV("ENV > CUT", patch.p.an.env_amt, UN_OCT, 0.0f, 6.0f) } },
  { "FILTER ENV", { FV("ATTACK", patch.p.an.fa, UN_S, 0.001f, 4.0f), FV("DECAY", patch.p.an.fd, UN_S, 0.01f, 4.0f), FV("SUSTAIN", patch.p.an.fs, UN_PCT, 0.0f, 1.0f), FV("RELEASE", patch.p.an.fr, UN_S, 0.01f, 6.0f) } },
  { "AMP ENV",    { FV("ATTACK", patch.p.an.aa, UN_S, 0.001f, 4.0f), FV("DECAY", patch.p.an.ad, UN_S, 0.01f, 4.0f), FV("SUSTAIN", patch.p.an.as, UN_PCT, 0.0f, 1.0f), FV("RELEASE", patch.p.an.ar, UN_S, 0.01f, 6.0f) } },
  { "NOTES",      { EN("TIE", tie, PT_U8, 0, 1, ONOFF_N), NOPAR, NOPAR, NOPAR } },   /* (TIE, 26 Nov: appended – the rows before keep their numbers) */
};
static const of_prow PR_FM[] = {
  { "ALGO",       { EN("ALGO", patch.p.fm.algo, PT_U8, 0, 3, ALGO_N), FV("FEEDBACK", patch.p.fm.feedback, UN_PCT, 0.0f, 1.0f), FV("VEL > BRIGHT", patch.p.fm.vel_bright, UN_PCT, 0.0f, 1.0f), EN("VOICES", voices, PT_U8, 0, 2, VOICES_N) } },
  { "RATIOS",     { FV("OP 1", patch.p.fm.ratio[0], UN_X, 0.25f, 16.0f), FV("OP 2", patch.p.fm.ratio[1], UN_X, 0.25f, 16.0f), FV("OP 3", patch.p.fm.ratio[2], UN_X, 0.25f, 16.0f), FV("OP 4", patch.p.fm.ratio[3], UN_X, 0.25f, 16.0f) } },
  { "LEVELS",     { FV("OP 1", patch.p.fm.level[0], UN_PCT, 0.0f, 1.0f), FV("OP 2", patch.p.fm.level[1], UN_PCT, 0.0f, 1.0f), FV("OP 3", patch.p.fm.level[2], UN_PCT, 0.0f, 1.0f), FV("OP 4", patch.p.fm.level[3], UN_PCT, 0.0f, 1.0f) } },
  { "DECAYS",     { FV("OP 1", patch.p.fm.decay[0], UN_S, 0.01f, 8.0f), FV("OP 2", patch.p.fm.decay[1], UN_S, 0.01f, 8.0f), FV("OP 3", patch.p.fm.decay[2], UN_S, 0.01f, 8.0f), FV("OP 4", patch.p.fm.decay[3], UN_S, 0.01f, 8.0f) } },
  { "SUSTAINS",   { FV("OP 1", patch.p.fm.sustain[0], UN_PCT, 0.0f, 1.0f), FV("OP 2", patch.p.fm.sustain[1], UN_PCT, 0.0f, 1.0f), FV("OP 3", patch.p.fm.sustain[2], UN_PCT, 0.0f, 1.0f), FV("OP 4", patch.p.fm.sustain[3], UN_PCT, 0.0f, 1.0f) } },
  { "AMP",        { FV("ATTACK", patch.p.fm.attack, UN_S, 0.001f, 4.0f), FV("RELEASE", patch.p.fm.release, UN_S, 0.01f, 6.0f), FV("GLIDE", lglide_b, UN_S, 0.0f, 1.0f), EN("TIE", tie, PT_U8, 0, 1, ONOFF_N) } },   /* (GLIDE: the lane's, 25 Nov; TIE 26 Nov) */
};
static const of_prow PR_DR[] = {
  { "KIT",        { NOPAR, FV("TUNE", patch.p.dr.tune, UN_ST, -12.0f, 12.0f), FV("DRIVE", patch.p.dr.drive, UN_PCT, 0.0f, 1.0f), NOPAR } },
  { "KICK",       { EN("TYPE", patch.p.dr.kick_kind, PT_U8, 0, KK_N - 1, KICK_N), FV("DECAY", patch.p.dr.kick_decay, UN_S, 0.05f, 2.0f), FV("PUNCH", patch.p.dr.kick_punch, UN_PCT, 0.0f, 1.0f), NOPAR } },
  { "SNARE",      { EN("TYPE", patch.p.dr.snare_kind, PT_U8, 0, SK_N - 1, SNARE_N), FV("TONE", patch.p.dr.snare_tone, UN_PCT, 0.0f, 1.0f), FV("SNAP", patch.p.dr.snare_snap, UN_PCT, 0.0f, 1.0f), NOPAR } },
  { "HATS",       { EN("TYPE", patch.p.dr.hat_kind, PT_U8, 0, HK_N - 1, HAT_N), FV("DECAY", patch.p.dr.hat_decay, UN_S, 0.01f, 1.0f), FV("TONE", patch.p.dr.hat_tone, UN_PCT, 0.0f, 1.0f), NOPAR } },
};
static const of_prow PR_PM[] = {
  { "TONE",       { TONE, EN("MODEL", patch.p.pm.type, PT_U8, 0, PM_COUNT - 1, PMT_N), FV("BRIGHT", patch.p.pm.bright, UN_PCT, 0.0f, 1.0f), FV("BODY", patch.p.pm.body, UN_PCT, 0.0f, 1.0f) } },
  { "TOUCH",      { FV("HARD", patch.p.pm.hard, UN_PCT, 0.0f, 1.0f), FV("DETUNE", patch.p.pm.detune, UN_P, 0.0f, 10.0f), FV("VIBRATO", patch.p.pm.vib, UN_PCT, 0.0f, 1.0f), FV("GLIDE", lglide_b, UN_S, 0.0f, 1.0f) } },
  { "ENVELOPE",   { FV("RING", patch.p.pm.decay, UN_S, 0.05f, 12.0f), FV("RELEASE", patch.p.pm.release, UN_S, 0.01f, 6.0f), EN("TIE", tie, PT_U8, 0, 1, ONOFF_N), NOPAR } },
};
static const of_prow PR_WT[] = {
  { "TONE",       { TONE, EN("TABLE", patch.p.wt.table, PT_U8, 0, 7, WT_NAME), FV("POSITION", patch.p.wt.pos, UN_PCT, 0.0f, 1.0f), FV("DETUNE", patch.p.wt.detune, UN_CT, 0.0f, 50.0f) } },
  { "MOTION",     { FV("ENV > POS", patch.p.wt.pos_env, UN_BI, -1.0f, 1.0f), FV("ITS TIME", patch.p.wt.pos_decay, UN_S, 0.01f, 8.0f), FV("LFO RATE", patch.p.wt.lfo_rate, UN_HZ, 0.05f, 12.0f), FV("LFO > POS", patch.p.wt.lfo_pos, UN_PCT, 0.0f, 1.0f) } },
  { "FILTER",     { FV("CUTOFF", patch.p.wt.cutoff, UN_HZ, 40.0f, 18000.0f), FV("RES", patch.p.wt.res, UN_PCT, 0.0f, 1.0f), FV("ENV > CUT", patch.p.wt.env_amt, UN_OCT, 0.0f, 6.0f), FV("GLIDE", lglide_b, UN_S, 0.0f, 1.0f) } },
  { "AMP ENV",    { FV("ATTACK", patch.p.wt.aa, UN_S, 0.001f, 4.0f), FV("DECAY", patch.p.wt.ad, UN_S, 0.01f, 4.0f), FV("SUSTAIN", patch.p.wt.as, UN_PCT, 0.0f, 1.0f), FV("RELEASE", patch.p.wt.ar, UN_S, 0.01f, 6.0f) } },
  { "NOTES",      { EN("TIE", tie, PT_U8, 0, 1, ONOFF_N), NOPAR, NOPAR, NOPAR } },   /* (TIE, 26 Nov: appended – the rows before keep their numbers) */
};
static const of_prow PR_GR[] = {
  { "TONE",       { NOPAR, EN("SOURCE", patch.p.gr.src, PT_U8, 0, 2, GSRC_N), FV("GRAIN", patch.p.gr.size, UN_S, 0.01f, 0.5f), FV("DENSITY", patch.p.gr.density, UN_NUM, 2.0f, 200.0f) } },
  { "CLOUD",      { FV("SPRAY", patch.p.gr.spray, UN_PCT, 0.0f, 1.0f), FV("POSITION", patch.p.gr.pos, UN_PCT, 0.0f, 1.0f), FV("SCAN", patch.p.gr.scan, UN_HZ, 0.0f, 2.0f), FV("DETUNE", patch.p.gr.detune, UN_CT, 0.0f, 100.0f) } },
  { "AMP",        { FV("ATTACK", patch.p.gr.aa, UN_S, 0.001f, 4.0f), FV("RELEASE", patch.p.gr.ar, UN_S, 0.01f, 8.0f), EN("TIE", tie, PT_U8, 0, 1, ONOFF_N), NOPAR } },
};
static const char *const ME_VEL[2] = { "OFF", "ON" };
static const of_prow PR_ME[] = {
  { "TAPE",       { EN("TAPE", patch.p.me.tape, PT_U8, 0, ME_N - 1, ME_NAME), FV("TONE", patch.p.me.tone, UN_PCT, 0.0f, 1.0f), FV("WOBBLE", patch.p.me.wobble, UN_PCT, 0.0f, 1.0f), FV("AGE", patch.p.me.age, UN_PCT, 0.0f, 1.0f) } },
  { "AMP",        { FV("ATTACK", patch.p.me.attack, UN_S, 0.004f, 2.0f), FV("TAPE END", patch.p.me.length, UN_S, 0.0f, 12.0f), FV("RELEASE", patch.p.me.release, UN_S, 0.01f, 4.0f), EN("VELOCITY", patch.p.me.vel, PT_U8, 0, 1, ME_VEL) } },
  { "NOTES",      { EN("TIE", tie, PT_U8, 0, 1, ONOFF_N), NOPAR, NOPAR, NOPAR } },   /* (TIE, 26 Nov: appended – the rows before keep their numbers) */
};
static const of_prow PR_ARP[] = {
  { "ARP",        { EN("MODE", arp_mode, PT_U8, 0, AM_COUNT - 1, AM_NAME), EN("RATE", arp_rate, PT_U8, 0, AR_COUNT - 1, AR_NAME), NU("OCTAVES", arp_oct, PT_U8, 1, 4), FV("LENGTH", arp_len, UN_PCT, 0.1f, 1.0f) } },
  { "GATE",       { EN("RATE", gt_rate, PT_U8, 0, GR_COUNT - 1, GR_NAME), FV("DEPTH", gt_depth, UN_PCT, 0.0f, 1.0f), FV("SMOOTH", gt_smooth, UN_PCT, 0.0f, 1.0f), NU("STEPS", gt_len, PT_U8, 4, 16) } },
};
static const of_par P_OCT = { "TRANSPOSE", LO(oct), PT_I8, UN_OCT, -3.0f, 3.0f, 0 };

/* the tables by number: the engines (E_*), 15 ARP / GATE */
enum { PTAB_ARP = 15, PTAB_N };
static const of_prow *ptab(int t, int *n, int *env)
{
  int e = 0; const of_prow *r = 0; *n = 0;
  switch (t) {
  case E_ANALOG: r = PR_AN; *n = (int)(sizeof PR_AN / sizeof PR_AN[0]); e = 3; break;
  case E_FM: r = PR_FM; *n = (int)(sizeof PR_FM / sizeof PR_FM[0]); e = 3; break;
  case E_DRUM: r = PR_DR; *n = (int)(sizeof PR_DR / sizeof PR_DR[0]); e = 1; break;
  case E_PHYS: r = PR_PM; *n = (int)(sizeof PR_PM / sizeof PR_PM[0]); e = 2; break;
  case E_WAVE: r = PR_WT; *n = (int)(sizeof PR_WT / sizeof PR_WT[0]); e = 3; break;
  case E_GRAIN: r = PR_GR; *n = (int)(sizeof PR_GR / sizeof PR_GR[0]); e = 2; break;
  case E_REEL: r = PR_ME; *n = (int)(sizeof PR_ME / sizeof PR_ME[0]); e = 1; break;
  case PTAB_ARP: r = PR_ARP; *n = 2; break;
  default: break;
  }
  if (env) *env = e;
  return r;
}
/* pid: table << 8 | row << 2 | knob */
static const of_par *par_of(int pid)
{
  int n; const of_prow *r = ptab(pid >> 8, &n, 0);
  int row = (pid >> 2) & 0x3F, k = pid & 3;
  if (!r || row >= n || !r[row].p[k].name) return 0;
  return &r[row].p[k];
}

/* ---- the watched layer, as the control flow keeps it -------------------------------------------------------------- */
static of_layer UL;                     /* a copy of the audio flow's WL, with this flow's changes on top */
static int ul_for = -1;                 /* the layer UL is, -1 = none yet */
static uint64_t ul_hold;                /* until then the copy is not refreshed (a change is on its way) */
static int u_watch = -1;

static void ul_sync(void)
{
  if (u_watch != u_sel) { u_watch = u_sel; cmd_send(C_WATCH, (uint8_t)u_sel, (uint8_t)u_sel, 0, 0.0f); ul_for = -1; }
  if (vibe_frames() < ul_hold && ul_for == u_sel) return;
  uint32_t a = wl_seq;
  if (a & 1) return;
  VIBE_ACQUIRE();
  if (wl_layer != u_sel) return;
  static of_layer t;
  memcpy(&t, (const void *)&WL, sizeof t);
  VIBE_ACQUIRE();
  if (wl_seq != a) return;
  UL = t; ul_for = u_sel;
}

/* a setting the layer's sound uses: the physical models each use only some (BODY: the string; DETUNE: the bars and
 * bells; VIBRATO: not the string; RING: not the flute) – the others are hidden and their knob does nothing */
static int par_shown(const of_par *p, int l)
{
  if (!p->name) return 0;
  if (ul_for != l || UL.engine != PUB.engine[l]) return 1;
  /* (6 Dec) a setting that only acts through another is shown when that one lets it: what it would change, it changes */
  size_t o = p->off; int e = UL.engine;
  int mono = UL.voices == 2 || (UL.voices != 1 && (UL.role == R_BASS || UL.role == R_LEAD));   /* (as the voices are taken: of_synth.h) */
  if (o == LO(tie)) return !mono;                        /* TIE: the next chord shares a note – chords only */
  if (e == E_ANALOG) {
    const an_patch *a = &UL.patch.p.an;
    if (o == LO(patch.p.an.wave2) || o == LO(patch.p.an.tune2) || o == LO(patch.p.an.detune)) return a->mix2 > 0.0f;   /* the second oscillator: heard with BLEND */
    if (o == LO(patch.p.an.fa) || o == LO(patch.p.an.fd) || o == LO(patch.p.an.fs) || o == LO(patch.p.an.fr)) return a->env_amt > 0.0f;   /* FILTER ENV: through ENV > CUT */
    if (o == LO(patch.p.an.glide)) return mono;          /* GLIDE: legato, one note at a time */
    return 1;
  }
  if (e == E_FM) {
    const fm_patch *f = &UL.patch.p.fm;
    for (int k = 0; k < 4; k++) {
      if (o == LO(patch.p.fm.level[k]) || o == LO(patch.p.fm.decay[k]) || o == LO(patch.p.fm.sustain[k])) { if (!k) return 0; if (o == LO(patch.p.fm.level[k])) return 1; return f->level[k] > 0.0f; }   /* (OP 1 is the carrier: its loudness is the AMP's) */
      if (k && o == LO(patch.p.fm.ratio[k])) return f->level[k] > 0.0f;
    }
    if (o == LO(patch.p.fm.feedback)) return f->level[3] > 0.0f;   /* (OP 4 feeds back on itself) */
    if (o == LO(patch.p.fm.vel_bright)) return f->level[1] > 0.0f || f->level[2] > 0.0f || f->level[3] > 0.0f;
    if (o == LO(lglide_b)) return mono;
    return 1;
  }
  if (e == E_WAVE) {
    const wt_patch *w = &UL.patch.p.wt;
    if (o == LO(patch.p.wt.pos_decay)) return w->pos_env != 0.0f || w->env_amt > 0.0f;   /* ITS TIME: the envelope ENV > POS and ENV > CUT ride */
    if (o == LO(patch.p.wt.lfo_rate)) return w->lfo_pos > 0.0f;
    if (o == LO(lglide_b)) return mono;
    return 1;
  }
  if (e != E_PHYS) return 1;
  int m = UL.patch.p.pm.type, modal = m >= PM_MARIMBA && !pm_nature(m) && m <= PM_CELESTA;
  if (o == LO(lglide_b)) return mono && (pm_str(m) || m == PM_BLOWN || m == PM_SCRATCH);   /* (a bar, a bell, nature: tuned when struck) */
  if (pm_nature(m)) {                                    /* nature: SPREAD for the drops, DROP / ROLL for drops and thunder */
    if (o == LO(patch.p.pm.vib)) return 0;
    if (o == LO(patch.p.pm.detune)) return m == PM_DROPS;
    if (o == LO(patch.p.pm.decay)) return m == PM_DROPS || m == PM_THUNDER;
    return 1;
  }
  if (o == LO(patch.p.pm.body)) return (pm_str(m) && m != PM_EGTR) || m == PM_SCRATCH;   /* (AMP GUITAR: how tight; SCRATCH: the fader; E-GUITAR: no box) */
  if (o == LO(patch.p.pm.detune)) return modal;
  if (o == LO(patch.p.pm.vib)) return m == PM_BLOWN;     /* (6 Dec: the breath's vibrato – the bars and bells have none) */
  if (o == LO(patch.p.pm.decay)) return m != PM_BLOWN;
  return 1;
}

/* a setting's name on the page: nature's models call theirs what they do there */
static const char *par_label(const of_par *p, int l)
{
  if (PUB.engine[l] != E_PHYS || ul_for != l || UL.engine != E_PHYS || !pm_nature(UL.patch.p.pm.type)) return p->name;
  int m = UL.patch.p.pm.type; size_t o = p->off;
  if (o == LO(patch.p.pm.hard)) return m == PM_THUNDER ? "OFTEN" : m == PM_DROPS ? "HOW MANY" : "AMOUNT";
  if (o == LO(patch.p.pm.body)) return m == PM_DROPS ? "ECHO" : m == PM_THUNDER ? "SUB" : "DEPTH";
  if (o == LO(patch.p.pm.detune)) return "SPREAD";
  if (o == LO(patch.p.pm.decay)) return m == PM_THUNDER ? "ROLL" : "DROP";
  return p->name;
}

static float par_get(const of_par *p, int l)
{
  if (p->ty == PT_FEEL) return PUB.feel_to[l][F_BRIGHT];
  if (ul_for != l) return p->lo;
  const uint8_t *f = (const uint8_t *)&UL + p->off;
  switch (p->ty) {
  case PT_F: { float v; memcpy(&v, f, 4); return v; }
  case PT_U8: return (float)*f;
  case PT_I8: return (float)*(const int8_t *)f;
  case PT_U16: { uint16_t v; memcpy(&v, f, 2); return (float)v; }
  default: return 0.0f;
  }
}

static int par_is_exp(const of_par *p) { return (p->unit == UN_HZ || p->unit == UN_S || p->unit == UN_X) && p->lo > 0.0f; }
static int par_is_int(const of_par *p) { return p->ty != PT_F && p->ty != PT_FEEL; }
/* the waves on the knob: SINE, TRIANGLE, SAW, SQUARE – soft to bright (22 Nov); stored as before (0 saw, 1 square, 2 tri, 3 sine) */
static const uint8_t WAVE_ORD[4] = { 3, 2, 0, 1 };
static int wave_pos(int w) { for (int k = 0; k < 4; k++) if (WAVE_ORD[k] == (w & 3)) return k; return 0; }
static float par_norm(const of_par *p, float v)
{
  if (p->names == WAVE_N) return (float)wave_pos((int)v) / 3.0f;
  if (p->hi <= p->lo) return 0.0f;
  if (par_is_exp(p)) return vd_clamp(vd_log2(vd_maxf(v, p->lo) / p->lo) / vd_log2(p->hi / p->lo), 0.0f, 1.0f);
  return vd_clamp((v - p->lo) / (p->hi - p->lo), 0.0f, 1.0f);
}
static float par_from(const of_par *p, float n)
{
  n = vd_clamp(n, 0.0f, 1.0f);
  if (p->names == WAVE_N) return (float)WAVE_ORD[(int)(n * 3.0f + 0.5f) & 3];
  float v = par_is_exp(p) ? p->lo * vd_exp2(n * vd_log2(p->hi / p->lo)) : p->lo + n * (p->hi - p->lo);
  if (par_is_int(p)) v = (float)(int)(v + (v >= 0 ? 0.5f : -0.5f));
  return v;
}

static void par_set(const of_par *p, int l, float v)
{
  v = vd_clamp(v, p->lo, p->hi);
  if (par_is_int(p)) v = (float)(int)(v + (v >= 0 ? 0.5f : -0.5f));
  if (p->ty == PT_FEEL) { PUB.feel_to[l][F_BRIGHT] = v; cmd_send(C_FEEL, (uint8_t)l, F_BRIGHT, 0, v); return; }
  if (ul_for == l) {
    uint8_t *f = (uint8_t *)&UL + p->off;
    if (p->ty == PT_F) memcpy(f, &v, 4);
    else if (p->ty == PT_U8) *f = (uint8_t)(int)v;
    else if (p->ty == PT_I8) *(int8_t *)f = (int8_t)(int)v;
    else { uint16_t x = (uint16_t)(int)v; memcpy(f, &x, 2); }
    ul_hold = vibe_frames() + (uint64_t)(SR * 0.4f);
  }
  cmd_send(C_PARAM, (uint8_t)l, (uint8_t)(p->off & 0xFF), (uint8_t)(((p->off >> 8) & 0x0F) | (p->ty << 4)), v);
}

/* a knob turned by t: a step at a time for the counted ones, else 1 % of the range (0.1 % with SHIFT) */
static void par_turn(const of_par *p, int l, float t, int fine)
{
  float v = par_get(p, l);
  if (p->names == WAVE_N) { int d = t > 0 ? 1 : t < 0 ? -1 : 0, k = wave_pos((int)v) + d; if (d && k >= 0 && k < 4) par_set(p, l, WAVE_ORD[k]); return; }
  if (par_is_int(p)) { int d = t > 0 ? 1 : t < 0 ? -1 : 0; if (d) par_set(p, l, v + d); return; }
  par_set(p, l, par_from(p, par_norm(p, v) + t * (fine ? 0.001f : 0.01f)));
}

/* "1.2 kHz", "350 ms", "+7 st", "SAW" */
static void par_text(const of_par *p, float v, char *o)
{
  char b[16]; int n = 0;
  o[0] = 0;
  if (p->off == LO(patch.p.me.length) && v <= 0.05f) { const char *q = "AS HELD"; while (*q) o[n++] = *q++; o[n] = 0; return; }   /* REEL: no tape end */
  if (p->off == LO(patch.p.pm.detune) && UL.engine == E_PHYS && pm_nature(UL.patch.p.pm.type)) {   /* the drops' SPREAD: octaves */
    int t10 = (int)(v * 2.0f + 0.5f); vg_itoa(t10 / 10, o); n = (int)strlen(o); o[n++] = '.'; o[n++] = (char)('0' + t10 % 10);
    const char *q = " OCT"; while (*q) o[n++] = *q++; o[n] = 0; return;
  }
  switch (p->unit) {
  case UN_ENUM: { int i = (int)v; const char *s = p->names && i >= 0 && i <= (int)p->hi ? p->names[i] : "?"; while (*s) o[n++] = *s++; o[n] = 0; return; }
  case UN_PCT: vg_itoa((int)(v * 100.0f + 0.5f), o); n = (int)strlen(o); o[n++] = ' '; o[n++] = '%'; o[n] = 0; return;
  case UN_P: vg_ftoa(v, 1, o); n = (int)strlen(o); o[n++] = ' '; o[n++] = '%'; o[n] = 0; return;   /* PHYS DETUNE: the overtones stretched 0-10 % */
  case UN_BI: vg_itoa((int)(v * 100.0f + (v >= 0 ? 0.5f : -0.5f)), b); if (v > 0.004f) o[n++] = '+'; for (char *q = b; *q; q++) o[n++] = *q; o[n++] = ' '; o[n++] = '%'; o[n] = 0; return;
  case UN_HZ: if (v >= 1000.0f) { vg_ftoa(v / 1000.0f, 1, o); n = (int)strlen(o); o[n++] = ' '; o[n++] = 'k'; } else { vg_ftoa(v, v < 10.0f ? 2 : 0, o); n = (int)strlen(o); o[n++] = ' '; } o[n++] = 'H'; o[n++] = 'z'; o[n] = 0; return;
  case UN_S: if (v < 1.0f) { vg_itoa((int)(v * 1000.0f + 0.5f), o); n = (int)strlen(o); o[n++] = ' '; o[n++] = 'm'; o[n++] = 's'; } else { vg_ftoa(v, 2, o); n = (int)strlen(o); o[n++] = ' '; o[n++] = 's'; } o[n] = 0; return;
  case UN_ST: vg_ftoa(v, 1, b); if (v > 0.04f) o[n++] = '+'; for (char *q = b; *q; q++) o[n++] = *q; o[n++] = ' '; o[n++] = 's'; o[n++] = 't'; o[n] = 0; return;
  case UN_CT: vg_itoa((int)(v + 0.5f), o); n = (int)strlen(o); o[n++] = ' '; o[n++] = 'c'; o[n++] = 't'; o[n] = 0; return;
  case UN_X: vg_ftoa(v, v < 10.0f ? 2 : 1, o); n = (int)strlen(o); o[n++] = ' '; o[n++] = 'x'; o[n] = 0; return;
  case UN_OCT:
    if (p->ty == PT_I8) { int i = (int)v; if (!i) { o[0] = '0'; o[1] = 0; return; } if (i > 0) o[n++] = '+'; vg_itoa(i, o + n); n = (int)strlen(o); for (const char *q = " OCT"; *q; q++) o[n++] = *q; o[n] = 0; return; }
    vg_ftoa(v, 1, o); n = (int)strlen(o); for (const char *q = " oct"; *q; q++) o[n++] = *q; o[n] = 0; return;
  default: vg_itoa((int)(v + 0.5f), o); return;
  }
}

#endif
