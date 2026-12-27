/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the MENU page: the starting groove's settings first, then the system: hardware, CPU, memory, licence and
 * credits. DATA walks the list, knob 1 changes the value in the frame, a push runs an action. Settings are saved on the
 * device ("settings") and used by every new groove.
 */
#ifndef OF_MENU_H
#define OF_MENU_H

enum { MI_HEAD, MI_VALUE, MI_ACTION, MI_INFO, MI_TEXT };
static void wz_open(void);   /* NEW SONG (of_wizui.h) */
enum { M_XSTART, M_H_START, M_STARTPG, M_NEWSONG, M_TMIN, M_TMAX, M_KEY, M_MOOD, M_SFORM, M_SCALES, M_AUTOSTART, M_NEW, M_EMPTY, M_DEMO, M_H_NOW, M_COMPOSER, M_TEMPO, M_SWING, M_FORM, M_SECTION, M_KEYCHG, M_CHORDS, M_HAND, M_REC, M_H_SES, M_SAVE, M_LOAD, M_EXPORT, M_IMPORT, M_H_CONN, M_MIDI, M_LEARN, M_CLKIN, M_PEDAL, M_PHONES, M_CUE, M_LIBRARY, M_H_SXP, M_SX0, M_SX1, M_SX2, M_SX3, M_SX4, M_SX5, M_SX6, M_SX7, M_SX8, M_SX9, M_SX10, M_SX11, M_SX12, M_SX13, M_SX14, M_SX15, M_SX16, M_SX17, M_SX18, M_SX19, M_SX20, M_SX21, M_H_MET, M_MPRE, M_MREC, M_MRUN, M_MVOL, M_H_SYS, M_THEME, M_WHEEL, M_TOAST, M_XMAS, M_JINGLE, M_RESUME, M_XWAV, M_XIMP, M_CREDITS, M_COUNT };
static const uint8_t MENU_KIND[M_COUNT] = {
  MI_HEAD, MI_HEAD, MI_ACTION, MI_ACTION, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_ACTION, MI_ACTION, MI_ACTION, MI_HEAD, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_ACTION, MI_VALUE, MI_ACTION, MI_ACTION, MI_ACTION, MI_HEAD, MI_ACTION, MI_ACTION, MI_ACTION, MI_ACTION, MI_HEAD, MI_ACTION, MI_ACTION, MI_ACTION, MI_ACTION, MI_VALUE, MI_VALUE, MI_ACTION, MI_HEAD, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_HEAD, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_HEAD, MI_VALUE, MI_VALUE, MI_VALUE, MI_VALUE, MI_ACTION, MI_VALUE, MI_HEAD, MI_HEAD, MI_HEAD,
};
static const char *const MENU_LABEL[M_COUNT] = {
  "THE START PAGE", "NEW GROOVES", "THE START PAGE", "GENERATE A GROOVE STEP BY STEP", "NEW: TEMPO FROM", "NEW: TEMPO UP TO", "NEW: KEY", "NEW: MOOD", "NEW: FORM", "NEW: SCALES", "NEW: AT START", "COMPOSE A GROOVE", "COMPOSE START CLEAN", "PLAY THE DEMO", "NOW PLAYING", "COMPOSER", "TEMPO", "SWING", "FORM", "SECTION", "KEY CHANGE", "CHORDS", "HAND PLAY", "REC (NOTES INTO A PART)", "SESSIONS", "SAVE TO", "LOAD", "EXPORT (GROOVE FILE, MIX, STEMS)", "LOAD A GROOVE", "CONNECTIONS", "MIDI, CLOCK & CV", "MIDI LEARN", "CLK IN", "PEDAL", "HEADPHONES", "CUE (SHIFT + DATA PUSH)", "FIRMWARE LIBRARY", "SAMPLE PADS", "SPEED x0.5", "SPEED x0.75", "SPEED x1.5", "SPEED x2", "HALF AS LONG", "TWICE AS LONG", "FREEZE", "TO THE BAR", "REVERSE", "REVERSE + CRUSH", "REVERSE + STRETCH", "PING-PONG", "STUTTER", "TAPE STOP", "SCRATCH", "GRAIN CLOUD", "ROBOT (PADS 2)", "RADIO (PADS 2)", "OCTAVE (PADS 2)", "CHOP (PADS 2)", "FORMANT BIGGER (PADS 2)", "FORMANT SMALLER (PADS 2)", "METRONOME", "BEFORE PLAY", "BEFORE REC", "WHILE IT RUNS", "VOLUME", "SYSTEM", "THEME", "DATA IN LISTS", "MESSAGES", "HOLIDAY", "PLAY THE HOLIDAY TUNE", "AT POWER-ON", "EXPORT", "IMPORT", "ABOUT",
};
/* ABOUT (MENU > ABOUT): what this is and how it runs now, then who made what */
enum { AB_VERSION, AB_DEVICE, AB_AUDIO, AB_LOAD, AB_VOICES, AB_MEM, AB_SAMPLES, AB_LICENSE, AB_N };
static const char *const AB_NAME[AB_N] = { "VERSION", "DEVICE", "AUDIO", "LOAD", "VOICES", "MEMORY", "SAMPLES", "LICENCE" };
extern unsigned char __heap_base;
static void about_value(int k, char *out)
{
  char b[16]; out[0] = 0;
  switch (k) {
  case AB_DEVICE: { vibe_device_info d; vibe_device(&d); int n = 0; for (int k = 0; k < 31 && d.name[k]; k++) out[n++] = d.name[k]; if (!n) { const char *s = "VIBE FM"; while (*s) out[n++] = *s++; } out[n] = 0; break; }
  case AB_AUDIO: { vg_itoa((int)SR, out); int n = (int)strlen(out); const char *s = " Hz, 2 flows"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_LOAD: { vg_itoa((int)(PUB.load * 100.0f + 0.5f), out); int n = (int)strlen(out); const char *s = " % of budget (estimate)"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_VOICES: { vg_itoa(PUB.voices, out); int n = (int)strlen(out); const char *s = " of 64 synth, 16 drum"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_MEM: {
    float mb = (float)(uintptr_t)&__heap_base / (1024.0f * 1024.0f);   /* (all of it: Overfall allocates nothing, the build lays out every byte) */
    vg_ftoa(mb, 1, b); int n = 0; for (const char *p = b; *p; p++) out[n++] = *p;
    const char *s = " MB in use, of 64"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_SAMPLES: {
    vg_itoa((int)sm_n, out); int n = (int)strlen(out);
    const char *s = " loaded, "; while (*s) out[n++] = *s++;
    vg_ftoa(sm_top * 2.0f / 1048576.0f, 1, b); for (const char *p = b; *p; p++) out[n++] = *p;
    s = " of 16 MB"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_VERSION: { const char *s = "1.2.21"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case AB_LICENSE: { const char *s = "GPL-3.0-only"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  default: break;
  }
  (void)b;
}

/* the credits, on ABOUT after the device's lines */
static const char *const CREDIT_LINE[][2] = {
  { "OVERFALL", "by delirioux" },
  { "BUILT WITH", "the VIBE FM SDK by Sven Trogus (zvenson), Apache-2.0" },
  { "SPECIAL THANKS", "zvenson, for running thefirmwarehub.com and the challenge" },
  { "PITCH TRACKING", "YIN (de Cheveigne and Kawahara, 2002)" },
  { "KEY FINDING", "the Krumhansl-Kessler key profiles" },
  { "JINGLE BELLS", "James Lord Pierpont, 1857 (public domain)" },
  { "AULD LANG SYNE", "traditional Scottish (public domain)" },
  { "FREE SOFTWARE", "GPL-3.0-only: the source is yours to read" },
};

static void me_save(void) { of_metro c; c.pre = ME.pre; c.run = ME.run; c.vol = ME.vol; me_gain(); vibe_store_write("metro", &c, sizeof c); }
static int m_sel = M_MIDI, m_top;
static int sp_sel, sp_from_menu;          /* (of_startui.h) the start page's choice; opened from the MENU */
static int m_save_slot = 1, m_load_slot = 1, m_confirm = -1;   /* the slots in the frame; m_confirm: the row waiting for a second push */

static void settings_save(void)
{
  of_settings st;
  st.tempo_min = SET.tempo_min; st.tempo_max = SET.tempo_max; st.key = SET.key; st.mood = SET.mood;
  st.form = SET.form; st.keychg = SET.keychg; st.all_scales = SET.all_scales; st.autostart = SET.autostart;
  vibe_store_write("settings", &st, sizeof st);
}

/* gone since 22 Nov (GENERATE and EVOLVE on HOME; a groove is a loop, a song your patterns): never shown, never picked */
static int m_gone(int i) { return (i >= M_H_START && i <= M_REC) || i == M_COMPOSER || i == M_FORM || i == M_SECTION || i == M_KEYCHG || i == M_SFORM || i == M_SAVE || i == M_LOAD || i == M_H_SES || i == M_EXPORT || i == M_IMPORT; }   /* (SAVE TO / LOAD: every groove keeps itself now, LOAD A GROOVE lists them) */
static int menu_selectable(int i) { return MENU_KIND[i] != MI_HEAD && !m_gone(i); }

/* the menu is a page of sections (m_sec < 0), each section a page of its own (m_sec = its heading's row) */
static int m_sec = -1, m_hsel = 0;      /* the section open; the one picked in the list (its heading's row) */
static int sec_end(int h) { int i = h + 1; while (i < M_COUNT && MENU_KIND[i] != MI_HEAD) i++; return i; }
static const char *sec_what(int h)
{
  switch (h) {
  case M_XSTART: return "NEW, GENERATE, STEP BY STEP, COMPOSE, LOAD";
  case M_H_START: return "STEP BY STEP, AN EMPTY ONE, ROLLED WITH THE NEW: SETTINGS, THE DEMO";
  case M_H_NOW: return "TEMPO, SWING, CHORDS, HAND PLAY, REC";
  case M_H_SES: return "SAVE, LOAD, EXPORT, GROOVE FILES";
  case M_H_CONN: return "MIDI, CLK IN, PEDAL, HEADPHONES, CUE, LIBRARY";
  case M_H_SXP: return "EVERY SAMPLE PAD'S EFFECT: HOW FAST, HOW LONG, HOW MUCH";
  case M_H_MET: return "THE CLICK: BEFORE PLAY, BEFORE REC, WHILE IT RUNS";
  case M_H_SYS: return "THEME, DATA IN LISTS, MESSAGES, HOLIDAY, AT POWER-ON";
  case M_XWAV: return "THE WHOLE GROOVE AS ONE STUDIO WAV: PUSH AND LET IT PLAY";
  case M_XIMP: return "A WAV AS A TRACK, OR AN .OVERFALL GROOVE";
  case M_CREDITS: return "THE VERSION, THE DEVICE NOW, WHO MADE WHAT";
  default: return "";
  }
}
static void sec_open(int h)
{
  if (h == M_CREDITS) { u_page = PG_CREDITS; return; }
  if (h == M_XSTART) { sp_from_menu = 1; sp_sel = 0; u_page = PG_START; return; }   /* THE START PAGE (25 Nov: NEW GROOVES, NOW PLAYING gone) */
  if (h == M_XIMP) { sb_open_import(); u_page = PG_SAMPLES; return; }   /* IMPORT: a WAV from the media as an audio lane */
  if (h == M_XWAV) { u_page = PG_EXPORT; xu_wav(); return; }   /* EXPORT: one push, no choices (of_exportui.h) */
  m_sec = h; m_sel = h + 1; m_top = h; m_confirm = -1;
  while (m_sel < M_COUNT - 1 && MENU_KIND[m_sel] != MI_HEAD && m_gone(m_sel)) m_sel++;   /* (a gone row first: the next one) */
}

static void menu_change(int i, float t)
{
  if (i >= M_SX0 && i <= M_SX21) { sxp_set(i - M_SX0, u_sxp[i - M_SX0] + (t > 0 ? 1 : t < 0 ? -1 : 0)); return; }   /* SAMPLE PADS: all sample lanes */
  int d = t > 0 ? 1 : (t < 0 ? -1 : 0);
  if (!d) return;
  switch (i) {
  case M_TMIN: { int v = SET.tempo_min + d; if (v < 40) v = 40; if (v > SET.tempo_max) v = SET.tempo_max; SET.tempo_min = v; settings_save(); break; }
  case M_TMAX: { int v = SET.tempo_max + d; if (v > 240) v = 240; if (v < SET.tempo_min) v = SET.tempo_min; SET.tempo_max = v; settings_save(); break; }
  case M_KEY:  { int v = SET.key + d; if (v < -1) v = 11; if (v > 11) v = -1; SET.key = v; settings_save(); break; }
  case M_MOOD: { int v = SET.mood + d; if (v < -1) v = 1; if (v > 1) v = -1; SET.mood = v; settings_save(); break; }
  case M_SFORM: { int v = SET.form + d; if (v < 0) v = 0; if (v >= FORM_CUSTOM) v = FORM_CUSTOM - 1; SET.form = v; settings_save(); break; }
  case M_SCALES: SET.all_scales = d > 0; settings_save(); break;
  case M_AUTOSTART: SET.autostart = d > 0; settings_save(); break;
  case M_FORM: { int top = PUB.own_n ? FORM_CUSTOM : FORM_CUSTOM - 1; int v = PUB.form + d; if (v < 0) v = 0; if (v > top) v = top; if (v == FORM_AUTO) v = d > 0 ? FORM_POP : FORM_LOOP; cmd_send(C_FORM, 0, (uint8_t)v, 0, 0.0f); PUB.form = (uint8_t)v; break; }
  case M_KEYCHG: SET.keychg = d > 0; settings_save(); cmd_send(C_KEYCHG, 0, (uint8_t)SET.keychg, 0, 0.0f); break;
  case M_PHONES: PH_PRIVATE = !PH_PRIVATE; { uint8_t v = PH_PRIVATE; vibe_store_write("phones", &v, 1); } break;
  case M_CUE:
    u_cue_en = !u_cue_en; { uint8_t v = (uint8_t)u_cue_en; vibe_store_write("cue", &v, 1); }
    if (!u_cue_en) for (int l = 0; l < OF_LAYERS; l++) if (PUB.cue[l]) cmd_send(C_CUE, (uint8_t)l, 0, 0, 0.0f);   /* off: nothing cued */
    break;
  case M_SAVE: { int v = m_save_slot + (d > 0 ? 1 : -1); if (v < 1) v = 1; if (v > SS_XSLOT - 1) v = SS_XSLOT - 1; m_save_slot = v; m_confirm = -1; break; }
  case M_LOAD: { int v = m_load_slot + (d > 0 ? 1 : -1); if (v < -1) v = -1;   /* (-1: THE DEMO, always there, first) */ if (v > SS_XSLOT) v = SS_XSLOT; m_load_slot = v; m_confirm = -1; break; }
  case M_RESUME: {                                       /* (27 Nov: the start page's choices in its order, then THE LAST SESSION, THE DEMO) */
    static const uint8_t O[] = { PW_ASK, PW_HAND, PW_GIG, PW_RANDOM, PW_COMPOSE, PW_NEWSONG, PW_LAST, PW_DEMO, PW_SONG, PW_TUNE };
    const int n = (int)sizeof O; int k = 0; for (int i = 0; i < n; i++) if (O[i] == pw_mode) k = i;
    k = (k + d % n + n) % n; pw_mode = O[k]; pw_save(); break; }   /* (START CLEAN: the empty groove, as PLAY FREELY's) */
  case M_THEME: u_theme = (u_theme + d + N_THEME) % N_THEME; theme_save(); break;
  case M_XMAS: xmas_set((u_xmas + (d > 0 ? 1 : HO_N - 1)) % HO_N); break;
  case M_MPRE: case M_MRUN: { int v = (i == M_MPRE ? ME.pre : ME.run) + (d > 0 ? 1 : -1); v = v < 0 ? 0 : v > 2 ? 2 : v; if (i == M_MPRE) ME.pre = (uint8_t)v; else ME.run = (uint8_t)v; me_save(); break; }
  case M_MREC: rp_change(RP_COUNT, d > 0 ? 1 : -1, 0); break;   /* (REC SET's COUNT-IN, the same) */
  case M_MVOL: { int v = ME.vol + d * 10; ME.vol = (uint8_t)(v < 10 ? 10 : v > 200 ? 200 : v); me_save(); break; }
  case M_WHEEL: u_wflip = !u_wflip; vibe_store_write("wheel", &u_wflip, 1); break;
  case M_TOAST: { int v = (int)u_toast_s + (d > 0 ? 1 : -1); if (v < 0) v = 0; if (v >= TS_N) v = TS_N - 1; u_toast_s = (uint8_t)v;
    vibe_store_write("toast", &u_toast_s, 1); toast("A MESSAGE STAYS THIS LONG"); break; }
  case M_COMPOSER: { int v = (PUB.composer + d + CM_COUNT) % CM_COUNT; cmd_send(C_COMPOSER, 0, (uint8_t)v, 0, 0.0f); PUB.composer = (uint8_t)v;
    toast(v == CM_EVOLVES ? "THE COMPOSER EVOLVES THE GROOVE" : v == CM_SONG ? "THE SECTIONS ONLY: THE PARTS STAY" : v == CM_HOLDS ? "THE COMPOSER HOLDS: NOTHING CHANGES BY ITSELF" : "THE COMPOSER IS OFF: ONLY WHAT YOU PLAY, AND A WRITE YOU ASK FOR"); break; }
  case M_TEMPO: user_tempo(bpm_step(d)); break;
  case M_SWING: cmd_send(C_SWING, 0, 0, 0, vd_clamp(PUB.swing + d * 0.01f, 0.0f, 1.0f)); break;
  default: break;
  }
}

/* an empty band in the key, the scale, the tempo and the chords that play now: yours to build up with ADD */
static void empty_groove(void);
/* MANUAL: an empty band, and what you ADD starts empty too (its sound, its way of playing; WRITE when you want notes) */
static void by_hand(void)
{
  empty_groove();
  cmd_send(C_BYHAND, 0, 0, 0, 0.0f);                    /* (after the empty groove: the ring keeps the order) */
  u_padmode = PM_PLAY;                                   /* the pads play the lane (and stay so when the band runs) */
  toast("AN EMPTY GROOVE: ADD A TRACK (F1), PLAY IT OR GENERATE (F4)");
}
/* LOAD A GROOVE's saved slots: filled (this build's), and their key and tempo */
static int sf_slot_ok(int slot) { if (!ss_info_ok) ss_info_load(); return ss_info[slot].ok == 1 && slot != SS_XSLOT && (slot || !gs_hostkept()); }   /* (0: THE LAST SESSION from before the grooves; a DAW's is back already) */
static const char *sf_slot_name(int slot, const char *dflt) { return ss_info[slot].name[0] ? ss_info[slot].name : dflt; }
static void sf_slot_info(int slot, char *o)
{
  const of_ssinfo *f = &ss_info[slot]; char b[8]; int n = 0;
  for (const char *p = NOTE_NAME[f->root % 12]; *p; p++) o[n++] = *p;
  o[n++] = ' ';
  for (const char *p = SCALE_NAME[f->scale % S_COUNT]; *p && n < 20; p++) o[n++] = *p;
  o[n++] = ' '; o[n++] = ' ';
  vg_itoa((int)(f->bpm + 0.5f), b); for (const char *p = b; *p; p++) o[n++] = *p;
  for (const char *p = " BPM"; *p; p++) o[n++] = *p;
  o[n] = 0;
}
/* LOAD A GROOVE: its screen (THE DEMO, the saved slots, the song files) */
static void gig_open(void)
{
  sb_open_songs(); u_page = PG_SAMPLES;
}

static void empty_groove(void)
{
  ss_cur = -1; gs_from_x = 0; gs_demo = 0; ui_groove_clean();                       /* (a new groove: its own place at its first save) */
  of_tmpl t; memset(&t, 0, sizeof t);
  t.style = ST_SURPRISE; t.key = (int8_t)(PUB.root % 12); t.scale = PUB.scale; t.bpm = PUB.bpm > 20.0f ? PUB.bpm : 120.0f;
  t.plen = 4; for (int i = 0; i < 4; i++) t.prog[i] = PUB.prog[i] % 7;
  t.meter = PUB.mt;                                       /* (the METER stays) */
  t.energy = t.density = t.complexity = t.bright = 0.5f;
  memcpy((void *)&TPL, &t, sizeof t);
  VIBE_RELEASE();
  uint64_t f = vibe_frames();
  cmd_send(C_TMPL, 0, (uint8_t)(f >> 3), (uint8_t)(f >> 11), 0.0f);
  cmd_send(C_FREE, 0, 1, 0, 0.0f);                       /* (28 Nov: an empty groove is FREE – KEY's F1 turns it off) */
  u_sel = 0; u_song = 1;                                 /* the GROOVE lane picked */
  go_home();
}

static void new_go(int a) { (void)a; new_groove(); }
static void empty_go(int a) { empty_groove(); if (a) { cmd_send(C_COMPOSER, 0, CM_EVOLVES, 0, 0.0f); PUB.composer = CM_EVOLVES; } }
static void new_groove(void)
{
  if (gs_hold(new_go, 0)) return;                        /* (the groove now saved first) */
  ss_cur = -1; gs_from_x = 0; gs_demo = 0; ui_groove_clean();
  uint64_t f = vibe_frames();
  cmd_send(C_NEW, 0, (uint8_t)(f >> 3), (uint8_t)(f >> 11), 0.0f);
  toast("A NEW GROOVE");
}

static int menu_event(const vibe_event *e)
{
  if (m_sec < 0) {                                       /* the list of sections */
    if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA) {
      int d = wl(e->value > 0 ? 1 : -1), i = m_hsel;
      do { i += d; } while (i >= 0 && i < M_COUNT && (MENU_KIND[i] != MI_HEAD || m_gone(i)));   /* (a gone group: skipped) */
      if (i >= 0 && i < M_COUNT) m_hsel = i;
      return 1;
    }
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_F1)) { sec_open(m_hsel); return 1; }
    return e->type == VIBE_EV_ENCODER;
  }
  if (m_edit && e->type == VIBE_EV_ENCODER && e->id == VE_DATA) { if (e->value) menu_change(m_sel, e->value > 0 ? 1.0f : -1.0f); return 1; }   /* in the value: DATA changes it */
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_F1)) {
    if (m_edit) { m_edit = 0; if (m_sel != M_SAVE && m_sel != M_LOAD) return 1; }   /* done (SAVE / LOAD: the slot picked, now do it) */
    else if (MENU_KIND[m_sel] == MI_VALUE) { m_edit = 1; return 1; }              /* a push goes into a value */
    else if ((m_sel == M_SAVE || m_sel == M_LOAD) && m_confirm != m_sel) { m_edit = 1; return 1; }   /* first the slot */
  }
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA) {
      int a = wl(u_accel(e->value)), d = a > 0 ? 1 : -1, end = sec_end(m_sec);
      for (int r = a > 0 ? a : -a; r > 0; r--) {
        int i = m_sel;
        do { i += d; } while (i > m_sec && i < end && !menu_selectable(i));
        if (i > m_sec && i < end) m_sel = i; else break;
      }
      m_confirm = -1;
      return 1;
    }
    if (e->id == VE_1) { menu_change(m_sel, e->value); return 1; }
    return 0;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_DATA_PUSH || e->id == VB_F1)) {
    if (!ss_info_ok) ss_info_load();
    if (m_sel == M_SAVE) {
      if (gs_demo) { toast("THE DEMO IS NOT SAVED: CHANGE IT ALL YOU LIKE"); return 1; }
      if (ss_info[m_save_slot].ok && m_confirm != M_SAVE) { m_confirm = M_SAVE; ss_say("PUSH AGAIN: SAVE OVER SLOT ", m_save_slot); return 1; }
      m_confirm = -1; ss_save(m_save_slot); return 1;
    }
    if (m_sel == M_LOAD && m_load_slot < 0) {           /* THE DEMO */
      if (m_confirm != M_LOAD) { m_confirm = M_LOAD; toast("PUSH AGAIN: THE DEMO (THE GROOVE NOW GOES)"); return 1; }
      m_confirm = -1; go_home(); demo_start(); return 1;
    }
    if (m_sel == M_LOAD) {
      if (!ss_info[m_load_slot].ok) { ss_say("NOTHING SAVED IN ", m_load_slot); return 1; }
      if (m_confirm != M_LOAD) { m_confirm = M_LOAD; toast("PUSH AGAIN: LOAD (THE GROOVE NOW GOES)"); return 1; }
      m_confirm = -1; ss_load(m_load_slot); return 1;
    }
    if (m_sel == M_EMPTY) {
      m_confirm = -1; if (!gs_hold(empty_go, 1)) empty_go(1); return 1;   /* (this groove is kept: no second push) */   /* (COMPOSE START CLEAN: the composer ON) */
    }
    m_confirm = -1;
    if (m_sel == M_RESUME) menu_change(M_RESUME, 1.0f);
    else if (m_sel == M_DEMO) demo_start();
    else if (m_sel == M_JINGLE) { if (!xmas_band()) XM_REQ = 1; else toast("STOP THE BAND FIRST: THE TUNE PLAYS ON ITS OWN"); }
    else if (m_sel == M_XMAS) menu_change(M_XMAS, 1.0f);
    else if (m_sel == M_WHEEL) menu_change(M_WHEEL, 1.0f);
    else if (m_sel == M_NEW) new_groove();
    else if (m_sel == M_NEWSONG) wz_open();
    else if (m_sel == M_STARTPG) { sp_from_menu = 1; sp_sel = 0; u_page = PG_START; }   /* the start page, any time (RETURN: back here) */
    else if (m_sel == M_EXPORT) u_page = PG_EXPORT;
    else if (m_sel == M_IMPORT) { sb_open_songs(); u_page = PG_SAMPLES; }
    else if (m_sel == M_MIDI) u_page = PG_MIDI;
    else if (m_sel == M_LEARN) { u_page = PG_MAIN; ml_arm(); }
    else if (m_sel == M_HAND) u_page = PG_HAND;
    else if (m_sel == M_CHORDS) { ch_from_menu = 1; u_song = 1; u_page = PG_CHORDS; }
    else if (m_sel == M_CREDITS) u_page = PG_CREDITS;
    else if (m_sel == M_REC) { u_page = PG_REC; u_rec_from_seq = 0; }
    else if (m_sel == M_CLKIN) { u_page = PG_CLKIN; u_ret_from_midi = 0; }
    else if (m_sel == M_PEDAL) u_page = PG_PEDAL;
    else if (m_sel == M_SECTION) { if (PUB.form) { cmd_send(C_NEXTSEC, 0, 0, 0, 0.0f); toast("ON TO THE NEXT SECTION AT THE 4-BAR LINE"); } else toast("THE FORM IS LOOP: PICK A FORM FIRST"); }
    else if (m_sel == M_LIBRARY) vibe_request(VIBE_REQ_FIRMWARE_MENU);
    else if (m_sel == M_PHONES) menu_change(M_PHONES, 1.0f);
    else if (m_sel == M_CUE) menu_change(M_CUE, 1.0f);
    return 1;
  }
  return 0;
}

static void menu_value(int i, char *out)
{
  if (i >= M_SX0 && i <= M_SX21) { sx_text(i - M_SX0, u_sxp[i - M_SX0], out); return; }
  char b[16];
  out[0] = 0;
  switch (i) {
  case M_CHORDS: { md_cpy(out, PUB.puser ? "YOURS" : "THE COMPOSER'S"); int n = (int)strlen(out); md_cpy(out + n, "  -  PUSH"); break; }
  case M_REC: { md_cpy(out, RM_NAME[RCS.mode % 3]); int n = (int)strlen(out); md_cpy(out + n, "  -  PUSH"); break; }
  case M_HAND: { if (!HS.rest) md_cpy(out, "PLAYS ALONG  -  PUSH"); else { vg_itoa(HS.rest, out); int n = (int)strlen(out); md_cpy(out + n, HS.rest == 1 ? " BAR  -  PUSH" : " BARS  -  PUSH"); } break; }
  case M_CLKIN: { ck_value(1, out); int n = 0; while (out[n]) n++; const char *s = " PPQ  -  PUSH"; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_TMIN: vg_itoa(SET.tempo_min, out); break;
  case M_TMAX: vg_itoa(SET.tempo_max, out); break;
  case M_KEY: { const char *s = SET.key < 0 ? "ANY" : NOTE_NAME[SET.key % 12]; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_MOOD: { const char *s = SET.mood < 0 ? "ANY" : SET.mood ? "BRIGHT" : "DARK"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_NEWSONG: case M_NEW: case M_EXPORT: case M_IMPORT: case M_DEMO: case M_EMPTY: { const char *s = "PUSH"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_SFORM: { const char *s = FORM_NAME[SET.form % FORM_COUNT]; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_AUTOSTART: { const char *s = SET.autostart ? "THE BAND PLAYS" : "WAIT FOR PLAY"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_SCALES: { const char *s = SET.all_scales ? "ALL (RARER TOO)" : "CURATED"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_FORM: { const char *s = FORM_NAME[PUB.form % FORM_COUNT]; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_KEYCHG: { const char *s = SET.keychg ? "LAST CHORUS UP A STEP" : "OFF"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_SECTION: {
    if (!PUB.form) { const char *s = "-"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
    int n = 0; for (const char *s = SECT_NAME[PUB.sec_type % SC_COUNT]; *s; s++) out[n++] = *s;
    { int sg = PUB.pt_mode == PT_SONG; out[n++] = ' '; vg_itoa((sg ? PUB.pt_bar : PUB.sec_bar) + 1, out + n); n = (int)strlen(out); out[n++] = '/'; vg_itoa(sg ? PUB.pt_len : PUB.sec_len, out + n); } n = (int)strlen(out);
    for (const char *s = "  PUSH: "; *s; s++) out[n++] = *s;
    for (const char *s = SECT_NAME[PUB.sec_next % SC_COUNT]; *s; s++) out[n++] = *s;
    out[n] = 0; break; }
  case M_SAVE: case M_LOAD: {
    if (!ss_info_ok) ss_info_load();
    int sl = i == M_SAVE ? m_save_slot : m_load_slot, n = 0;
    if (sl < 0) { const char *p = "PLAY THE DEMO"; while (*p) out[n++] = *p++; out[n] = 0; break; }
    const of_ssinfo *f = &ss_info[sl];
    for (const char *p = sl == SS_XSLOT ? "IMPORT" : sl ? "SLOT " : "AUTO"; *p; p++) out[n++] = *p;
    if (sl && sl != SS_XSLOT) out[n++] = (char)('0' + sl);
    for (const char *p = "   "; *p; p++) out[n++] = *p;
    if (f->ok == 1) {
      for (const char *p = NOTE_NAME[f->root % 12]; *p; p++) out[n++] = *p;
      out[n++] = ' ';
      for (const char *p = SCALE_NAME[f->scale % S_COUNT]; *p; p++) out[n++] = *p;
      out[n++] = ' '; out[n++] = ' ';
      vg_itoa((int)(f->bpm + 0.5f), b); for (const char *p = b; *p; p++) out[n++] = *p;
      for (const char *p = " BPM  "; *p; p++) out[n++] = *p;
      vg_itoa(f->nlay, b); for (const char *p = b; *p; p++) out[n++] = *p;
      for (const char *p = " TRACKS"; *p; p++) out[n++] = *p;
    } else for (const char *p = f->ok == 2 ? "OLDER VERSION" : "EMPTY"; *p; p++) out[n++] = *p;
    out[n] = 0; break; }
  case M_MPRE: case M_MREC: { int v = i == M_MPRE ? ME.pre : RCS.count; md_cpy(out, v == 0 ? "OFF" : v == 1 ? "1 BAR" : "2 BARS"); break; }
  case M_MRUN: md_cpy(out, ME.run == MR_OFF ? "OFF" : ME.run == MR_REC ? "REC, IF NO DRUMS PLAY" : "ALWAYS"); break;
  case M_MVOL: vg_itoa(ME.vol, out); { int n = (int)strlen(out); out[n++] = ' '; out[n++] = '%'; out[n] = 0; } break;
  case M_WHEEL: { const char *s = u_wflip ? "RIGHT GOES UP" : "RIGHT GOES DOWN"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_TOAST: { vg_ftoa(TS_SEC[u_toast_s % TS_N], 1, out); int n = (int)strlen(out); out[n++] = ' '; out[n++] = 'S'; out[n] = 0; break; }
  case M_XMAS: { const char *s = u_xmas == HO_XMAS ? "CHRISTMAS" : u_xmas == HO_NY ? "NEW YEAR" : "OFF"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_JINGLE: { const char *s = XM_TUNE ? "AULD LANG SYNE" : "JINGLE BELLS"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_THEME: { const char *s = THEMES[u_theme].name; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_RESUME: { const char *s = PW_NAME[pw_mode % PW_COUNT]; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_LIBRARY: { const char *s = "PUSH: OPEN"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_CUE: { const char *s = !u_cue_en ? "OFF" : PH_PRIVATE ? "ON" : "ON (NEEDS PRIVATE CUE)";   /* (HEADPHONES above: PRIVATE CUE, or it does nothing) */ int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_PHONES: { const char *s = PH_PRIVATE ? (PUB.cue_host ? "PRIVATE CUE" : "PRIVATE (NO OUTPUT HERE)") : "SAME AS OUT"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_PEDAL: { const char *s = "PUSH: OPEN  (PER TRACK)"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_LEARN: { const char *s = "PUSH: THEN A KNOB OR KEY"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_MIDI: { const char *s = "PUSH: OPEN"; int n = 0; while (*s) out[n++] = *s++; out[n] = 0; break; }
  case M_COMPOSER: { const char *q = CM_NAME[PUB.composer % CM_COUNT]; int n = 0; while (*q) out[n++] = *q++; out[n] = 0; break; }
  case M_TEMPO: vg_itoa((int)(PUB.bpm + 0.5f), out); break;
  case M_SWING: { vg_itoa((int)(PUB.swing * 100.0f + 0.5f), out); int n = (int)strlen(out); out[n] = ' '; out[n + 1] = '%'; out[n + 2] = 0; break; }
  default: break;
  }
}

/* CREDITS: five lines at a time; DATA scrolls */
static int cr_top;
static int credits_event(const vibe_event *e)
{
  int n = AB_N + (int)(sizeof CREDIT_LINE / sizeof CREDIT_LINE[0]), d = 0;
  if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA) d = wl(e->value > 0 ? 1 : e->value < 0 ? -1 : 0);
  if (!d) return 1;                                      /* (the rest: nothing here – not HOME's either) */
  cr_top += d;
  if (cr_top > n - 5) cr_top = n - 5;
  if (cr_top < 0) cr_top = 0;
  return 1;
}
static void draw_credits(void)
{
  int nc = (int)(sizeof CREDIT_LINE / sizeof CREDIT_LINE[0]), n = AB_N + nc;
  vg_text("ABOUT", 12, 31, VG_BOLD, FOAM, VG_LEFT);
  vg_text(n > 5 ? "DATA: SCROLL   RETURN: THE MENU" : "RETURN: THE MENU", 472, 31, VG_SMALL, FAINT, VG_RIGHT);
  vg_round(4, 50, 472, 228, 6, PANEL);
  if (cr_top > n - 5) cr_top = n - 5;
  if (cr_top < 0) cr_top = 0;
  for (int r = 0; r < 5 && cr_top + r < n; r++) {
    int i = cr_top + r, y = 60 + r * 43;
    if (i < AB_N) {                                      /* the device's lines first, then the credits */
      char v[48]; about_value(i, v);
      vg_text(AB_NAME[i], 20, y, VG_BOLD, TEAL, VG_LEFT);
      of_text_fit(v, 20, y + 16, VG_MED, i == AB_VERSION ? FOAM : TEXT2, VG_LEFT, 440);
    } else {
      int c = i - AB_N;
      vg_text(CREDIT_LINE[c][0], 20, y, VG_BOLD, TEAL, VG_LEFT);
      of_text_fit(CREDIT_LINE[c][1], 20, y + 16, VG_MED, c ? TEXT2 : FOAM, VG_LEFT, 440);
    }
  }
  if (n > 5) {                                           /* where in the list: a thin bar on the right */
    int h = 220 * 5 / n, y = 54 + (220 - h) * cr_top / (n - 5);
    vg_rect(470, 54, 2, 220, LINE); vg_rect(470, y, 2, h, TEAL);
  }
  { static const char *const F[6] = { 0, 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F6 as RETURN) */
}

/* the menu's first page: its sections, each with what is in it */
static void draw_menu_sections(void)
{
  int tx = 12 + vg_text("MENU", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 12;
  of_text_fit("DATA: CHOOSE  PUSH: OPEN  RETURN: BACK", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 472 - tx);
  vg_rect(4, 46, 472, 234, PANEL);
  int y = 50, ns = 0;
  for (int h = 0; h < M_COUNT; h++) if (MENU_KIND[h] == MI_HEAD && !m_gone(h)) ns++;
  int rs = ns > 1 ? (228 - 48) / (ns - 1) : 36; if (rs > 36) rs = 36;   /* (4 Dec: all of them in the panel, the last one too – it ran over the F-keys) */
  for (int h = 0; h < M_COUNT; h++) {
    if (MENU_KIND[h] != MI_HEAD || m_gone(h)) continue;
    int sel = h == m_hsel, rh = sel ? 48 : rs;            /* the one picked opens to say what is in it */
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    vg_text(MENU_LABEL[h], 20, y + 3, OF_SEL(VG_BIG, sel), sel ? FOAM : TEXT2, VG_LEFT);
    if (sel) of_text_fit(sec_what(h), 20, y + 28, VG_SMALL, TEXT2, VG_LEFT, 430);
    vg_text(">", 462, y + (sel ? 10 : 3), VG_BIG, sel ? TEAL : LINE, VG_RIGHT);
    y += rh;
  }
  { static const char *const F[6] = { "OPEN", 0, 0, 0, 0, "BACK" }; fkeys(F, 0); }   /* (27 Dec: F1 as a push, F6 as RETURN) */
}

static int m_tx;
static void draw_menu(void)
{
  if (m_sec < 0) { draw_menu_sections(); return; }
  int end = sec_end(m_sec);
  { char t[40]; int n = 0; const char *q = "MENU  >  "; while (*q) t[n++] = *q++; for (q = MENU_LABEL[m_sec]; *q && n < 38; q++) t[n++] = *q; t[n] = 0;
    m_tx = 12 + vg_text(t, 12, 31, VG_BOLD, FOAM, VG_LEFT) + 12; }
  if (m_edit) of_text_fit(m_sel == M_SAVE || m_sel == M_LOAD ? "DATA: THE SLOT   PUSH: DO IT" : "DATA: CHANGE IT   PUSH: DONE", 472, 31, VG_BOLD, WARN, VG_RIGHT, 472 - m_tx);
  else of_text_fit("DATA: WALK  PUSH: INTO A VALUE / DO IT", 472, 31, VG_SMALL, FAINT, VG_RIGHT, 472 - m_tx);
  const int ROWS = 7, rh = 26, y0 = 50;
  int first = m_sec + 1, cnt = end - first;
  /* keep the frame in view, within the section */
  if (m_top < first) m_top = first;
  if (m_sel < m_top) m_top = m_sel;
  if (m_sel >= m_top + ROWS) m_top = m_sel - ROWS + 1;
  if (m_top > end - ROWS) m_top = end - ROWS;
  if (m_top < first) m_top = first;
  vg_rect(4, y0 - 2, 472, ROWS * rh + 4, PANEL);
  char v[48];
  for (int r = 0, i = m_top; r < ROWS && i < end; i++) {
    if (m_gone(i)) continue;
    int y = y0 + r * rh; r++;
    int k = MENU_KIND[i];
    if (menu_selectable(i)) tz_add(4, y, 472, rh, TZ_MENU, i);   /* (TOUCH) */
    int sel = i == m_sel;
    if (sel) { vg_rect(6, y, 468, rh - 1, PANEL2); vg_rect(6, y, 3, rh - 1, TEAL); }
    menu_value(i, v);
    /* big where label and value fit side by side, else the value a size down */
    int B = OF_SEL(VG_BIG, sel), M = OF_SEL(VG_MED, sel);  /* the picked row a step up */
    int lb = vg_text_width(MENU_LABEL[i], B), vb = vg_text_width(v, B), vm = vg_text_width(v, M);
    int lf = B, vf = B;
    if (20 + lb + 16 + vb > 468) { vf = M; if (20 + lb + 16 + vm > 468) lf = M; }   /* (long ones a size down) */
    vg_text(MENU_LABEL[i], 20, (lf & 0xFF) == VG_BIG ? y + 2 : y + 6, lf, sel ? FOAM : (k == MI_INFO ? DIM : TEXT2), VG_LEFT);
    int vw = vg_text(v, 466, (vf & 0xFF) == VG_BIG ? y + 2 : y + 6, vf, sel ? (m_edit ? WARN : TEAL) : (k == MI_INFO ? TEXT2 : FOAM), VG_RIGHT);
    if (sel && m_edit) vg_frame(466 - vw - 6, y, vw + 10, rh - 1, 2, WARN);   /* the value DATA changes, framed */
  }
  /* scroll bar, when the section is longer than the page */
  if (cnt > ROWS) { vg_rect(476, y0, 2, ROWS * rh, LINE); vg_rect(476, y0 + ROWS * rh * (m_top - first) / cnt, 2, ROWS * rh * ROWS / cnt, FAINT); }

  char a[64], b[16];
  menu_value(m_sel, a);
  { int n = 0; while (a[n] && n < 18) n++; a[n] = 0; }       /* (what fits the frame below) */
  vg_itoa((int)(PUB.bpm + 0.5f), b);
  (void)b;
  const char *K[4] = { MENU_LABEL[m_sel], "", "", "" };   /* (25 Nov: no TEMPO / SWING here – A and B are on HOME and the GROOVE lane) */
  const char *Vv[4] = { a, "", "", "" };
  vg_rect(0, 254, 480, 26, BG);
  vg_rect(0, 238, 480, 42, PANEL);
  for (int i = 0; i < 3; i++) {
    int x = i * 160;
    if (i) vg_rect(x, 242, 1, 34, LINE);
    if (vg_text_width(K[i], VG_SMALL) <= 146) vg_text(K[i], x + 10, 242, VG_SMALL, DIM, VG_LEFT);
    else {                                                 /* a long name: up to its "(" or "," (EXPORT, NEW SONG) */
      char c[40]; int n = 0; for (const char *q = K[i]; *q && n < 39 && !(*q == ' ' && q[1] == '(') && *q != ','; q++) c[n++] = *q;
      c[n] = 0; of_text_fit(c, x + 10, 242, VG_SMALL, DIM, VG_LEFT, 146);
    }
    kv_text(Vv[i], x + 10, FOAM);
  }
  static const char *const F[6] = { "DO IT", "", "", "", "", "BACK" };   /* (27 Dec: F6 BACK, as RETURN) */
  int act = m_sel == M_NEWSONG || m_sel == M_EXPORT || m_sel == M_IMPORT || m_sel == M_DEMO || m_sel == M_JINGLE || m_sel == M_EMPTY || m_sel == M_NEW || m_sel == M_SAVE || m_sel == M_LOAD;
  for (int i = 0; i < 6; i++) {
    int x = i * 80;
    vg_round(x + 3, 287, 74, 28, 4, PANEL2);
    if (F[i][0]) vg_text(F[i], x + 40, 293, VG_BOLD, (act && i == 0) ? FOAM : i == 5 ? DIM : FAINT, VG_CENTER);
  }
}

#endif
