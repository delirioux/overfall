/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – ADD (F1): a new layer of any kind in the first free slot. First the ready-made ones (a sound and a way of
 * playing: a string bed, reeltape flutes, an arpeggio ...), then the eight roles, your own synth, a sample, a take, the input. DATA picks the kind, DATA push takes
 * it; F1-F5 go to a group (again: its next), F6 BACK. A played role gets a sound that suits it and a part the composer writes to the chords there are; YOUR OWN SYNTH
 * an INIT sound and an empty part (to design on SOUND, to play and record on SEQ); the rest open their own pages.
 */
#ifndef OF_ADDUI_H
#define OF_ADDUI_H

enum { AK_ROLE, AK_DESIGN, AK_SAMPLE, AK_TAKE, AK_INPUT, AK_READY, AK_HEAD, AK_SLICES };   /* (HEAD: a group's name, not picked) */
typedef struct { const char *name, *what; uint8_t kind, role; const char *sound; uint8_t style; } of_addrow;
static const of_addrow ADDROW[] = {   /* (22 Nov: by group, from the bottom up – each group its role first, the composer's sound) */
  { "PERCUSSION", 0, AK_HEAD, 0, 0, 0 },
  { "DRUMS",           "A BEAT: KICK, SNARE, HATS",                          AK_ROLE, R_DRUMS, 0, 0 },
  { "PERCUSSION",      "SHAKERS, RIMS, CONGAS AROUND THE BEAT",               AK_ROLE, R_PERC, 0, 0 },
  { "SHAKERS & RIMS",  "LIGHT PERCUSSION AROUND THE BEAT",                    AK_READY, R_PERC, "TIGHT KIT", AS_BUSY },
  { "CONGAS",          "A TUMBAO: MUTED, SLAPPED, THE LOW ONE OPEN",          AK_READY, R_PERC, "TIGHT KIT", AS_CONGAS },
  { "CLAVES",          "THE CLAVE OVER TWO BARS",                             AK_READY, R_PERC, "TIGHT KIT", AS_CLAVES },
  { "COWBELL",         "ON THE BEAT, THE ANDS AS IT GETS BUSY",               AK_READY, R_PERC, "TIGHT KIT", AS_COWBELL },
  { "TAMBOURINE",      "SHAKEN SIXTEENTHS, HIT ON THE BACKBEAT",              AK_READY, R_PERC, "TIGHT KIT", AS_TAMB },
  { "TOMS",            "LOW, MID AND HIGH: A TOM GROOVE",                     AK_READY, R_PERC, "TIGHT KIT", AS_TOMS },
  { "BASS", 0, AK_HEAD, 0, 0, 0 },
  { "BASS",            "THE LOW END, ON THE CHORDS",                          AK_ROLE, R_BASS, 0, 0 },
  { "SUB BASS",        "LOW AND FEW NOTES",                                   AK_READY, R_BASS, "SUB BASS", AS_SPARSE },
  { "BUSY BASS",       "A MOVING BASS LINE",                                  AK_READY, R_BASS, "ROUND BASS", AS_BUSY },
  { "HARMONY", 0, AK_HEAD, 0, 0, 0 },
  { "CHORDS",          "THE HARMONY, IN RHYTHM",                              AK_ROLE, R_CHORDS, 0, 0 },
  { "PAD",             "LONG CHORDS UNDERNEATH",                              AK_ROLE, R_PAD, 0, 0 },
  { "STRING BED",      "TAPE VIOLINS, LONG CHORDS",                      AK_READY, R_PAD, "REEL STRINGS", AS_SPARSE },
  { "ORGAN",           "CHORDS IN RHYTHM",                                    AK_READY, R_CHORDS, "ORGAN", AS_AUTO },
  { "KEYS",            "ELECTRIC KEYS, COMPING",                              AK_READY, R_CHORDS, "E PIANO", AS_AUTO },
  { "BRASS STABS",     "SHORT HITS ON THE CHORDS",                            AK_READY, R_CHORDS, "REEL BRASS", AS_SPARSE },
  { "GATED PAD",       "A PAD CHOPPED BY THE TRANCE GATE",                    AK_READY, R_PAD, "SWEEP PAD", AS_GATE },
  { "REELTAPE CHOIR",  "AAH ON THE CHORDS",                                   AK_READY, R_PAD, "REEL CHOIR", AS_SPARSE },
  { "REELTAPE FLUTES", "THE TAPE FLUTES, SOFT CHORDS",                        AK_READY, R_PAD, "REEL FLUTE", AS_AUTO },
  { "MELODY", 0, AK_HEAD, 0, 0, 0 },
  { "LEAD",            "A MELODY ON TOP",                                     AK_ROLE, R_LEAD, 0, 0 },
  { "PLUCK",           "SHORT NOTES, AN ARPEGGIO FEEL",                       AK_ROLE, R_PLUCK, 0, 0 },
  { "MARIMBA",         "WOODEN BARS, A RUNNING FIGURE",                       AK_READY, R_PLUCK, "MARIMBA", AS_AUTO },
  { "PIZZICATO",       "PLUCKED STRINGS, LIGHT",                              AK_READY, R_PLUCK, "NYLON", AS_SPARSE },
  { "ARPEGGIO",        "THE CHORDS UP AND DOWN IN 16THS",                     AK_READY, R_PLUCK, "HARP", AS_ARP },
  { "FLUTE MELODY",    "A TUNE ON A FLUTE",                                   AK_READY, R_LEAD, "FLUTE", AS_AUTO },
  { "BELL MELODY",     "A TUNE ON BELLS, ON TOP",                             AK_READY, R_LEAD, "BELLS", AS_AUTO },
  { "ANSWER",          "IT LISTENS TO THE TRACK YOU'RE ON AND PLAYS BACK",    AK_READY, R_LEAD, "SOFT LEAD", AS_ANSWER },
  { "ATMOSPHERE", 0, AK_HEAD, 0, 0, 0 },
  { "SFX",             "AIR, MOVEMENT AND EFFECTS IN THE BACK",               AK_ROLE, R_TEXTURE, 0, 0 },
  { "DRONE",           "A SLOW BED THAT HARDLY MOVES",                        AK_READY, R_TEXTURE, "DRIFT", AS_SPARSE },
  { "CHOIR CLOUD",     "GRAINS OF VOICES, FLOATING",                          AK_READY, R_TEXTURE, "CLOUD PAD", AS_SPARSE },
  { "RAIN",            "RAIN ON THE ROOF: AMOUNT, DEPTH, BRIGHT",             AK_READY, R_TEXTURE, "RAIN", AS_SPARSE },
  { "WATERFALL",       "FALLING WATER, CHURNING ON ITS OWN",                  AK_READY, R_TEXTURE, "WATERFALL", AS_SPARSE },
  { "DROPLETS",        "DRIPS IN A CAVE, ON THE KEY'S PITCH",                 AK_READY, R_TEXTURE, "DROPLETS", AS_SPARSE },
  { "ROLLING THUNDER", "A STORM: A ROLL NOW, THEN NOW AND THEN",               AK_READY, R_TEXTURE, "ROLLING THUNDER", AS_SPARSE },
  { "YOUR OWN", 0, AK_HEAD, 0, 0, 0 },
  { "YOUR OWN SYNTH",  "AN INIT SOUND, NO NOTES: DESIGN IT, PLAY IT",         AK_DESIGN, R_LEAD, 0, 0 },
  { "A SAMPLE",        "EMPTY: REC RECORDS, SHIFT + F1 LOADS A WAV",           AK_SAMPLE, 0, 0, 0 },
  { "SLICES",          "REC A LOOP, OKAY CUTS IT: THE PADS PLAY THE PIECES",  AK_SLICES, 0, 0, 0 },
  { "A TAKE",          "SING OR PLAY: AUDIO INTO NOTES",       AK_TAKE, 0, 0, 0 },
  { "INPUT",           "WHAT COMES IN, AS A TRACK WITH ITS PEDALS (TWO AT MOST)", AK_INPUT, 0, 0, 0 },
};
#define N_ADDROW (int)(sizeof ADDROW / sizeof ADDROW[0])
static int ad_sel = 1;                    /* (0: the first group's name) */

static int ad_free_slot(void) { for (int i = 0; i < OF_LAYERS; i++) if (!PUB.role[i]) return i; return -1; }

static char ad_msg[48];
static const char *ad_answer_msg(void) { return ad_msg; }
static void ad_ok(void)
{
  const of_addrow *a = &ADDROW[ad_sel];
  if (a->kind == AK_HEAD) return;
  if (a->kind == AK_SAMPLE) { sample_lane_add(); return; }
  if (a->kind == AK_SLICES) { int l = sample_lane_add(); if (l >= 0) { u_slices[l] = 1; toast("SLICES: REC A LOOP, OKAY CUTS IT"); } return; }   /* (25 Nov: a lane to REC into; a card's samples: SAMPLES) */
  if (a->kind == AK_TAKE) { lane_rec(-1); return; }   /* (records at once: REC again stops) */
  if (a->kind == AK_INPUT) { int sl = in_add(); if (sl >= 0) { u_sel = sl; u_song = 0; u_page = PG_LAYER; toast(LV.on ? "INPUT 2 ON IN 2: KNOB 1 PICKS THE JACK" : "INPUT 1 ON IN 1: KNOB 1 PICKS THE JACK"); } return; }   /* (two at most) */
  int slot = ad_free_slot();
  if (slot < 0) { toast("ALL 16 TRACKS ARE IN USE"); return; }
  int pr = -1, from = u_sel, src = 255;
  if (a->style == AS_ANSWER && a->kind == AK_READY) {   /* ANSWER: a melodic lane to listen to – the one picked, else the first */
    #define AD_MEL(l) (((PUB.role[l] >= R_BASS && PUB.role[l] <= R_PLUCK) || PUB.role[l] == R_TAKE) && PUB.comp[l] != LC_ANSWER)   /* (a TAKE of notes too) */
    if (from >= 0 && from < OF_LAYERS && AD_MEL(from)) src = from;
    else for (int l = 0; l < OF_LAYERS && src == 255; l++) if (AD_MEL(l)) src = l;
    if (src == 255) { toast("NOTHING TO ANSWER YET: ADD A TRACK TO PLAY FIRST"); return; }
  }
  if (a->sound) for (int i = 0; i < N_PRESET; i++) if (strcmp(PRESET[i].name, a->sound) == 0) { pr = i; break; }
  cmd_send(C_LAYER_ADD, (uint8_t)slot, a->role, a->kind == AK_DESIGN ? AS_INIT : a->style, (float)(pr + 1));
  u_lboard_n[slot] = 0; memset(u_lboard[slot], 0, sizeof u_lboard[slot]); tape_ui_new(slot); u_mute[slot] = 0; u_solo[slot] = 0;   /* (this flow's copies: a new lane's, not the slot's last) */
  u_sel = slot; u_song = 0;                              /* (the new lane picked – not the GROOVE, if that was) */
  if (a->style == AS_ANSWER && a->kind == AK_READY) {   /* it listens to the layer you were on – and the keys stay there */
    cmd_send(C_ANSWER, (uint8_t)slot, 0, 0, (float)src);
    cmd_send(C_ANSWER, (uint8_t)slot, 1, 0, (float)AM2_CONTINUE);   /* (the lane's own line: it goes on with it, every 2 bars – WHAT YOU PLAY on knob 1: IN TURN) */
    cmd_send(C_ANSWER, (uint8_t)slot, 2, 0, 1.0f);
    u_sel = src; u_peek = slot; u_peek_sel = src;       /* (the keys play what it answers; HOME shows the new lane too) */
    u_padmode = PM_PLAY;                                 /* (the pads play the call, band running or not) */
    char *t = ad_msg; int n = 0;
    for (const char *q = "TRACK "; *q; q++) t[n++] = *q;
    t[n++] = (char)('0' + (slot + 1) / 10); t[n++] = (char)('0' + (slot + 1) % 10);
    for (const char *q = " ANSWERS "; *q; q++) t[n++] = *q;
    for (const char *q = lane_rname(src); *q; q++) t[n++] = *q;
    t[n] = 0;
  }
  if (a->kind == AK_DESIGN) { pg_row = 0; u_page = PG_SOUND; toast("YOUR OWN SYNTH: TURN, PLAY, F5 SAVES"); }
  else { u_page = PG_MAIN; toast(a->style == AS_ANSWER ? ad_answer_msg() : PUB.style1 == 254 && (a->role == R_CHORDS || a->role == R_PAD) ? "A LIT PAD: THE CHORD - KNOB 4: THE NEXT" : PUB.style1 == 254 ? "EMPTY: PLAY IT, OR GENERATE (F4 ON HOME)" : a->kind == AK_READY ? "IT PLAYS ALONG" : "A NEW TRACK"); }
}

/* the F keys (27 Dec): F1 PERC, F2 BASS, F3 HARMONY, F4 MELODY, F5 MORE (ATMOSPHERE and YOUR OWN) go to their group's
   first, again: its next, round; F6 BACK. Key k's rows: from its group's name to the next key's group's name. */
static int ad_head(int n) { for (int i = 0; i < N_ADDROW; i++) if (ADDROW[i].kind == AK_HEAD && !n--) return i; return N_ADDROW; }
static int ad_key(int i) { for (int k = 4; k >= 0; k--) if (i > ad_head(k)) return k; return 0; }   /* (the group's key) */
static void ad_fkey(int k)
{
  int a = ad_head(k) + 1, b = k < 4 ? ad_head(k + 1) : N_ADDROW, i = ad_sel;
  if (ad_key(ad_sel) != k) i = a;
  else { i++; while (i < b && ADDROW[i].kind == AK_HEAD) i++; if (i >= b) i = a; }
  ad_sel = i;
}

static int add_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) { int d = wl(e->value > 0 ? 1 : -1), k = ad_sel + d;
      while (k >= 0 && k < N_ADDROW && ADDROW[k].kind == AK_HEAD) k += d > 0 ? 1 : -1;   /* (over a group's name) */
      if (k >= 0 && k < N_ADDROW) ad_sel = k; }
    return 1;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH)) { ad_ok(); return 1; }
  if (e->type == VIBE_EV_BUTTON && e->down && !u_shift && e->id >= VB_F1 && e->id <= VB_F5) { ad_fkey(e->id - VB_F1); return 1; }
  if (e->type == VIBE_EV_BUTTON && e->down && !u_shift && e->id == VB_F6) { u_page = PG_MAIN; return 1; }   /* BACK (as RETURN) */
  return 0;
}

static void draw_add(void)
{
  vg_text("ADD A TRACK", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  int used = 0; for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) used++;
  { char b[24]; vg_itoa(used, b); int n = (int)strlen(b); const char *q = " OF 16 IN USE"; while (*q) b[n++] = *q++; b[n] = 0;
    vg_text(b, 472, 31, VG_SMALL, used >= OF_LAYERS ? HOT : DIM, VG_RIGHT); }
  const int rows = 9, rh = 22, y0 = 48;
  static int top;
  if (ad_sel - 1 < top) top = ad_sel - 1 < 0 ? 0 : ad_sel - 1;   /* (a group's name in view above its first) */
  if (ad_sel >= top + rows) top = ad_sel - rows + 1;
  vg_rect(4, y0 - 2, 472, rows * rh + 4, PANEL);
  for (int r = 0; r < rows && top + r < N_ADDROW; r++) {
    int i = top + r, y = y0 + r * rh, sel = i == ad_sel;
    tz_add(4, y, 472, rh, TZ_ADD, i);                   /* (TOUCH) */
    const of_addrow *a = &ADDROW[i];
    if (a->kind == AK_HEAD) { if (i) vg_rect(10, y + 1, 460, 1, LINE); vg_text(a->name, 16, y + 6, VG_SMALL, TEAL, VG_LEFT); continue; }   /* a group */
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    uint32_t c = a->kind == AK_ROLE || a->kind == AK_READY ? ROLE_COLOUR[a->role % R_COUNT] : a->kind == AK_DESIGN ? WARN : TEAL;
    vg_rect(16, y + 6, 8, 8, c);
    int nx = 32 + vg_text(a->name, 32, y + 3, OF_SEL(VG_MED, sel), sel ? FOAM : TEXT2, VG_LEFT) + 10;
    of_text_fit(a->what, 470, y + 5, VG_SMALL, sel ? TEXT2 : DIM, VG_RIGHT, 470 - nx);
  }
  if (N_ADDROW > rows) { int h = rows * rh * rows / N_ADDROW, y = y0 + rows * rh * top / N_ADDROW; vg_rect(477, y0, 2, rows * rh, LINE); vg_rect(477, y, 2, h, DIM); }
  vg_rect(0, 254, 480, 26, PANEL);
  vg_text("DATA OR F1-F5: CHOOSE   PUSH: OK   F6: BACK", 240, 260, VG_SMALL, DIM, VG_CENTER);
  static const char *const F[6] = { "PERC", "BASS", "HARMONY", "MELODY", "MORE", "BACK" };
  fkeys(F, 1 << ad_key(ad_sel));
}

#endif
