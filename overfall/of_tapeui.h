/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – an audio lane's tape state, the control flow's copy. The TAPE page went (29 Nov): its REVERSE is the
 * SAMPLE page's, the rest the pad effects and PEDALS have; a loop keeps its pitch at any tempo. Control flow.
 */
#ifndef OF_TAPEUI_H
#define OF_TAPEUI_H

typedef struct { int pitch, keep, speed, rev, chop; float cut, res; int sx, grain, smooth, bits; } of_tapeui;
static of_tapeui u_tp[OF_LAYERS];
static void tape_reset_ui(int l) { memset(&u_tp[l], 0, sizeof u_tp[l]); u_tp[l].cut = 0.5f; u_tp[l].res = 0.15f; u_tp[l].grain = 30; u_lboard_n[l] = 0; }
static void am_ui_new(int l);
static void trim_open(int l);   /* (of_trimui.h) */
static void tape_ui_new(int l) { tape_reset_ui(l); am_ui_new(l); }
static void tp_send(int l, int what, float v) { cmd_send(C_TAPE, (uint8_t)l, (uint8_t)what, 0, v); }

#endif
