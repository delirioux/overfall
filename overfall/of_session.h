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

enum { SS_IDLE, SS_SAVE_WAIT, SS_LOAD_CLEAR };
static int ss_state, ss_slot;
static uint8_t ss_seq;
static uint32_t ss_want;                /* the PUB.sess_ack that ends the wait */
static uint64_t ss_since;               /* when the wait began (a host that stopped the audio: give up after 2 s) */

typedef struct { uint8_t ok, nlay, root, scale; float bpm; } of_ssinfo;
static of_ssinfo ss_info[SS_SLOTS];
static uint8_t ss_info_ok;
static struct { uint8_t on, slot; } ss_resume_set = { 1, 0 };   /* AT POWER-ON, and which slot was used last */
static char ss_msg[48];

static void ss_name(char *o, int slot, const char *file, int k)
{
  int n = 0;
  for (const char *p = "sessions/"; *p; p++) o[n++] = *p;
  o[n++] = (char)('0' + slot); o[n++] = '/';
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
    f->nlay = h.nlay; f->root = h.root; f->scale = h.scale; f->bpm = h.bpm;
  }
  ss_info_ok = 1;
}

static void ss_resume_save(void) { vibe_store_write("resume", &ss_resume_set, sizeof ss_resume_set); }

/* ---- saving --------------------------------------------------------------------------------------------------- */
/* SSF.s and SSF.au hold the session: keep only the samples and kits it uses, numbered afresh, and write it all */
static int ss_write(int slot)
{
  int smap[SM_MAX], kmap[KIT_MAX], ns = 0, nk = 0;
  for (int i = 0; i < SM_MAX; i++) smap[i] = -1;
  for (int i = 0; i < KIT_MAX; i++) kmap[i] = -1;
  of_session *s = &SSF.s;
  int nsm = (int)sm_n, nkt = (int)kit_n;
  /* what the layers use */
  for (int i = 0; i < OF_LAYERS; i++) {
    of_layer *ly = &s->L[i];
    if (!ly->role) continue;
    if (ly->engine == E_SAMPLE) {
      int x = ly->patch.p.sm.smp;
      if (ly->patch.p.sm.mode >= SM_KIT) { if (x < nkt && kmap[x] < 0) kmap[x] = nk++; }
      else if (x < nsm && smap[x] < 0) smap[x] = 0;
    }
    if (ly->role == R_AUDIO && ly->smp_src && ly->smp < nsm) smap[ly->smp] = 0;
    if (ly->engine == E_GRAIN && ly->patch.p.gr.src == 3 && ly->patch.p.gr.smp < nsm) smap[ly->patch.p.gr.smp] = 0;
  }
  for (int k = 0; k < nkt; k++) if (kmap[k] >= 0) for (int e = 0; e < KIT[k].n; e++) if (KIT[k].e[e].smp < nsm) smap[KIT[k].e[e].smp] = 0;
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) smap[i] = ns++;   /* (0 meant "used": numbered in order now) */
  /* the samples, the kits */
  memset(SSF.smp, 0, sizeof SSF.smp); memset(SSF.kit, 0, sizeof SSF.kit);
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) {
    of_ssmp *m = &SSF.smp[smap[i]];
    m->len = SMP[i].len; m->rate = SMP[i].rate; m->root = sm_root[i]; m->hash = sm_hash[i];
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
    if (ly->engine == E_SAMPLE) {
      int x = ly->patch.p.sm.smp;
      ly->patch.p.sm.smp = (uint8_t)(ly->patch.p.sm.mode >= SM_KIT ? (x < nkt && kmap[x] >= 0 ? kmap[x] : 0) : (x < nsm && smap[x] >= 0 ? smap[x] : 0));
    }
    if (ly->role == R_AUDIO && ly->smp_src) ly->smp = (uint8_t)(ly->smp < nsm && smap[ly->smp] >= 0 ? smap[ly->smp] : 0);
    if (ly->engine == E_GRAIN && ly->patch.p.gr.src == 3) ly->patch.p.gr.smp = (uint8_t)(ly->patch.p.gr.smp < nsm && smap[ly->patch.p.gr.smp] >= 0 ? smap[ly->patch.p.gr.smp] : 0);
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
  for (int i = 0; i < nsm; i++) if (smap[i] >= 0) {
    ss_name(nm, slot, "s", smap[i]);
    if (vibe_store_write(nm, sm_pool + SMP[i].off, (int)(SMP[i].len * 2u)) != 0) return -1;
  }
  for (int k = ns; k < SM_MAX; k++) { ss_name(nm, slot, "s", k); if (vibe_store_size(nm) < 0) break; vibe_store_delete(nm); }
  for (int k = 0; k < AU_SLOTS; k++) {
    ss_name(nm, slot, "t", k);
    const of_au *a = &SSF.au[k];
    if (!a->used) { vibe_store_delete(nm); continue; }
    if (vibe_store_write(nm, au_pool[k], (int)(a->len * 2u)) != 0) return -1;
  }
  ss_name(nm, slot, "song", -1);
  if (vibe_store_write(nm, &SSF, sizeof SSF) != 0) return -1;
  ss_resume_set.slot = (uint8_t)slot; ss_resume_save();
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
  toast("SAVING ...");
}

/* the host keeps its state now (VIBE_EV_SAVE): no block runs during this call, so the session is read as it is */
static void ss_host_save(void)
{
  if (ss_state != SS_IDLE) return;
  SSF.s = S; memcpy(SSF.au, AU, sizeof AU);
  ss_write(0);
}

/* ---- loading -------------------------------------------------------------------------------------------------- */
/* SSF holds a sound "song": the samples, kits and takes into their pools (nothing plays them now) */
static void ss_fill_pools(int slot)
{
  char nm[48];
  sm_n = 0; sm_top = 0; kit_n = 0;
  memset(sm_pinned, 0, sizeof sm_pinned);
  for (int i = 0; i < SSF.h.nsmp; i++) {
    of_ssmp *m = &SSF.smp[i];
    uint32_t len = m->len;
    if (sm_top + len > SM_POOL) len = SM_POOL - sm_top;
    ss_name(nm, slot, "s", i);
    int got = vibe_store_read(nm, sm_pool + sm_top, (int)(len * 2u));
    if (got < 0) got = 0;
    if ((uint32_t)got < len * 2u) memset((uint8_t *)(sm_pool + sm_top) + got, 0, len * 2u - (uint32_t)got);
    char b[24]; memcpy(b, m->name, sizeof b); b[23] = 0;
    int idx = sm_publish_new(len, m->rate, b, m->hash);
    sm_root[idx] = m->root;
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
}

/* the control flow's own copies of what the pages show */
static void ss_ui_from(const of_session *s)
{
  for (int l = 0; l < OF_LAYERS; l++) {
    const of_layer *ly = &s->L[l];
    tape_ui_new(l);
    if (!ly->role || ly->role == R_INPUT) continue;
    of_tapeui *t = &u_tp[l];
    t->pitch = ly->tp_pitch; t->keep = ly->tp_keep; t->speed = ly->tp_speed; t->rev = ly->tp_rev; t->chop = ly->tp_chop;
    t->cut = ly->tp_cut; t->res = ly->tp_res;
    of_amui *a = &u_am[l];
    a->bits = ly->am_bits; a->rate = ly->am_rate; a->slide = ly->am_slide; a->arp = ly->am_arp; a->pp = ly->am_pp; a->retrig = ly->am_retrig;
    u_lboard_n[l] = ly->board_n > OF_PEDALS ? OF_PEDALS : ly->board_n;
    memcpy(u_lboard[l], ly->board, sizeof u_lboard[l]);
  }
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
  if (vibe_store_read(nm, &SSF, sizeof SSF) != (int)sizeof SSF) return 0;
  return ss_head_ok(&SSF.h);
}

static void ss_load(int slot)
{
  if (ss_state != SS_IDLE) return;
  if (!ss_read_head(slot)) { ss_say(ss_info[slot].ok == 2 ? "FROM ANOTHER VERSION: CAN'T LOAD " : "NOTHING SAVED IN ", slot); return; }
  ss_slot = slot; ss_state = SS_LOAD_CLEAR;
  cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
  ss_cmd(SS_OP_CLEAR);
  toast("LOADING ...");
}

/* power-on (vibe_on_init, before the audio runs): the last session straight in */
static void ss_resume(void)
{
  if (vibe_store_read("resume", &ss_resume_set, sizeof ss_resume_set) != (int)sizeof ss_resume_set) { ss_resume_set.on = 1; ss_resume_set.slot = 0; }
  if (ss_resume_set.slot >= SS_SLOTS) ss_resume_set.slot = 0;
  if (!ss_resume_set.on || !ss_read_head(ss_resume_set.slot)) return;
  uint8_t play = a_playing;
  ss_audio_op(SS_OP_CLEAR);
  ss_fill_pools(ss_resume_set.slot);
  ss_audio_op(SS_OP_APPLY);
  a_playing = play;                                        /* AT START decides, as for a new groove */
  ss_ui_from(&SSF.s);
}

/* every frame: the audio flow's answers */
static void ss_work(void)
{
  if (ss_state == SS_IDLE) return;
  if (PUB.sess_ack != ss_want) {
    if (vibe_frames() - ss_since > (uint64_t)(SR * 2.0f)) { ss_state = SS_IDLE; toast("THE AUDIO IS NOT RUNNING: TRY AGAIN"); }
    return;
  }
  VIBE_ACQUIRE();
  if (ss_state == SS_SAVE_WAIT) {
    ss_state = SS_IDLE;
    if (ss_write(ss_slot) == 0) ss_say("SAVED TO SLOT ", ss_slot); else toast("SAVING FAILED: THE CARD IS FULL?");
  } else if (ss_state == SS_LOAD_CLEAR) {
    ss_fill_pools(ss_slot);
    ss_ui_from(&SSF.s);
    ss_state = SS_IDLE;
    ss_cmd(SS_OP_APPLY);                                   /* (the answer needs no wait: the ring keeps the order) */
    ss_resume_set.slot = (uint8_t)ss_slot; ss_resume_save();
    ss_say("LOADED SLOT ", ss_slot);
  }
}

#endif
