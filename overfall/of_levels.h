/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – every made sound about as loud as the next: a trim per sound in dB, by name (made by tools/mklevels.sh
 * from what each sound measures straight from its voices – do not edit by hand, run it again after a sound changes).
 * Tonal sounds: their RMS (their three loudest of C2-C6) to -15 dB (no note's peak past -3 dBFS); kits: kick and snare to -9 dB.
 * LVL_ENG: the engine's middle trim, for your own sounds and anything not listed.
 */
#ifndef OF_LEVELS_H
#define OF_LEVELS_H

typedef struct { const char *name; int8_t half_db; } of_lvl;   /* the trim in half dB */
static const of_lvl LVL[] = {
  { "AIR", -4 }, { "BASIC BASS", -5 }, { "BELLS", -26 }, { "BIG BAND KIT", 0 }, { "BOOM KIT", 0 }, { "BREATH", -13 },
  { "BRIGHT BASS FM", -2 }, { "BRIGHT BASS GROWL", -7 }, { "BRIGHT BASS PLUCKED", -24 }, { "BRIGHT BASS SAW", 0 },
  { "BRIGHT BASS SOFT", 1 }, { "BRIGHT BASS SQUARE", -3 }, { "BRIGHT DRONE GLASS", 1 }, { "BRIGHT DRONE SAW", -3 },
  { "BRIGHT DRONE SOFT", -2 }, { "BRIGHT DRONE TAPE", 13 }, { "BRIGHT DRONE VOWEL", 1 }, { "BRIGHT KEYS DIGI", 7 },
  { "BRIGHT KEYS FM", 1 }, { "BRIGHT KEYS ORGAN", -3 }, { "BRIGHT KEYS SAW", 6 }, { "BRIGHT KEYS SQUARE", -7 },
  { "BRIGHT KEYS TAPE", 2 }, { "BRIGHT LEAD", -3 }, { "BRIGHT MELODY FM", -4 }, { "BRIGHT MELODY SAW", -1 },
  { "BRIGHT MELODY SOFT", -2 }, { "BRIGHT MELODY SQUARE", -8 }, { "BRIGHT MELODY SYNC", 2 },
  { "BRIGHT MELODY TAPE", 2 }, { "BRIGHT MELODY VOWEL", 2 }, { "BRIGHT PAD FM", -8 }, { "BRIGHT PAD GLASS", 4 },
  { "BRIGHT PAD SAW", -2 }, { "BRIGHT PAD SOFT", -5 }, { "BRIGHT PAD SQUARE", -8 }, { "BRIGHT PAD TAPE", 4 },
  { "BRIGHT PAD VOWEL", 7 }, { "BRIGHT PLUCK DIGI", 7 }, { "BRIGHT PLUCK FM", -2 }, { "BRIGHT PLUCK MALLET", -24 },
  { "BRIGHT PLUCK PLUCKED", -19 }, { "BRIGHT PLUCK SAW", 6 }, { "BRIGHT PLUCK SQUARE", 1 }, { "CELESTA", -19 },
  { "CHOIR", 4 }, { "CHURCH BELL", -23 }, { "CLOUD PAD", 5 }, { "CLUB KIT", -1 }, { "COLD BASS FM", 0 },
  { "COLD BASS GROWL", -10 }, { "COLD BASS PLUCKED", -20 }, { "COLD BASS SAW", -4 }, { "COLD BASS SOFT", -4 },
  { "COLD BASS SQUARE", -11 }, { "COLD DRONE GLASS", -2 }, { "COLD DRONE SAW", -5 }, { "COLD DRONE SOFT", -5 },
  { "COLD DRONE TAPE", 13 }, { "COLD DRONE VOWEL", 0 }, { "COLD KEYS DIGI", 3 }, { "COLD KEYS FM", 0 },
  { "COLD KEYS ORGAN", -5 }, { "COLD KEYS SAW", 5 }, { "COLD KEYS SQUARE", -7 }, { "COLD KEYS TAPE", 3 },
  { "COLD MELODY FM", 0 }, { "COLD MELODY SAW", 0 }, { "COLD MELODY SOFT", -1 }, { "COLD MELODY SQUARE", -8 },
  { "COLD MELODY SYNC", 4 }, { "COLD MELODY TAPE", 3 }, { "COLD MELODY VOWEL", 2 }, { "COLD PAD FM", -8 },
  { "COLD PAD GLASS", 3 }, { "COLD PAD SAW", -3 }, { "COLD PAD SOFT", -5 }, { "COLD PAD SQUARE", -9 },
  { "COLD PAD TAPE", 4 }, { "COLD PAD VOWEL", 3 }, { "COLD PLUCK DIGI", 3 }, { "COLD PLUCK FM", -2 },
  { "COLD PLUCK MALLET", -22 }, { "COLD PLUCK PLUCKED", -20 }, { "COLD PLUCK SAW", 5 }, { "COLD PLUCK SQUARE", 0 },
  { "CS BRASS", -2 }, { "DARK BASS FM", 4 }, { "DARK BASS GROWL", -9 }, { "DARK BASS PLUCKED", -15 },
  { "DARK BASS SAW", 0 }, { "DARK BASS SOFT", 0 }, { "DARK BASS SQUARE", -2 }, { "DARK DRONE GLASS", 4 },
  { "DARK DRONE SAW", -5 }, { "DARK DRONE SOFT", -7 }, { "DARK DRONE TAPE", 17 }, { "DARK DRONE VOWEL", 3 },
  { "DARK KEYS DIGI", 7 }, { "DARK KEYS FM", 2 }, { "DARK KEYS ORGAN", -6 }, { "DARK KEYS SAW", 3 },
  { "DARK KEYS SQUARE", -6 }, { "DARK KEYS TAPE", 6 }, { "DARK MELODY FM", 1 }, { "DARK MELODY SAW", 1 },
  { "DARK MELODY SOFT", -1 }, { "DARK MELODY SQUARE", -6 }, { "DARK MELODY SYNC", 2 }, { "DARK MELODY TAPE", 5 },
  { "DARK MELODY VOWEL", 1 }, { "DARK PAD FM", -4 }, { "DARK PAD GLASS", 5 }, { "DARK PAD SAW", -3 },
  { "DARK PAD SOFT", -7 }, { "DARK PAD SQUARE", -7 }, { "DARK PAD TAPE", 7 }, { "DARK PAD VOWEL", 8 },
  { "DARK PLUCK DIGI", 8 }, { "DARK PLUCK FM", -2 }, { "DARK PLUCK MALLET", -22 }, { "DARK PLUCK PLUCKED", -18 },
  { "DARK PLUCK SAW", 7 }, { "DARK PLUCK SQUARE", 1 }, { "DEEP DRONE", -8 }, { "DIGI PLUCK", 15 }, { "DISCO KIT", 0 },
  { "DREAMY BASS FM", 4 }, { "DREAMY BASS GROWL", -8 }, { "DREAMY BASS PLUCKED", -22 }, { "DREAMY BASS SAW", -1 },
  { "DREAMY BASS SOFT", -1 }, { "DREAMY BASS SQUARE", -4 }, { "DREAMY DRONE GLASS", 16 }, { "DREAMY DRONE SAW", 7 },
  { "DREAMY DRONE SOFT", 4 }, { "DREAMY DRONE TAPE", 15 }, { "DREAMY DRONE VOWEL", 18 }, { "DREAMY KEYS DIGI", 7 },
  { "DREAMY KEYS FM", 2 }, { "DREAMY KEYS ORGAN", -2 }, { "DREAMY KEYS SAW", 2 }, { "DREAMY KEYS SQUARE", -7 },
  { "DREAMY KEYS TAPE", 5 }, { "DREAMY MELODY FM", 1 }, { "DREAMY MELODY SAW", -1 }, { "DREAMY MELODY SOFT", -4 },
  { "DREAMY MELODY SQUARE", -9 }, { "DREAMY MELODY SYNC", 1 }, { "DREAMY MELODY TAPE", 4 },
  { "DREAMY MELODY VOWEL", 4 }, { "DREAMY PAD FM", -5 }, { "DREAMY PAD GLASS", 5 }, { "DREAMY PAD SAW", -3 },
  { "DREAMY PAD SOFT", -5 }, { "DREAMY PAD SQUARE", -9 }, { "DREAMY PAD TAPE", 6 }, { "DREAMY PAD VOWEL", 6 },
  { "DREAMY PLUCK DIGI", 5 }, { "DREAMY PLUCK FM", -2 }, { "DREAMY PLUCK MALLET", -24 },
  { "DREAMY PLUCK PLUCKED", -19 }, { "DREAMY PLUCK SAW", 6 }, { "DREAMY PLUCK SQUARE", 0 }, { "DRIFT", -6 },
  { "DROPLETS", -1 }, { "E PIANO", 2 }, { "FLUTE", -5 }, { "FM BASS", 1 }, { "FM BRASS", 1 }, { "FM PAD", -7 },
  { "FM PLUCK", -2 }, { "GLASS DUST", 12 }, { "GLASS PAD", 6 }, { "GLASS STAB", -4 }, { "HALO PAD", -4 },
  { "HANDBELLS", -23 }, { "HARD BASS FM", -3 }, { "HARD BASS GROWL", -11 }, { "HARD BASS PLUCKED", -22 },
  { "HARD BASS SAW", 7 }, { "HARD BASS SOFT", 7 }, { "HARD BASS SQUARE", 5 }, { "HARD DRONE GLASS", -1 },
  { "HARD DRONE SAW", 3 }, { "HARD DRONE SOFT", 3 }, { "HARD DRONE TAPE", 14 }, { "HARD DRONE VOWEL", 1 },
  { "HARD KEYS DIGI", 4 }, { "HARD KEYS FM", 1 }, { "HARD KEYS ORGAN", -4 }, { "HARD KEYS SAW", 9 },
  { "HARD KEYS SQUARE", 2 }, { "HARD KEYS TAPE", 3 }, { "HARD MELODY FM", -2 }, { "HARD MELODY SAW", 7 },
  { "HARD MELODY SOFT", 6 }, { "HARD MELODY SQUARE", 2 }, { "HARD MELODY SYNC", 2 }, { "HARD MELODY TAPE", 3 },
  { "HARD MELODY VOWEL", 3 }, { "HARD PAD FM", -9 }, { "HARD PAD GLASS", 3 }, { "HARD PAD SAW", 4 },
  { "HARD PAD SOFT", 2 }, { "HARD PAD SQUARE", 1 }, { "HARD PAD TAPE", 5 }, { "HARD PAD VOWEL", 4 },
  { "HARD PLUCK DIGI", 4 }, { "HARD PLUCK FM", -2 }, { "HARD PLUCK MALLET", -28 }, { "HARD PLUCK PLUCKED", -20 },
  { "HARD PLUCK SAW", 13 }, { "HARD PLUCK SQUARE", 9 }, { "HARP", -18 }, { "INIT ANALOG", 1 }, { "INIT DRUMS", 0 },
  { "INIT FM", 3 }, { "INIT GRAIN", 12 }, { "INIT PHYS", -16 }, { "INIT REELTAPE", 4 }, { "INIT WAVE", -3 },
  { "JAZZ BRUSHES", 0 }, { "KALIMBA", -27 }, { "LO-FI KIT", 0 }, { "LOUNGE KIT", 0 }, { "MALLET", 0 },
  { "MARCHING KIT", -2 }, { "MARIMBA", -23 }, { "NYLON", -20 }, { "ORGAN", 0 }, { "PAN FLUTE", -5 },
  { "PICK BASS", -20 }, { "PLUCK", 6 }, { "POLY STAB", 7 }, { "PPG KEYS", 8 }, { "RAIN", -1 }, { "REEL BRASS", 3 },
  { "REEL CHOIR", 14 }, { "REEL FLUTE", 4 }, { "REEL STRINGS", 5 }, { "RHYTHM BOX", 0 }, { "ROLLING THUNDER", -22 },
  { "ROUND BASS", 0 }, { "SEQ SQUARE", 0 }, { "SESSION DRUMS", 0 }, { "SLEIGH BELLS", -17 }, { "SOFT KIT", 0 },
  { "SOFT LEAD", -1 }, { "SOFT PAD", -3 }, { "SQUARE BASS", 0 }, { "STAR BELLS", -25 }, { "STRING MACHINE", 0 },
  { "SUB BASS", -5 }, { "SWEEP PAD", 5 }, { "SYNC LEAD", 5 }, { "TECHNO KIT", -3 }, { "TIGHT KIT", -1 },
  { "TRAP KIT", -3 }, { "VIBES", -22 }, { "VOWEL LEAD", 5 }, { "WARM BASS FM", 4 }, { "WARM BASS GROWL", -6 },
  { "WARM BASS PLUCKED", -20 }, { "WARM BASS SAW", -1 }, { "WARM BASS SOFT", -1 }, { "WARM BASS SQUARE", -4 },
  { "WARM DRONE GLASS", 5 }, { "WARM DRONE SAW", -3 }, { "WARM DRONE SOFT", -8 }, { "WARM DRONE TAPE", 15 },
  { "WARM DRONE VOWEL", 7 }, { "WARM KEYS", 0 }, { "WARM KEYS DIGI", 9 }, { "WARM KEYS FM", 2 },
  { "WARM KEYS ORGAN", -3 }, { "WARM KEYS SAW", 6 }, { "WARM KEYS SQUARE", -7 }, { "WARM KEYS TAPE", 4 },
  { "WARM MELODY FM", 1 }, { "WARM MELODY SAW", -1 }, { "WARM MELODY SOFT", -3 }, { "WARM MELODY SQUARE", -8 },
  { "WARM MELODY SYNC", 6 }, { "WARM MELODY TAPE", 4 }, { "WARM MELODY VOWEL", 7 }, { "WARM PAD", -3 },
  { "WARM PAD FM", -6 }, { "WARM PAD GLASS", 7 }, { "WARM PAD SAW", -2 }, { "WARM PAD SOFT", -4 },
  { "WARM PAD SQUARE", -8 }, { "WARM PAD TAPE", 6 }, { "WARM PAD VOWEL", 10 }, { "WARM PLUCK DIGI", 8 },
  { "WARM PLUCK FM", -2 }, { "WARM PLUCK MALLET", -21 }, { "WARM PLUCK PLUCKED", -16 }, { "WARM PLUCK SAW", 8 },
  { "WARM PLUCK SQUARE", 0 }, { "WATERFALL", -11 }, { "WOBBLE BASS", -9 },
};
#define LVL_N (int)(sizeof LVL / sizeof LVL[0])
static const int8_t LVL_ENG[E_COUNT] = { 0, -1, -1, 0, 0, -20, 3, 5, 5 };   /* by engine, half dB */

#endif
