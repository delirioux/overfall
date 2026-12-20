/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – sessions on the device, the control flow's part (the file and the hand-over: of_sessfile.h).
 * MENU > SESSIONS: SAVE to slot 1-8, LOAD from slot 0-8 (0: the one the host keeps by itself – a DAW saving its project,
 * the VIBE before it switches off), AT POWER-ON: the last session or a new groove. A load leaves the band stopped.
 * Everything here runs in vibe_on_event and vibe_on_draw: the files are written and read here, never in the audio flow.
 */
#ifndef OF_SESSION_H
#define OF_SESSION_H

enum { SS_IDLE, SS_SAVE_WAIT, SS_LOAD_CLEAR, SS_GX };   /* (SS_GX: an XFADE into a loaded groove runs – SSF holds it) */
static int ss_state, ss_slot;
static uint8_t ss_seq;
static uint32_t ss_want;                /* the PUB.sess_ack that ends the wait */
static uint64_t ss_since;               /* when the wait began (a host that stopped the audio: give up after 2 s) */

typedef struct { uint8_t ok, nlay, root, scale; float bpm; char name[14]; } of_ssinfo;
static of_ssinfo ss_info[SS_SLOTS];
static uint8_t ss_info_ok;
static struct { uint8_t on, slot; } ss_resume_set = { 1, 0 };   /* which slot was used last (on: the old AT POWER-ON) */
static char ss_msg[48];
static uint8_t ss_quiet;                /* AUTOSAVE's save: no toasts (but a failure) */
static uint8_t ss_mark = 1;             /* AUTOSAVE: take the state as saved at the next look (after a load, at power-on) */
static uint64_t ss_auto_at;             /* AUTOSAVE: when it looked last */
static int ss_x_done;                   /* EXPORT: the session is in slot 9 (1), it failed (-1) */

static void ss_name(char *o, int slot, const char *file, int k)
{
  int n = 0;
  for (const char *p = "sessions/"; *p; p++) o[n++] = *p;
  if (slot >= 10) o[n++] = (char)('0' + slot / 10);      /* (sessions/0 .. sessions/51) */
  o[n++] = (char)('0' + slot % 10); o[n++] = '/';
  for (const char *p = file; *p; p++) o[n++] = *p;
  if (k >= 0) { if (k >= 10) o[n++] = (char)('0' + k / 10); o[n++] = (char)('0' + k % 10); }
  o[n] = 0;
}

static int ss_head_ok(const of_sshead *h)
{
  return h->magic == SS_MAGIC && h->ver == SS_VER && h->ses_size == sizeof(of_session) && h->layer_size == sizeof(of_layer)
      && h->file_size == sizeof(of_ssfile) && h->nsmp <= SM_MAX && h->nkit <= KIT_MAX;
}

static void ss_info_load(void)
{
  char nm[48];
  for (int s = 0; s < SS_SLOTS; s++) {
    of_sshead h;
    ss_name(nm, s, "song", -1);
    of_ssinfo *f = &ss_info[s];
    memset(f, 0, sizeof *f);
    if (vibe_store_read_at(nm, 0, &h, sizeof h) != (int)sizeof h) continue;
    f->ok = ss_head_ok(&h) ? 1 : 2;                         /* 2: there, but from another build */
    f->nlay = h.nlay; f->root = h.root; f->scale = h.scale; f->bpm = of_real(&h.bpm) ? vd_clamp(h.bpm, 0.0f, 999.0f) : 0.0f;
    if (f->ok == 1) { vibe_store_read_at(nm, (int)(offsetof(of_ssfile, s) + offsetof(of_session, name)), f->name, sizeof f->name); f->name[13] = 0; }   /* (its NAME) */
  }
  ss_info_ok = 1;
}

static void ss_resume_save(void) { vibe_store_write("resume", &ss_resume_set, sizeof ss_resume_set); }

/* ---- saving --------------------------------------------------------------------------------------------------- */
/* the samples and kits a layer uses (marked in ss_smap / ss_kmap), and the layer pointed at their new numbers */
static int ss_smap[SM_MAX], ss_kmap[KIT_MAX], ss_nsm, ss_nkt, ss_nk;
static void ss_use(const of_layer *ly)
{
  if (!ly->role) return;
  if (ly->engine == E_SAMPLE) {
    int x = ly->patch.p.sm.smp;
    if (ly->patch.p.sm.mode >= SM_KIT) { if (x < ss_nkt && ss_kmap[x] < 0) ss_kmap[x] = ss_nk++; }
    else if (x < ss_nsm && ss_smap[x] < 0) ss_smap[x] = 0;
  }
  if (ly->role == R_AUDIO && ly->smp_src && ly->smp < ss_nsm) ss_smap[ly->smp] = 0;
  if (ly->engine == E_GRAIN && ly->patch.p.gr.src == 3 && ly->patch.p.gr.smp < ss_nsm) ss_smap[ly->patch.p.gr.smp] = 0;
}
static void ss_remap(of_layer *ly)
{
  if (!ly->role) return;
  int nsm = ss_nsm, nkt = ss_nkt;
  if (ly->engine == E_SAMPLE) {
    int x = ly->patch.p.sm.smp;
    ly->patch.p.sm.smp = (uint8_t)(ly->patch.p.sm.mode >= SM_KIT ? (x < nkt && ss_kmap[x] >= 0 ? ss_kmap[x] : 0) : (x < nsm && ss_smap[x] >= 0 ? ss_smap[x] : 0));
  }
  if (ly->role == R_AUDIO && ly->smp_src) ly->smp = (uint8_t)(ly->smp < nsm && ss_smap[ly->smp] >= 0 ? ss_smap[ly->smp] : 0);
  if (ly->engine == E_GRAIN && ly->patch.p.gr.src == 3) ly->patch.p.gr.smp = (uint8_t)(ly->patch.p.gr.smp < nsm && ss_smap[ly->patch.p.gr.smp] >= 0 ? ss_smap[ly->patch.p.gr.smp] : 0);
}

/* the patterns and the song: "sg" (which patterns there are, the slots) and "p<k>" per pattern, samples renumbered */
typedef struct { uint32_t magic; uint16_t ver, _r; uint32_t pat_size; uint16_t used; uint8_t _p[2]; of_songc sg; } of_sshdr_pt;
#define SS_PT_MAGIC 0x5450464Fu         /* "OFPT" */
static of_pat ss_pt;                    /* one pattern on its way to the card */

static int ss_write_patterns(int slot)
{
  char nm[48];
  of_sshdr_pt hd;
  memset(&hd, 0, sizeof hd);
  hd.magic = SS_PT_MAGIC; hd.ver = 1; hd.pat_size = sizeof(of_pat);
  VIBE_ACQUIRE();
  for (int k = 0; k < PT_N; k++) {
    ss_name(nm, slot, "p", k);
    if (!PT[k].used) { vibe_store_delete(nm); continue; }
    ss_pt = PT[k];
    for (int i = 0; i < OF_LAYERS; i++) ss_remap(&ss_pt.L[i]);
    if (vibe_store_write(nm, &ss_pt, sizeof ss_pt) != 0) return -1;
    hd.used |= (uint16_t)(1u << k);
  }
  hd.sg = SG;
  ss_name(nm, slot, "sg", -1);
  return vibe_store_write(nm, &hd, sizeof hd);
}

/* the gig setup: what the device keeps for itself – MENU > MIDI, CLOCK & CV (each layer's channel, notes in and out,
 * clock, CV), the MIDI LEARN bindings, CLK IN, the PEDAL page – travels with the session ("gm", "gl", "gc", "gp", copies
 * of the device's own files) and with its song file. Loading a session that has them puts them on the device again;
 * a song without them (the demo) leaves the device's as they are. */
static const char *const SS_GIG[4][2] = { { "midi", "gm" }, { "learn", "gl" }, { "clkin", "gc" }, { "pedal", "gp" } };
static int ss_copy(const char *from, const char *to)
{
  static uint8_t b[2048];
  int n = vibe_store_size(from);
  if (n <= 0 || n > (int)sizeof b) return -1;
  if (vibe_store_read(from, b, n) != n) return -1;
  return vibe_store_write(to, b, n);
}
static void ss_gig_write(int slot)
{
  char nm[48];
  ms_save(); ml_save(); mc_save(); pd_save();              /* (the device's files as they are now) */
  for (int k = 0; k < 4; k++) { ss_name(nm, slot, SS_GIG[k][1], -1); if (ss_copy(SS_GIG[k][0], nm) != 0) vibe_store_delete(nm); }
}
static void ss_gig_read(int slot)
{
  char nm[48]; int any = 0;
  for (int k = 0; k < 4; k++) { ss_name(nm, slot, SS_GIG[k][1], -1); if (ss_copy(nm, SS_GIG[k][0]) == 0) any = 1; }
  if (!any) return;
  ms_load(); ml_load(); pd_load();                         /* (ms_load reads CLK IN too) */
}

/* SSF.s and SSF.au hold the session: keep only the samples and kits it uses (its patterns' too), numbered afresh */
/* ---- what is on the card already: a sample's or a take's bytes are written again only when they changed ---------- */
static uint32_t ss_fnvb(const void *p, uint32_t n, uint32_t step, uint32_t h)
{
  const uint8_t *b = (const uint8_t *)p;
  for (uint32_t i = 0; i < n; i += step) { h ^= b[i]; h *= 16777619u; if (step > 1 && i + 1 < n) { h ^= b[i + 1]; h *= 16777619u; } }
  return h;
}
static uint32_t sm_ch[SM_MAX], sm_ck[SM_MAX];            /* a sample's bytes' hash, and the place it was taken for (a sample is
                                                            not changed once it is in: its place says it is the same one) */
static uint32_t ss_smp_hash(int i)
{
  uint32_t key = SMP[i].off * 2654435761u ^ SMP[i].len ^ 0x5A5Au;
  if (sm_ck[i] != key || !sm_ch[i]) { sm_ch[i] = ss_fnvb(sm_pool + SMP[i].off, SMP[i].len * 2u, 1, 2166136261u) | 1u; sm_ck[i] = key; }
  return sm_ch[i];
}
static uint32_t ss_take_hash(int k)                      /* (a take changes when it is played in again: every 16th byte pair) */
{
  return ss_fnvb(au_pool[k], AU[k].len * 2u, 32, 2166136261u ^ AU[k].len) | 1u;
}
static uint32_t ss_old_h[SM_MAX > AU_SLOTS ? SM_MAX : AU_SLOTS], ss_new_h[SM_MAX > AU_SLOTS ? SM_MAX : AU_SLOTS];

static int ss_write(int slot)
{
  int ns = 0;
  for (int i = 0; i < SM_MAX; i++) ss_smap[i] = -1;
  for (int i = 0; i < KIT_MAX; i++) ss_kmap[i] = -1;
  of_session *s = &SSF.s;
  ss_nsm = (int)sm_n; ss_nkt = (int)kit_n; ss_nk = 0;
  int nsm = ss_nsm, nkt = ss_nkt, nk;
  int *smap = ss_smap, *kmap = ss_kmap;
  /* what the layers use, in the band and in the patterns */
  for (int i = 0; i < OF_LAYERS; i++) ss_use(&s->L[i]);
  VIBE_ACQUIRE();
  for (int k = 0; k < PT_N; k++) if (PT[k].used) for (int i = 0; i < OF_LAYERS; i++) ss_use(&PT[k].L[i]);
  nk = ss_nk;
  for (int k = 0; k < nkt; k++) if (kmap[k] >= 0) for (int e = 0; e < KIT[k].n; e++) if (KIT[k].e[e].smp < nsm) smap[KIT[k].e[e].smp] = 0;
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) smap[i] = ns++;   /* (0 meant "used": numbered in order now) */
  /* the samples, the kits */
  memset(SSF.smp, 0, sizeof SSF.smp); memset(SSF.kit, 0, sizeof SSF.kit);
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) {
    of_ssmp *m = &SSF.smp[smap[i]];
    m->len = SMP[i].len; m->rate = SMP[i].rate; m->root = sm_root[i]; m->hash = sm_hash[i]; m->ls = SMP[i].ls; m->le = SMP[i].le;
    memcpy(m->name, sm_name[i], sizeof m->name);
  }
  for (int k = 0; k < nkt; k++) if (kmap[k] >= 0) {
    of_sskit *t = &SSF.kit[kmap[k]];
    t->k = KIT[k];
    for (int e = 0; e < t->k.n; e++) t->k.e[e].smp = (uint8_t)(t->k.e[e].smp < nsm && smap[t->k.e[e].smp] >= 0 ? smap[t->k.e[e].smp] : 0);
    memcpy(t->name, kit_name[k], sizeof t->name);
  }
  /* the layers point at the new numbers */
  int nl = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &s->L[i];
    if (!ly->role) continue;
    nl++;
    ss_remap(ly);
  }
  /* the head */
  char nm[48];
  of_sshead old;
  ss_name(nm, slot, "song", -1);
  uint32_t saves = vibe_store_read_at(nm, 0, &old, sizeof old) == (int)sizeof old && old.magic == SS_MAGIC ? old.saves : 0;
  of_sshead *h = &SSF.h;
  memset(h, 0, sizeof *h);
  h->magic = SS_MAGIC; h->ver = SS_VER;
  h->ses_size = sizeof(of_session); h->layer_size = sizeof(of_layer); h->file_size = sizeof(of_ssfile);
  h->nsmp = (uint8_t)ns; h->nkit = (uint8_t)nk; h->nlay = (uint8_t)nl;
  h->root = s->h.root; h->scale = s->h.scale; h->form = s->form; h->bpm = s->h.bpm;
  h->saves = saves + 1;
  /* the sound first, the session last: a "song" is only there once all it needs is */
  memset(ss_old_h, 0, sizeof ss_old_h); memset(ss_new_h, 0, sizeof ss_new_h);
  ss_name(nm, slot, "sh", -1);
  vibe_store_read(nm, ss_old_h, (int)(SM_MAX * sizeof(uint32_t)));
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) {
    int k = smap[i];
    ss_name(nm, slot, "s", k);
    ss_new_h[k] = ss_smp_hash(i);
    if (ss_old_h[k] == ss_new_h[k] && vibe_store_size(nm) == (int)(SMP[i].len * 2u)) continue;   /* (on the card already) */
    if (vibe_store_write(nm, sm_pool + SMP[i].off, (int)(SMP[i].len * 2u)) != 0) return -1;
  }
  ss_name(nm, slot, "sh", -1);
  if (vibe_store_write(nm, ss_new_h, (int)(SM_MAX * sizeof(uint32_t))) != 0) return -1;
  for (int k = ns; k < SM_MAX; k++) { ss_name(nm, slot, "s", k); if (vibe_store_size(nm) < 0) break; vibe_store_delete(nm); }
  memset(ss_old_h, 0, sizeof ss_old_h); memset(ss_new_h, 0, sizeof ss_new_h);
  ss_name(nm, slot, "th", -1);
  vibe_store_read(nm, ss_old_h, (int)(AU_SLOTS * sizeof(uint32_t)));
  for (int k = 0; k < AU_SLOTS; k++) {
    ss_name(nm, slot, "t", k);
    const of_au *a = &SSF.au[k];
    if (!a->used) { vibe_store_delete(nm); continue; }
    ss_new_h[k] = ss_take_hash(k);
    if (ss_old_h[k] == ss_new_h[k] && vibe_store_size(nm) == (int)(a->len * 2u)) continue;   /* (on the card already) */
    if (vibe_store_write(nm, au_pool[k], (int)(a->len * 2u)) != 0) return -1;
  }
  ss_name(nm, slot, "th", -1);
  if (vibe_store_write(nm, ss_new_h, (int)(AU_SLOTS * sizeof(uint32_t))) != 0) return -1;
  if (ss_write_patterns(slot) != 0) return -1;
  ss_gig_write(slot);                                      /* the gig setup: MIDI, learn, clock, pedals */
  ss_name(nm, slot, "song", -1);
  if (vibe_store_write(nm, &SSF, sizeof SSF) != 0) return -1;
  if (slot != SS_XSLOT) { ss_resume_set.slot = (uint8_t)slot; ss_resume_save(); }
  ss_info_ok = 0;
  return 0;
}

static void ss_say(const char *a, int slot)
{
  int n = 0;
  for (const char *p = a; *p; p++) ss_msg[n++] = *p;
  if (slot >= 0) { if (slot == 0) for (const char *p = "AUTO"; *p; p++) ss_msg[n++] = *p; else ss_msg[n++] = (char)('0' + slot); }
  ss_msg[n] = 0;
  toast(ss_msg);
}

static void ss_cmd(int op)
{
  ss_seq++;
  ss_want = (uint32_t)ss_seq + (uint32_t)op * 256u;
  ss_since = vibe_frames();
  cmd_send(C_SESSION, 0, (uint8_t)op, ss_seq, 0.0f);
}

static void ss_save(int slot)
{
  if (ss_state != SS_IDLE) return;
  ss_slot = slot; ss_state = SS_SAVE_WAIT;
  ss_cmd(SS_OP_SNAP);
  if (!ss_quiet) toast("SAVING ...");
}

/* the host keeps its state now (VIBE_EV_SAVE): no block runs during this call, so the session is read as it is */
static void ss_host_save(void)
{
  if (ss_state != SS_IDLE) return;
  ss_audio_op(SS_OP_SNAP);                                 /* (as a SAVE takes it: a pattern playing keeps the groove's own form) */
  ss_write(0);
  { uint8_t one = 1; vibe_store_write("hostkept", &one, 1); }   /* (a host that keeps state, a DAW: its project resumes) */
}

/* ---- loading -------------------------------------------------------------------------------------------------- */
static void ss_read_patterns(int slot);
/* SSF holds a sound "song": the samples, kits and takes into their pools (nothing plays them now) */
/* ---- the load check (3 Dec): a groove read from the card is looked over before anything plays it – every field that
   picks from a list, counts, or is a number that must be one, put back in its range. A damaged or hand-made file plays
   what is left of it, never reads past an array. ss_fixes counts what was put right (a toast says so). ---------------- */
static int ss_fixes;
static uint8_t ss_corrupt_pt;            /* a pattern was left out (its toast stays) */
#define SS_FIX_MAX 256                    /* more damage than this: the file is corrupt (a lost track counts 32) */
static int ck_u8(uint8_t *v, int lo, int hi, int def) { if (*v < lo || *v > hi) { *v = (uint8_t)def; ss_fixes++; return 1; } return 0; }
static int ck_i8(int8_t *v, int lo, int hi, int def) { if (*v < lo || *v > hi) { *v = (int8_t)def; ss_fixes++; return 1; } return 0; }
static void ck_f(float *v, float lo, float hi, float def)
{
  if (!of_real(v)) { *v = def; ss_fixes++; return; }       /* (NaN or infinite) */
  float x = *v;
  if (x < lo) { *v = lo; ss_fixes++; } else if (x > hi) { *v = hi; ss_fixes++; }
}
static void ck_harm(of_harmony *h)
{
  ck_u8(&h->root, 0, 11, 0); ck_u8(&h->scale, 0, S_COUNT - 1, S_IONIAN);
  for (int b = 0; b < OF_MAXBARS; b++) ck_u8(&h->prog[b], 0, 6, 0);
  if (h->plen && h->plen != 4 && h->plen != 8 && h->plen != 16) { h->plen = 4; ss_fixes++; }
  ck_u8(&h->user, 0, 1, 0); ck_u8(&h->sevenths, 0, CH_LV_N - 1, 0);
  if (h->style1 > ST_COUNT && h->style1 < 254) { h->style1 = 0; ss_fixes++; }
  ck_u8(&h->meter1, 0, MT_COUNT, 0);
  ck_f(&h->bpm, 40.0f, 240.0f, 120.0f);
}
/* the sound's own values (19 Dec), by its pages' table – far outside a knob's range (a factory sound may go a little past it, never
 * this far): as the factory sound has it, else the knob's middle. One of 53 million screamed */
static void ck_sound(of_layer *ly)
{
  int rows; const of_prow *t = ptab(ly->patch.engine, &rows, 0);
  const of_patch *fp = snd_ok(ly->preset) && snd_patch(ly->preset)->engine == ly->patch.engine ? snd_patch(ly->preset) : 0;
  size_t at = offsetof(of_layer, patch);
  for (int r = 0; t && r < rows; r++) for (int k = 0; k < 4; k++) {
    const of_par *q = &t[r].p[k];
    if (!q->name || q->ty != PT_F || q->off < at || q->off + sizeof(float) > at + sizeof(of_patch)) continue;
    float v, span = 4.0f * (q->hi - q->lo); memcpy(&v, (uint8_t *)ly + q->off, sizeof v);
    if (of_real((uint8_t *)ly + q->off) && v >= q->lo - span && v <= q->hi + span) continue;
    float d = 0.5f * (q->lo + q->hi); if (fp) memcpy(&d, (const uint8_t *)fp + (q->off - at), sizeof d);
    if (d == v) continue;                                /* (the factory's own) */
    memcpy((uint8_t *)ly + q->off, &d, sizeof d); ss_fixes++;
  }
}
static void ck_layer(of_layer *ly)
{
  if (ly->role >= R_COUNT) { memset(ly, 0, sizeof *ly); ss_fixes += 32; return; }   /* (no kind it could be: an empty track) */
  if (!ly->role) {                                       /* (an empty track: clean, or wiped) */
    if (!of_real(&ly->level) || !of_real(&ly->pan) || ly->pan < -1.0f || ly->pan > 1.0f || ly->engine >= E_COUNT || ly->board_n > OF_PEDALS) { memset(ly, 0, sizeof *ly); ss_fixes++; }
    return;
  }
  if (ly->patch.engine >= E_COUNT) {                     /* (a sound no engine plays: the one its name says, else gone) */
    ss_fixes++;
    if (snd_ok(ly->preset)) ly->patch = *snd_patch(ly->preset); else { memset(ly, 0, sizeof *ly); ss_fixes += 31; return; }
  }
  if (ly->engine != ly->patch.engine) { ly->engine = ly->patch.engine; ss_fixes++; }
  if (ly->preset >= N_SOUND) { ly->preset = 0; ss_fixes++; }
  if (ly->role != R_INPUT && ly->role != R_AUDIO) ck_sound(ly);
  ck_u8(&ly->mute, 0, 1, 0); ck_u8(&ly->solo, 0, 1, 0);
  ck_f(&ly->level, 0.0f, 1.0f, 0.62f); ck_f(&ly->pan, -1.0f, 1.0f, 0.0f); ck_f(&ly->pump, 0.0f, 1.0f, 0.0f);
  ck_f(&ly->rev, 0.0f, 1.0f, 0.2f); ck_f(&ly->width, 0.0f, 1.0f, 0.2f); ck_f(&ly->dly, 0.0f, 1.0f, 0.0f);
  for (int f = 0; f < F_COUNT; f++) { ck_f(&ly->feel[f], 0.0f, 1.0f, 0.5f); ck_f(&ly->feel_t[f], 0.0f, 1.0f, 0.5f); }
  ck_u8(&ly->rate, 0, RT_COUNT - 1, RT_16);
  if (ly->bars != 1 && ly->bars != 2 && ly->bars != 4 && ly->bars != 8 && ly->bars != 16) { ly->bars = OF_BARS; ss_fixes++; }
  while (ly->bars > 1 && ly->bars * RT_SPB[ly->rate] > RT_STEPS_MAX) { ly->bars /= 2; ss_fixes++; }   /* (the grid fits the part) */
  for (int s = 0; s < OF_STEPS * OF_MAXBARS; s++) {
    of_step *st = &ly->part[s];
    ck_u8(&st->n, 0, OF_POLY, 0);
    for (int k = 0; k < OF_POLY; k++) ck_u8(&st->note[k], 0, 127, 60);
    ck_u8(&st->vel, 0, 127, 100); if (st->n && !st->vel) { st->vel = 100; ss_fixes++; }
    if (st->roll > 4) { st->roll = 0; ss_fixes++; }
  }
  ck_u8(&ly->au, 0, AU_SLOTS - 1, 0);
  ck_f(&ly->loop_bpm, 0.0f, 999.0f, 0.0f); ck_f(&ly->expr_cut, 0.0f, 1.0f, 0.0f);
  ck_i8(&ly->tp_speed, -1, 1, 0); ck_u8(&ly->tp_chop, 0, 3, 0); ck_i8(&ly->tp_pitch, -48, 48, 0);
  ck_f(&ly->tp_cut, 0.0f, 1.0f, 0.5f); ck_f(&ly->tp_res, 0.0f, 1.0f, 0.0f);
  ck_f(&ly->am_bits, 0.0f, 1.0f, 0.0f); ck_f(&ly->am_rate, 0.0f, 1.0f, 0.0f); ck_f(&ly->am_slide, 0.0f, 1.0f, 0.0f);
  ck_u8(&ly->am_arp, 0, 4, 0); ck_u8(&ly->am_retrig, 0, 2, 0);
  ck_f(&ly->sp_az, -180.0f, 180.0f, 0.0f); ck_f(&ly->sp_dist, 0.0f, 1.0f, 0.15f); ck_f(&ly->sp_h, -1.0f, 1.0f, 0.0f);
  ck_f(&ly->sp_depth, 0.0f, 1.0f, 0.5f); ck_u8(&ly->sp_move, 0, MV_COUNT - 1, MV_STILL); ck_u8(&ly->sp_bars, 0, 7, 0);
  ck_u8(&ly->board_n, 0, OF_PEDALS, 0);
  for (int i = 0; i < OF_PEDALS; i++) {
    of_pedal_cfg *p = &ly->board[i];
    if (p->type >= PD_COUNT) { memset(p, 0, sizeof *p); ss_fixes++; }
    for (int k = 0; k < 4; k++) ck_f(&p->p[k], -1e6f, 1e6f, 0.0f);
  }
  ck_i8(&ly->oct, -3, 3, 0);
  ck_u8(&ly->arp_mode, 0, AM_COUNT - 1, AM_UP); ck_u8(&ly->arp_rate, 0, AR_COUNT - 1, AR_16);
  if (ly->arp_on && ck_u8(&ly->arp_oct, 1, 4, 1)) {} ck_f(&ly->arp_len, 0.0f, 1.0f, 0.6f);
  ck_u8(&ly->gt_rate, 0, GR_COUNT - 1, GR_16); ck_u8(&ly->gt_len, 0, 16, 16);
  ck_f(&ly->gt_depth, 0.0f, 1.0f, 0.9f); ck_f(&ly->gt_smooth, 0.0f, 1.0f, 0.25f);
  for (int i = 0; i < 2; i++) {
    of_lfo *o = &ly->lfo[i];
    ck_u8(&o->shape, 0, LFS_COUNT - 1, LFS_SINE); ck_u8(&o->dest, 0, LFD_COUNT - 1, LFD_NONE);
    if (o->sync && of_real(&o->rate) && (o->rate < 0.0f || o->rate > LF_NSYNC - 1)) { o->rate = 4.0f; ss_fixes++; }
    ck_f(&o->rate, 0.0f, 100.0f, 1.0f); ck_f(&o->depth, -1.0f, 1.0f, 0.0f);
    ck_f(&o->lo, -1e6f, 1e6f, 0.0f); ck_f(&o->hi, -1e6f, 1e6f, 1.0f);
    if (o->dest == LFD_SOUND) {                          /* (its place is its setting's own: it writes there) */
      int n, ok = 0; const of_prow *t = ptab(o->pid >> 8, &n, 0);
      for (int r = 0; t && r < n; r++) for (int j = 0; j < 4; j++) if (t[r].p[j].name && t[r].p[j].ty == PT_F && t[r].p[j].off == o->off) ok = 1;
      if (!ok) { o->dest = LFD_NONE; o->pid = 0; o->off = 0; ss_fixes++; }
    }
  }
  ck_u8(&ly->comp, 0, LC_COUNT - 1, LC_AUTO); ck_u8(&ly->hum, 0, 100, 0);
  if (ly->once > 1 && ly->once - 2 >= SC_COUNT) { ly->once = 0; ss_fixes++; }
  ck_u8(&ly->xfade, 0, 2, 0);
  if (ly->ans_src >= OF_LAYERS && ly->ans_src != 255) { ly->ans_src = 255; ss_fixes++; }
  ck_u8(&ly->ans_mode, 0, AM2_COUNT - 1, 0); ck_u8(&ly->ans_when, 0, 1, 0); ck_u8(&ly->ans_len, 0, 4, 2);
  ck_i8(&ly->st_x, -2, 6, 0); ck_u8(&ly->st_smooth, 0, 100, 0); ck_u8(&ly->st_bits, 0, 2, 0);
  ck_u8(&ly->voices, 0, 2, 0); ck_u8(&ly->pkind, 0, PK_COUNT - 1, PK_AUTO);
  ck_u8(&ly->tie, 0, 1, 0); ck_u8(&ly->tie_set, 0, 1, 0); ck_u8(&ly->byhand, 0, 1, 0);
}
static void ck_session(of_session *s)
{
  for (int i = 0; i < OF_LAYERS; i++) ck_layer(&s->L[i]);
  ck_harm(&s->h);
  ck_u8(&s->form, 0, FORM_COUNT - 1, FORM_LOOP);
  ck_u8(&s->nsec, 0, 16, 0); if (s->nsec ? s->sec >= s->nsec : s->sec != 0) { s->sec = 0; ss_fixes++; }
  for (int i = 0; i < 16; i++) { ck_u8(&s->sec_type[i], 0, SC_COUNT - 1, SC_VERSE); ck_u8(&s->own_type[i], 0, SC_COUNT - 1, SC_VERSE); }
  ck_u8(&s->own_n, 0, 16, 0);
  for (int p = 0; p < 3; p++) for (int b = 0; b < OF_BARS; b++) ck_u8(&s->progs[p][b], 0, 6, 0);
  ck_u8(&s->root0, 0, 11, 0); ck_u8(&s->keychg, 0, 11, 0);
  ck_u8(&s->dstyle, 0, DS_COUNT - 1, DS_AUTO); ck_u8(&s->bstyle, 0, BS_COUNT - 1, BS_AUTO); ck_u8(&s->style, 0, ST_COUNT - 1, 0);
  ck_u8(&s->composer, 0, CM_COUNT - 1, CM_EVOLVES);
  ck_u8(&s->meter, 0, MT_COUNT - 1, MT_44); ck_u8(&s->mvol, 0, 200, 0);
  if (s->name[sizeof s->name - 1]) { s->name[sizeof s->name - 1] = 0; ss_fixes++; }
  ck_u8(&s->arc_on, 0, 1, 0); ck_u8(&s->arc_len, 0, 2, 0); ck_u8(&s->arc_peak, 0, 100, 0); ck_u8(&s->free, 0, 1, 0);
}
static void ck_file(of_ssfile *f)                       /* the session, and what the pools are filled from */
{
  ck_session(&f->s);
  ck_u8(&f->h.nsmp, 0, SM_MAX, 0); ck_u8(&f->h.nkit, 0, KIT_MAX, 0);
  for (int i = 0; i < f->h.nsmp; i++) {
    of_ssmp *m = &f->smp[i];
    if (m->len > SM_POOL) { m->len = 0; ss_fixes++; }      /* (longer than all the memory: no length at all) */
    ck_f(&m->rate, 1000.0f, 5e6f, 48000.0f); ck_f(&m->root, 0.0f, 200.0f, 0.0f);
  }
  for (int i = 0; i < f->h.nkit; i++) {
    of_kit *k = &f->kit[i].k;
    ck_u8(&k->n, 0, KIT_E, 0);
    for (int n = 0; n < 128; n++) if (k->map[n] >= KIT_E && k->map[n] != 255) { k->map[n] = 255; ss_fixes++; }
    ck_f(&k->att, 0.0f, 10.0f, 0.0f); ck_f(&k->rel, 0.0f, 10.0f, 0.0f);
    for (int e = 0; e < KIT_E; e++) ck_f(&k->e[e].root, 0.0f, 127.0f, 60.0f);
    for (int e = 0; e < 4; e++) ck_f(&k->spare[e], 0.0f, (float)KIT_E, 0.0f);
  }
  for (int i = 0; i < AU_SLOTS; i++) {
    of_au *a = &f->au[i];
    ck_u8(&a->used, 0, 1, 0);
    if (!a->used) continue;                              /* (an empty slot: nothing in it to be wrong – its rate 0 made THE DEMO "damaged", 19 Dec) */
    if (a->len > REC_MAX) { a->len = REC_MAX; ss_fixes++; }
    if (a->lat < 0 || (uint32_t)a->lat > a->len) { a->lat = 0; ss_fixes++; }
    ck_f(&a->rate, 8000.0f, 192000.0f, 48000.0f); ck_f(&a->bpm, 0.0f, 999.0f, 120.0f);
  }
}
static void ck_patterns(void)                           /* PT and the song chain, as read */
{
  for (int k = 0; k < PT_N; k++) {
    of_pat *p = &PT[k];
    if (!p->used) continue;
    ck_u8(&p->used, 0, 1, 1);
    if (p->bars != 1 && p->bars != 2 && p->bars != 4 && p->bars != 8 && p->bars != 16) { p->bars = 4; ss_fixes++; }
    if (p->sect >= SC_COUNT && p->sect != 255) { p->sect = 255; ss_fixes++; }
    int f0 = ss_fixes;
    ck_harm(&p->h);
    for (int i = 0; i < OF_LAYERS; i++) ck_layer(&p->L[i]);
    if (ss_fixes - f0 > SS_FIX_MAX) {                    /* beyond putting right: this pattern is left out */
      memset(p, 0, sizeof *p); ss_fixes = f0;
      static char m[40]; const char *t = "PATTERN P   IS CORRUPT: LEFT OUT"; int n = 0; for (; t[n]; n++) m[n] = t[n]; m[n] = 0;
      m[9] = (char)('0' + (k + 1) / 10); m[10] = (char)('0' + (k + 1) % 10); toast(m); ss_corrupt_pt = 1;
    }
  }
  ck_u8(&SG.n, 0, SG_N, 0); ck_u8(&SG.loop, 0, 1, 1);
  for (int i = 0; i < SG.n; i++) { ck_u8(&SG.s[i].pat, 0, PT_N - 1, 0); if (!SG.s[i].reps) { SG.s[i].reps = 1; ss_fixes++; } }
}

static void ss_said_repair(void) { if (ss_repaired && !ss_corrupt_pt) toast("THIS GROOVE HAD DAMAGE: PUT RIGHT"); ss_repaired = 0; }
static void ss_fill_pools(int slot)
{
  char nm[48];
  sm_n = 0; sm_top = 0; kit_n = 0;
  memset(sm_pinned, 0, sizeof sm_pinned); memset(tr_known, 0, sizeof tr_known);   /* (a loaded session's samples: as trimmed, whole) */
  for (int i = 0; i < SSF.h.nsmp; i++) {
    of_ssmp *m = &SSF.smp[i];
    uint32_t len = m->len;
    if (len > SM_POOL - sm_top) len = SM_POOL - sm_top;
    ss_name(nm, slot, "s", i);
    int got = vibe_store_read(nm, sm_pool + sm_top, (int)(len * 2u));
    if (got < 0) got = 0;
    if ((uint32_t)got < len * 2u) memset((uint8_t *)(sm_pool + sm_top) + got, 0, len * 2u - (uint32_t)got);
    char b[24]; memcpy(b, m->name, sizeof b); b[23] = 0;
    int idx = sm_publish_new(len, m->rate, b, m->hash);
    sm_root[idx] = m->root;
    if (m->le > m->ls && m->le <= len) { SMP[idx].ls = m->ls; SMP[idx].le = m->le; VIBE_RELEASE(); }
    sm_pinned[idx] = 1;
  }
  for (int k = 0; k < SSF.h.nkit; k++) {
    KIT[k] = SSF.kit[k].k;
    memcpy(kit_name[k], SSF.kit[k].name, sizeof kit_name[k]); kit_name[k][23] = 0;
    kit_publish(k);
  }
  for (int k = 0; k < AU_SLOTS; k++) {
    of_au *a = &SSF.au[k];
    if (!a->used) continue;
    if (a->len > REC_MAX) a->len = REC_MAX;
    ss_name(nm, slot, "t", k);
    int got = vibe_store_read(nm, au_pool[k], (int)(a->len * 2u));
    if (got < 0) got = 0;
    if ((uint32_t)got < a->len * 2u) memset((uint8_t *)au_pool[k] + got, 0, a->len * 2u - (uint32_t)got);
  }
  ss_read_patterns(slot);
  ss_gig_read(slot);                                       /* the gig setup, when the session has one */
}

/* the patterns and the song of slot `slot` into PT and SG (the audio flow has cleared them: none plays now) */
static void ss_read_patterns(int slot)
{
  char nm[48];
  of_sshdr_pt hd;
  ss_name(nm, slot, "sg", -1);
  if (vibe_store_read(nm, &hd, sizeof hd) != (int)sizeof hd || hd.magic != SS_PT_MAGIC || hd.ver != 1 || hd.pat_size != sizeof(of_pat)) return;
  for (int k = 0; k < PT_N; k++) {
    PT[k].used = 0;
    if (!((hd.used >> k) & 1)) continue;
    ss_name(nm, slot, "p", k);
    if (vibe_store_read(nm, &PT[k], sizeof PT[k]) != (int)sizeof PT[k]) memset(&PT[k], 0, sizeof PT[k]);
  }
  SG = hd.sg;
  if (SG.n > SG_N) SG.n = 0;
  ss_fixes = 0; ss_corrupt_pt = 0; ck_patterns();          /* (3 Dec: looked over before it plays) */
  if (ss_fixes) ss_repaired = 1;
  ss_fixes = 0;
  VIBE_RELEASE();
}

/* the control flow's own copies of what the pages show */
static void ss_ui_layers(const of_layer *L)
{
  for (int l = 0; l < OF_LAYERS; l++) {
    const of_layer *ly = &L[l];
    tape_ui_new(l);
    if (!ly->role || ly->role == R_INPUT) continue;
    of_tapeui *t = &u_tp[l];
    t->pitch = ly->tp_pitch; t->keep = ly->tp_keep; t->speed = ly->tp_speed; t->rev = ly->tp_rev; t->chop = ly->tp_chop;
    t->cut = ly->tp_cut; t->res = ly->tp_res;
    t->sx = ly->st_x; t->grain = ly->st_grain ? ly->st_grain : 30; t->smooth = ly->st_smooth; t->bits = ly->st_bits;
    of_amui *a = &u_am[l];
    a->bits = ly->am_bits; a->rate = ly->am_rate; a->slide = ly->am_slide; a->arp = ly->am_arp; a->pp = ly->am_pp; a->retrig = ly->am_retrig; a->rev = ly->engine == E_SAMPLE && ly->tp_rev;
    u_lboard_n[l] = ly->board_n > OF_PEDALS ? OF_PEDALS : ly->board_n;
    memcpy(u_lboard[l], ly->board, sizeof u_lboard[l]);
  }
}

/* a loaded session (a slot, a song file, power-on): more than two VOCODERs or HARMONYs – the ones beyond go on bypass,
   on their boards, so the device does not crackle; 1: some did */
static int ss_heavy_bypass_l(of_layer *L)
{
  int nv = 0, nh = 0, nd = 0, by = 0;
  for (int l = 0; l < OF_LAYERS; l++) {
    of_layer *ly = &L[l];
    if (!ly->role || ly->role == R_INPUT) continue;
    for (int i = 0; i < ly->board_n && i < OF_PEDALS; i++) {
      of_pedal_cfg *p = &ly->board[i];
      if (!p->on) continue;
      if ((p->type == PD_VOCODER && ++nv > PD_HEAVY_MAX) || (p->type == PD_HARMONY && ++nh > PD_HEAVY_MAX) || (p->type == PD_DELAY && ++nd > PDL_MAX)) { p->on = 0; by = 1; }
    }
  }
  return by;
}
static int ss_heavy_bypass(of_session *s)               /* the session, and every pattern loaded with it */
{
  int by = ss_heavy_bypass_l(s->L);
  for (int k = 0; k < PT_N; k++) if (PT[k].used) by |= ss_heavy_bypass_l(PT[k].L);
  return by;
}

static void ss_ui_from(const of_session *s)
{
  ui_groove_clean();                                     /* (a load: nothing of the groove before on the pages either) */
  ss_ui_layers(s->L);
  u_playing = 0;
  if (u_padmode == PM_MUTE) u_padmode = PM_PLAY;
  u_sel = 0;
  { static const uint8_t PREF[] = { R_CHORDS, R_PLUCK, R_LEAD, R_PAD, R_BASS };
    for (int k = 0, done = 0; k < 5 && !done; k++) for (int i = 0; i < OF_LAYERS; i++) if (s->L[i].role == PREF[k]) { u_sel = i; done = 1; break; } }
}

/* read "song" into SSF; 1 = a session this build can play */
static int ss_read_head(int slot)
{
  char nm[48];
  ss_name(nm, slot, "song", -1);
  ss_corrupt = 0;
  int got = vibe_store_read(nm, &SSF, sizeof SSF);
  if (got != (int)sizeof SSF) { if (got > 0 && got >= (int)sizeof SSF.h && ss_head_ok(&SSF.h)) ss_corrupt = 1; return 0; }   /* (this build's, cut short: corrupt) */
  if (!ss_head_ok(&SSF.h)) return 0;
  ss_fixes = 0; ss_repaired = 0; ck_file(&SSF);                             /* (3 Dec: looked over before it plays) */
  if (ss_fixes > SS_FIX_MAX) { ss_corrupt = 1; ss_fixes = 0; return 0; }   /* beyond putting right: not loaded */
  ss_repaired = ss_fixes > 0;
  ss_fixes = 0;
  return 1;
}

static int gs_hold(void (*f)(int), int a);
static void demo_msg(void);              /* (of_ui.h: THE DEMO's big message) */
static void ss_load(int slot)
{
  if (ss_state != SS_IDLE) return;
  if (gs_hold(ss_load, slot)) return;                   /* (the groove now saved first) */
  if (!ss_read_head(slot)) { ss_say(ss_info[slot].ok == 2 ? "FROM ANOTHER VERSION: CAN'T LOAD " : ss_corrupt ? "FILE CORRUPT: CAN'T LOAD " : "NOTHING SAVED IN ", slot); return; }
  ss_slot = slot; ss_state = SS_LOAD_CLEAR;
  cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
  ss_cmd(SS_OP_CLEAR);
  toast("LOADING ...");
}

/* ---- GROOVES (22 Nov): every groove its own place – 1-8 and 10-51, 50 of them (0: a DAW's, 9: EXPORT's) – and AUTOSAVE
   keeps it there; a new groove takes its place at its first save. LOAD A GROOVE lists them, the last used on top; at 50
   the one not opened longest makes room. Starting another groove (or loading one) saves this one first. ---------------- */
#define GS_MAX 50
static int ss_cur = -1;                 /* the groove's place now (-1: none yet) */
static uint8_t gs_from0;                /* loaded from place 0 (the old LAST SESSION): saved as a groove, 0 goes */
static uint8_t gs_from_x, gs_user;      /* the demo or a song file: kept as a groove only once you touched it (playing it changes it too) */
static uint8_t gs_demo;                 /* THE DEMO is loaded (24 Nov): change it all you like – it is never saved, nor written as a song file */
static uint16_t gs_order[SS_SLOTS], gs_seq;
static uint8_t gs_ord_in;
static void (*gs_then)(int); static int gs_arg;
static void gname_default(void);        /* (of_nameui.h: Groove001 …) */
static int gs_ok(int s) { return s >= 1 && s < SS_SLOTS && s != SS_XSLOT; }
static int gs_hostkept(void) { uint8_t h = 0; vibe_store_read("hostkept", &h, 1); return h; }
static void gs_ord(void)
{
  if (gs_ord_in) return;
  gs_ord_in = 1; memset(gs_order, 0, sizeof gs_order);
  vibe_store_read("gorder", gs_order, sizeof gs_order);
  for (int s = 0; s < SS_SLOTS; s++) if (gs_order[s] > gs_seq) gs_seq = gs_order[s];
}
static unsigned gs_age(int s) { gs_ord(); return s >= 0 && s < SS_SLOTS ? gs_order[s] : 0; }
static void gs_renum(void)                     /* (3 Dec) the order near its top (16 bits): 1..n again, the same ranks */
{
  uint16_t nw[SS_SLOTS]; memset(nw, 0, sizeof nw); uint16_t r = 0;
  for (;;) { int best = -1; for (int s = 0; s < SS_SLOTS; s++) if (gs_order[s] && !nw[s] && (best < 0 || gs_order[s] < gs_order[best])) best = s;
    if (best < 0) break; nw[best] = ++r; }
  memcpy(gs_order, nw, sizeof nw); gs_seq = r;
}
static void gs_touch(int s) { if (!gs_ok(s)) return; gs_ord(); if (gs_seq >= 65000u) gs_renum(); gs_order[s] = ++gs_seq; vibe_store_write("gorder", gs_order, sizeof gs_order); }
/* a place emptied: every file under sessions/<s>/ */
static void gs_delete(int s)
{
  static char L[16384]; char pre[24]; ss_name(pre, s, "", -1);
  for (int round = 0; round < 8; round++) {             /* (a list as long as fits: again, until none is left) */
    int n = vibe_store_list(L, (int)sizeof L - 1), del = 0; if (n <= 0) break; L[n] = 0;
    for (char *p = L; *p; ) {
      char *e = p; while (*e && *e != '\n') e++;
      char c = *e; *e = 0;
      const char *a = p, *b = pre; while (*b && *a == *b) { a++; b++; }
      if (!*b) { vibe_store_delete(p); del++; }
      *e = c; p = c ? e + 1 : e;
    }
    if (!del) break;
  }
  gs_ord(); gs_order[s] = 0; vibe_store_write("gorder", gs_order, sizeof gs_order);
  ss_info_ok = 0; if (ss_cur == s) ss_cur = -1;
}
/* a place for a new groove: a free one, else the one not opened longest (it makes room, said so) */
static int gs_alloc(void)
{
  if (!ss_info_ok) ss_info_load();
  for (int s = 1; s < SS_SLOTS; s++) if (gs_ok(s) && !ss_info[s].ok) return s;
  gs_ord(); int old = -1;
  for (int s = 1; s < SS_SLOTS; s++) if (gs_ok(s) && (old < 0 || gs_order[s] < gs_order[old])) old = s;
  { static char t[48]; int n = 0; const char *q; for (q = "50 GROOVES: "; *q; q++) t[n++] = *q;
    for (q = ss_info[old].name[0] ? ss_info[old].name : "THE OLDEST"; *q && n < 30; q++) t[n++] = *q;
    for (q = " MADE ROOM"; *q; q++) t[n++] = *q; t[n] = 0; toast(t); }
  gs_delete(old);
  return old;
}
/* anything in it worth a place? (an empty band without patterns: no) */
static int gs_worth(void) { for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role) return 1; for (int k = 0; k < PT_N; k++) if (PT[k].used) return 1; return 0; }
/* this groove saved into its place now (quietly) */
static void gs_save_now(void)
{
  if (!gs_worth()) return;
  if (gs_from_x && !gs_user) return;                    /* (only listened to: not yours yet) */
  if (gs_demo) return;                                   /* (THE DEMO: never) */
  if (!gs_ok(ss_cur)) ss_cur = gs_alloc();
  if (!PUB.gname[0]) gname_default();                    /* (every groove a name: Groove001 …) */
  ss_quiet = 1; ss_save(ss_cur);
}
/* before another groove (new or loaded): this one saved first, if it changed – then f(a) goes on */
static uint32_t ss_state_hash(void);
static uint32_t ss_auto_h;
static int gs_hold(void (*f)(int), int a)
{
  if (gs_then || ss_state != SS_IDLE || ss_mark || !gs_worth() || gs_demo) return 0;
  uint32_t h = ss_state_hash();
  if (h == ss_auto_h) return 0;
  ss_auto_h = h; gs_then = f; gs_arg = a;
  gs_save_now();
  if (ss_state == SS_IDLE) { gs_then = 0; return 0; }    /* (it could not start: go on) */
  toast("SAVING THIS GROOVE FIRST");
  return 1;
}

/* XFADE (27 Nov): into the groove in place `slot` – this one saved first; the new one's head read now (its tempo, its
   lanes), its samples, takes and patterns after the switch (gx_done) */
static int gx_bars = 4; static uint8_t gx_seen;
static void gx_begin(int slot)
{
  if (ss_state != SS_IDLE) return;
  if (gs_hold(gx_begin, slot)) return;
  if (!ss_read_head(slot)) { ss_say(ss_info[slot].ok == 2 ? "FROM ANOTHER VERSION: CAN'T LOAD " : ss_corrupt ? "FILE CORRUPT: CAN'T LOAD " : "NOTHING SAVED IN ", slot); return; }
  ss_heavy_bypass_l(SSF.s.L);
  ss_slot = slot; ss_state = SS_GX; gx_seen = PUB.gx_sw;
  cmd_send(C_GX, 0, (uint8_t)gx_bars, 0, SSF.s.h.bpm);
  toast(u_playing ? "XFADE: OUT, THEN THE NEXT GROOVE ON THE BAR" : "THE NEXT GROOVE IS IN: PRESS PLAY");
}
static void gx_done(void)
{
  int playing = u_playing;
  ss_fill_pools(ss_slot);                                  /* (its samples, takes, patterns: the old groove's gone already) */
  ss_ui_from(&SSF.s);
  u_playing = playing;
  cmd_send(C_GX, 0, 255, 0, 0.0f);                         /* (its sample lanes may sound now) */
  ss_state = SS_IDLE; ss_said_repair();
  ss_resume_set.slot = (uint8_t)ss_slot; ss_resume_save();
  ss_cur = gs_ok(ss_slot) ? ss_slot : -1; gs_from0 = ss_slot == 0; gs_touch(ss_slot);
  gs_from_x = 0; gs_user = 0; gs_demo = 0;
  ss_mark = 1; ss_auto_at = vibe_frames();
}

/* every frame: the audio flow's answers */
static void ss_work(void)
{
  if (ss_state == SS_IDLE) return;
  if (ss_state == SS_GX) { if (PUB.gx_sw != gx_seen) { VIBE_ACQUIRE(); gx_done(); } return; }   /* (an XFADE: as long as it takes) */
  if (PUB.sess_ack != ss_want) {
    if (vibe_frames() - ss_since > (uint64_t)(SR * 2.0f)) { ss_state = SS_IDLE; if (!ss_quiet) toast("THE AUDIO IS NOT RUNNING: TRY AGAIN"); ss_quiet = 0; }
    return;
  }
  VIBE_ACQUIRE();
  if (ss_state == SS_SAVE_WAIT) {
    ss_state = SS_IDLE;
    int ok = ss_write(ss_slot) == 0;
    if (ss_slot == SS_XSLOT) ss_x_done = ok ? 1 : -1;      /* EXPORT's song file: it writes on from here */
    else if (ss_quiet) { if (!ok) toast("AUTOSAVE FAILED: THE CARD IS FULL?"); }
    else if (ok) { toast("SAVED"); ss_mark = 1; ss_auto_at = 0; } else toast("SAVING FAILED: THE CARD IS FULL?");
    if (ok && gs_ok(ss_slot)) { gs_touch(ss_slot); ss_info_ok = 0; if (gs_from0) { gs_from0 = 0; if (!gs_hostkept()) gs_delete(0); } }   /* (the list: newest on top; the old LAST SESSION, saved as a groove: gone) */
    if (gs_then) { void (*f)(int) = gs_then; gs_then = 0; f(gs_arg); }   /* (what waited for this groove to be saved) */
    ss_quiet = 0;
  } else if (ss_state == SS_LOAD_CLEAR) {
    ss_fill_pools(ss_slot);
    int by = ss_heavy_bypass(&SSF.s);
    ss_ui_from(&SSF.s);
    ss_state = SS_IDLE;
    ss_cmd(SS_OP_APPLY);
    ss_said_repair();                                   /* (the answer needs no wait: the ring keeps the order) */
    if (ss_slot == SS_XSLOT && ss_play_after)              /* THE DEMO: each style's own drum kit (it was made with CLUB KIT throughout) */
      for (int st = 0; st < ST_COUNT; st++) for (int j = 0; j < 7; j++) {
        const of_slay *y = &STY[st].lay[j];
        if (y->role != R_DRUMS || !y->snd || st == ST_NUBALLAD) continue;   /* (the ballad: Vangelis' SESSION DRUMS, as saved – 25 Nov) */
        const char *nm = y->snd[0] == '@' ? y->alt : y->snd;
        for (int i = 0; nm && i < N_PRESET; i++) if (!strcmp(PRESET[i].name, nm)) { cmd_send(C_DEMO_KIT, 0, (uint8_t)(st + 1), (uint8_t)i, 0.0f); break; }
        break;
      }
    cmd_send(C_PAT, 0, PO_SONG, 0, 0.0f);                  /* a song of patterns in it: ready to play from slot 1 (none: nothing) */
    ss_resume_set.slot = (uint8_t)ss_slot; ss_resume_save();
    if (u_page == PG_START) u_page = PG_MAIN;
    gs_demo = ss_slot == SS_XSLOT && ss_play_after && !dz_which;   /* (THE OVERFALL SONG: a groove of yours) */     /* (THE DEMO: loaded to play at once; a song file of yours: not) */
    if (ss_slot == SS_XSLOT) {
      if (u_page == PG_SAMPLES) { cmd_send(C_PREVIEW, 0, 255, 0, 0.0f); u_page = PG_MAIN; }
      if (ss_play_after) { ss_play_after = 0; if (!u_playing) { u_playing = 1; cmd_send(C_PLAY, 0, 3, 0, 0.0f); } }   /* (3: four clicks first) */
      else toast("THE GROOVE IS IN: PRESS PLAY");
    }
    else toast("LOADED");
    ss_cur = gs_ok(ss_slot) ? ss_slot : -1; gs_from0 = ss_slot == 0; gs_touch(ss_slot);
    gs_from_x = ss_slot == SS_XSLOT; gs_user = 0;   /* (this groove's place: AUTOSAVE keeps it there) */
    if (by) toast("MORE THAN TWO VOCODERS OR HARMONYS: THE REST ON BYPASS");
    ss_mark = 1; ss_auto_at = vibe_frames();              /* AUTOSAVE: this is what is saved (looked at once the load is in) */
  }
}

/* the groove used last (power-on's THE LAST SESSION): -1 none */
static int gs_last(void)
{
  if (!ss_info_ok) ss_info_load();
  gs_ord(); int b = -1;
  for (int s = 1; s < SS_SLOTS; s++) if (gs_ok(s) && ss_info[s].ok == 1 && (b < 0 || gs_order[s] > gs_order[b])) b = s;
  return b;
}

/* power-on with THE DEMO (25 Nov) or THE OVERFALL SONG (19 Dec: which 1; it comes in as a groove of yours): unpacked, stored and loaded here, before the audio runs, as the last session is */
static int demo_unpack_sync(int which);   /* (of_exportui.h) */
static void ss_demo_boot(int which)
{
  if (!demo_unpack_sync(which) || !ss_read_head(SS_XSLOT)) return;
  ss_audio_op(SS_OP_CLEAR);
  ss_fill_pools(SS_XSLOT);
  ss_heavy_bypass(&SSF.s);
  ss_audio_op(SS_OP_APPLY);
  ss_ui_from(&SSF.s);
  for (int st = 0; st < ST_COUNT; st++) for (int j = 0; j < 7; j++) {   /* each style's own drum kit (as PLAY THE DEMO) */
    const of_slay *y = &STY[st].lay[j];
    if (y->role != R_DRUMS || !y->snd || st == ST_NUBALLAD) continue;   /* (the ballad: Vangelis' SESSION DRUMS, as saved – 25 Nov) */
    const char *nm = y->snd[0] == '@' ? y->alt : y->snd;
    for (int i = 0; nm && i < N_PRESET; i++) if (!strcmp(PRESET[i].name, nm)) { cmd_send(C_DEMO_KIT, 0, (uint8_t)(st + 1), (uint8_t)i, 0.0f); break; }
    break;
  }
  cmd_send(C_PAT, 0, PO_SONG, 0, 0.0f);
  a_cin = 5; a_cin_s = 0.0;                                /* it plays at once – after four clicks (27 Nov) */
  gs_demo = !which; ss_songboot = (uint8_t)which; gs_from_x = 1; gs_user = 0; ss_cur = -1;
  ss_resumed = 1; ss_mark = 1;
}

/* power-on (vibe_on_init, before the audio runs): the last session straight in */
static void ss_resume(void)
{
  int had = vibe_store_read("resume", &ss_resume_set, sizeof ss_resume_set) == (int)sizeof ss_resume_set;
  if (!had) { ss_resume_set.on = 1; ss_resume_set.slot = 0; }
  if (ss_resume_set.slot >= SS_SLOTS) ss_resume_set.slot = 0;
  if (vibe_store_read("power", &pw_mode, 1) != 1 || pw_mode >= PW_COUNT) pw_mode = had && !ss_resume_set.on ? PW_RANDOM : PW_DEMO;   /* (a fresh device: THE DEMO – 25 Nov) */   /* (from before: a new groove stays one) */
  /* the start page begins empty (THE LAST SESSION waits in LOAD A GROOVE) – but a DAW's project comes back as it was kept */
  uint8_t host = 0; vibe_store_read("hostkept", &host, 1);
  if (pw_mode == PW_LAST && !host) { int g = gs_last(); if (g > 0) ss_resume_set.slot = (uint8_t)g; }   /* (the groove used last; else the old place 0) */
  if ((pw_mode == PW_DEMO || pw_mode == PW_SONG) && !host) { ss_demo_boot(pw_mode == PW_SONG); return; }   /* THE DEMO, at once (house rule 1) */
  if ((pw_mode != PW_LAST && !((pw_mode == PW_ASK || pw_mode == PW_DEMO || pw_mode == PW_SONG || pw_mode == PW_TUNE) && host)) || !ss_read_head(ss_resume_set.slot)) return;
  uint8_t play = a_playing;
  ss_audio_op(SS_OP_CLEAR);
  ss_fill_pools(ss_resume_set.slot);
  ss_heavy_bypass(&SSF.s);
  ss_audio_op(SS_OP_APPLY);
  a_playing = play;                                        /* AT START decides, as for a new groove */
  ss_ui_from(&SSF.s);
  ss_resumed = 1;                                          /* (damage put right: said on HOME, ui_init) */
  ss_mark = 1;
  ss_cur = gs_ok(ss_resume_set.slot) ? ss_resume_set.slot : -1; gs_from0 = ss_resume_set.slot == 0;
}

/* ---- AUTOSAVE: every 45 s, if the session changed, it is kept in its place (GROOVES above) – quietly; a crash or a pulled plug
   costs at most that much. Not on the start page, not while recording, saving, exporting or importing. ---------------- */
static of_session ss_tmp;
static uint32_t ss_state_hash(void)
{
  VIBE_ACQUIRE();
  ss_tmp = S; ss_norm(&ss_tmp); ss_tmp.cycles = 0; ss_tmp.sec = 0;   /* (playing on is no change; what is played is) */
  uint32_t h = ss_fnvb(&ss_tmp, (uint32_t)sizeof ss_tmp, 1, 2166136261u);
  h = ss_fnvb(PT, (uint32_t)sizeof PT, 1, h);
  h = ss_fnvb(&SG, (uint32_t)sizeof SG, 1, h);
  for (int k = 0; k < AU_SLOTS; k++) { h ^= AU[k].used * 977u + AU[k].len; h *= 16777619u; }
  h ^= sm_n * 31u + kit_n; h *= 16777619u;
  return h;
}
static void ss_autosave(int busy)
{
  uint64_t now = vibe_frames();
  if (now - ss_auto_at < (uint64_t)(SR * (ss_mark ? 1.0f : 45.0f))) return;
  if (ss_state != SS_IDLE || busy) return;
  ss_auto_at = now;
  uint32_t h = ss_state_hash();
  if (ss_mark) { ss_mark = 0; ss_auto_h = h; return; }   /* (just loaded or saved: nothing new) */
  if (h == ss_auto_h || u_page == PG_START) return;
  ss_auto_h = h;
  gs_save_now();
}

/* ---- UNDO / REDO (SHIFT + LEFT / SHIFT + RIGHT; the audio flow's part: of_undo.h) ---------------------------------- */
static uint32_t ud_seen;
static int ud_dir;                      /* what was asked last: 0 UNDO, 1 REDO */
static const char *ud_word(int c)
{
  switch (c) {
  case C_LEVEL: return "LEVEL"; case C_MASTER: return "MASTER VOLUME"; case C_PAN: return "PAN"; case C_PUMP: return "PUMP"; case C_FEEL: return "FEEL";
  case C_NEW: return "NEW GROOVE"; case C_TMPL: return "NEW GROOVE"; case C_METER: return "TIME SIGNATURE"; case C_KEY: return "KEY"; case C_SCALE: return "SCALE"; case C_PAT: return "PATTERNS";
  case C_SEED_KEY: return "KEY"; case C_SEED_PROG: case C_PROG: return "CHORDS"; case C_RESEED: return "NEW PARTS";
  case C_TEMPO: return "TEMPO"; case C_SWING: return "SWING";
  case C_BOARD_CLEAR: case C_PEDAL_PUT: case C_PEDAL_PARAM: case C_TB_CLEAR: case C_TB_PUT: case C_TB_PARAM: return "PEDALS";
  case C_AUDIO_MAKE: case C_SAMPLE_MAKE: case C_TAKE_MAKE: case C_LAYER_ADD: case C_BYHAND: return "ADD";
  case C_TAKE_KILL: return "DELETE"; case C_SEND: return "SEND"; case C_TAPE: return "SAMPLE"; case C_TRACKER: return "TRACKER";
  case C_FORM: return "FORM"; case C_KEYCHG: return "KEY CHANGE"; case C_PRESET: case C_PARAM: return "SOUND";
  case C_SPACE: return "SPACE"; case C_VAR: return "VARIATION"; case C_STEP: return "STEPS"; case C_LFO: return "LFO";
  case C_KIT_SOUND: return "KIT"; case C_COMPOSER: case C_LCOMP: return "COMPOSER"; case C_WRITE: return "GENERATE";
  case C_TRIM: return "TRIM"; case C_ONCE: return "PLAYS ONCE"; case C_RATE: return "GRID"; case C_ANSWER: return "ANSWER";
  case C_FOLLOW: return "FOLLOW";
  default: return "A CHANGE";
  }
}
static void ud_ask(int fwd)
{
  VIBE_ACQUIRE();
  if (!fwd && !PUB.ud_back) { toast("NOTHING TO UNDO"); return; }
  if (fwd && !PUB.ud_fwd) { toast("NOTHING TO REDO"); return; }
  ud_dir = fwd;
  cmd_send(C_UNDO, 0, (uint8_t)fwd, 0, 0.0f);
}
static void ud_work(void)
{
  uint32_t q = PUB.ud_seq;
  if (q == ud_seen) return;
  ud_seen = q;
  VIBE_ACQUIRE();
  ss_ui_layers(S.L);                                       /* the layers' settings this flow keeps: as they are now */
  static char msg[48];
  int n = 0;
  for (const char *p = ud_dir ? "REDONE: " : "UNDONE: "; *p; p++) msg[n++] = *p;
  for (const char *p = ud_word(PUB.ud_what); *p; p++) msg[n++] = *p;
  int more = ud_dir ? PUB.ud_fwd : PUB.ud_back;
  if (more) { for (const char *p = " ("; *p; p++) msg[n++] = *p; if (more >= 10) msg[n++] = (char)('0' + more / 10); msg[n++] = (char)('0' + more % 10); for (const char *p = " MORE)"; *p; p++) msg[n++] = *p; }
  msg[n] = 0;
  toast(msg);
}

#endif