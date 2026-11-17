/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SONG page (F6) and the SCENE pad mode: patterns caught from the band and chained into a song.
 * The audio flow's part is of_pattern.h; the files are of_session.h's.
 *
 * SONG: the 16 patterns on the left (one per pad), the song's slots on the right. Knob 4 (or DATA inside the tab)
 * picks a slot, knob 1 its pattern, knob 2 how many times it plays, knob 3 the pattern's length in bars. A pad: a
 * saved one, you're in that pattern (from the next bar line); an empty one keeps the band as it is now as that
 * pattern (SHIFT + pad: save over it). F1 INSERT, F2 DELETE (SHIFT + F2 twice: clear the pattern), F3 LOOP, F4 PLAY / STOP SONG,
 * F5 FREE (the composer writes again), F6 KEEP (the band into the next empty pattern, in the sequence, and you're in
 * it) / NEXT (inside a pattern: a copy of it after its slot, to change). What you change in a pattern sticks to it.
 * SCENE pads (SHIFT + pad 4): a saved pad plays its pattern from the next bar line, an empty one saves, hold saves over.
 */
#ifndef OF_SONGUI_H
#define OF_SONGUI_H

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

static void pt_leds(void)
{
  for (int p = 0; p < 16; p++) {
    uint32_t c = 0; float lv = 0.0f;
    if (PUB.pt_cue == p) { c = WARN; lv = (vibe_frames() / (uint64_t)(SR * 0.15f)) & 1 ? 1.0f : 0.25f; }
    else if (PUB.pt_cur == p && PUB.pt_mode != PT_FREE) { c = TEAL; lv = 1.0f; }
    else if (pt_used(p)) {
      int slot_pat = -1;
      if (u_page == PG_SONG && u_slot < sg_n()) { VIBE_ACQUIRE(); slot_pat = SG.s[u_slot].pat; }
      c = slot_pat == p ? FOAM : TEAL; lv = slot_pat == p ? 0.6f : 0.25f;
    }
    vibe_led_pad(p, c, lv);
  }
}

/* ---- the page ------------------------------------------------------------------------------------------------- */
static int slot_pat(int s) { VIBE_ACQUIRE(); return s < SG.n ? SG.s[s].pat : -1; }
static int slot_reps(int s) { VIBE_ACQUIRE(); return s < SG.n ? SG.s[s].reps : 1; }
static const uint8_t PT_LENS[5] = { 1, 2, 4, 8, 16 };

static int song_event(const vibe_event *e)
{
  int n = sg_n();
  if (e->type == VIBE_EV_PAD) {
    int pad = e->id;
    if (pad >= 16) return 1;
    if (!e->down) return 1;
    if (u_shift || !pt_used(pad)) { pt_save(pad); return 1; }    /* an empty pad (or SHIFT): the band as it is now */
    int at = -1; for (int s = 0; s < n; s++) if (slot_pat(s) == pad) { at = s; break; }
    if (PUB.pt_mode == PT_SONG && at >= 0) {             /* the sequence plays: it jumps there and goes on */
      cmd_send(C_PAT, 0, PO_SONG, (uint8_t)at, 0.0f); u_slot = at;
      pt_say("THE SEQUENCE: ON FROM PATTERN ", pad, ""); return 1; }
    cmd_send(C_PAT, 0, PO_CUE, (uint8_t)pad, 0.0f);       /* a saved one: into it (from the next bar line), to hear and change */
    if (at >= 0) u_slot = at;
    pt_say("PATTERN ", pad, u_playing ? " FROM THE NEXT BAR" : "");
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_DATA || e->id == VE_4) { u_slot += d; if (u_slot >= n) u_slot = n - 1; if (u_slot < 0) u_slot = 0; return 1; }   /* (DATA: the SONG lane's tabs) */
    if (u_slot >= n) return 1;
    if (e->id == VE_1) { int p = (slot_pat(u_slot) + d + PT_N) % PT_N; cmd_send(C_PAT, 0, PO_SLOT_PAT, (uint8_t)u_slot, (float)p); }
    else if (e->id == VE_2) { int r = slot_reps(u_slot) + d; cmd_send(C_PAT, 0, PO_SLOT_REPS, (uint8_t)u_slot, (float)(r < 1 ? 1 : r > 64 ? 64 : r)); }
    else if (e->id == VE_3) {
      int p = slot_pat(u_slot); if (p < 0 || !pt_used(p)) return 1;
      int b; { VIBE_ACQUIRE(); b = PT[p].bars; }
      int i = 0; while (i < 4 && PT_LENS[i] < b) i++;
      i += d; if (i < 0) i = 0; if (i > 4) i = 4;
      cmd_send(C_PAT, 0, PO_LEN, (uint8_t)p, (float)PT_LENS[i]);
    }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: {                                          /* INSERT: after the selected slot, its pattern again */
    if (n >= SG_N) { toast("THE SEQUENCE IS FULL (64 SLOTS)"); return 1; }
    int p = n ? slot_pat(u_slot) : (PUB.pt_cur >= 0 ? PUB.pt_cur : 0);
    int at = n ? u_slot + 1 : 0;
    cmd_send(C_PAT, 0, PO_INSERT, (uint8_t)at, (float)p);
    u_slot = at;
    return 1; }
  case VB_F2:
    if (u_shift) {                                       /* SHIFT + F2, twice: the slot's pattern cleared */
      static uint64_t armed; static int armed_p = -1;
      int p = slot_pat(u_slot);
      if (p < 0 || !pt_used(p)) return 1;
      if (armed_p == p && vibe_frames() - armed < (uint64_t)(SR * 2.0f)) { cmd_send(C_PAT, 0, PO_CLEAR, (uint8_t)p, 0.0f); armed_p = -1; pt_say("PATTERN ", p, " CLEARED"); }
      else { armed = vibe_frames(); armed_p = p; pt_say("SHIFT + F2 AGAIN: CLEAR PATTERN ", p, ""); }
      return 1;
    }
    if (n) { cmd_send(C_PAT, 0, PO_DELETE, (uint8_t)u_slot, 0.0f); if (u_slot > 0 && u_slot >= n - 1) u_slot--; }
    return 1;
  case VB_F3: { int lp; { VIBE_ACQUIRE(); lp = SG.loop; } cmd_send(C_PAT, 0, PO_LOOP, 0, lp ? 0.0f : 1.0f); toast(lp ? "LOOP OFF: THE BAND STOPS AT THE END" : "LOOP ON: THE SEQUENCE GOES ROUND"); return 1; }
  case VB_F4:
    if (PUB.pt_mode == PT_SONG) { cmd_send(C_PAT, 0, PO_STOP, 0, 0.0f); toast("SEQUENCE STOPPED: THIS PATTERN LOOPS"); return 1; }
    if (!n) { toast("NO SLOTS YET: F6 KEEPS THE BAND AS A PATTERN"); return 1; }
    cmd_send(C_PAT, 0, PO_SONG, (uint8_t)u_slot, 0.0f);
    if (!u_playing) { u_playing = 1; cmd_send(C_PLAY, 0, 1, 0, 0.0f); }
    toast("THE SEQUENCE PLAYS");
    return 1;
  case VB_F5: cmd_send(C_PAT, 0, PO_FREE, 0, 0.0f); toast("FREE: THE COMPOSER WRITES AGAIN"); return 1;
  case VB_F6: {                                          /* KEEP / NEXT: the band into the first empty pattern, in the sequence, and you're in it */
    if (PUB.pt_mode == PT_SONG) { toast("THE SEQUENCE PLAYS: F4 STOP SEQ, THEN F6 NEXT"); return 1; }   /* (no copy, no hold, by accident) */
    int k = 0; while (k < PT_N && pt_used(k)) k++;
    if (k >= PT_N) { toast("ALL 16 PATTERNS ARE TAKEN (SHIFT + PAD: SAVE OVER)"); return 1; }
    int cur = PUB.pt_mode != PT_FREE ? PUB.pt_cur : -1, at = n ? u_slot + 1 : 0;
    if (cur >= 0) {                                      /* NEXT: right after the slot of the pattern you're in */
      int s = -1;
      if (u_slot < n && slot_pat(u_slot) == cur) s = u_slot;
      else for (int i = 0; i < n && s < 0; i++) if (slot_pat(i) == cur) s = i;
      at = s >= 0 ? s + 1 : n;
    }
    if (n >= SG_N) at = 255;
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.smp[l] < SM_MAX) sm_pinned[PUB.smp[l]] = 1;
    cmd_send(C_PAT, 0, PO_KEEP, (uint8_t)k, (float)at);
    if (at != 255) u_slot = at;
    if (cur >= 0) { static char t[40]; char a[3], c[3]; two(a, k + 1); two(c, cur + 1);
      int q = 0; const char *w = "PATTERN "; while (*w) t[q++] = *w++; t[q++] = a[0]; t[q++] = a[1];
      w = ": A COPY OF "; while (*w) t[q++] = *w++; t[q++] = c[0]; t[q++] = c[1]; w = ", CHANGE IT"; while (*w) t[q++] = *w++; t[q] = 0;
      toast(t); }
    else pt_say("PATTERN ", k, " KEPT: IT LOOPS, CHANGES STICK");
    return 1; }
  case VB_ENTER: case VB_DATA_PUSH: {
    int p = slot_pat(u_slot);
    if (p < 0 || !pt_used(p)) return 1;
    cmd_send(C_PAT, 0, PO_CUE, (uint8_t)p, 0.0f);
    pt_say("PATTERN ", p, u_playing ? " FROM THE NEXT BAR" : "");
    return 1; }
  default: return 0;
  }
}

static void two(char *b, int v) { b[0] = (char)('0' + v / 10 % 10); b[1] = (char)('0' + v % 10); b[2] = 0; }

static void draw_song(void)
{
  char b[48];
  VIBE_ACQUIRE();
  int n = SG.n, mode = PUB.pt_mode, cur = PUB.pt_cur, cue = PUB.pt_cue;
  vg_text("SEQUENCE", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  /* the state, beside the title */
  {
    int k = 0; const char *a;
    if (mode == PT_SONG) { a = "PLAYS  SLOT "; while (*a) b[k++] = *a++; two(b + k, PUB.sg_slot + 1); k += 2; }
    else if (mode == PT_HOLD && cur >= 0) { a = "PATTERN "; while (*a) b[k++] = *a++; two(b + k, cur + 1); k += 2; a = " LOOPS"; while (*a) b[k++] = *a++; }
    else { a = "FREE: THE COMPOSER WRITES"; while (*a) b[k++] = *a++; }
    b[k] = 0;
    vg_text(b, 66, 32, VG_SMALL, mode == PT_FREE ? DIM : TEAL, VG_LEFT);
  }
  /* the song's length */
  {
    int bars = 0;
    for (int s = 0; s < n; s++) { int p = SG.s[s].pat % PT_N; if (PT[p].used) bars += (PT[p].bars ? PT[p].bars : OF_BARS) * (SG.s[s].reps ? SG.s[s].reps : 1); }
    float sec = PUB.bpm > 0.0f ? bars * 4.0f * 60.0f / PUB.bpm : 0.0f;
    int k = 0; char t[12];
    vg_itoa(bars, t); for (char *q = t; *q; q++) b[k++] = *q;
    const char *a = " BARS  "; while (*a) b[k++] = *a++;
    int m = (int)(sec / 60.0f), ss = (int)sec - m * 60;
    vg_itoa(m, t); for (char *q = t; *q; q++) b[k++] = *q;
    b[k++] = ':'; b[k++] = (char)('0' + ss / 10); b[k++] = (char)('0' + ss % 10);
    a = SG.loop ? "  LOOP" : "  ONCE"; while (*a) b[k++] = *a++;
    b[k] = 0;
    vg_text(b, 472, 32, VG_SMALL, DIM, VG_RIGHT);
  }
  /* the patterns, as the pads lie */
  int sp = u_slot < n ? SG.s[u_slot].pat : -1;
  of_text_sdk("PATTERNS", 8, 47, VG_SMALL, FAINT, VG_LEFT);
  for (int k = 0; k < PT_N; k++) {
    int x = 8 + (k % 4) * 57, y = 62 + (k / 4) * 42;
    const of_pat *p = &PT[k];
    int playing = k == cur && mode != PT_FREE;
    uint32_t bg = !p->used ? 0x0C151B : playing ? TEAL_D : PANEL2;
    vg_round(x, y, 53, 38, 4, bg);
    if (k == sp && p->used) { vg_rect(x, y, 53, 1, FOAM); vg_rect(x, y + 37, 53, 1, FOAM); vg_rect(x, y, 1, 38, FOAM); vg_rect(x + 52, y, 1, 38, FOAM); }
    if (k == cue && ((vibe_frames() / (uint64_t)(SR * 0.15f)) & 1)) { vg_rect(x, y, 53, 2, WARN); vg_rect(x, y + 36, 53, 2, WARN); }
    two(b, k + 1);
    vg_text(b, x + 5, y + 3, VG_BOLD, p->used ? (playing ? FOAM : TEXT2) : FAINT, VG_LEFT);
    if (!p->used) { vg_text("+", x + 46, y + 3, VG_SMALL, FAINT, VG_RIGHT); continue; }
    char t[8]; vg_itoa(p->bars ? p->bars : OF_BARS, t);
    int w = vg_text(t, x + 48, y + 4, VG_SMALL, DIM, VG_RIGHT); (void)w;
    vg_text(p->sect < SC_COUNT ? SECT_NAME[p->sect] : "LOOP", x + 5, y + 21, VG_SMALL, playing ? FOAM : DIM, VG_LEFT);
    if (playing) {                                       /* how far this pass is */
      int len = PUB.pt_len ? PUB.pt_len : OF_BARS;
      int st = PUB.step < 0 ? 0 : PUB.step % OF_STEPS;
      vg_rect(x + 3, y + 33, (47 * (PUB.pt_bar * OF_STEPS + st + 1)) / (len * OF_STEPS), 2, FOAM);
    }
  }
  /* the slots */
  vg_rect(240, 46, 1, 186, LINE);
  of_text_sdk("SLOT", 250, 47, VG_SMALL, FAINT, VG_LEFT);
  of_text_sdk("PATTERN", 290, 47, VG_SMALL, FAINT, VG_LEFT);
  of_text_sdk("TIMES", 382, 47, VG_SMALL, FAINT, VG_LEFT);
  of_text_sdk("BARS", 470, 47, VG_SMALL, FAINT, VG_RIGHT);
  if (!n) {
    vg_text("NO SLOTS YET", 356, 110, VG_BOLD, DIM, VG_CENTER);
    of_text_fit("F6 KEEP: THE BAND AS IT PLAYS", 358, 134, VG_SMALL, FAINT, VG_CENTER, 228);
    of_text_fit("NOW BECOMES PATTERN 1", 358, 150, VG_SMALL, FAINT, VG_CENTER, 228);
    of_text_fit("THEN F6 NEXT: A COPY TO CHANGE", 358, 174, VG_SMALL, FAINT, VG_CENTER, 228);
    of_text_fit("F4: PLAY THEM ONE AFTER ANOTHER", 358, 190, VG_SMALL, FAINT, VG_CENTER, 228);
  } else {
    const int rows = 8;
    if (u_slot < u_slot_top) u_slot_top = u_slot;
    if (u_slot >= u_slot_top + rows) u_slot_top = u_slot - rows + 1;
    for (int r = 0; r < rows && u_slot_top + r < n; r++) {
      int s = u_slot_top + r, y = 64 + r * 21;
      const of_slot *sl = &SG.s[s];
      int pk = sl->pat % PT_N, ok = PT[pk].used;
      int now = mode == PT_SONG && s == PUB.sg_slot;
      if (s == u_slot) { vg_rect(244, y - 2, 232, 20, PANEL2); vg_rect(244, y - 2, 3, 20, TEAL); }
      if (now) vg_tri(250, y + 2, 250, y + 12, 257, y + 7, TEAL);
      two(b, s + 1); vg_text(b, 262, y, VG_SMALL, s == u_slot ? TEAL : DIM, VG_LEFT);
      b[0] = 'P'; two(b + 1, pk + 1);
      vg_text(b, 290, y, VG_BOLD, !ok ? HOT : now ? FOAM : TEXT2, VG_LEFT);
      vg_text(!ok ? "EMPTY" : PT[pk].sect < SC_COUNT ? SECT_NAME[PT[pk].sect] : "LOOP", 324, y + 1, VG_SMALL, !ok ? HOT : DIM, VG_LEFT);
      int k = 0;
      if (now) { char t[6]; vg_itoa(PUB.sg_rep + 1, t); for (char *q = t; *q; q++) b[k++] = *q; b[k++] = '/'; }
      else b[k++] = 'x';
      { char t[6]; vg_itoa(sl->reps ? sl->reps : 1, t); for (char *q = t; *q; q++) b[k++] = *q; }
      b[k] = 0;
      vg_text(b, 382, y, VG_BOLD, now ? FOAM : TEXT2, VG_LEFT);
      if (ok) { char t[6]; vg_itoa(PT[pk].bars ? PT[pk].bars : OF_BARS, t); vg_text(t, 470, y, VG_SMALL, DIM, VG_RIGHT); }
    }
    if (n > rows) {                                      /* where the view is in a long song */
      int h = 168 * rows / n, y0 = 62 + 168 * u_slot_top / n;
      vg_rect(477, 62, 2, 168, LINE); vg_rect(477, y0, 2, h, DIM);
    }
  }
  /* the knobs, the keys */
  const char *K[4] = { "PATTERN", "TIMES", "BARS", "SLOT" }, *Vv[4] = { "-", "-", "-", "-" };
  static char ks[8]; if (n) { ks[0] = 0; vg_itoa(u_slot + 1, ks); Vv[3] = ks; }
  static char kv[3][8];
  if (u_slot < n) {
    int pk = SG.s[u_slot].pat % PT_N;
    kv[0][0] = 'P'; two(kv[0] + 1, pk + 1); Vv[0] = kv[0];
    kv[1][0] = 'x'; vg_itoa(SG.s[u_slot].reps ? SG.s[u_slot].reps : 1, kv[1] + 1); Vv[1] = kv[1];
    if (PT[pk].used) { vg_itoa(PT[pk].bars ? PT[pk].bars : OF_BARS, kv[2]); Vv[2] = kv[2]; }
  }
  knobs4(K, Vv, 0xF);
  static const char *const F1[6] = { "INSERT", "DELETE", "LOOP", "PLAY SEQ", "FREE", "KEEP" };
  static const char *const F3[6] = { "INSERT", "DELETE", "LOOP", "PLAY SEQ", "FREE", "NEXT" };
  static const char *const F2[6] = { "INSERT", "DELETE", "LOOP", "STOP SEQ", "FREE", "" };
  fkeys(mode == PT_SONG ? F2 : mode == PT_HOLD && cur >= 0 ? F3 : F1, (SG.loop ? 4 : 0) | (mode == PT_SONG ? 8 : 0) | (mode == PT_FREE ? 16 : 0));
}

#endif
