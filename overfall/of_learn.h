/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – MIDI LEARN, as on the FM-1 firmwares: up to ML_N of a controller's CCs, each bound to one control of one
 * layer, whatever channel the CC comes on. SHIFT + ENTER on the main page arms it; turn a knob (1-4: level, pan, pump,
 * energy of the selected layer) or press a pad (that layer's mute), then move a knob or press a button on the
 * controller. A learned CC is the user's: it no longer reaches the standard CC map. The CCs with a meaning of their
 * own (bank select 0/32, 1 mod, 6/38 data entry, 11 expression, 64 sustain, 96..101 (N)RPN, 120..127 the channel
 * modes) are never learned, as on the FM-1. The control flow is the one writer; the table is saved on the device
 * ("learn"). The MIDI page lists the bindings and clears them.
 */
#ifndef OF_LEARN_H
#define OF_LEARN_H

#define ML_N 16
enum { MLP_NONE, MLP_LEVEL, MLP_PAN, MLP_PUMP, MLP_ENERGY, MLP_MUTE, MLP_INSTR, MLP_TRANS, MLP_VAR, MLP_PAR, MLP_COUNT };
static const char *const MLP_NAME[MLP_COUNT] = { "-", "LEVEL", "PAN", "PUMP", "ENERGY", "MUTE", "INSTR", "TRANSPOSE", "VARIATION", "" };

/* param 0: an empty entry; last: the CC's last value; pid: MLP_PAR's parameter (of_params.h) */
typedef struct { uint8_t cc, layer, param, last; uint16_t pid, _r; } of_learn;
static void instr_abs(int l, float n);
static void var_set(int l, int v);
static int arp_drum_ui(int l);
static of_learn ML[ML_N];

enum { ML_OFF, ML_PICK, ML_WAIT };                             /* SHIFT + ENTER: pick a control, then the CC */
static int ml_state, ml_layer, ml_param, ml_pad_held, ml_pid;
static char ml_msg[48];

static int ml_free_cc(int cc)
{
  return cc && cc < 120 && cc != 1 && cc != 6 && cc != 11 && cc != 32 && cc != 38 && cc != 64 && (cc < 96 || cc > 101);
}

static void ml_save(void) { vibe_store_write("learn", ML, sizeof ML); }
/* a knob learned before the SOUND pages were sorted (22 Nov, _r 0): to where it went (analog, FM) */
static uint16_t ml_pid_new(uint16_t pid)
{
  int e = pid >> 8, rk = pid & 255;
  static const uint8_t AN[12] = { 255, 2 << 2 | 0, 2 << 2 | 1, 2 << 2 | 2,  0 << 2 | 0, 0 << 2 | 1, 0 << 2 | 3, 1 << 2 | 0,  0 << 2 | 2, 1 << 2 | 1, 2 << 2 | 3, 1 << 2 | 2 };
  static const uint8_t FM[4] = { 255, 0, 1, 2 };   /* (TONE: gone from these pages – it is the lane's BRIGHT) */
  if (e == E_ANALOG && rk < 12) return (uint16_t)(e << 8 | AN[rk]);
  if (e == E_FM && rk < 4) return (uint16_t)(e << 8 | FM[rk]);
  return pid;
}
static void ml_load(void)
{
  of_learn t[ML_N];
  memset(ML, 0, sizeof ML);
  if (vibe_store_read("learn", t, sizeof t) != (int)sizeof t) return;   /* (an older build's table: forgotten) */
  for (int i = 0; i < ML_N; i++) if (t[i].param == MLP_PAR && !t[i]._r) { t[i].pid = ml_pid_new(t[i].pid); t[i]._r = 1; }
  for (int i = 0, n = 0; i < ML_N; i++)                      /* the sound ones, packed */
    if (t[i].param && t[i].param < MLP_COUNT && t[i].layer < OF_LAYERS && ml_free_cc(t[i].cc) && (t[i].param != MLP_PAR || par_of(t[i].pid))) ML[n++] = t[i];
}


static int ml_count(void) { int n = 0; while (n < ML_N && ML[n].param != MLP_NONE) n++; return n; }

static int ml_cat(char *o, int n, const char *s) { while (*s) o[n++] = *s++; o[n] = 0; return n; }
static int ml_num(char *o, int n, int v) { char b[8]; vg_itoa(v, b); return ml_cat(o, n, b); }

/* "CC 21  02 BASS LEVEL" */
static void ml_describe(const of_learn *m, char *o)
{
  int n = ml_cat(o, 0, "CC ");
  n = ml_num(o, n, m->cc);
  n = ml_cat(o, n, "  ");
  o[n++] = (char)('0' + (m->layer + 1) / 10); o[n++] = (char)('0' + (m->layer + 1) % 10); o[n++] = ' '; o[n] = 0;
  n = ml_cat(o, n, PUB.role[m->layer] ? ROLE_NAME[PUB.role[m->layer] % R_COUNT] : "(EMPTY)");
  o[n++] = ' '; o[n] = 0;
  const of_par *p = m->param == MLP_PAR ? par_of(m->pid) : 0;
  ml_cat(o, n, p ? p->name : MLP_NAME[m->param]);
}

/* SHIFT + ENTER: arm, or (armed) cancel */
static void ml_arm(void)
{
  if (ml_state != ML_OFF) { ml_state = ML_OFF; toast("MIDI LEARN: CANCELLED"); return; }
  ml_state = ML_PICK;
}

/* a knob (1-4) or a pad, picked while armed */
static void ml_pick(int layer, int param)
{
  if (!PUB.role[layer]) return;
  ml_layer = layer; ml_param = param; ml_pid = 0; ml_state = ML_WAIT;
}
/* a knob of SOUND or ARP / GATE */
static void ml_pick_par(int layer, int pid) { if (!par_of(pid)) return; ml_pick(layer, MLP_PAR); ml_pid = pid; }

/* the CC that came while waiting: bind it */
static void ml_bind(int cc, int v)
{
  int slot = -1;
  for (int i = 0; i < ML_N; i++)                               /* the same CC on the same control: the same entry */
    if (ML[i].param == ml_param && ML[i].layer == ml_layer && ML[i].cc == cc && ML[i].pid == ml_pid) slot = i;
  for (int i = 0; i < ML_N && slot < 0; i++) if (ML[i].param == MLP_NONE) slot = i;
  ml_state = ML_OFF;
  if (slot < 0) { toast("MIDI LEARN FULL: CLEAR ONE ON THE MIDI PAGE"); return; }
  ML[slot].cc = (uint8_t)cc; ML[slot].layer = (uint8_t)ml_layer; ML[slot].param = (uint8_t)ml_param; ML[slot].last = (uint8_t)v; ML[slot].pid = (uint16_t)ml_pid; ML[slot]._r = 1;
  ml_save();
  ml_describe(&ML[slot], ml_msg);
  toast(ml_msg);
}

/* (the entries stay packed: the MIDI page lists the first ml_count()) */
static void ml_clear(int i)
{
  if (i < 0 || i >= ML_N) return;
  for (int k = i; k < ML_N - 1; k++) ML[k] = ML[k + 1];
  memset(&ML[ML_N - 1], 0, sizeof ML[0]);
  ml_save();
}
static void ml_clear_all(void) { memset(ML, 0, sizeof ML); ml_save(); }

/* another instrument in layer l (engine: its engine; -1 = the layer deleted): the CCs learned onto the old sound's
 * settings go (the lane's own – level, pan, mute ... – and ARP / GATE stay with the lane) */
static void ml_drop_sound(int l, int engine)
{
  int gone = 0;
  for (int i = 0; i < ML_N; ) {
    int t = ML[i].pid >> 8;
    if (ML[i].param == MLP_PAR && ML[i].layer == l && t != PTAB_ARP && t != engine) { ml_clear(i); gone = 1; } else i++;
  }
  (void)gone;
}

/* a CC from the controller; 1 = it is the user's (learned, or taken by MIDI LEARN waiting for one) */
static int ml_cc(int cc, int v)
{
  if (!ml_free_cc(cc)) return 0;
  if (ml_state == ML_WAIT) { ml_bind(cc, v); return 1; }
  if (ml_state == ML_PICK) return 1;                           /* armed, no control picked yet: not the map's either */
  int hit = 0;
  for (int i = 0; i < ML_N; i++) {
    of_learn *m = &ML[i];
    if (m->param == MLP_NONE || m->cc != cc) continue;
    hit = 1;
    int l = m->layer, was = m->last;
    m->last = (uint8_t)v;
    if (!PUB.role[l]) continue;
    switch (m->param) {
    case MLP_LEVEL: set_level(l, v / 127.0f); break;
    case MLP_PAN: set_pan(l, (v - 64) / (v >= 64 ? 63.0f : 64.0f)); break;
    case MLP_PUMP: set_pump(l, v / 127.0f); break;
    case MLP_ENERGY: set_energy(l, v / 127.0f); break;
    case MLP_MUTE:                                             /* a button's press (crossing 64 upwards) flips it */
      if (v >= 64 && was < 64) { u_mute[l] = !u_mute[l]; cmd_send(C_MUTE, (uint8_t)l, u_mute[l], 0, 0.0f); }
      break;
    case MLP_INSTR: instr_abs(l, v / 127.0f); break;
    case MLP_TRANS: if (!arp_drum_ui(l)) { int o = (v * 7) / 128 - 3; if (((was * 7) / 128 - 3) != o || was == v) par_set(&P_OCT, l, (float)o); } break;
    case MLP_VAR: { int nv = (v * (OF_VARS + 1)) / 128; if ((was * (OF_VARS + 1)) / 128 != nv) var_set(l, nv); break; }
    case MLP_PAR: {
      const of_par *p = par_of(m->pid);
      int t = m->pid >> 8;
      if (!p || (t != PTAB_ARP && t != PUB.engine[l])) break;   /* another engine now: not this knob any more */
      if (!par_shown(p, l)) break;                               /* a PHYS setting this model doesn't use */
      if (par_is_int(p)) { float nv = par_from(p, v / 127.0f), ov = par_from(p, was / 127.0f); if (nv == ov && was != v) break; }
      par_set(p, l, par_from(p, v / 127.0f));
      break; }
    default: break;
    }
  }
  return hit;
}

/* the banner on the main page while armed */
static void draw_learn(void)
{
  if (ml_state == ML_OFF) return;
  const char *t = ml_state == ML_PICK ? "TURN A KNOB OR PRESS A PAD" : "NOW MOVE A CONTROL ON YOUR CONTROLLER";
  vg_round(70, 104, 340, 76, 6, PANEL2);
  vg_round(70, 104, 340, 3, 1, TEAL);
  vg_text("MIDI LEARN", 240, 113, VG_SMALL, TEAL, VG_CENTER);
  vg_text(t, 240, 129, VG_BOLD, FOAM, VG_CENTER);
  if (ml_state == ML_WAIT) {
    of_learn m = { 0, (uint8_t)ml_layer, (uint8_t)ml_param, 0, (uint16_t)ml_pid, 1 };
    char b[48]; ml_describe(&m, b);
    vg_text(b + 6, 240, 148, VG_SMALL, TEAL, VG_CENTER);     /* (without the "CC 0  ") */
  }
  vg_text("SHIFT + ENTER: CANCEL", 240, 163, VG_SMALL, DIM, VG_CENTER);
}

#endif
