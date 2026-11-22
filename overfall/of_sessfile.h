/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – a session on the device: what is kept, and the buffer both flows hand it over in.
 *
 * A session is a folder in the firmware's storage, "sessions/<n>/" (n 0 = the one the host keeps by itself, 1-8 the
 * player's): "song" holds this file – the whole session (layers, parts, sounds, feel, Siren Space, pedalboards, the
 * form), the samples it uses (their names and roots; their sound in "s<k>", 16-bit mono), its kits, and its audio takes
 * (their sound in "t<k>"), its patterns ("p<k>", 0-15) and the song's slots ("sg"). Samples the session does not use stay out; the ones it does are kept whole, so a session
 * plays again without the stick or folder they came from.
 *
 * The hand-over (C_SESSION): SAVE – the audio flow copies the session into SSF and answers (PUB.sess_ack); the control
 * flow writes the files. LOAD – the control flow reads "song" into SSF, the audio flow clears the band (nothing plays a
 * sample any more), the control flow fills the sample and take pools from the files, then the audio flow takes the
 * session from SSF. A file of another build (another session size) is refused, never half read.
 */
#ifndef OF_SESSFILE_H
#define OF_SESSFILE_H
#include "of_core.h"
#include "of_samples.h"
#include "of_audio.h"

#define SS_SLOTS 52                     /* 0 = the host's (VIBE_EV_SAVE), 9 = EXPORT / IMPORT's, 1-8 and 10-51: the grooves */
#define SS_XSLOT 9
#define SS_MAGIC 0x5346564Fu            /* "OVFS" */
#define SS_VER 100                      /* 1.0's format, frozen: sizes stay; new fields come out of the spare bytes */

typedef struct {
  uint32_t magic;
  uint16_t ver, _r;
  uint32_t ses_size, layer_size, file_size;   /* this build's: another build's session is not read */
  uint8_t nsmp, nkit, nlay, root, scale, form, _p[2];
  float bpm;
  uint32_t saves;                       /* how often this slot was written */
} of_sshead;

typedef struct { uint32_t len; float rate, root; uint32_t hash; char name[24]; uint32_t ls, le; } of_ssmp;
typedef struct { of_kit k; char name[24]; } of_sskit;

typedef struct {
  of_sshead h;
  of_session s;
  of_ssmp smp[SM_MAX];
  of_sskit kit[KIT_MAX];
  of_au au[AU_SLOTS];
} of_ssfile;

static of_ssfile SSF;                   /* one writer at a time: the state machine in of_session.h decides whose turn */

enum { SS_OP_SNAP, SS_OP_CLEAR, SS_OP_APPLY };

/* a session as a load leaves it: the pedals' state, the cue, the board; the live input is plugged in again by hand –
   so the same session always saves the same */
static void ss_norm(of_session *s)
{
  s->sec_bar = 0;                                          /* (a load starts the section from its top) */
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &s->L[i];
    if (ly->role == R_INPUT) memset(ly, 0, sizeof *ly);
    ly->pb = 0; ly->sustain = 0; ly->expr_cut = 0.0f; ly->cue = 0;
    for (int f = 0; f < F_COUNT; f++) if (ly->feel_pend & (1u << f)) ly->feel[f] = ly->feel_t[f];   /* a feel on its way: where it was going */
    ly->feel_pend = 0;
  }
}

#endif
