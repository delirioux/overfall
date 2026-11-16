/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the CHORDS page (SHIFT + F5, MENU > NOW PLAYING > CHORDS): the chord progression by hand. A chord per bar,
 * within the key (I-VII: the scale gives each its kind), 4, 8 or 16 bars. Once you change it it is yours (LOCK lit): the
 * composer no longer writes new ones, a song form plays it in every section, the layers follow from the next bar.
 *
 *   DATA / KNOB 1  the bar / its chord        PADS 1-7  the chord I-VII into the bar, and on to the next
 *   KNOB 2 BARS (4 / 8 / 16)   KNOB 3 SEVENTHS   KNOB 4 the slot for SAVE / LOAD
 *   F1 LOCK (yours / the composer's)  F2 SAVE  F3 LOAD  F4 COPY (bars 1-4 over the rest)  F5 NEW (an idea)  F6 back
 */
#ifndef OF_CHORDUI_H
#define OF_CHORDUI_H

#define PBK_N 16
static void chord_name(int deg, int seventh, char *out);
typedef struct { uint8_t used, len, sev, _r; uint8_t prog[OF_MAXBARS]; char name[12]; } of_progbank;
static of_progbank PBK[PBK_N];
static int ch_bar, ch_slot;

static void pbk_load(void) { if (vibe_store_read("progs", PBK, sizeof PBK) != (int)sizeof PBK) memset(PBK, 0, sizeof PBK); }
static void pbk_save(void) { vibe_store_write("progs", PBK, sizeof PBK); }

static const char *const ROMAN[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };

static void ch_send(int op, int bar, float v) { cmd_send(C_PROG, 0, (uint8_t)op, (uint8_t)bar, v); }

static void ch_set(int bar, int deg)
{
  ch_send(PO2_SET, bar, (float)deg);
  PUB.prog[bar % OF_MAXBARS] = (uint8_t)deg; PUB.puser = 1;     /* (shown at once; the audio flow says the same soon) */
}

static int chords_event(const vibe_event *e)
{
  int L = PUB.plen == 8 || PUB.plen == 16 ? PUB.plen : 4;
  if (ch_bar >= L) ch_bar = L - 1;
  if (e->type == VIBE_EV_PAD) {
    if (!e->down) return 1;
    if (e->id < 7) { ch_set(ch_bar, e->id); ch_bar = (ch_bar + 1) % L; }   /* I-VII into the bar, on to the next */
    return 1;
  }
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    /* (DATA turns the SONG lane's tabs) knob 1 the bar, 2 its chord, 3 how many bars, 4 sevenths; SHIFT + 4 the bank's slot */
    if (e->id == VE_1 || e->id == VE_DATA) { ch_bar += d; if (ch_bar < 0) ch_bar = 0; if (ch_bar >= L) ch_bar = L - 1; return 1; }
    if (e->id == VE_2) { ch_set(ch_bar, (PUB.prog[ch_bar] + 7 + d) % 7); return 1; }
    if (e->id == VE_3) { int nl = d > 0 ? (L == 4 ? 8 : 16) : (L == 16 ? 8 : 4); if (nl != L) ch_send(PO2_LEN, 0, (float)nl); return 1; }
    if (e->id == VE_4 && u_shift) { ch_slot = (ch_slot + PBK_N + d) % PBK_N; return 1; }
    if (e->id == VE_4) { ch_send(PO2_SEV, 0, d > 0 ? 1.0f : 0.0f); return 1; }
    return 0;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  switch (e->id) {
  case VB_F1: ch_send(PO2_LOCK, 0, PUB.puser ? 0.0f : 1.0f); toast(PUB.puser ? "THE COMPOSER'S CHORDS AGAIN" : "YOUR CHORDS: NOTHING REWRITES THEM"); return 1;
  case VB_F2: {
    of_progbank *b = &PBK[ch_slot];
    b->len = (uint8_t)L; b->sev = PUB.seventh; for (int k = 0; k < OF_MAXBARS; k++) b->prog[k] = PUB.prog[k];
    if (!b->used) { const char *a = "PROG"; int n = 0; while (*a) b->name[n++] = *a++; b->name[n++] = (char)('0' + (ch_slot + 1) / 10); b->name[n++] = (char)('0' + (ch_slot + 1) % 10); b->name[n] = 0; }
    b->used = 1; pbk_save();
    toast("SAVED"); return 1; }
  case VB_F3: {
    const of_progbank *b = &PBK[ch_slot];
    if (!b->used) { toast("NOTHING IN THIS SLOT"); return 1; }
    if (b->len != L) ch_send(PO2_LEN, 0, (float)b->len);
    for (int k = 0; k < b->len && k < OF_MAXBARS; k++) ch_set(k, b->prog[k] % 7);
    ch_send(PO2_SEV, 0, b->sev ? 1.0f : 0.0f);
    toast("LOADED: THE LAYERS FOLLOW FROM THE NEXT BAR"); return 1; }
  case VB_F4: if (L > 4) { ch_send(PO2_COPY, 0, 0.0f); toast("BARS 1-4 OVER THE REST"); } return 1;
  case VB_F5: ch_send(PO2_NEW, 0, 0.0f); toast("A NEW PROGRESSION"); return 1;
  case VB_F6: if (ch_from_menu) u_page = PG_MENU; else go_home(); return 1;
  default: return 0;
  }
}

static void draw_chords(void)
{
  int L = PUB.plen == 8 || PUB.plen == 16 ? PUB.plen : 4;
  if (ch_bar >= L) ch_bar = L - 1;
  int tx = 12 + vg_text("CHORDS", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  { char k[24]; int n = 0; const char *q = NOTE_NAME[PUB.root % 12]; while (*q) k[n++] = *q++; k[n++] = ' ';
    for (q = SCALE_NAME[PUB.scale % S_COUNT]; *q && n < 20; q++) k[n++] = *q; k[n] = 0;
    tx += vg_text(k, tx, 31, VG_SMALL, TEAL, VG_LEFT) + 12; }
  of_text_fit(PUB.puser ? "YOURS: NOTHING REWRITES THEM" : "THE COMPOSER'S: TURN ONE TO MAKE THEM YOURS", 472, 31, VG_SMALL, PUB.puser ? WARN : DIM, VG_RIGHT, 472 - tx);
  /* the bars: four a row */
  int rows = L / 4, ch = rows == 1 ? 120 : rows == 2 ? 86 : 44;
  int now = PUB.step >= 0 ? (PUB.step / OF_STEPS) % L : -1;
  for (int b = 0; b < L; b++) {
    int x = 6 + (b % 4) * 117, y = 50 + (b / 4) * (ch + 4), w = 113;
    int sel = b == ch_bar, play = b == now;
    vg_round(x, y, w, ch, 5, play ? TEAL_D : sel ? PANEL2 : PANEL);
    if (sel) { vg_rect(x, y, w, 2, FOAM); vg_rect(x, y + ch - 2, w, 2, FOAM); }
    char t[16]; vg_itoa(b + 1, t);
    vg_text(t, x + 6, y + 4, VG_SMALL, sel ? FOAM : DIM, VG_LEFT);
    int deg = PUB.prog[b] % 7;
    chord_name(deg, PUB.seventh, t);
    if (ch >= 80) {
      vg_text(t, x + w / 2, y + ch / 2 - 16, VG_BIG, play || sel ? FOAM : TEXT2, VG_CENTER);
      vg_text(ROMAN[deg], x + w / 2, y + ch / 2 + 12, VG_BOLD, sel ? TEAL : DIM, VG_CENTER);
    } else {
      vg_text(t, x + w / 2, y + 14, VG_MED, play || sel ? FOAM : TEXT2, VG_CENTER);
      vg_text(ROMAN[deg], x + w - 6, y + 4, VG_SMALL, sel ? TEAL : DIM, VG_RIGHT);
    }
  }
  /* the knobs, the keys */
  static char kv[4][20];
  { chord_name(PUB.prog[ch_bar] % 7, PUB.seventh, kv[0]); int n = (int)strlen(kv[0]); kv[0][n++] = ' '; const char *q = ROMAN[PUB.prog[ch_bar] % 7]; while (*q) kv[0][n++] = *q++; kv[0][n] = 0; }
  vg_itoa(L, kv[1]);
  { const char *q = PUB.seventh ? "ON" : "OFF"; int n = 0; while (*q) kv[2][n++] = *q++; kv[2][n] = 0; }
  { const of_progbank *b = &PBK[ch_slot]; if (b->used) { int n = 0; for (const char *q = b->name; *q && n < 12; q++) kv[3][n++] = *q; kv[3][n] = 0; } else { kv[3][0] = 'S'; kv[3][1] = 'L'; kv[3][2] = 'O'; kv[3][3] = 'T'; kv[3][4] = ' '; vg_itoa(ch_slot + 1, kv[3] + 5); } }
  static char bb[8]; vg_itoa(ch_bar + 1, bb); { int n = (int)strlen(bb); bb[n++] = '/'; vg_itoa(L, bb + n); }
  const char *K[4] = { "BAR", "CHORD (PADS 1-7)", "BARS", u_shift ? "SAVE / LOAD SLOT" : "SEVENTHS" };
  const char *Vv[4] = { bb, kv[0], kv[1], u_shift ? kv[3] : kv[2] };
  knobs4(K, Vv, 0xF);
  static const char *const F[6] = { "LOCK", "SAVE", "LOAD", "COPY 1-4", "NEW", "BACK" };
  fkeys(F, PUB.puser ? 1 : 0);
}

static void ch_leds(void)
{
  int deg = PUB.prog[ch_bar % OF_MAXBARS] % 7;
  for (int p = 0; p < 16; p++) vibe_led_pad(p, p < 7 ? (p == deg ? FOAM : TEAL) : 0, p < 7 ? (p == deg ? 1.0f : 0.3f) : 0.0f);
}

#endif
