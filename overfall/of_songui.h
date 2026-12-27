/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SONG page (F6): patterns caught from the band and chained into a song (SHIFT + a pad saves one, any page).
 * The audio flow's part is of_pattern.h; the files are of_session.h's.
 *
 * SONG: the 16 patterns on the left (one per pad), the song's slots on the right. Knob 4 (or DATA inside the tab)
 * picks a slot, knob 1 its pattern, knob 2 how many times it plays, knob 3 the pattern's length in bars. A pad: a
 * saved one, you're in that pattern (from the next bar line); an empty one keeps the band as it is now as that
 * pattern (SHIFT + pad: save over it). F1 INSERT, F2 DELETE (SHIFT + F2 twice: clear the pattern), F3 LOOP, F4 PLAY / STOP SONG,
 * F5 FREE (the composer writes again), F6 KEEP (the band into the next empty pattern, in the sequence, and you're in
 * it) / NEXT (inside a pattern: a copy of it after its slot, to change). What you change in a pattern sticks to it.
 * The pads in colour by TEMPO (pt_col): on PATTERNS, on CHAIN, and anywhere with SHIFT held.
 */
#ifndef OF_SONGUI_H
#define OF_SONGUI_H

/* the song's time: slot by slot, each pattern in its own METER and tempo (a glide as it goes; safe = 1: a hair
 * longer, for EXPORT); up to bar `upto` of the song (-1: all of it). No song: the bars in the METER and tempo now */
static float sg_secs(int upto, int safe)
{
  float now = PUB.bpm > 20.0f ? PUB.bpm : 120.0f, sec = 0.0f; int bar = 0;
  for (int s = 0; s < SG.n; s++) {
    const of_pat *p = &PT[SG.s[s].pat % PT_N];
    if (!p->used) continue;
    int m = p->h.meter1 ? (p->h.meter1 - 1) % MT_COUNT : PUB.mt % MT_COUNT;
    float b = p->h.bpm >= 40.0f ? p->h.bpm : now;
    if (p->_r & PT_GLIDE) {                              /* (the way out: it glides to the next slot's tempo – a beat's time
                                                            over a straight glide: ln(b2 / b1) / (b2 - b1) minutes) */
      const of_pat *q = &PT[SG.s[(s + 1) % SG.n].pat % PT_N];
      float b2 = q->used && q->h.bpm >= 40.0f ? q->h.bpm : b;
      if (vd_absf(b2 - b) > 0.5f) { float t = vd_log2(b2 / b) * 0.693147f / (b2 - b); b = 1.0f / t; }
      if (safe) b *= 0.99f;                               /* (EXPORT: a hair longer rather than cut) */
    }
    int n = (p->bars ? p->bars : OF_BARS) * (SG.s[s].reps ? SG.s[s].reps : 1);
    if (upto >= 0 && bar + n > upto) n = upto - bar;
    sec += (float)n * (MT_BL[m] / 4.0f) * 60.0f / b;
    bar += n;
    if (upto >= 0 && bar >= upto) break;
  }
  return sec;
}
static int u_slot;                       /* the selected slot */
static int u_slot_top;                   /* the first slot in view */
static uint32_t u_pt_seq;                /* PUB.pt_seq seen */
static uint8_t u_pt_end;                 /* PUB.pt_ended seen */
static char u_pt_msg[40];

static void pt_say(const char *a, int k, const char *b)
{
  int n = 0;
  for (const char *p = a; *p && n < 30; p++) u_pt_msg[n++] = *p;
  if (k >= 0) { u_pt_msg[n++] = (char)('0' + (k + 1) / 10); u_pt_msg[n++] = (char)('0' + (k + 1) % 10); }
  for (const char *p = b; *p && n < 38; p++) u_pt_msg[n++] = *p;
  u_pt_msg[n] = 0;
  toast(u_pt_msg);
}

static void two(char *b, int v);
static int pt_used(int k) { VIBE_ACQUIRE(); return PT[k % PT_N].used != 0; }
static int sg_n(void) { VIBE_ACQUIRE(); return SG.n; }

/* the band as it is now into pattern k: its samples stay in memory with it */
static void pt_save(int k)
{
  for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.smp[l] < SM_MAX) sm_pinned[PUB.smp[l]] = 1;
  cmd_send(C_PAT, 0, PO_SAVE, (uint8_t)k, 0.0f);
  pt_say("PATTERN ", k, " SAVED");
}

/* every frame: a pattern came in (the pages' own copies follow it), the song came to its end */
static void pt_ui_work(void)
{
  uint32_t q = PUB.pt_seq;
  if (q != u_pt_seq) {
    u_pt_seq = q;
    VIBE_ACQUIRE();
    int k = PUB.pt_cur;
    if (k >= 0 && k < PT_N) ss_ui_layers(PT[k].L);
  }
  uint8_t e = PUB.pt_ended;
  if (e != u_pt_end) { u_pt_end = e; u_playing = 0; toast("THE END OF THE GROOVE"); }
  int n = sg_n();
  if (u_slot >= n) u_slot = n ? n - 1 : 0;
}

static uint64_t u_pt_arm;                  /* SAVE (PATTERNS' F1, GROOVE's F2): armed until then – the next pad tapped gets the band */
static int nx_free_pad(int after);         /* (of_ui.h: the next free pad) */
static void nx_from_patterns(void);        /* (of_ui.h: NEXT) */
/* SCENE pads: a saved pattern from the next bar line, an empty pad saves, a held pad saves over */
static void scene_pad(int pad, int down)
{
  static uint64_t at[16];
  if (down) { at[pad] = vibe_frames(); return; }
  int held = vibe_frames() - at[pad] > (uint64_t)(SR * 0.6f);
  if (!pt_used(pad) || held) { pt_save(pad); return; }
  cmd_send(C_PAT, 0, PO_CUE, (uint8_t)pad, 0.0f);
  pt_say("PATTERN ", pad, u_playing ? " FROM THE NEXT BAR" : "");
}

/* a pattern's colour (26 Nov): one colour per TEMPO – every pattern at the same tempo the same colour, none of the lanes'
   colours. SAME steel; the tempos used, slowest first: indigo, lime, magenta, ice, coral, gold (then round again).
   The pads (SHIFT held, PATTERNS, CHAIN) and the screen's PATTERNS and CHAIN the same */
static uint32_t pt_col(int k)
{
  static const uint32_t TP[3][6] = { { 0x5040FF, 0xB6F22E, 0xFF3CD2, 0xBFE9FF, 0xFF8A80, 0xC9A227 },
    { 0x5040FF, 0xF0F22E, 0xC83C90, 0xBFE9FF, 0xFF7A20, 0x9A7400 }, { 0x5040FF, 0x8FB800, 0xFF3CD2, 0xDDF4FF, 0xFF8A80, 0x8A4A00 } };   /* (as usual; DEUTAN and PROTAN; TRITAN) */
  const uint32_t *TC = TP[TH->cb == 3 ? 2 : TH->cb == 1 || TH->cb == 2];
  k %= PT_N;
  if (!(PT[k]._r & PT_TEMPO)) return 0x8796A0;
  int b = (int)(PT[k].h.bpm + 0.5f), rank = 0, seen[PT_N], ns = 0;
  for (int q = 0; q < PT_N; q++) if (PT[q].used && (PT[q]._r & PT_TEMPO)) {   /* the other tempos below this one, each once */
    int v = (int)(PT[q].h.bpm + 0.5f), dup = 0;
    if (v >= b) continue;
    for (int i = 0; i < ns; i++) if (seen[i] == v) dup = 1;
    if (!dup) { seen[ns++] = v; rank++; }
  }
  return TC[rank % 6];
}
static void pt_leds(void)
{
  for (int p = 0; p < 16; p++) {
    uint32_t c = 0; float lv = 0.0f;
    if (PUB.pt_cue == p) { c = WARN; lv = (vibe_frames() / (uint64_t)(SR * 0.15f)) & 1 ? 1.0f : 0.25f; }
    else if (PUB.pt_cur == p && PUB.pt_mode != PT_FREE) { VIBE_ACQUIRE(); c = pt_col(p); lv = 1.0f; }
    else if (pt_used(p)) {
      int slot_pat = -1;
      if (u_page == PG_SONG && u_slot < sg_n()) { VIBE_ACQUIRE(); slot_pat = SG.s[u_slot].pat; }
      { VIBE_ACQUIRE(); c = pt_col(p); } lv = slot_pat == p ? 0.6f : 0.25f;
    }
    vibe_led_pad(p, c, lv);
  }
}

/* ---- the page ------------------------------------------------------------------------------------------------- */
static int slot_pat(int s) { VIBE_ACQUIRE(); return s < SG.n ? SG.s[s].pat : -1; }
static int slot_reps(int s) { VIBE_ACQUIRE(); return s < SG.n ? SG.s[s].reps : 1; }
static const uint8_t PT_LENS[5] = { 1, 2, 4, 8, 16 };

static int u_sg_view;                    /* the GROOVE's PATTERNS (0) or SONG (1) page */
static int u_psel;                       /* PATTERNS: the pattern knob 1 points at */


static int song_event(const vibe_event *e)
{
  int n = sg_n();
  if (e->type == VIBE_EV_PAD) {
    int pad = e->id;
    if (pad >= 16) return 1;
    if (u_sg_view == 1) {                                /* SONG: a tap puts the pattern at the end of the song */
      if (!e->down) return 1;
      if (!pt_used(pad)) { pt_say("PATTERN ", pad, " IS EMPTY: SAVE IT ON PATTERNS"); return 1; }
      if (n >= SG_N) { toast("THE CHAIN IS FULL (64)"); return 1; }
      cmd_send(C_PAT, 0, PO_INSERT, (uint8_t)n, (float)pad); u_slot = n;
      pt_say("PATTERN ", pad, " ADDED TO THE CHAIN"); return 1;
    }
    /* PATTERNS: a tap plays it from the next bar (an empty pad: the band saved there), held: saved over;
       after F3 SAVE: the band saved on the pad tapped, whatever was there */
    static uint64_t at[16];
    if (e->down) { at[pad] = vibe_frames(); return 1; }
    u_psel = pad;
    if (u_pt_arm && vibe_frames() < u_pt_arm) { u_pt_arm = 0; pt_save(pad); return 1; }
    int held = vibe_frames() - at[pad] > (uint64_t)(SR * 0.6f);
    if (!pt_used(pad) || held || u_shift) { pt_save(pad); return 1; }
    int s = -1; for (int i = 0; i < n; i++) if (slot_pat(i) == pad) { s = i; break; }
    if (PUB.pt_mode == PT_SONG && s >= 0) { cmd_send(C_PAT, 0, PO_SONG, (uint8_t)s, 0.0f); pt_say("THE CHAIN: ON FROM PATTERN ", pad, ""); return 1; }
    cmd_send(C_PAT, 0, PO_CUE, (uint8_t)pad, 0.0f);
    pt_say("PATTERN ", pad, u_playing ? " FROM THE NEXT BAR" : "");
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d || e->id == VE_DATA) return d ? 0 : 1;         /* (DATA: the pages) */
    if (u_sg_view == 0) {
      if (e->id == VE_1) { u_psel = (u_psel + d + PT_N) % PT_N; return 1; }
      if (e->id == VE_2 && pt_used(u_psel)) {           /* its length */
        int b; { VIBE_ACQUIRE(); b = PT[u_psel].bars; }
        int i = 0; while (i < 4 && PT_LENS[i] < b) i++;
        i += d; if (i < 0) i = 0; if (i > 4) i = 4;
        cmd_send(C_PAT, 0, PO_LEN, (uint8_t)u_psel, (float)PT_LENS[i]);
      }
      if (e->id == VE_3 && pt_used(u_psel)) {           /* its TEMPO: SAME (the tempo goes on as it is), or its own */
        int on, b; { VIBE_ACQUIRE(); on = (PT[u_psel]._r & PT_TEMPO) != 0; b = (int)(PT[u_psel].h.bpm + 0.5f); }
        if (!on) b = d > 0 ? (int)(PUB.bpm + 0.5f) : 0;   /* (from SAME: the tempo now) */
        else { b += d * (u_shift ? 10 : 1); if (b < 40) b = 0; if (b > 300) b = 300; }
        cmd_send(C_PAT, 0, PO_TEMPO, (uint8_t)u_psel, (float)b);
      }
      return 1;
    }
    if (e->id == VE_1) { u_slot += d; if (u_slot >= n) u_slot = n - 1; if (u_slot < 0) u_slot = 0; return 1; }
    if (u_slot >= n) return 1;
    if (e->id == VE_2) { int p = (slot_pat(u_slot) + d + PT_N) % PT_N; cmd_send(C_PAT, 0, PO_SLOT_PAT, (uint8_t)u_slot, (float)p); }
    else if (e->id == VE_3) { int r = slot_reps(u_slot) + d; cmd_send(C_PAT, 0, PO_SLOT_REPS, (uint8_t)u_slot, (float)(r < 1 ? 1 : r > 64 ? 64 : r)); }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  static uint64_t armed; static int armed_k = -1;
  if (u_sg_view == 0) switch (e->id) {
  case VB_F1:                                            /* SAVE: then the pad (F1 again: no) */
    if (u_pt_arm && vibe_frames() < u_pt_arm) {           /* (3 Dec) SAVE again: the next free one – as HOME's F2 (RETURN: not) */
      u_pt_arm = 0; int k = nx_free_pad(-1);
      if (k < 0) { toast("16 PATTERNS: TAP ONE TO SAVE OVER IT"); u_pt_arm = vibe_frames() + (uint64_t)(SR * 8.0f); } else pt_save(k);
    }
    else { u_pt_arm = vibe_frames() + (uint64_t)(SR * 8.0f); toast("SAVE: TAP A PAD - F1 AGAIN: THE NEXT FREE ONE"); }
    return 1;
  case VB_F2: {                                          /* CLEAR the pattern knob 1 points at: twice */
    int p = u_psel; if (!pt_used(p)) { toast("AN EMPTY PATTERN: NOTHING TO CLEAR"); return 1; }   /* (27 Dec: it said nothing) */
    if (armed_k == p && vibe_frames() - armed < (uint64_t)(SR * 2.0f)) { cmd_send(C_PAT, 0, PO_CLEAR, (uint8_t)p, 0.0f); armed_k = -1; pt_say("PATTERN ", p, " CLEARED"); }
    else { armed = vibe_frames(); armed_k = p; pt_say("F2 AGAIN: CLEAR PATTERN ", p, ""); }
    return 1; }
  case VB_F3: nx_from_patterns(); return 1;               /* NEXT: the next part, on HOME (2 Dec: F2 there is SAVE) */
  case VB_DATA_PUSH:
    if (u_pt_arm && vibe_frames() < u_pt_arm) { u_pt_arm = 0; pt_save(u_psel); return 1; }   /* after SAVE: on knob 1's (a device without pads, 24 Nov) */
    if (!pt_used(u_psel)) { pt_say("PATTERN ", u_psel, " IS EMPTY: F1 SAVE, THEN PUSH"); return 1; }
    cmd_send(C_PAT, 0, PO_CUE, (uint8_t)u_psel, 0.0f); pt_say("PATTERN ", u_psel, u_playing ? " FROM THE NEXT BAR" : ""); return 1;
  default: return 0;
  }
  switch (e->id) {                                       /* SONG */
  case VB_DATA_PUSH:                      /* PUSH: the pattern picked on PATTERNS at the end (as its pad tapped) – without pads */
    if (!pt_used(u_psel)) { pt_say("PATTERN ", u_psel, " IS EMPTY: SAVE IT ON PATTERNS"); return 1; }
    if (n >= SG_N) { toast("THE CHAIN IS FULL (64)"); return 1; }
    cmd_send(C_PAT, 0, PO_INSERT, (uint8_t)n, (float)u_psel); u_slot = n;
    pt_say("PATTERN ", u_psel, " ADDED TO THE CHAIN"); return 1;
  case VB_F1:
    if (PUB.pt_mode == PT_SONG) { cmd_send(C_PAT, 0, PO_STOP, 0, 0.0f); toast("THE CHAIN STOPPED: THIS PATTERN LOOPS"); return 1; }
    if (!n) { toast("TAP PADS IN ORDER (OR PUSH: PATTERNS' PICK): THAT IS THE CHAIN"); return 1; }
    cmd_send(C_PAT, 0, PO_SONG, (uint8_t)(u_slot < n ? u_slot : 0), 0.0f);
    if (!PUB.playing) ln_play(1);
    if (!u_playing) { u_playing = 1; cmd_send(C_PLAY, 0, 1, 0, 0.0f); }
    toast("THE CHAIN PLAYS"); return 1;
  case VB_F2: if (n) { cmd_send(C_PAT, 0, PO_DELETE, (uint8_t)u_slot, 0.0f); if (u_slot > 0 && u_slot >= n - 1) u_slot--; } return 1;
  case VB_F3: { int lp; { VIBE_ACQUIRE(); lp = SG.loop; } cmd_send(C_PAT, 0, PO_LOOP, 0, lp ? 0.0f : 1.0f); toast(lp ? "ONCE: THE BAND STOPS AT THE END" : "LOOP: THE CHAIN GOES ROUND"); return 1; }
  case VB_F6:                                            /* CLEAR the song: twice */
    if (!n) { toast("THE CHAIN IS EMPTY"); return 1; }
    if (armed_k == 100 && vibe_frames() - armed < (uint64_t)(SR * 2.0f)) { for (int i = 0; i < n; i++) cmd_send(C_PAT, 0, PO_DELETE, 0, 0.0f); u_slot = 0; armed_k = -1; toast("THE CHAIN CLEARED (THE PATTERNS STAY)"); }
    else { armed = vibe_frames(); armed_k = 100; toast("F6 AGAIN: CLEAR THE CHAIN"); }
    return 1;
  default: return 0;
  }
}

static void two(char *b, int v) { b[0] = (char)('0' + v / 10 % 10); b[1] = (char)('0' + v % 10); b[2] = 0; }

static void draw_song(void)
{
  char b[48];
  VIBE_ACQUIRE();
  int n = SG.n, mode = PUB.pt_mode, cur = PUB.pt_cur, cue = PUB.pt_cue;
  if (u_sg_view == 0) {                                  /* PATTERNS: the pads as they lie */
    for (int k = 0; k < PT_N; k++) {
      int x = 6 + (k % 4) * 118, y = 52 + (k / 4) * 46;
      const of_pat *p = &PT[k];
      int playing = k == cur && mode != PT_FREE;
      vg_round(x, y, 114, 42, 4, !p->used ? 0x0C151B : playing ? TEAL_D : PANEL2);
      if (k == u_psel) { vg_rect(x, y, 114, 2, FOAM); vg_rect(x, y + 40, 114, 2, FOAM); vg_rect(x, y, 2, 42, FOAM); vg_rect(x + 112, y, 2, 42, FOAM); }
      if (k == cue && ((vibe_frames() / (uint64_t)(SR * 0.15f)) & 1)) { vg_rect(x, y, 114, 3, WARN); vg_rect(x, y + 39, 114, 3, WARN); }
      if (u_pt_arm && vibe_frames() < u_pt_arm && ((vibe_frames() / (uint64_t)(SR * 0.3f)) & 1)) { vg_rect(x, y, 114, 3, TEAL); vg_rect(x, y + 39, 114, 3, TEAL); vg_rect(x, y, 3, 42, TEAL); vg_rect(x + 111, y, 3, 42, TEAL); }   /* (SAVE: every pad a place for it) */
      if (p->used) vg_rect(x, y + 4, 4, 34, pt_col(k));    /* (its colour, as its pad) */
      two(b, k + 1);
      vg_text(b, x + 8, y + 4, VG_BOLD, p->used ? (playing ? FOAM : TEXT2) : FAINT, VG_LEFT);
      if (!p->used) continue;
      vg_text(p->sect < SC_COUNT ? SECT_NAME[p->sect] : "LOOP", x + 8, y + 22, VG_SMALL, playing ? FOAM : DIM, VG_LEFT);
      char t[8]; vg_itoa(p->bars ? p->bars : OF_BARS, t); { int q = (int)strlen(t); t[q++] = ' '; t[q++] = 'B'; t[q] = 0; }
      vg_text(t, x + 106, y + 5, VG_SMALL, DIM, VG_RIGHT);
      if (playing) {
        int len = PUB.pt_len ? PUB.pt_len : OF_BARS, st = PUB.step < 0 ? 0 : PUB.step % g_bl;
        vg_rect(x + 4, y + 36, (106 * (PUB.pt_bar * g_bl + st + 1)) / (len * g_bl), 2, FOAM);
      }
    }
    static char k1[8], k2[8], k3[8]; const char *K[4] = { "PATTERN", "BARS", "TEMPO", "" }, *Vv[4] = { k1, "-", "-", "" };
    k1[0] = 'P'; two(k1 + 1, u_psel + 1);
    if (PT[u_psel].used) { vg_itoa(PT[u_psel].bars ? PT[u_psel].bars : OF_BARS, k2); Vv[1] = k2;
      if (PT[u_psel]._r & PT_TEMPO) vg_itoa((int)(PT[u_psel].h.bpm + 0.5f), k3); else { k3[0] = 'S'; k3[1] = 'A'; k3[2] = 'M'; k3[3] = 'E'; k3[4] = 0; }
      Vv[2] = k3; }
    knobs4(K, Vv, 0x7);
    static const char *const F[6] = { "SAVE", "CLEAR", "NEXT", "", "", "" };
    fkeys(F, u_pt_arm && vibe_frames() < u_pt_arm ? 1 : 0);
    return;
  }
  /* SONG: the list, top to bottom */
  { int bars = 0;
    for (int s = 0; s < n; s++) { int p = SG.s[s].pat % PT_N; if (PT[p].used) bars += (PT[p].bars ? PT[p].bars : OF_BARS) * (SG.s[s].reps ? SG.s[s].reps : 1); }
    float sec = sg_secs(-1, 0);
    int k = 0; char t[12];
    vg_itoa(bars, t); for (char *q = t; *q; q++) b[k++] = *q;
    const char *a = " BARS  "; while (*a) b[k++] = *a++;
    int m = (int)(sec / 60.0f), ss = (int)sec - m * 60;
    vg_itoa(m, t); for (char *q = t; *q; q++) b[k++] = *q;
    b[k++] = ':'; b[k++] = (char)('0' + ss / 10); b[k++] = (char)('0' + ss % 10);
    a = SG.loop ? "  LOOP" : "  ONCE"; while (*a) b[k++] = *a++; b[k] = 0;
    vg_text(b, 472, 52, VG_SMALL, DIM, VG_RIGHT); }
  if (!n) {
    vg_text("TAP PADS IN ORDER - OR PUSH", 240, 120, VG_BIG, DIM, VG_CENTER);   /* (PUSH: PATTERNS' pick, a device without pads) */
    vg_text("THAT IS THE CHAIN", 240, 152, VG_BOLD, FAINT, VG_CENTER);
  } else {
    const int rows = 7;
    if (u_slot < u_slot_top) u_slot_top = u_slot;
    if (u_slot >= u_slot_top + rows) u_slot_top = u_slot - rows + 1;
    for (int r = 0; r < rows && u_slot_top + r < n; r++) {
      int s = u_slot_top + r, y = 68 + r * 24;
      const of_slot *sl = &SG.s[s];
      int pk = sl->pat % PT_N, ok = PT[pk].used, now = mode == PT_SONG && s == PUB.sg_slot;
      if (s == u_slot) { vg_rect(6, y - 2, 466, 23, PANEL2); vg_rect(6, y - 2, 3, 23, TEAL); }
      if (now) vg_tri(14, y + 3, 14, y + 15, 22, y + 9, TEAL);
      two(b, s + 1); vg_text(b, 30, y + 1, VG_SMALL, s == u_slot ? TEAL : DIM, VG_LEFT);
      b[0] = 'P'; two(b + 1, pk + 1);
      if (ok) vg_round(60, y + 2, 6, 16, 2, pt_col(pk)); /* (its colour, as its pad) */
      vg_text(b, 70, y, VG_BOLD, !ok ? HOT : now ? FOAM : TEXT2, VG_LEFT);
      vg_text(!ok ? "EMPTY" : PT[pk].sect < SC_COUNT ? SECT_NAME[PT[pk].sect] : "LOOP", 130, y + 1, VG_BOLD, !ok ? HOT : DIM, VG_LEFT);
      int k = 0;
      if (now) { char t[6]; vg_itoa(PUB.sg_rep + 1, t); for (char *q = t; *q; q++) b[k++] = *q; b[k++] = ' '; b[k++] = '/'; b[k++] = ' '; }
      else { b[k++] = 'x'; }
      { char t[6]; vg_itoa(sl->reps ? sl->reps : 1, t); for (char *q = t; *q; q++) b[k++] = *q; } b[k] = 0;
      vg_text(b, 330, y, VG_BOLD, now ? FOAM : TEXT2, VG_LEFT);
      if (ok) { char t[8]; vg_itoa(PT[pk].bars ? PT[pk].bars : OF_BARS, t); { int q = (int)strlen(t); t[q++] = ' '; t[q++] = 'B'; t[q] = 0; } vg_text(t, 464, y + 1, VG_SMALL, DIM, VG_RIGHT); }
    }
    if (n > rows) { int h = 168 * rows / n, y0 = 66 + 168 * u_slot_top / n; vg_rect(476, 66, 2, 168, LINE); vg_rect(476, y0, 2, h, DIM); }
  }
  static char kv[3][8]; const char *K[4] = { "ROW", "PATTERN", "TIMES", "" }, *Vv[4] = { "-", "-", "-", "" };
  if (u_slot < n) {
    int pk = SG.s[u_slot].pat % PT_N;
    vg_itoa(u_slot + 1, kv[0]); Vv[0] = kv[0];
    kv[1][0] = 'P'; two(kv[1] + 1, pk + 1); Vv[1] = kv[1];
    kv[2][0] = 'x'; vg_itoa(SG.s[u_slot].reps ? SG.s[u_slot].reps : 1, kv[2] + 1); Vv[2] = kv[2];
  }
  knobs4(K, Vv, 0x7);
  static const char *const F1[6] = { "PLAY", "DELETE", "LOOP", "", "", "CLEAR" };
  static const char *const F2[6] = { "STOP", "DELETE", "LOOP", "", "", "CLEAR" };
  fkeys(mode == PT_SONG ? F2 : F1, (SG.loop ? 4 : 0) | (mode == PT_SONG ? 1 : 0));
}

#endif
