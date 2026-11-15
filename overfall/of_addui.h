/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – ADD (F1): a new layer of any kind in the first free slot. DATA picks the kind, DATA push (or ENTER) takes
 * it. A played role gets a sound that suits it and a part the composer writes to the chords there are; YOUR OWN SYNTH
 * an INIT sound and an empty part (to design on SOUND, to play and record on SEQ); the rest open their own pages.
 */
#ifndef OF_ADDUI_H
#define OF_ADDUI_H

enum { AK_ROLE, AK_DESIGN, AK_SAMPLE, AK_TAKE, AK_INPUT };
typedef struct { const char *name, *what; uint8_t kind, role; } of_addrow;
static const of_addrow ADDROW[] = {
  { "DRUMS",           "A BEAT: KICK, SNARE, HATS",                          AK_ROLE, R_DRUMS },
  { "BASS",            "THE LOW END, ON THE CHORDS",                          AK_ROLE, R_BASS },
  { "CHORDS",          "THE HARMONY, IN RHYTHM",                              AK_ROLE, R_CHORDS },
  { "PAD",             "LONG CHORDS UNDERNEATH",                              AK_ROLE, R_PAD },
  { "LEAD",            "A MELODY ON TOP",                                     AK_ROLE, R_LEAD },
  { "PLUCK",           "SHORT NOTES, AN ARPEGGIO FEEL",                       AK_ROLE, R_PLUCK },
  { "PERCUSSION",      "SHAKERS, RIMS, CONGAS AROUND THE BEAT",               AK_ROLE, R_PERC },
  { "TEXTURE",         "AIR AND MOVEMENT IN THE BACK",                        AK_ROLE, R_TEXTURE },
  { "YOUR OWN SYNTH",  "AN INIT SOUND, NO NOTES: DESIGN IT, PLAY IT",         AK_DESIGN, R_LEAD },
  { "A SAMPLE",        "FROM A CARD OR A STICK: LOOP, HIT, KIT, SLICES",      AK_SAMPLE, 0 },
  { "A TAKE",          "SING OR PLAY INTO IN 1 / IN 2: NOTES OR AUDIO",       AK_TAKE, 0 },
  { "THE LIVE INPUT",  "WHAT COMES IN, AS A LAYER WITH ITS PEDALS",           AK_INPUT, 0 },
};
#define N_ADDROW (int)(sizeof ADDROW / sizeof ADDROW[0])
static int ad_sel;

static int ad_free_slot(void) { for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) return i; return -1; }

static void ad_ok(void)
{
  const of_addrow *a = &ADDROW[ad_sel];
  if (a->kind == AK_SAMPLE) { sb_open(); u_page = PG_SAMPLES; return; }
  if (a->kind == AK_TAKE) { c_open(); u_page = PG_CATCH; return; }
  if (a->kind == AK_INPUT) { live_open(); u_bt = -1; u_page = PG_LIVE; return; }
  int slot = ad_free_slot();
  if (slot < 0) { toast("ALL 16 LAYERS ARE IN USE"); return; }
  cmd_send(C_LAYER_ADD, (uint8_t)slot, a->role, a->kind == AK_DESIGN ? 1 : 0, 0.0f);
  u_sel = slot;
  if (a->kind == AK_DESIGN) { pg_row = 0; u_page = PG_SOUND; toast("YOUR OWN SYNTH: TURN, PLAY, F5 SAVES"); }
  else { u_page = PG_MAIN; toast("A NEW LAYER"); }
}

static int add_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { ad_sel += e->value > 0 ? 1 : -1; if (ad_sel < 0) ad_sel = 0; if (ad_sel >= N_ADDROW) ad_sel = N_ADDROW - 1; }
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_ENTER)) { ad_ok(); return 1; }
  return 0;
}

static void draw_add(void)
{
  vg_text("ADD A LAYER", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  int used = 0; for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) used++;
  { char b[24]; vg_itoa(used, b); int n = (int)strlen(b); const char *q = " OF 16 IN USE"; while (*q) b[n++] = *q++; b[n] = 0;
    vg_text(b, 472, 31, VG_SMALL, used >= OF_LAYERS ? HOT : DIM, VG_RIGHT); }
  const int rows = 9, rh = 22, y0 = 48;
  static int top;
  if (ad_sel < top) top = ad_sel;
  if (ad_sel >= top + rows) top = ad_sel - rows + 1;
  vg_rect(4, y0 - 2, 472, rows * rh + 4, PANEL);
  for (int r = 0; r < rows && top + r < N_ADDROW; r++) {
    int i = top + r, y = y0 + r * rh, sel = i == ad_sel;
    const of_addrow *a = &ADDROW[i];
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    uint32_t c = a->kind == AK_ROLE ? ROLE_COLOUR[a->role % R_COUNT] : a->kind == AK_DESIGN ? WARN : TEAL;
    vg_rect(16, y + 6, 8, 8, c);
    vg_text(a->name, 32, y + 3, VG_MED, sel ? FOAM : TEXT2, VG_LEFT);
    vg_text(a->what, 470, y + 5, VG_SMALL, sel ? TEXT2 : DIM, VG_RIGHT);
    if (i == 8 || i == 9) vg_rect(10, y - 1, 460, 1, LINE);              /* (the groups) */
  }
  if (N_ADDROW > rows) { int h = rows * rh * rows / N_ADDROW, y = y0 + rows * rh * top / N_ADDROW; vg_rect(477, y0, 2, rows * rh, LINE); vg_rect(477, y, 2, h, DIM); }
  vg_rect(0, 254, 480, 26, PANEL);
  vg_text("DATA: CHOOSE   PUSH: OK   RETURN: BACK", 240, 260, VG_SMALL, DIM, VG_CENTER);
  for (int i = 0; i < 6; i++) vg_round(i * 80 + 3, 287, 74, 28, 4, PANEL2);
}

#endif
