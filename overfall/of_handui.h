/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the HAND PLAY page (GROOVE lane > F2 HAND PLAY): what the band does when you play a layer yourself, on the keys, the
 * pads or from MIDI. The control flow is HS's one writer (the audio flow reads it, overfall.c); saved as "hand".
 */
#ifndef OF_HANDUI_H
#define OF_HANDUI_H

enum { HP_REST, HP_BACK, HP_FADE, HP_DRUMS, HP_ROOM, HP_MIDI, HP_COUNT };
static int hp_sel;
static const uint8_t HP_RESTS[6] = { 0, 1, 2, 4, 8, 16 };

static void hs_save(void)
{
  of_handset c;
  c.rest = HS.rest; c.back = HS.back; c.fade = HS.fade; c.drums = HS.drums; c.room = HS.room; c.midi = HS.midi;
  vibe_store_write("hand", &c, sizeof c);
}

static void hs_load(void)
{
  of_handset c;
  if (vibe_store_read("hand", &c, sizeof c) != (int)sizeof c) return;
  int ok = 0; for (int i = 0; i < 6; i++) if (HP_RESTS[i] == c.rest) ok = 1;
  HS.rest = ok ? c.rest : 2; HS.back = c.back % 3; HS.fade = c.fade & 1; HS.drums = c.drums & 1; HS.room = c.room % 3; HS.midi = c.midi & 1;
}

static int hp_rest_index(void) { for (int i = 0; i < 6; i++) if (HP_RESTS[i] == HS.rest) return i; return 2; }

/* d: -1 / +1; wrap: round past the ends (a push) */
static void hp_change(int r, int d, int wrap)
{
  int v, n;
  switch (r) {
  case HP_REST: v = hp_rest_index(); n = 6; break;
  case HP_BACK: v = HS.back; n = 3; break;
  case HP_FADE: v = HS.fade; n = 2; break;
  case HP_DRUMS: v = HS.drums; n = 2; break;
  case HP_ROOM: v = HS.room; n = 3; break;
  default: v = HS.midi; n = 2; break;
  }
  v += d;
  if (wrap) v = (v + n) % n; else { if (v < 0) v = 0; if (v >= n) v = n - 1; }
  switch (r) {
  case HP_REST: HS.rest = HP_RESTS[v]; break;
  case HP_BACK: HS.back = (uint8_t)v; break;
  case HP_FADE: HS.fade = (uint8_t)v; break;
  case HP_DRUMS: HS.drums = (uint8_t)v; break;
  case HP_ROOM: HS.room = (uint8_t)v; break;
  default: HS.midi = (uint8_t)v; break;
  }
  hs_save();
}

static int hand_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    if (!d) return 1;
    if (e->id == VE_DATA) { hp_sel += wl(d); if (hp_sel < 0) hp_sel = 0; if (hp_sel >= HP_COUNT) hp_sel = HP_COUNT - 1; return 1; }
    if (e->id == VE_1) { hp_change(hp_sel, d, 0); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH)) { hp_change(hp_sel, 1, 1); return 1; }
  return 0;
}

static const char *const HP_LABEL[HP_COUNT] = { "THE PART RESTS FOR", "AND COMES BACK AT", "COMING BACK", "PADS ON DRUMS", "THE OTHER MELODIES", "NOTES FROM MIDI / DAW" };

static const char *hp_hint(int r)
{
  switch (r) {
  case HP_REST: return HS.rest ? "AFTER YOUR LAST NOTE: THE REST OF THAT BAR, THEN THESE BARS" : "YOUR NOTES PLAY ON TOP OF THE TRACK'S PART";
  case HP_BACK: return "WAIT FOR THE MUSIC TO TURN A CORNER BEFORE THE PART RETURNS";
  case HP_FADE: return "THE PART'S FIRST BAR BACK GROWS FROM SOFT TO FULL";
  case HP_DRUMS: return HS.drums ? "FINGER DRUMMING OVER THE BEAT: THE PATTERN KEEPS GOING" : "PLAYING THE PADS ON A DRUM TRACK RESTS ITS PATTERN";
  case HP_ROOM: return "WHILE YOU PLAY: THE LEAD, PLUCK AND YOUR TRACK'S ROLE MAKE ROOM";
  default: return HS.midi ? "ONLY THE KEYS AND PADS TAKE A TRACK OVER" : "A KEYBOARD OR THE DAW TAKES A TRACK OVER LIKE THE KEYS";
  }
}

static void hp_value(int r, char *o)
{
  int n = 0; o[0] = 0;
  switch (r) {
  case HP_REST:
    if (!HS.rest) { md_cpy(o, "NOTHING: IT PLAYS ALONG"); break; }
    vg_itoa(HS.rest, o); n = (int)strlen(o); md_cpy(o + n, HS.rest == 1 ? " BAR" : " BARS");
    break;
  case HP_BACK: { static const char *const B[3] = { "THE NEXT BAR LINE", "THE NEXT 4-BAR LINE", "THE NEXT SECTION / PATTERN" }; md_cpy(o, B[HS.back % 3]); break; }
  case HP_FADE: md_cpy(o, HS.fade ? "FADING IN OVER A BAR" : "AT ONCE"); break;
  case HP_DRUMS: md_cpy(o, HS.drums ? "PLAY ALONG WITH THE BEAT" : "TAKE THE BEAT OVER"); break;
  case HP_ROOM: { static const char *const R[3] = { "PLAY ON", "PLAY SOFTER", "REST" }; md_cpy(o, R[HS.room % 3]); break; }
  default: md_cpy(o, HS.midi ? "PLAY ALONG" : "TAKE OVER, AS THE KEYS"); break;
  }
}

static void draw_hand(void)
{
  vg_text("HAND PLAY", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  of_text_fit("DATA: WALK  KNOB 1 OR DATA PUSH: CHANGE", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 448 - vg_text_width("HAND PLAY", VG_BOLD));
  const int rh = 24, y0 = 52;
  vg_rect(4, y0 - 2, 472, HP_COUNT * rh + 4, PANEL);
  char v[48];
  for (int r = 0; r < HP_COUNT; r++) {
    int y = y0 + r * rh, sel = r == hp_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    vg_text(HP_LABEL[r], 24, y + 4, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT);
    hp_value(r, v);
    vg_text(v, 466, y + 4, OF_SEL(VG_BOLD, sel), sel ? TEAL : FOAM, VG_RIGHT);
  }
  vg_text(hp_hint(hp_sel), 240, y0 + HP_COUNT * rh + 10, VG_SMALL, DIM, VG_CENTER);
  /* the layers now: which are played by hand, how many bars before their part returns */
  vg_rect(0, 238, 480, 42, PANEL);
  vg_text("BY HAND NOW", 10, 242, VG_SMALL, DIM, VG_LEFT);
  int x = 10, any = 0;
  for (int i = 0; i < OF_LAYERS; i++) {
    if (!PUB.role[i] || !PUB.hand[i]) continue;
    char b[24]; int n = 0;
    for (const char *q = lane_rname(i); *q && n < 10; q++) b[n++] = *q;
    b[n++] = ' '; vg_itoa(PUB.hand[i], b + n);
    if (x > 400) break;
    x += vg_text(b, x, 257, VG_BOLD, ROLE_COLOUR[PUB.role[i] % R_COUNT], VG_LEFT) + 14;
    any = 1;
  }
  if (!any) vg_text("NONE: THE BAND PLAYS EVERY PART", 10, 257, VG_BOLD, FAINT, VG_LEFT);
  { static const char *const F[6] = { "CHANGE", 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F1 as a push, F6 as RETURN) */
}

#endif
