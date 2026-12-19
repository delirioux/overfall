/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the song form. In LOOP the band evolves on its four bars, as before. In a form it plays sections: an
 * intro, verses, choruses, a build and a drop, a break, a bridge, an outro – each with its own players, its own push,
 * its own chords (verse, chorus, bridge), a drum fill into the next, and if asked a key change on the last chorus.
 * At the end it goes round again from the first verse. The player's layers (takes, input, audio) always play.
 * Audio flow, at bar lines; a section change regenerates the harmonic parts (bounded work).
 */
#ifndef OF_SONG_H
#define OF_SONG_H
#include "of_comp.h"

enum of_form { FORM_LOOP, FORM_AUTO, FORM_POP, FORM_CLUB, FORM_HIPHOP, FORM_AMBIENT, FORM_JAM, FORM_CUSTOM, FORM_COUNT };
static const char *const FORM_NAME[FORM_COUNT] = { "LOOP", "AUTO", "POP", "CLUB", "HIP HOP", "AMBIENT", "JAM", "YOURS" };   /* YOURS: NEW SONG's sections */

enum of_sect { SC_INTRO, SC_VERSE, SC_PRE, SC_CHORUS, SC_BREAK, SC_BUILD, SC_DROP, SC_BRIDGE, SC_OUTRO, SC_COUNT };
static const char *const SECT_NAME[SC_COUNT] = { "INTRO", "VERSE", "PRE", "CHORUS", "BREAK", "BUILD", "DROP", "BRIDGE", "OUTRO" };
/* what a section is for, in a line (the FORM tab, and a note on HOME when one starts) */
static const char *const SECT_DESC[SC_COUNT] = {
  "QUIET START: PADS, PLUCKS, PERCUSSION", "THE GROOVE: DRUMS AND BASS COME IN", "LIFTS TO THE CHORUS: ALL BUT THE LEAD",
  "EVERYTHING PLAYS, HARDER, ITS OWN CHORDS", "A BREATH: NO DRUMS, NO BASS", "RISES TO THE DROP: THE DRUMS ROLL",
  "THE PEAK: EVERYTHING, HARDEST", "SOMETHING ELSE: OTHER CHORDS", "THE END: QUIET, NO DRUMS, NO BASS" };

#define RB2(r) (1u << (r))
/* who plays in a section (the generated roles; the player's own layers always play) */
static const uint16_t SECT_ROLES[SC_COUNT] = {
  RB2(R_PAD) | RB2(R_TEXTURE) | RB2(R_PLUCK) | RB2(R_PERC),                                            /* intro */
  RB2(R_DRUMS) | RB2(R_BASS) | RB2(R_CHORDS) | RB2(R_PLUCK) | RB2(R_PERC) | RB2(R_TEXTURE),             /* verse */
  RB2(R_DRUMS) | RB2(R_BASS) | RB2(R_CHORDS) | RB2(R_PAD) | RB2(R_PLUCK) | RB2(R_PERC),                 /* pre */
  0xFFFF,                                                                                               /* chorus */
  RB2(R_PAD) | RB2(R_TEXTURE) | RB2(R_CHORDS) | RB2(R_LEAD),                                            /* break */
  RB2(R_DRUMS) | RB2(R_PAD) | RB2(R_CHORDS) | RB2(R_PLUCK) | RB2(R_TEXTURE),                            /* build */
  0xFFFF,                                                                                               /* drop */
  RB2(R_BASS) | RB2(R_CHORDS) | RB2(R_PAD) | RB2(R_PERC) | RB2(R_LEAD),                                 /* bridge */
  RB2(R_PAD) | RB2(R_TEXTURE) | RB2(R_CHORDS) | RB2(R_PERC),                                            /* outro */
};
/* how hard it pushes (velocity), how much of the part it keeps (off-beats thinned below 1), the chords (0 A 1 B 2 C) */
static const float SECT_PUSH[SC_COUNT]  = { 0.72f, 0.88f, 0.95f, 1.10f, 0.72f, 0.92f, 1.18f, 0.90f, 0.70f };
static const float SECT_KEEP[SC_COUNT]  = { 0.55f, 0.85f, 0.95f, 1.00f, 0.60f, 0.80f, 1.00f, 0.85f, 0.55f };
static const uint8_t SECT_PROG[SC_COUNT] = { 0, 0, 0, 1, 2, 0, 1, 2, 0 };

typedef struct { uint8_t t, bars; } of_sec;
#define FORM_MAX 16
static const of_sec FORMS[FORM_COUNT][FORM_MAX] = {
  { { 0, 0 } },
  { { 0, 0 } },                                                                                         /* AUTO: picked */
  { { SC_INTRO, 4 }, { SC_VERSE, 16 }, { SC_PRE, 8 }, { SC_CHORUS, 16 }, { SC_VERSE, 16 }, { SC_PRE, 8 },
    { SC_CHORUS, 16 }, { SC_BRIDGE, 8 }, { SC_CHORUS, 16 }, { SC_OUTRO, 8 } },
  { { SC_INTRO, 4 }, { SC_VERSE, 16 }, { SC_BUILD, 8 }, { SC_DROP, 16 }, { SC_BREAK, 16 }, { SC_BUILD, 8 },
    { SC_DROP, 16 }, { SC_OUTRO, 16 } },
  { { SC_INTRO, 4 }, { SC_VERSE, 16 }, { SC_CHORUS, 8 }, { SC_VERSE, 16 }, { SC_CHORUS, 8 }, { SC_BRIDGE, 8 },
    { SC_CHORUS, 8 }, { SC_OUTRO, 8 } },
  { { SC_INTRO, 8 }, { SC_VERSE, 16 }, { SC_BREAK, 16 }, { SC_CHORUS, 16 }, { SC_BRIDGE, 16 }, { SC_OUTRO, 16 } },
  { { SC_VERSE, 8 }, { SC_CHORUS, 8 }, { SC_BREAK, 8 }, { SC_BUILD, 4 }, { SC_DROP, 8 }, { SC_BRIDGE, 8 } },
  { { 0, 0 } },                                                                                         /* YOURS: NEW SONG's */
};


static int sec_type(void) { return S.form == FORM_LOOP || !S.nsec ? -1 : S.sec_type[S.sec % S.nsec]; }

/* a section's pattern: how many bars of it there are before it comes round (pt_from_form) */
static int sec_pbars(int i) { int b = S.sec_len[i] ? S.sec_len[i] : 8; return b >= 16 ? 16 : b >= 8 ? 8 : b >= 4 ? 4 : b >= 2 ? 2 : 1; }
/* TRUGSCHLUSS (4 Dec): before the last chorus and at the song's end, now and then (more with COMPLEX) the section's last
   four bars go V - vi - IV - V: the dominant lands on vi (in minor bVI) instead of home, one more phrase, then home.
   (19 Dec) In every style: it asked for chords of eight bars, which most never have. Likelier before the last chorus.
   Does section i have it? (from the groove's seed: the same each time) */
static int trug_at(int i)
{
  if (S.h.user || S.nsec < 2 || i >= S.nsec || sec_pbars(i) < 4) return 0;
  int t = S.sec_type[i], nx = i + 1, before_last = 0, at_end = nx >= S.nsec || (nx == S.nsec - 1 && S.sec_type[nx] == SC_OUTRO);
  if (t == SC_INTRO || t == SC_OUTRO) return 0;
  if (nx < S.nsec && S.sec_type[nx] == SC_CHORUS) { before_last = 1; for (int k = nx + 1; k < S.nsec; k++) if (S.sec_type[k] == SC_CHORUS) before_last = 0; }
  if (!before_last && (!at_end || sec_pbars(i) < 8)) return 0;   /* (the end: a last chorus of four bars would be nothing else, and never be home) */
  float cx = 0.5f; for (int k = 0; k < OF_LAYERS; k++) if (S.L[k].role == R_CHORDS) { cx = S.L[k].feel[F_COMPLEX]; break; }
  uint32_t h = (S.seed * 2654435761u) ^ ((uint32_t)(i + 1) * 0x9E3779B9u); h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
  return (float)(h % 1000u) < 1000.0f * ((before_last ? 0.5f : 0.25f) + 0.5f * cx);
}
/* the cadence's chords over the last four of n bars, and their colour: in a minor key the V is major (19 Dec; the leading
   note pulls home, so missing home is heard), whatever CHORD COLOUR says */
static const uint8_t TRUG_P[4] = { 4, 5, 3, 4 };          /* V vi IV V (scale degrees: in minor bVI and iv) */
static void trug_hue(int n)
{
  int v = SCALE[S.h.scale % S_COUNT][4], maj = v == 7 && deg_kind(0) == CQ_MIN && deg_kind(4) == CQ_MIN;
  for (int k = 0; k < 4; k++) {
    int b = n - 4 + k, on = maj && TRUG_P[k] == 4;
    S.hx[b] = (uint8_t)(on ? v + 1 : 0); S.hq[b] = (uint8_t)((S.hq[b] & 0xF0) | (on ? CQ_MAJ : 0));
  }
}
/* a pattern called back (it keeps the colour of four chords): do its last four bars hold the cadence, after others? */
static void trug_again(void)
{
  int n = prog_len(&S.h); if (S.h.user || n < 8) return;
  int at = 1, same = 1;
  for (int k = 0; k < 4; k++) { if (S.h.prog[n - 4 + k] != TRUG_P[k]) at = 0; if (S.h.prog[k] != TRUG_P[k]) same = 0; }
  if (at && !same) trug_hue(n);
}
/* its chords, round and round as they were, up to the last four of its n bars (4, 8, 16) */
static void trug_put(int n)
{
  int L = prog_len(&S.h);
  for (int b = L; b < n; b++) { S.h.prog[b] = S.h.prog[b - L]; S.hx[b] = S.hx[b - L]; S.hq[b] = S.hq[b - L]; }
  for (int k = 0; k < 4; k++) S.h.prog[n - 4 + k] = TRUG_P[k];
  trug_hue(n);
  S.h.plen = (uint8_t)n;
}

/* the chords of the current section into the harmony; the harmonic layers written again */
static void song_harmony(void)
{
  int t = sec_type();
  if (t < 0) return;
  if (!S.h.user) prog_take(SECT_PROG[t]);   /* (yours: every section plays it) */
  int last_chorus = 0;
  if (S.keychg && t == SC_CHORUS) { last_chorus = 1; for (int i = S.sec + 1; i < S.nsec; i++) if (S.sec_type[i] == SC_CHORUS) last_chorus = 0; }
  if (trug_at(S.sec)) trug_put(sec_pbars(S.sec));
  S.h.root = (uint8_t)((S.root0 + (last_chorus ? 2 : 0)) % 12);
  for (int i = 0; i < OF_LAYERS; i++) {
    int r = S.L[i].role;
    if (r && r != R_DRUMS && r != R_PERC && S.L[i].comp == LC_AUTO) gen_layer(i);
  }
}

/* ARC's LENGTH: the form's sections shorter or longer (halved, as they are, half again – on 4, 8, 16 or 16s of bars) */
static void arc_lengths(int form)
{
  static const float F[3] = { 0.5f, 1.0f, 1.5f };
  for (int i = 0; i < S.nsec && i < FORM_MAX; i++) {
    int b = FORMS[form][i].bars ? FORMS[form][i].bars : S.sec_len[i];
    float x = b * F[S.arc_len % 3];                    /* (on lengths the song's patterns play whole: 4, 8, 16, then 16s) */
    int v = x < 6.0f ? 4 : x < 12.0f ? 8 : x < 24.0f ? 16 : (int)(x / 16.0f + 0.5f) * 16; if (v > 48) v = 48;
    S.sec_len[i] = (uint8_t)v;
  }
}
/* a form into the session: AUTO picks by the groove's mood and energy */
static void song_plan(int form, uint32_t *r)
{
  S.form = (uint8_t)form;
  S.nsec = 0; S.sec = 0; S.sec_bar = 0;
  if (form == FORM_LOOP) return;
  if (form == FORM_CUSTOM) {                             /* YOURS: NEW SONG's sections, as you set them */
    if (!S.own_n) { S.form = FORM_LOOP; return; }
    S.nsec = S.own_n > 16 ? 16 : S.own_n;
    for (int i = 0; i < S.nsec; i++) { S.sec_type[i] = S.own_type[i] % SC_COUNT; S.sec_len[i] = S.own_len[i] ? S.own_len[i] : 8; }
  } else {
  if (form == FORM_AUTO) {
    float e = 0.5f, mo = 0.5f;
    for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == R_DRUMS) { e = S.L[i].feel[F_ENERGY]; mo = S.L[i].feel[F_MOOD]; }
    form = e > 0.62f ? FORM_CLUB : e < 0.38f ? FORM_AMBIENT : (mo > 0.5f ? FORM_POP : FORM_HIPHOP);
    if (of_rf(r) < 0.2f) form = FORM_JAM;
  }
  for (int i = 0; i < FORM_MAX && FORMS[form][i].bars; i++) { S.sec_type[i] = FORMS[form][i].t; S.sec_len[i] = FORMS[form][i].bars; S.nsec++; }
  if (S.arc_on) arc_lengths(form);                      /* ARC's LENGTH */
  }
  /* the chorus and the bridge get chords of their own */
  prog_roll(r, S.progs[1], S.progs[0], S.pcx[1], S.pcq[1]); prog_roll(r, S.progs[2], S.progs[1], S.pcx[2], S.pcq[2]);
}

/* a new groove's form: its chords become the verse's */
static void song_new(uint32_t seed)
{
  uint32_t r = seed * 2246822519u + 3266489917u;
  memcpy(S.progs[0], S.h.prog, OF_BARS); memcpy(S.pcx[0], S.hx, OF_BARS); memcpy(S.pcq[0], S.hq, OF_BARS);
  S.root0 = S.h.root;
  S.keychg = 0; S.arc_on = 0;                          /* (no sections, no KEY CHANGE: a groove is a loop – COMPOSE A SONG makes a song) */
  song_plan(FORM_LOOP, &r);
  song_harmony();
}

/* at every bar line: on to the next section when this one is done (or a jump was asked for, at a 4-bar line) */
/* the build sweeps up; a drop lands bright (also for a pattern caught in such a section) */
/* ARC's PEAK (0..1; a song not from COMPOSE: as before, 0.5) */
static float arc_peak(void) { return S.arc_on ? (S.arc_peak ? S.arc_peak : 50) / 100.0f : 0.5f; }
static void song_bright(int t, int bar, int len)
{
  /* subtle (23 Nov): a touch darker at the edges and in a break, a touch brighter in a chorus, the build rising slowly; PEAK
     scales it, and it glides there (song_glide) – never a jump */
  float u = bar / (float)(len ? len : 1), k = 0.5f + arc_peak();
  float v = t == SC_BUILD ? -0.10f + 0.18f * u : t == SC_DROP ? 0.07f : t == SC_CHORUS ? 0.05f : t == SC_PRE ? 0.02f * u
          : t == SC_BREAK ? -0.08f : t == SC_INTRO ? -0.10f + 0.06f * u : t == SC_OUTRO ? -0.08f - 0.06f * u : t == SC_BRIDGE ? -0.03f : 0.0f;
  sec_bright_t = v * k;
}
static void song_glide(int frames) { float a = frames / (SR * 2.5f); if (a > 1.0f) a = 1.0f; sec_bright += (sec_bright_t - sec_bright) * a; }

static uint8_t sec_loop;                 /* LOOP (SHIFT + PLAY): the section (or the pattern) goes round, the groove waits */
static int song_bar(int cycle_bar)
{
  if (S.form == FORM_LOOP || !S.nsec) { sec_bright_t = 0.0f; return 0; }
  int t = sec_type();
  S.sec_bar++;
  int next = S.sec_bar >= S.sec_len[S.sec % S.nsec] || (S.jump && cycle_bar % 4 == 0);
  if (next && sec_loop && !S.jump) { S.sec_bar = 0; song_bright(t, 0, S.sec_len[S.sec % S.nsec]); return 0; }   /* LOOP: round again */
  if (next) {
    S.jump = 0; S.sec_bar = 0;
    S.sec++;
    if (S.sec >= S.nsec) S.sec = S.nsec > 1 && S.sec_type[0] == SC_INTRO ? 1 : 0;   /* round again, past the intro */
    song_harmony();
    t = sec_type();
  }
  song_bright(t, S.sec_bar, S.sec_len[S.sec % S.nsec]);
  return next;
}

/* who plays in a section, for this band: the section's roles – but never silence. When none of the band's parts is in
 * them (an intro of pads for a band without pads), its harmony comes in (chords, a pad, a pluck, the lead, the bass –
 * the first it has); and when there is still no beat in a section that has one, the drums or the percussion */
static uint16_t sect_roles(int t)
{
  uint16_t m = SECT_ROLES[t], band = 0;
  for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role && S.L[i].role < R_TAKE) band |= (uint16_t)RB2(S.L[i].role);
  if (!(m & band)) {
    static const uint8_t HARM[] = { R_CHORDS, R_PAD, R_PLUCK, R_LEAD, R_TEXTURE, R_BASS, R_DRUMS, R_PERC };
    for (int k = 0; k < (int)sizeof HARM; k++) if (band & RB2(HARM[k])) { m |= (uint16_t)RB2(HARM[k]); break; }
  }
  return m;
}

/* who plays now: the section's roles, and in an intro's second half the bass comes in (it leads into what follows) */
static uint16_t sect_roles_now(int t)
{
  uint16_t m = sect_roles(t);
  if (t == SC_INTRO && S.nsec) { int len = S.sec_len[S.sec % S.nsec]; if (len >= 2 && S.sec_bar * 2 >= len) m |= (uint16_t)RB2(R_BASS); }
  return m;
}

/* a layer in the current section: plays? and how (velocity factor; 0 = this step is left out) */
static float song_step(int li, const of_layer *ly, int step, int note)
{
  int t = sec_type();
  if (t < 0 || ly->role >= R_TAKE || ly->once || ly->comp == LC_ANSWER) return 1.0f;   /* (PLAYS ONCE, ANSWERS: placed by hand, the section takes it as it is) */
  if (amb()) {                                           /* AMBIENT: the pads and the drone never stop, nothing pushes */
    if (ly->role == R_PAD || ly->role == R_BASS) return 0.9f;
    if (!(sect_roles_now(t) & RB2(ly->role))) return 0.0f;
    (void)step; (void)note; return 0.85f;
  }
  if (!(sect_roles_now(t) & RB2(ly->role))) return 0.0f;
  float keep = SECT_KEEP[t];
  if (S.arc_on) keep = 1.0f - (1.0f - keep) * (0.4f + 1.2f * arc_peak()); if (keep < 0.2f) keep = 0.2f;
  if (keep < 1.0f && step % 4) {
    uint32_t h = (uint32_t)(step * 2654435761u) ^ (uint32_t)(li * 40503u) ^ (uint32_t)(S.sec * 97u);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    if ((h & 1023) / 1023.0f > keep) return 0.0f;
  }
  (void)note;
  if (!S.arc_on) return SECT_PUSH[t];
  return 1.0f + (SECT_PUSH[t] - 1.0f) * (0.4f + 1.2f * arc_peak());   /* ARC's PEAK: the contrast between the quiet and the loud */
}

/* the drums' extra notes: a fill in a section's last bar, the build's roll – notes to add at this step (0..3) */
static int song_drums(int bar_step, uint8_t *notes, uint8_t *vel)
{
  int t = sec_type();
  if (t < 0) return 0;
  int len = S.sec_len[S.sec % S.nsec], last = S.sec_bar == len - 1;
  if (t == SC_BUILD) {
    /* quarters, then eighths, then sixteenths, louder all the way */
    float prog = (S.sec_bar + bar_step / (float)g_bl) / (float)(len ? len : 1);
    int every = prog < 0.5f ? 0 : prog < 0.8f ? 2 : 1;   /* (0: the METER's beats – dotted ones in 6/8, 2+2+3 in 7/8) */
    if (every ? bar_step % every : !mt_beat(bar_step)) return 0;
    notes[0] = 38; vel[0] = (uint8_t)(60 + 60 * prog);
    return 1;
  }
  int lb = mt_lastbeat();                                 /* the bar's last beat (4/4: four sixteenths; three eighths in 6/8, 12/8, 7/8 …) */
  int e = bar_step - (g_bl - lb);
  if (last && e >= 0 && e < lb) {
    static const uint8_t FILL[4] = { 45, 45, 48, 38 }, FILL6[6] = { 45, 45, 47, 47, 48, 38 };
    notes[0] = lb == 6 ? FILL6[e] : FILL[e]; vel[0] = (uint8_t)(85 + (lb == 6 ? 7 : 10) * e);
    return 1;
  }
  return 0;
}

#endif
