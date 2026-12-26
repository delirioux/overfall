/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the control flow: the controls (vibe_on_event) and the main screen (vibe_on_draw), as in docs/DESIGN.md.
 * Reads only the published values (PUB, the scope ring) and sends commands; never touches the session.
 */
#ifndef OF_UI_H
#define OF_UI_H

/* ---- colours: a theme (MENU > SYSTEM > THEME), the studio look first: teal and foam on deep blue-black ------------- */
typedef struct {
  const char *name;
  uint32_t bg, panel, panel2, line, teal, teal_d, foam, dim, faint, warn, hot, text2;
  uint32_t well, selbg;                  /* a scope's or a list's sunken ground; a picked row on it */
  uint8_t square;                        /* corners square, not round */
  uint8_t mono;                          /* every colour drawn becomes one of the theme's tints (THEONE: greens; 2, GREY: greys) */
  uint8_t cb;                            /* a look for colour-blind eyes: the set of fixed colours it uses (ROLE_PAL: 1 DEUTAN, 2 PROTAN, 3 TRITAN, 4 GREY) */
} of_theme;
static const of_theme THEMES[] = {
  { "OVERFALL", 0x070D12, 0x0D1820, 0x122230, 0x1E3442, 0x1FB8C9, 0x0E5560, 0xE8F4F2, 0x6F8A96, 0x3A5260, 0xE8A33C, 0xE5484D, 0xB8C8CE, 0x0A1218, 0x12303A, 0 },
  { "DAYLIGHT", 0xDDE5E8, 0xF4F7F8, 0xC6D7DE, 0xA3B8C1, 0x00707D, 0x9ED3DA, 0x0B1A22, 0x4E646E, 0x8A9FA8, 0xA55E00, 0xC62828, 0x22353E, 0xE9EFF1, 0xB9DDE2, 0 },
  { "AMBER",    0x000000, 0x0B0700, 0x1C1200, 0x3D2800, 0xFFB000, 0x5A3A00, 0xFFD685, 0xA87418, 0x5C4008, 0xFF6A00, 0xFF3B1F, 0xE6A635, 0x050300, 0x2A1C00, 1 },
  { "CONTRAST", 0x000000, 0x000000, 0x262626, 0x8C8C8C, 0xFFE600, 0x5C5300, 0xFFFFFF, 0xCCCCCC, 0x8C8C8C, 0xFF9900, 0xFF3B3B, 0xFFFFFF, 0x000000, 0x333300, 1 },
  { "NEON",     0x0B0614, 0x150C24, 0x221338, 0x3A2458, 0xFF3EA5, 0x5E1742, 0xF4E9FF, 0x9C86B8, 0x4E3A6A, 0x36E0FF, 0xFF5A3C, 0xD2C2E8, 0x0E0819, 0x3A1430, 0 },
  { "NIGHTFALL", 0x05070F, 0x0B1020, 0x141B33, 0x232D4D, 0x7FA7FF, 0x24346A, 0xE6ECFF, 0x7C88AE, 0x3A4468, 0xF2C14E, 0xFF5D73, 0xBFC8E6, 0x080C18, 0x1C2850, 0 },
  { "DISCOBALL", 0x0A0A0C, 0x15151A, 0x22222A, 0x3A3A46, 0xF5C542, 0x5C4A12, 0xF5F5FA, 0xA0A0B4, 0x50505E, 0xFF4FD8, 0xFF3B3B, 0xD8D8E4, 0x0E0E12, 0x3A3220, 0 },
  { "ROMANTIC",  0x14070C, 0x220C14, 0x32121E, 0x4E2232, 0xFF7A9C, 0x6A2238, 0xFFEFF2, 0xC08A98, 0x6A3A48, 0xF7C59F, 0xFF4060, 0xEAC9D2, 0x18080E, 0x4A1A2A, 0 },
  { "CHRISTMAS", 0x061008, 0x0C1B10, 0x142A19, 0x234329, 0xE53935, 0x5A1416, 0xFBF7EE, 0x8FAF95, 0x3E5E44, 0xF4C542, 0xFF8A65, 0xD9E6D5, 0x081409, 0x3A1416, 0 },
  /* (the device keeps a theme by its number: a new one goes at the end) */
  /* THEONE: every green there is, on black – the code rain's look, square like a terminal */
  { "THEONE",    0x000000, 0x010A03, 0x03160A, 0x0A3A18, 0x00FF41, 0x00661C, 0xD0FFD8, 0x3FBF5F, 0x165C2A, 0xB6FF3C, 0xE8FFE8, 0x86E89A, 0x000502, 0x0B4A1E, 1, 1 },
  { "NEW YEAR",  0x050818, 0x0B1230, 0x16204A, 0x2A376C, 0xF4C95D, 0x57461A, 0xFFF8E6, 0x8F9AC4, 0x46527E, 0xFF9F6B, 0xFF4F7B, 0xCDD4F0, 0x070B20, 0x3A3318, 0 },
  /* for colour-blind eyes (19 Dec): green-weak, red-weak, blue-weak, and no colour at all. Their accent, warning and alarm, the
   * track colours and the other fixed colours were picked by computing how such eyes see them (Machado 2009, full strength) */
  { "DEUTAN",    0x070D12, 0x0D1820, 0x122230, 0x1E3442, 0x5AC8FF, 0x1C4E78, 0xF4F8FA, 0x7E95A2, 0x40566A, 0xFFD24A, 0xFF6A1A, 0xC0CED6, 0x0A1218, 0x16324A, 0, 0, 1 },
  { "PROTAN",    0x070D12, 0x0D1820, 0x122230, 0x1E3442, 0x5AC8FF, 0x1C4E78, 0xF4F8FA, 0x7E95A2, 0x40566A, 0xFFD24A, 0xFF6A1A, 0xC0CED6, 0x0A1218, 0x16324A, 0, 0, 2 },
  { "TRITAN",    0x070D12, 0x0D1820, 0x122230, 0x1E3442, 0x20C8C8, 0x0E5A5E, 0xF4F8FA, 0x7E95A2, 0x40566A, 0xFFB9A0, 0xFF2E3C, 0xC0CED6, 0x0A1218, 0x12363A, 0, 0, 3 },
  { "GREY",      0x000000, 0x0C0C0C, 0x242424, 0x4A4A4A, 0xDCDCDC, 0x505050, 0xFFFFFF, 0xA4A4A4, 0x6E6E6E, 0xBEBEBE, 0xFFFFFF, 0xD0D0D0, 0x060606, 0x383838, 0, 2, 4 },
};
#define N_THEME (int)(sizeof THEMES / sizeof THEMES[0])
static int u_theme;                       /* kept on the device ("theme") */
#define TH (&THEMES[u_theme])
#define BG      (TH->bg)
#define PANEL   (TH->panel)
#define PANEL2  (TH->panel2)
#define LINE    (TH->line)
#define TEAL    (TH->teal)
#define TEAL_D  (TH->teal_d)
#define FOAM    (TH->foam)
#define DIM     (TH->dim)
#define FAINT   (TH->faint)
#define WARN    (TH->warn)
#define HOT     (TH->hot)
#define TEXT2   (TH->text2)
#define WELL    (TH->well)
#define SELBG   (TH->selbg)
#define ROLE_COLOUR (ROLE_PAL[TH->cb])   /* a role's colour, in the look worn */
#define VIOLET  (TH->cb == 1 || TH->cb == 2 ? 0xA060FFu : 0xB07CFFu)   /* from outside the key */
static uint8_t u_theme_set;              /* a theme was picked (else the HOLIDAY's, while one is on, is the look) */
static void theme_load(void) { uint8_t t = 0; if (vibe_store_read("theme", &t, 1) == 1 && t < N_THEME) { u_theme = t; u_theme_set = 1; } }
static void theme_save(void) { uint8_t t = (uint8_t)u_theme; u_theme_set = 1; vibe_store_write("theme", &t, 1); }
/* SAMPLE PADS (29 Nov): the pads' effects' settings, one set for all sample lanes – the device's, as THEME */
static int8_t u_sxp[22];
static void sxp_load(void) { if (vibe_store_read("sxpads", u_sxp, sizeof u_sxp) != (int)sizeof u_sxp) memset(u_sxp, 0, sizeof u_sxp);
  for (int i = 0; i < 22; i++) if (u_sxp[i]) cmd_send(C_SXP, 0, (uint8_t)i, 0, (float)u_sxp[i]); }
static void sxp_set(int fx, int v)
{
  if (fx < 0 || fx >= 22) return;
  if (v < -120) v = -120; if (v > 120) v = 120;
  u_sxp[fx] = (int8_t)v; cmd_send(C_SXP, 0, (uint8_t)fx, 0, (float)v); vibe_store_write("sxpads", u_sxp, sizeof u_sxp);
}
/* THEONE: any colour drawn – the theme's own, a lane's, a pad's, the bells' – turned into a green: its hue spread over
   yellow-green .. blue-green (so colours that differed still differ), its brightness kept; greens stay as they are */
static uint32_t th_col(uint32_t c)
{
  if (!TH->mono) return c;
  if (TH->mono == 2) {                                    /* GREY: as bright as the eye takes it for */
    uint32_t y = (77u * (c >> 16 & 255) + 150u * (c >> 8 & 255) + 29u * (c & 255)) >> 8;
    return y << 16 | y << 8 | y;
  }
  float r = (float)(c >> 16 & 255) / 255.0f, g = (float)(c >> 8 & 255) / 255.0f, b = (float)(c & 255) / 255.0f;
  float mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
  if (g >= r && g >= b && d > 0.15f) return c;           /* (a green already) */
  float h = 0.0f;                                         /* the hue, 0..6 */
  if (d > 0.0001f) { if (mx == r) { h = (g - b) / d; if (h < 0.0f) h += 6.0f; } else if (mx == g) h = 2.0f + (b - r) / d; else h = 4.0f + (r - g) / d; }
  float s = mx > 0.0f ? d / mx : 0.0f;
  float th = 1.25f + h / 6.0f * 1.5f;                     /* 75° .. 165°, in sixths of the circle */
  float sat = s < 0.45f ? 0.45f + s * 0.3f : s;           /* (greys become a quieter green) */
  if (mx > 0.85f && s < 0.2f) sat = 0.18f;                /* (white: a pale green, still readable) */
  int i = (int)th; float f = th - (float)i, p = mx * (1.0f - sat), q = mx * (1.0f - sat * f), t = mx * (1.0f - sat * (1.0f - f));
  float R, G, B;
  switch (i % 6) { case 1: R = q; G = mx; B = p; break; case 2: R = p; G = mx; B = t; break; default: R = mx; G = t; B = p; break; }
  return (uint32_t)(R * 255.0f + 0.5f) << 16 | (uint32_t)(G * 255.0f + 0.5f) << 8 | (uint32_t)(B * 255.0f + 0.5f);
}
static inline void thg_clear(uint32_t c) { vg_clear(th_col(c)); }
static inline void thg_rect(int x, int y, int w, int h, uint32_t c) { vg_rect(x, y, w, h, th_col(c)); }
static inline void thg_rect_a(int x, int y, int w, int h, uint32_t c, float a) { vg_rect_a(x, y, w, h, th_col(c), a); }
static inline void thg_frame(int x, int y, int w, int h, int t, uint32_t c) { vg_frame(x, y, w, h, t, th_col(c)); }
static inline void thg_line(float x0, float y0, float x1, float y1, float w, uint32_t c) { vg_line(x0, y0, x1, y1, w, th_col(c)); }
static inline void thg_circle(float x, float y, float r, uint32_t c) { vg_circle(x, y, r, th_col(c)); }
static inline void thg_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) { vg_tri(x0, y0, x1, y1, x2, y2, th_col(c)); }
static inline int thg_text(const char *s, int x, int y, int font, uint32_t c, int align) { return vg_text(s, x, y, font, th_col(c), align); }
#define vg_clear thg_clear
#define vg_rect thg_rect
#define vg_rect_a thg_rect_a
#define vg_frame thg_frame
#define vg_line thg_line
#define vg_circle thg_circle
#define vg_tri thg_tri
#undef vg_text
#define vg_text thg_text
/* a theme with square corners draws every rounded box square */
static inline void of_round(int x, int y, int w, int h, int r, uint32_t c) { vg_round(x, y, w, h, TH->square ? 0 : r, th_col(c)); }
#define vg_round of_round
static inline int thg_text_fit(const char *t, int x, int y, int font, uint32_t c, int align, int maxw) { return of_text_fit(t, x, y, font, th_col(c), align, maxw); }
#define of_text_fit thg_text_fit              /* (19 Dec: drew past the look – a groove's name stayed orange in THEONE) */

/* ---- the control flow's own state ----------------------------------------------------------------------------- */
enum { PM_PLAY, PM_MUTE, PM_DROP, PM_SCENE, PM_SELECT, PMODE_N };   /* (the pad modes, gone 26 Nov: u_padmode stays PLAY) */
/* SHIFT held: only the pads with a job light, each in its own colour – PLAY green (go, play it yourself), MUTE amber
 * (switch with care), DROP / FILL red (the big moments), SCENE blue (the song's patterns), SELECT white (pad n: lane n);
 * the same on the screen */
enum { PG_MAIN, PG_CATCH, PG_MENU, PG_LIVE, PG_SAMPLES, PG_MIDI, PG_PEDAL, PG_FEEL, PG_TAPE, PG_TRACKER, PG_SPACE, PG_LAYER, PG_SOUND, PG_ARP, PG_SONG, PG_CLKIN, PG_HAND, PG_SEQ, PG_REC, PG_ADD, PG_CREDITS, PG_CHORDS, PG_LFO, PG_BROWSE, PG_WIZ, PG_EXPORT, PG_START, PG_SONGSET, PG_TRIM, PG_TLINE, PG_MIX, PG_NAME, PG_PERF, PG_EDIT, PG_SLICE };   /* (PERF: the LIVE page – PG_LIVE is the pedals') */
static int u_song;                         /* the SONG lane is picked (u_sel keeps the layer the keys play) */
static int u_page = PG_MAIN;
/* AT POWER-ON (MENU > SESSIONS): the start page (the last session behind it, when there is one), the last session,
 * a clean start, a rolled groove, or NEW SONG step by step; kept on the device ("power") */
enum { PW_ASK, PW_LAST, PW_CLEAN, PW_RANDOM, PW_NEWSONG, PW_GIG, PW_HAND, PW_DEMO, PW_COMPOSE, PW_SONG, PW_TUNE, PW_COUNT };   /* (COMPOSE: 27 Nov – all the start page's) */   /* (new ones at the end: a stored choice stays) */
static const char *const PW_NAME[PW_COUNT] = { "ASK (THE START PAGE)", "THE LAST GROOVE", "NEW EMPTY GROOVE", "GENERATE A GROOVE", "GENERATE STEP BY STEP", "LOAD A GROOVE", "NEW EMPTY GROOVE", "THE DEMO", "COMPOSE A GROOVE", "THE OVERFALL SONG", "THE HOLIDAY TUNE" };   /* (START CLEAN and PLAY FREELY: both the empty groove now) */
static uint8_t pw_mode = PW_ASK;
static uint8_t ss_songboot;             /* THE OVERFALL SONG came in at power-on (19 Dec) */
static uint8_t u_roll_play;              /* power-on's random groove waits for PLAY (the moment is the dice); 2: COMPOSE A GROOVE's */
static uint8_t ss_repaired;              /* the last read was put right: said once it has loaded (ss_said_repair) */
static uint8_t ss_corrupt;               /* 1: the last read was beyond putting right (or cut short): not loaded */
static uint8_t ss_resumed;                /* the last session was loaded at power-on */
static uint8_t u_from_start;              /* LOAD A GROOVE / STEP BY STEP opened from the start page: RETURN goes back there */
static uint8_t gs_demo;                   /* (of_session.h: THE DEMO is in) */
static uint8_t dz_which;                  /* the built-in song being unpacked: 0 THE DEMO, 1 THE OVERFALL SONG (of_exportui.h) */
static uint8_t ss_play_after;             /* PLAY THE DEMO: the band starts once it is in */
static void pw_save(void) { vibe_store_write("power", &pw_mode, 1); }
static int u_sel;                         /* selected layer (slot) */
static int u_help;                        /* HOME: 0 off, 1 the controls (25 Nov, SDK house rule 5), 2 every scope, 3 the mixer */
static int ch_from_menu;                  /* CHORDS opened from the menu: RETURN goes back there */
static int u_rec_from_seq;                /* REC's page opened from SEQ: RETURN goes back there */
static int u_ret_from_midi;               /* CLK IN opened from the MIDI page: RETURN goes back there */
static uint64_t u_ret_down;               /* RETURN pressed at (0: up); held 0.6 s: back to the layers */
static void go_home(void);
static void demo_start(void);              /* (of_exportui.h) */
static void song_start(void);              /* (of_exportui.h: THE OVERFALL SONG) */
static void xu_wav(void);                  /* (of_exportui.h) */
static void empty_groove(void);            /* (of_menu.h) */
static void by_hand(void);                 /* (of_menu.h) */
static void new_groove(void);              /* (of_menu.h) */
static void gname_flush(void);             /* (of_nameui.h) */
static void nm_open_after(int style);     /* (of_nameui.h) */
static void lane_rec(int l);              /* (of_layerui.h) */
static int ipop_on(int l); static void ipop_back(void);   /* (of_layerui.h: the INSTRUMENT list) */
static int u_on_layer_page(void);
static void b_skip(int v);               /* (below) */
static void ui_groove_clean(void);       /* (below) */
static int u_gname_pend;                   /* (of_nameui.h: a name waiting for its new groove) */
static void gig_open(void);                /* (of_menu.h) */
static void wz_open(void);                 /* (of_wizui.h) */
static int lt_ok(int l);                   /* (of_tabs.h) */
static int u_push_home;                  /* the layer's pages were opened with DATA push from home: the last one's push goes home */
static int m_edit;                         /* MENU: a push went into a value – DATA changes it (push or RETURN: done) */
static int u_pick = -1;                    /* ADD on a pedalboard: the chooser open (the pedal picked), -1 closed */
static int u_fx_back = 0;                 /* where FX (a layer's board on the LIVE page) goes back to */
static int u_shift;
static int u_padmode = PM_PLAY;          /* PLAY until the band runs: the pads sound from the start (house rule 1) */
static uint32_t u_gen;                    /* PUB.gen seen last */
static float u_level[OF_LAYERS], u_pan[OF_LAYERS], u_pump[OF_LAYERS], u_energy[OF_LAYERS];
static uint8_t u_mute[OF_LAYERS], u_solo[OF_LAYERS];
static uint64_t u_pad_down[16];
static int u_pad_note[16];
static uint8_t u_playing;
static const char *u_toast;
static uint64_t u_toast_until;
static int u_top;                         /* first row shown in the layer list */
/* the SOUND page's drawings: a key held on the lane you design (its note's way, live: a dot on the envelope, the filter's sweep) */
static uint64_t sv_on_t, sv_off_t; static int sv_held, sv_lane = -1;
static void sv_note(int l, int down) { if (down) { if (!sv_held || sv_lane != l) sv_on_t = vibe_frames(); sv_held++; sv_lane = l; } else if (sv_held > 0 && --sv_held == 0) sv_off_t = vibe_frames(); }
static int sv_k = -1; static uint64_t sv_k_t;   /* the knob turned last on the SOUND page (its part of the drawing lit) */
static int u_peek = -1, u_peek_sel;       /* a lane just added beside the one picked (ANSWER): scrolled into view once it is there */
static of_pedal_cfg u_lboard[OF_LAYERS][OF_PEDALS];   /* the audio layers' own boards, as the control flow keeps them */
static int u_lboard_n[OF_LAYERS];
static uint8_t u_slices[OF_LAYERS];             /* ADD › SLICES (29 Nov): a sample lane that OKAY cuts into slices */
static void tape_ui_new(int l);

static void toast(const char *s);
static int kb_octave(void);                             /* (the keys below C2: of_ui.h, 14 Dec) */
static void u_sync(void)
{
  uint32_t g = PUB.gen;
  if (g == u_gen) return;
  VIBE_ACQUIRE();
  u_gen = g;
  { static uint8_t was[OF_LAYERS];                       /* (6 Dec) a composer's lane edited by hand turns ON REQUEST: said once, as it turns */
    for (int i = 0; i < OF_LAYERS; i++) {
      uint8_t c = PUB.comp[i];
      if (was[i] == LC_AUTO && c == LC_REQUEST && cmd_yours == i && PUB.role[i] && PUB.role[i] < R_TAKE) toast("YOURS NOW: THE COMPOSER LEAVES IT - WRITE GIVES IT BACK");
      was[i] = c;
    }
  }
  for (int i = 0; i < OF_LAYERS; i++) {
    u_level[i] = PUB.level[i]; u_pan[i] = PUB.pan[i]; u_pump[i] = PUB.pump[i]; u_energy[i] = PUB.energy[i];
    u_mute[i] = PUB.mute[i]; u_solo[i] = PUB.solo[i];
  }
  if (!PUB.role[u_sel]) u_sel = 0;
}

/* MENU > SYSTEM > MESSAGES: how long an on-screen message stays ("toast", the step; 1.6 s as before) */
#define TS_N 6
static const float TS_SEC[TS_N] = { 1.0f, 1.6f, 2.5f, 4.0f, 6.0f, 10.0f };
static uint8_t u_toast_s = 1;
static float toast_secs(float base) { return base * TS_SEC[u_toast_s % TS_N] / 1.6f; }   /* (a longer one stays longer in step) */
static int u_toast_knob = -1;                            /* a hint that asks for a knob: gone as soon as it turns (30 Nov) */
static void toast(const char *t)
{
  u_toast = t; u_toast_knob = -1;
  u_toast_until = vibe_frames() + (uint64_t)(SR * toast_secs(1.6f));
}
static void toast_knob(const char *t, int knob) { toast(t); u_toast_knob = knob; }

/* the active layers in order; returns the count */
static int active_list(int *out)
{
  int n = 0;
  for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i]) out[n++] = i;
  return n;
}

static int scale_note_ctl(int deg, int oct)
{
  int d = deg % 7; if (d < 0) d += 7;
  int o = (deg - d) / 7;
  return 12 * (oct + 1 + o) + PUB.root + SCALE[PUB.scale % S_COUNT][d];
}

static const uint8_t PAD_DRUM[16] = { 36, 38, 39, 42, 46, 45, 48, 37, 70, 36, 38, 42, 41, 47, 39, 70 };

static const char U_PLAY_HINT[] = "PLAY STARTS THE BAND";
static void daw_init(void);                /* (SDK 11, below) */
static void ui_init(void)
{
  u_playing = (uint8_t)(SET.autostart != 0);
  /* the keys start on a layer with notes: the first keyed one */
  { static const uint8_t PREF[] = { R_CHORDS, R_PLUCK, R_LEAD, R_PAD, R_BASS };
    for (int k = 0, done = 0; k < 5 && !done; k++) for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] == PREF[k]) { u_sel = i; done = 1; break; } }
  if (!u_playing) { u_toast = U_PLAY_HINT; u_toast_until = (uint64_t)(SR * toast_secs(4.0f)); }
  /* AT POWER-ON: the start page, a clean start or NEW SONG (the last session and a rolled groove are in already) */
  if (pw_mode == PW_ASK || pw_mode == PW_TUNE) { if (!ss_resumed) empty_groove(); u_page = PG_START; u_toast = 0; }   /* empty until you choose */
  else if (pw_mode == PW_CLEAN) by_hand();               /* (the empty groove, as the start page's) */
  else if (pw_mode == PW_RANDOM && !ss_resumed && !u_playing) u_roll_play = 1;
  else if (pw_mode == PW_COMPOSE && !ss_resumed && !u_playing) u_roll_play = 2;
  else if (pw_mode == PW_NEWSONG) wz_open();
  else if (pw_mode == PW_GIG) { if (!ss_resumed) empty_groove(); gig_open(); }
  else if (pw_mode == PW_HAND) by_hand();
  else if ((pw_mode == PW_DEMO && gs_demo) || (pw_mode == PW_SONG && ss_songboot)) { u_page = PG_MAIN; u_playing = 1; u_toast = 0; }   /* THE DEMO, playing (of_session.h ss_demo_boot; a DAW project comes back as kept) */
  if (ss_corrupt || ss_repaired) {                       /* the last groove at power-on (3 Dec): damaged – said on HOME, after the splash */
    u_toast = ss_corrupt ? "FILE CORRUPT: THE LAST GROOVE CAN'T LOAD" : "THIS GROOVE HAD DAMAGE: PUT RIGHT";
    u_toast_until = (uint64_t)(SR * toast_secs(4.0f)) + (uint64_t)(SR * 2.0f); ss_corrupt = 0; ss_repaired = 0;
  }
  static const char *const F[6] = { "ADD", "", "LIVE", "GENERATE", "EVOLVE", "CHAIN" };   /* (F2: SAVE on GROOVE, else none – 2 Dec) */
  static const char *const K[6] = { "SOUND", "ENV", "LFO", "ARP", "FX", "SEQ" };
  for (int i = 0; i < 6; i++) { vibe_label(VB_F1 + i, F[i]); vibe_label(VB_K1 + i, K[i]); }   /* (the F keys: then each frame what the page shows, vibe_on_draw) */
  u_sync();
  u_song = 1;                                            /* at start: the GROOVE lane picked (25 Nov) – the keys wait for a lane */
  daw_init();                                            /* SDK 11: the mixer as parameters */
}

static void hbar(int x, int y, int w, int h, float v, uint32_t on, uint32_t off);
/* a value in the knob row under the screen: big where it fits, as on the SOUND pages */
static void kv_text(const char *v, int x, uint32_t c)
{
  if (of_vf_on && x >= 10 && (x - 10) % 120 == 0 && x < 480) vf_encoder(VE_1 + (x - 10) / 120, x - 10, 238, 120, 42);   /* FOCUS: the knob's value */
  if (vg_text_width(v, VG_BIG) <= 106) vg_text(v, x, 254, VG_BIG, c, VG_LEFT);
  else if (vg_text_width(v, VG_MED) <= 106) vg_text(v, x, 258, VG_MED, c, VG_LEFT);
  else if (vg_text_width(v, VG_SMALL) <= 108) vg_text(v, x, 259, VG_SMALL, c, VG_LEFT);
  else {                                                 /* a long name ("DREAMY MELODY VOWEL"): two lines, split at a space */
    char a[40]; int n = 0, cut = -1;
    for (; v[n] && n < 39; n++) { a[n] = v[n]; if (v[n] == ' ') { a[n] = 0; if (vg_text_width(a, VG_SMALL) <= 108) cut = n; a[n] = ' '; } }
    a[n] = 0;
    if (cut < 0) { of_text_fit(v, x, 259, VG_SMALL, c, VG_LEFT, 108); return; }
    a[cut] = 0;
    vg_text(a, x, 255, VG_SMALL, c, VG_LEFT);
    of_text_fit(a + cut + 1, x, 268, VG_SMALL, c, VG_LEFT, 108);
  }
}
/* METRONOME, BEFORE PLAY (19 Dec): PLAY from a standstill, with its clicks or without. A DAW, Link or a clock leads: never counted.
 * PLAY held half a second: this once the other way; REC held: the same about its count-in */
static uint64_t u_play_at, u_rec_at; static uint8_t u_play_cnt;
static int ln_on(void);                                  /* (below) */
static int me_can(void) { return !PUB.playing && !a_host_led && !ln_on() && !clk_alive(); }
static void play_start(void)
{
  int b = ME.pre && me_can() ? ME.pre : 0;
  u_play_cnt = (uint8_t)b;
  cmd_send(C_PLAY, 0, b ? 4 : 1, (uint8_t)b, 0.0f);
  if (b) toast(b == 2 ? "COUNT-IN: 2 BARS (HOLD PLAY: AT ONCE)" : "COUNT-IN: 1 BAR (HOLD PLAY: AT ONCE)");
}
static void me_held(void)                                  /* each frame */
{
  uint64_t now = vibe_frames(), half = (uint64_t)(SR * 0.5f);
  if (u_play_at && now - u_play_at > half) {
    u_play_at = 0;
    if (u_playing && u_play_cnt) { cmd_send(C_PLAY, 0, 5, 0, 0.0f); toast("NO COUNT-IN, THIS ONCE"); }
    else if (u_playing && !a_host_led && !ln_on() && !clk_alive()) { cmd_send(C_PLAY, 0, 6, 1, 0.0f); toast("COUNT-IN, THIS ONCE"); }
  }
  if (u_rec_at && now - u_rec_at > half) {
    u_rec_at = 0;
    if (PUB.rec_state) { cmd_send(C_REC, PUB.rec_layer, RO_START, 1, 0.0f); toast(RCS.count ? "REC: NO COUNT-IN, THIS ONCE" : "REC: COUNT-IN, THIS ONCE"); }
  }
}
static int page_main(void) { u_page = PG_MAIN; return 1; }
static void cue_toggle(void);
/* the wheel, faster on long lists: turned quickly in one direction, a detent goes further */
/* MENU > SYSTEM > DATA IN LISTS: turned the other way, the wheel goes up a list instead of down ("wheel", 0 = as usual) */
static uint8_t u_wflip;
static inline int wl(int v) { return u_wflip ? -v : v; }
static int u_accel(float v)
{
  static uint64_t last; static int dir;
  uint64_t now = vibe_frames();
  int d = v > 0 ? 1 : v < 0 ? -1 : 0;
  float dt = (float)(now - last) / SR;
  int m = d == dir && dt < 0.03f ? 8 : d == dir && dt < 0.07f ? 3 : 1;
  last = now; dir = d;
  return d * m;
}
/* a knob turn on the tempo: whole BPM (a smooth wheel's fractions add up) */
/* LINK (SDK 31, 16 Dec): what the user does here goes to the session too – PLAY, STOP, the tempo. The calls do nothing in
 * the plugin and the browser. Only what is pressed or turned: never THE DEMO's or a groove's own tempo */
static uint8_t ln_still;                                /* a knob's fraction of a step: no new tempo, nothing to ask */
static float ln_bpm; static uint64_t ln_at;             /* the tempo asked for last, and when: the answer takes a moment */
static int ln_on(void) { return vibe_transport()->has && (MS.clock_src == CK_AUTO || MS.clock_src == CK_MIDI || MS.clock_src == CK_LINK); }
static void ln_play(int on) { if (ln_on()) vibe_transport_ask_play(on); }
static void user_tempo(float bpm)
{
  cmd_send(C_TEMPO, 0, 0, 0, bpm);
  if (!ln_still && ln_on()) { ln_bpm = bpm; ln_at = vibe_frames(); vibe_transport_ask_tempo(bpm); }
  ln_still = 0;
}
static float ln_now(void) { return ln_bpm > 0.0f && vibe_frames() - ln_at < (uint64_t)(SR * 0.5f) && ln_on() ? ln_bpm : PUB.bpm; }
static float bpm_step(float d)
{
  static float acc;
  if ((acc > 0.0f && d < 0.0f) || (acc < 0.0f && d > 0.0f)) acc = 0.0f;   /* (turned back: start counting again) */
  acc += d; int n = (int)acc; acc -= (float)n; ln_still = n == 0;
  return vd_clamp((float)((int)(ln_now() + 0.5f) + n), 40.0f, 240.0f);
}
/* TOUCH (SDK 29, 30 Nov): what the last frame drew that a tap can take – a track on HOME, a row of a list, the page
   strip's < and > – kept while drawing; a tap (VIBE_EV_TOUCH DOWN) acts on it: picks it, or on the one picked does what
   the DATA push would. Touch is the short way: every one of them is there with the knobs and keys too */
enum { TZ_TRACK, TZ_PAGE, TZ_ADD, TZ_FILE, TZ_MENU, TZ_INSTR, TZ_SNDPG, TZ_PICK, TZ_LFO, TZ_STYLE, TZ_SLICE };
typedef struct { int16_t x, y, w, h; uint8_t kind; int16_t v; } of_tz;
#define TZ_MAX 48
static of_tz TZ[TZ_MAX]; static int tz_n;
/* F1–F4 under the knobs (2 Dec): this frame's F-keys and knobs in use (u_fk_now, u_kn_now), the last frame's (u_fk, u_kn) –
   an F-key with nothing of its own under a knob that has steps that knob (SHIFT: back) */
static uint8_t u_fk_now, u_kn_now, u_fk, u_kn; static const char *u_kn_nm[4];
static void fk_mark(int i, const char *s) { if (s && s[0] && i >= 0 && i < 6) u_fk_now |= (uint8_t)(1u << i); }
static char u_kn_txt[4][16];               /* (the last frame's knob names: the F-key under it says it) */
static void kn_mark(int i, const char *s) { if (s && s[0] && i >= 0 && i < 4) { u_kn_now |= (uint8_t)(1u << i); u_kn_nm[i] = s; } }
static void tz_add(int x, int y, int w, int h, int kind, int v)
{ if (tz_n < TZ_MAX) TZ[tz_n++] = (of_tz){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (uint8_t)kind, (int16_t)v }; }
#include "of_catchui.h"
#include "of_liveui.h"
#include "of_sampleui.h"
#include "of_pack.h"
static void set_level(int li, float v) { u_level[li] = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_LEVEL, (uint8_t)li, 0, 0, u_level[li]); }
static void set_pan(int li, float v)   { u_pan[li] = vd_clamp(v, -1.0f, 1.0f); cmd_send(C_PAN, (uint8_t)li, 0, 0, u_pan[li]); }

/* SDK 11 (25 Nov): the mixer as parameters with the fixed ids – mix_1_level … mix_16_solo, mix_select – so the DAW automates
   the lanes and a mixer controller (the host's profiles) moves them; what Overfall does itself goes back (daw_sync).
   The ids are for ever: never renumber or rename them. */
#define DAW_W 4
#define DAW_MIX (OF_LAYERS * DAW_W + 1)  /* mix_1_level .. mix_16_solo, mix_select: the first 65, as they were */
/* 26 Nov: every lane's place in Siren Space, its sends, PUMP and ENERGY; the room, the master, swing, the LIVE fade,
   EVOLVE and the pattern that plays next – 249 of the SDK's 256. Appended: the first 65 keep their places and ids. */
#define DAW_LW 11
#define DAW_G 8
#define DAW_N (DAW_MIX + OF_LAYERS * DAW_LW + DAW_G)
static vibe_param daw_list[DAW_N];
static char daw_id[DAW_N][20], daw_nm[DAW_N][24];
static const char *daw_grp[DAW_N];
static void sp_set(int l, int what, float v);
static void set_pump(int li, float v);
/* (6 Dec) PUMP ducks to a kick: a lane that can play one – a DRUMS lane or a drum kit; none, and the knob is not shown */
static int has_kick(void) { for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] == R_DRUMS || PUB.engine[l] == E_DRUM) return 1; return 0; }
static void set_energy(int li, float v);
static int lv_fade;
static void daw_name(int j, const char *pre, const char *ln, const char *post, const char *npost)   /* id pre+N+post, name "Track N"+npost */
{
  char *s = daw_id[j], *n = daw_nm[j]; int k = 0;
  for (const char *q = pre; *q; q++) s[k++] = *q;
  for (const char *q = ln; *q; q++) s[k++] = *q;
  for (const char *q = post; *q; q++) s[k++] = *q; s[k] = 0;
  k = 0; for (const char *q = "Track "; *q; q++) n[k++] = *q;
  for (const char *q = ln; *q; q++) n[k++] = *q;
  for (const char *q = npost; *q; q++) n[k++] = *q; n[k] = 0;
}
static void daw_init(void)
{
  static const char *const W[DAW_W] = { "level", "pan", "mute", "solo" }, *const WN[DAW_W] = { " Level", " Pan", " Mute", " Solo" };
  static const char *const G[DAW_W] = { "MIX \xc2\xb7 LEVEL", "MIX \xc2\xb7 PAN", "MIX \xc2\xb7 MUTE", "MIX \xc2\xb7 SOLO" };
  static const char *const ONOFF[2] = { "OFF", "ON" };
  static const char *const LN[OF_LAYERS] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" };
  for (int t = 0; t < OF_LAYERS; t++) for (int w = 0; w < DAW_W; w++) {
    int j = t * DAW_W + w;
    char post[8] = "_"; { int k = 1; for (const char *q = W[w]; *q; q++) post[k++] = *q; post[k] = 0; }
    daw_name(j, "mix_", LN[t], post, WN[w]);
    daw_list[j] = (vibe_param){ daw_id[j], daw_nm[j], w == 1 ? -1.0f : 0.0f, 1.0f, w == 0 ? 0.8f : 0.0f, "", w >= 2 ? 2 : 0, w >= 2 ? ONOFF : 0 };
    daw_grp[j] = G[w];
  }
  daw_list[DAW_MIX - 1] = (vibe_param){ "mix_select", "Track", 1.0f, (float)OF_LAYERS, 1.0f, "", OF_LAYERS, LN };
  daw_grp[DAW_MIX - 1] = "MIX \xc2\xb7 TRACK";
  /* the lanes' place, sends, pump, energy */
  static const char *const LP[DAW_LW] = { "space_", "space_", "space_", "space_", "space_", "space_", "space_", "send_", "send_", "lane_", "lane_" };
  static const char *const LS[DAW_LW] = { "_angle", "_distance", "_height", "_width", "_move", "_speed", "_depth", "_reverb", "_delay", "_pump", "_energy" };
  static const char *const LNM[DAW_LW] = { " Angle", " Distance", " Height", " Width", " Move", " Speed", " Depth", " Reverb", " Delay", " Pump", " Energy" };
  static const char *const LG[DAW_LW] = { "SPACE \xc2\xb7 ANGLE", "SPACE \xc2\xb7 DISTANCE", "SPACE \xc2\xb7 HEIGHT", "SPACE \xc2\xb7 WIDTH",
    "SPACE \xc2\xb7 MOVE", "SPACE \xc2\xb7 SPEED", "SPACE \xc2\xb7 DEPTH", "SENDS \xc2\xb7 REVERB", "SENDS \xc2\xb7 DELAY", "TRACK \xc2\xb7 PUMP", "TRACK \xc2\xb7 ENERGY" };
  static const char *SPN[8];
  for (int r = 0; r < 8; r++) SPN[r] = SP_BNAME[SP_ORDER[r]];   /* (SPEED slow to fast) */
  for (int t = 0; t < OF_LAYERS; t++) for (int w = 0; w < DAW_LW; w++) {
    int j = DAW_MIX + t * DAW_LW + w;
    daw_name(j, LP[w], LN[t], LS[w], LNM[w]);
    vibe_param p = { daw_id[j], daw_nm[j], 0.0f, 1.0f, 0.0f, "", 0, 0 };
    switch (w) {
    case 0: p.min = -180.0f; p.max = 180.0f; p.unit = "\xc2\xb0"; break;
    case 1: p.def = 0.15f; break;
    case 2: p.min = -1.0f; break;
    case 4: p.max = (float)(MV_COUNT - 1); p.steps = MV_COUNT; p.choices = MOVE_NAME; break;
    case 5: p.max = 7.0f; p.def = 1.0f; p.steps = 8; p.choices = SPN; break;
    case 6: p.def = 0.5f; break;
    case 7: p.def = 0.15f; break;
    case 8: p.def = 0.1f; break;
    case 10: p.def = 0.5f; break;
    default: break;
    }
    daw_list[j] = p; daw_grp[j] = LG[w];
  }
  /* the whole groove */
  static const char *const FADES[5] = { "CUT", "1 BEAT", "2 BEATS", "1 BAR", "2 BARS" };
  int g = DAW_MIX + OF_LAYERS * DAW_LW;
  daw_list[g + 0] = (vibe_param){ "master", "Master", -100.0f, 0.0f, 0.0f, "dB", 0, 0 };
  daw_list[g + 1] = (vibe_param){ "room_size", "Room Size", 0.0f, 1.0f, 0.64f, "", 0, 0 };
  daw_list[g + 2] = (vibe_param){ "room_tone", "Room Tone", 0.0f, 1.0f, 0.5f, "", 0, 0 };
  daw_list[g + 3] = (vibe_param){ "room_amount", "Room Amount", 0.0f, 1.0f, 0.8f, "", 0, 0 };
  daw_list[g + 4] = (vibe_param){ "swing", "Swing", 0.0f, 1.0f, 0.0f, "", 0, 0 };
  daw_list[g + 5] = (vibe_param){ "live_fade", "Live Fade", 0.0f, 4.0f, 3.0f, "", 5, FADES };
  daw_list[g + 6] = (vibe_param){ "evolve", "Evolve", 0.0f, 1.0f, 0.0f, "", 2, ONOFF };
  daw_list[g + 7] = (vibe_param){ "pattern", "Pattern", 1.0f, (float)PT_N, 1.0f, "", PT_N, LN };
  for (int k = 0; k < DAW_G; k++) daw_grp[g + k] = k == 0 ? "GROOVE \xc2\xb7 MASTER" : k <= 3 ? "GROOVE \xc2\xb7 ROOM" : "GROOVE";
  vibe_params(daw_list, DAW_N);
  vibe_param_groups(daw_grp);
}
static float daw_of(int j)
{
  if (j == DAW_MIX - 1) return (float)(u_sel + 1);
  if (j < DAW_MIX) {
    int t = j / DAW_W, w = j % DAW_W;
    return w == 0 ? PUB.level[t] : w == 1 ? PUB.pan[t] : w == 2 ? (float)(PUB.mute[t] != 0) : (float)(PUB.solo[t] != 0);
  }
  int k = j - DAW_MIX;
  if (k < OF_LAYERS * DAW_LW) {
    int t = k / DAW_LW, w = k % DAW_LW;
    switch (w) {
    case 0: return PUB.spb_az[t];
    case 1: return PUB.spb_dist[t];
    case 2: return PUB.spb_h[t];
    case 3: return PUB.width[t];
    case 4: return (float)(PUB.spb_move[t] % MV_COUNT);
    case 5: { int r = 0; for (int q = 0; q < 8; q++) if (SP_ORDER[q] == PUB.spb_bars[t] % 8) r = q; return (float)r; }
    case 6: return PUB.spb_depth[t];
    case 7: return PUB.rev[t];
    case 8: return PUB.dly[t];
    case 9: return PUB.pump[t];
    default: return PUB.energy[t];
    }
  }
  switch (k - OF_LAYERS * DAW_LW) {
  case 0: return -0.5f * (float)PUB.mvol;
  case 1: return ROOM_SIZE;
  case 2: return ROOM_TONE;
  case 3: return SP_AMT;
  case 4: return PUB.swing;
  case 5: return (float)lv_fade;
  case 6: return (float)(PUB.composer == CM_EVOLVES);
  default: return (float)((PUB.pt_cue >= 0 ? PUB.pt_cue : PUB.pt_cur >= 0 ? PUB.pt_cur : 0) + 1);   /* (cued: the one coming) */
  }
}
static void daw_param(int j, float v)                    /* the DAW's automation or a mixer controller */
{
  if (j < 0 || j >= DAW_N) return;
  if (j == DAW_MIX - 1) { int l = (int)(v + 0.5f) - 1; if (l >= 0 && l < OF_LAYERS && PUB.role[l]) { u_sel = l; u_song = 0; } return; }
  if (j < DAW_MIX) {
    int t = j / DAW_W, w = j % DAW_W;
    if (w == 0) set_level(t, v);
    else if (w == 1) set_pan(t, v);
    else if (w == 2) { u_mute[t] = v >= 0.5f; cmd_send(C_MUTE, (uint8_t)t, u_mute[t], 0, 0.0f); }
    else { u_solo[t] = v >= 0.5f; cmd_send(C_SOLO, (uint8_t)t, u_solo[t], 0, 0.0f); }
    return;
  }
  int k = j - DAW_MIX;
  if (k < OF_LAYERS * DAW_LW) {
    int t = k / DAW_LW, w = k % DAW_LW;
    /* (each also written to PUB at once, so daw_sync doesn't send the old value back before the audio flow has it) */
    switch (w) {
    case 0: PUB.spb_az[t] = vd_clamp(v, -180.0f, 180.0f); sp_set(t, 0, PUB.spb_az[t]); break;
    case 1: PUB.spb_dist[t] = vd_clamp(v, 0.0f, 1.0f); sp_set(t, 1, PUB.spb_dist[t]); break;
    case 2: PUB.spb_h[t] = vd_clamp(v, -1.0f, 1.0f); sp_set(t, 2, PUB.spb_h[t]); break;
    case 3: PUB.width[t] = vd_clamp(v, 0.0f, 1.0f); sp_set(t, 6, PUB.width[t]); break;
    case 4: { int m = (int)(v + 0.5f); if (m < 0) m = 0; if (m >= MV_COUNT) m = MV_COUNT - 1; PUB.spb_move[t] = (uint8_t)m; sp_set(t, 3, (float)m); break; }
    case 5: { int r = (int)(v + 0.5f); if (r < 0) r = 0; if (r > 7) r = 7; PUB.spb_bars[t] = SP_ORDER[r]; sp_set(t, 4, (float)SP_ORDER[r]); break; }
    case 6: PUB.spb_depth[t] = vd_clamp(v, 0.0f, 1.0f); sp_set(t, 5, PUB.spb_depth[t]); break;
    case 7: PUB.rev[t] = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_SEND, (uint8_t)t, 0, 0, PUB.rev[t]); break;
    case 8: PUB.dly[t] = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_SEND, (uint8_t)t, 1, 0, PUB.dly[t]); break;
    case 9: set_pump(t, v); PUB.pump[t] = u_pump[t]; break;
    default: set_energy(t, v); PUB.energy[t] = u_energy[t]; break;
    }
    return;
  }
  switch (k - OF_LAYERS * DAW_LW) {
  case 0: { int m = (int)(-v * 2.0f + 0.5f); if (m < 0) m = 0; if (m > 200) m = 200; PUB.mvol = (uint8_t)m; cmd_send(C_MASTER, 0, (uint8_t)m, 0, 0.0f); break; }
  case 1: ROOM_SIZE = vd_clamp(v, 0.0f, 1.0f); break;   /* (the room isn't saved from the DAW: the DAW keeps its automation) */
  case 2: ROOM_TONE = vd_clamp(v, 0.0f, 1.0f); break;
  case 3: SP_AMT = vd_clamp(v, 0.0f, 1.0f); break;
  case 4: PUB.swing = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_SWING, 0, 0, 0, PUB.swing); break;
  case 5: { int f = (int)(v + 0.5f); lv_fade = f < 0 ? 0 : f > 4 ? 4 : f; break; }
  case 6: { int on = v >= 0.5f;
    if (on == (PUB.composer == CM_EVOLVES)) break;
    if (on && PUB.pt_mode != PT_FREE) cmd_send(C_PAT, 0, PO_FREE, 0, 0.0f);   /* (as F5: EVOLVE leaves the chain) */
    PUB.composer = on ? CM_EVOLVES : CM_HOLDS; cmd_send(C_COMPOSER, 0, PUB.composer, 0, 0.0f); break; }
  default: { int p = (int)(v + 0.5f) - 1; if (p < 0 || p >= PT_N) break;
    int now = PUB.pt_cue >= 0 ? PUB.pt_cue : PUB.pt_cur;
    int used; { VIBE_ACQUIRE(); used = PT[p].used != 0; }
    if (p != now && used) { PUB.pt_cue = (int8_t)p; cmd_send(C_PAT, 0, PO_CUE, (uint8_t)p, 0.0f); }   /* (from the next bar) */
    break; }
  }
}
static void daw_sync(void)                               /* what Overfall changed itself: to the DAW (only what differs) */
{
  for (int j = 0; j < DAW_N; j++) { float v = daw_of(j); if (vibe_param_get(j) != v) vibe_param_set(j, v); }
}
static void set_pump(int li, float v)  { u_pump[li] = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_PUMP, (uint8_t)li, 0, 0, u_pump[li]); }
static void set_energy(int li, float v){ u_energy[li] = vd_clamp(v, 0.0f, 1.0f); cmd_send(C_FEEL, (uint8_t)li, F_ENERGY, 0, u_energy[li]); }
#include "of_params.h"
#include "of_learn.h"
#include "of_midiui.h"
#include "of_clkui.h"
#include "of_handui.h"
#include "of_pedalui.h"
/* (15 Dec) HOME's knobs 2–4: the value, said as it turns – NAME then the number then the unit (unit 0: no number) */
static void home_knob_toast(const char *name, int v, const char *unit)
{
  static char b[40]; int n = 0;
  for (const char *p = name; *p && n < 30; p++) b[n++] = *p;
  if (unit) { vg_itoa(v, b + n); n = (int)strlen(b); for (const char *p = unit; *p && n < 38; p++) b[n++] = *p; }
  b[n] = 0; toast(b);
}
#include "of_feelui.h"
#include "of_tapeui.h"
#include "of_xmasui.h"
#include "of_samplingui.h"
#include "of_trackerui.h"
#include "of_spaceui.h"
#include "of_session.h"
/* (14 Dec) opening EDIT or SEQ while the band plays on: once per power-on, where LOOP is – it holds the pattern for you */
static void loop_hint(void)
{
  static uint8_t said;
  if (said || !PUB.playing || PUB.sec_loop) return;
  said = 1; toast("SHIFT + PLAY: LOOP - THE PATTERN HOLDS WHILE YOU EDIT");
}
#include "of_layerui.h"
#include "of_recui.h"
#include "of_sequi.h"
static void ud_ask(int fwd);              /* (of_session.h) */
static void layer_note(int note, int down, float vel);   /* (below) */
static uint8_t spg_bank;
static int spx_held = -1;               /* the sample pad held: DATA turns its effect's setting */                /* the SAMPLE pads' bank: 0 the sixteen, 1 ROBOT ... FORMANT (ENTER on SAMPLE – 28 Nov) */
#include "of_editui.h"
#include "of_trimui.h"
#include "of_sliceui.h"
#include "of_menu.h"
#include "of_songui.h"
#include "of_addui.h"
#include "of_chordui.h"
#include "of_lfoui.h"
#include "of_browse.h"
#include "of_wizui.h"
#include "of_exportui.h"
#include "of_startui.h"
#include "of_nameui.h"
#include "of_songlane.h"
#include "of_tabs.h"
#include "of_tlineui.h"

/* ---- events --------------------------------------------------------------------------------------------------- */
static int u_note_midi;                  /* the note being sent came from MIDI or the DAW (HAND PLAY can let those play along) */
/* what a key, a MIDI note or a pad started, so letting it go ends that – also when another track (or page) was picked meanwhile:
 * the old sound rings until then, the new track plays at once (19 Dec: it rang for ever) */
enum { LN_KEYS, LN_PADS, LN_MIDI, LN_HOST, LN_PAD, LN_N };  /* (by source: the first four as vibe_note_source; LN_PAD: a pad by its number) */
static struct { uint8_t lane, note, key; } ln_own[LN_N][128];  /* lane + 1; key: SX_KEY + 1 or the sample pad's effect + 1, else 0 */
static int ln_src = -1, ln_id, ln_up, ln_show;           /* the event being handled; ln_show: a note shown as a key goes up (EDIT: a tap) */
static void ln_end(int s, int id)
{
  int l = (int)ln_own[s][id].lane - 1; if (l < 0) return;
  ln_own[s][id].lane = 0;
  if (ln_own[s][id].key) { cmd_send(C_SPAD, (uint8_t)l, (uint8_t)(ln_own[s][id].key - 1), ln_own[s][id].note, -1.0f); return; }
  cmd_send(C_NOTE_OFF, (uint8_t)l, ln_own[s][id].note, 0, 0.0f);
  sv_note(l, 0);
}
static void ln_take(int l, int note, int key)
{
  if (ln_src < 0 || ln_up) return;
  ln_end(ln_src, ln_id);
  ln_own[ln_src][ln_id].lane = (uint8_t)(l + 1); ln_own[ln_src][ln_id].note = (uint8_t)note; ln_own[ln_src][ln_id].key = (uint8_t)key;
}
static void layer_note(int note, int down, float vel)
{
  if (down) ln_show = ln_src >= 0 && ln_up;
  if (!down && ln_src >= 0 && !ln_show) {                            /* let go: what this key started (ended by vibe_on_event_ already, if its own) */
    if (!ln_up && ln_own[ln_src][ln_id].lane && !ln_own[ln_src][ln_id].key) ln_end(ln_src, ln_id);   /* (a note only shown: EDIT) */
    return;
  }
  int l = u_sel;
  if (u_song && down && !u_note_midi) {                  /* the GROOVE picked: nothing plays (24 Nov) – a lane must be picked */
    static uint64_t said; if (vibe_frames() - said > (uint64_t)(SR * 3.0f)) { said = vibe_frames(); toast("PICK A TRACK TO PLAY IT"); }
    return;
  }
  if (!PUB.role[l]) {                                    /* (MIDI, with the GROOVE picked: the track picked last – gone: the first there is) */
    if (!u_song) return;
    for (l = 0; l < OF_LAYERS && !PUB.role[l]; l++) ;
    if (l >= OF_LAYERS) return;
  }
  if (spg_lane(l)) {                                     /* a sample lane (28 Nov): the keys play the sample, middle C as it was recorded */
    if (down) ln_take(l, note, SX_KEY + 1);
    cmd_send(C_SPAD, (uint8_t)l, SX_KEY, (uint8_t)note, down ? vd_clamp(vel, 0.1f, 1.0f) : -1.0f);
    return;
  }
  { int kk = sl_track(l) ? PUB.kit[l] : -1;              /* SLICES' CHOP (2 Dec): the keys play its slice at pitch – middle C as recorded */
    if (kk >= 0 && KIT[kk].spare[KS_CHOP] >= 1.0f) { note += CHOP_C - 60; if (note < CHOP_N) note += 12 * ((CHOP_N - note + 11) / 12); if (note > 127) note = 127; } }
  if (down) { ln_take(l, note, 0); sus_join(l); sq_heard(l, note); }
  if (down) cmd_send(C_NOTE_ON, (uint8_t)l, (uint8_t)note, (uint8_t)vd_clamp(vel * 127.0f, 1.0f, 127.0f), u_note_midi ? 1.0f : 0.0f);
  else cmd_send(C_NOTE_OFF, (uint8_t)l, (uint8_t)note, 0, 0.0f);
  sv_note(l, down);
}

/* LIVE (23 Nov; was DROP / FILL): one page for what you do live – two banks of 16 pads, top row first. DRUMS: the fills
 * picked (and one at random), the build-ups, the drum parts out, one-shots. BAND: the drops, the riser, the sweep, the
 * tape stop, the beat repeats, the fades (the lane picked, BASS, HARMONY, MELODY, everything). The page: HOME F3 */
enum { LK_DF, LK_SHOT, LK_STAB, LK_CUT, LK_FADE };
typedef struct { const char *name, *sub; uint8_t kind, arg; } of_lvpad;
/* 25 Nov: one map, no banks – four rows, one kind each: FILLS, DROPS, MOVES, STUTTER (SCENES: the pads' SCENE mode) */
static const of_lvpad LV_PAD[2][16] = {
  { { "ROLL", "FILL", LK_DF, DF_FROLL }, { "TOMS", "FILL", LK_DF, DF_FTOMS }, { "KICKS", "FILL", LK_DF, DF_FKICKS }, { "CRASH", "ONE-SHOT", LK_SHOT, 49 },
    { "DRUMS", "DROP", LK_DF, DF_DDRUMS }, { "BASS", "DROP", LK_DF, DF_DBASS }, { "DRUMS + BASS", "DROP", LK_DF, DF_DBOTH }, { "THE BAND", "DROP", LK_DF, DF_DALL },
    { "RISER", "4 BARS", LK_DF, DF_RISER }, { "BUILD", "4 BARS", LK_DF, DF_BUILD4 }, { "SWEEP", "1 BAR DOWN", LK_DF, DF_SWEEP }, { "TAPE STOP", "HOLD", LK_DF, DF_TAPE },
    { "1/4", "STUTTER", LK_DF, DF_REP4 }, { "1/8", "STUTTER", LK_DF, DF_REP8 }, { "1/16", "STUTTER", LK_DF, DF_REP16 }, { "1/32", "STUTTER", LK_DF, DF_REP32 } },
  { { 0 } } };
static const char *const LV_ROW[4] = { "FILLS", "DROPS", "MOVES", "STUTTER" };
static const uint32_t LV_COL[3][4] = { { 0xD9A441, 0xC0444A, 0x8E6BD6, 0x3FA6A0 }, { 0xC0444A, 0x6C63D9, 0x3FA6A0, 0x8E6BD6 }, { 0x5B8CFF, 0x5B8CFF, 0x5B8CFF, 0x5B8CFF } };
static int lv_bank, lv_fade = 3, lv_build = 70, lv_row;  /* the bank: DRUMS, BAND, SCENES; FADE: CUT, 1 BEAT, 2 BEATS, 1 BAR, 2 BARS; BUILD: how hard, %;
                                                            the row K1-K4 play (DATA picks it – a device without pads, 24 Nov) */
static uint8_t df_held[16];
static uint64_t df_stab_off;                             /* the stab's notes end then */
static uint8_t df_stab_note[OF_LAYERS];

static int lv_in(int g, int l)                           /* lane l in fade group g (0 the picked lane, 1 BASS, 2 HARMONY, 3 MELODY, 4 all) */
{
  int r = PUB.role[l];
  if (!r) return 0;
  switch (g) {
  case 0: return l == u_sel && !u_song;
  case 1: return r == R_BASS;
  case 2: return r == R_CHORDS || r == R_PAD;
  case 3: return r == R_LEAD || r == R_PLUCK || r == R_TAKE;
  default: return 1;
  }
}
static float lv_fade_secs(void)
{
  float beat = 60.0f / (PUB.bpm > 20.0f ? PUB.bpm : 120.0f), bar = beat * (PUB.bl ? PUB.bl : 16) / 4.0f;
  static const float B[5] = { 0, 1, 2, 0, 0 };
  return lv_fade == 3 ? bar : lv_fade == 4 ? bar * 2.0f : B[lv_fade % 5] * beat;
}
/* a pad that is on (or waiting for the line) shows it */
static int df_lit(int p)
{
  if (lv_bank == 2) return (PUB.pt_cur == (p & 15) && PUB.pt_mode != PT_FREE) || (PUB.pt_cue == (p & 15) && ((vibe_frames() / (uint64_t)(SR * 0.15f)) & 1));   /* SCENES: playing, or blinking for the next bar */
  const of_lvpad *d = &LV_PAD[lv_bank & 1][p & 15];
  int o = PUB.df_on;
  switch (d->kind) {
  case LK_CUT: return ((PUB.df_cut | PUB.df_cut >> 4) & d->arg) != 0;
  case LK_FADE: { int any = 0; for (int l = 0; l < OF_LAYERS; l++) if (lv_in(d->arg, l)) { if (!(PUB.lv_out >> l & 1)) return 0; any = 1; } return any; }
  case LK_DF:
    if (d->arg == DF_BUILD2 || d->arg == DF_BUILD4) return PUB.df_build;
    return d->arg == DF_DDRUMS ? (o & 1) && !(o & 2) : d->arg == DF_DBASS ? (o & 2) && !(o & 1) : d->arg == DF_DBOTH ? (o & 3) == 3 : d->arg == DF_DALL ? (o & 4) != 0 : 0;
  default: return 0;
  }
}

static void df_pad(int pad, int down, float vel)
{
  pad &= 15;
  df_held[pad] = (uint8_t)down;
  if (lv_bank == 2) { scene_pad(pad, down); return; }   /* SCENES (the pads' SCENE mode): a saved one plays from the next bar, an empty one saves; held: saves over */
  const of_lvpad *d = &LV_PAD[lv_bank & 1][pad];
  switch (d->kind) {
  case LK_DF: {
    static uint64_t up_at[2][16];
    int b = down, drop = d->arg == DF_DDRUMS || d->arg == DF_DBASS || d->arg == DF_DBOTH || d->arg == DF_DALL;
    uint64_t *u = &up_at[lv_bank & 1][pad];
    if (drop) {                                          /* the drops: a double tap holds them until tapped again */
      if (down && *u && vibe_frames() - *u < (uint64_t)(SR * 0.3f)) b = 2;
      if (!down) *u = vibe_frames();
      if (b == 2) { *u = 0; toast("DROPPED UNTIL YOU TAP AGAIN"); }
      else if (down && df_lit(pad)) toast("DROP OFF");      /* (pressed again: gone at once, waiting or not – of_dropfill.h) */
    } else if (!down && d->arg != DF_TAPE && (d->arg < DF_REP4 || d->arg > DF_REP32)) return;   /* (only TAPE and the repeats are held) */
    cmd_send(C_DF, 0, d->arg, (uint8_t)b, d->arg == DF_BUILD2 || d->arg == DF_BUILD4 ? lv_build / 100.0f : 0.0f);
    return; }
  case LK_CUT:
    if (!down) return;
    { int want = ((PUB.df_cut >> 4) ^ d->arg) & 15; cmd_send(C_DF, 0, DF_CUT, (uint8_t)want, 0.0f); PUB.df_cut = (uint8_t)((PUB.df_cut & 15) | want << 4); }
    return;
  case LK_FADE: {
    if (!down) return;
    int any = 0, in = 0;
    for (int l = 0; l < OF_LAYERS; l++) if (lv_in(d->arg, l)) { any = 1; if (!(PUB.lv_out >> l & 1)) in = 1; }
    if (!any) { toast(d->arg ? "NO SUCH TRACK IN THE BAND" : "PICK A TRACK FIRST (DATA)"); return; }
    float t = lv_fade_secs();
    for (int l = 0; l < OF_LAYERS; l++) if (lv_in(d->arg, l)) {   /* any of them in: all out; all out: all back */
      cmd_send(C_DF, (uint8_t)l, DF_FADE, (uint8_t)!in, t);
      if (in) PUB.lv_out |= (uint16_t)(1u << l); else PUB.lv_out &= (uint16_t)~(1u << l);
    }
    return; }
  case LK_SHOT:                                          /* a one-shot on the first drum layer */
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] == R_DRUMS || PUB.role[l] == R_PERC) {
      if (down) cmd_send(C_NOTE_ON, (uint8_t)l, d->arg, (uint8_t)vd_clamp((vel > 0.0f ? vel : 0.9f) * 127.0f, 1.0f, 127.0f), 0.0f);
      else cmd_send(C_NOTE_OFF, (uint8_t)l, d->arg, 0, 0.0f);
      break;
    }
    return;
  default: break;
  }
  if (!down) return;                                     /* STAB: the band's chord, short, on its chord-playing layers */
  for (int l = 0; l < OF_LAYERS; l++) {
    int r = PUB.role[l];
    if (r != R_CHORDS && r != R_PAD && r != R_LEAD && r != R_BASS && r != R_PLUCK) continue;
    int n = scale_note_ctl(0, r == R_BASS ? 2 : 4);
    df_stab_note[l] = (uint8_t)n;
    cmd_send(C_NOTE_ON, (uint8_t)l, (uint8_t)n, 115, 0.0f);
  }
  df_stab_off = vibe_frames() + (uint64_t)(SR * 0.18f);
}
static void df_tick(void)
{
  if (!df_stab_off || vibe_frames() < df_stab_off) return;
  df_stab_off = 0;
  for (int l = 0; l < OF_LAYERS; l++) if (df_stab_note[l]) { cmd_send(C_NOTE_OFF, (uint8_t)l, df_stab_note[l], 0, 0.0f); df_stab_note[l] = 0; }
}
#include "of_perfui.h"                                  /* (the LIVE page: after its pads) */

/* < > (see the global buttons): pages where there are; the lane only where the page is the lane's */
static int nav_lane_page(void)
{
  if (u_page == PG_MAIN || u_page == PG_FEEL || u_page == PG_SPACE || u_page == PG_TRACKER) return 1;
  if ((u_page == PG_LAYER || u_page == PG_ARP || u_page == PG_LFO || u_page == PG_SEQ) && !lt_ok(u_sel)) return 1;   /* (a sample layer's single pages) */
  return 0;
}
static void sec_open(int h);
static int wiz_event(const vibe_event *e);
static void nav_pages(int d)
{
  if (u_page == PG_PERF) return;                          /* LIVE: one map (25 Nov) */
  if (u_page == PG_SOUND) { int n, env; const of_prow *R = ptab(PUB.engine[u_sel], &n, &env); if (R) { pg_row += d; if (pg_row < 0) pg_row = 0; if (pg_row >= n) pg_row = n - 1; } return; }
  if (u_page == PG_WIZ) {                                /* NEW SONG: the step before / after (BUILD stays F6 or ENTER) */
    if (d > 0 && wz_step == WZ_DONE) return;
    vibe_event f; memset(&f, 0, sizeof f); f.type = VIBE_EV_BUTTON; f.down = 1; f.id = d > 0 ? VB_F6 : VB_F5;   /* (F5 is BACK: F1 is the page's own key – 26 Dec, < did ADD, INSERT, NEW) */
    wiz_event(&f); return;
  }
  /* no pages here: < > walk the list as DATA does, a step at a time – < the one before, > the next (whichever way
     DATA IN LISTS turns the wheel) */
  if (u_page == PG_MENU && m_edit) return;              /* (in a value: DATA changes it, < > leave it alone) */
  vibe_event f; memset(&f, 0, sizeof f);
  f.type = VIBE_EV_ENCODER; f.id = VE_DATA; f.value = (float)wl(d);
  vibe_on_event(&f);
}

/* an ANSWER lane in the band: the pads stay PLAY (it listens to what you play) */
static int u_answers(void) { for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.comp[l] == LC_ANSWER) return 1; return 0; }

/* CHORD LIGHTS (19 Dec): in an empty groove, a CHORDS or PAD track lights the pads that make one of the key's chords – any of
 * them plays it – and shows it on a small piano; knob 4 walks them: the seven triads, then the seven sevenths. Nothing is written */
static int smp_silent(int sm)                            /* a sample with nothing in it yet (at most 960 samples of silence) */
{
  if (sm >= (int)sm_n) return 1;
  if (SMP[sm].len > 960) return 0;
  for (uint32_t i = 0; i < SMP[sm].len; i++) if (sm_pool[SMP[sm].off + i]) return 0;
  return 1;
}
static int ck_i; static uint64_t ck_until;
static int ck_on(int l)
{
  return !u_song && l >= 0 && l < OF_LAYERS && PUB.style1 == 254 && (PUB.role[l] == R_CHORDS || PUB.role[l] == R_PAD) && PUB.engine[l] != E_DRUM && !spg_lane(l);
}
/* its notes as semitones above the key's note, and the pads they are on (counted from the bottom left, as pad_event); returns how many */
static int ck_notes(int semi[4], int place[4])
{
  const int8_t *sc = SCALE[PUB.scale % S_COUNT]; int d = ck_i % 7, n = ck_i >= 7 ? 4 : 3;
  for (int k = 0; k < n; k++) {
    int g = d + 2 * k, s = sc[g % 7] + 12 * (g / 7);
    if (PUB.free && s > 15) s -= 12;                     /* (FREE: sixteen semitones of pads – the top note goes below) */
    semi[k] = s; place[k] = PUB.free ? s : g;
  }
  return n;
}
static int ck_pad(int pad) { int s[4], p[4], n = ck_notes(s, p), at = (3 - pad / 4) * 4 + pad % 4; for (int k = 0; k < n; k++) if (p[k] == at) return 1; return 0; }
static void ck_turn(float t)
{
  static float acc; acc += t; int st = (int)acc; acc -= (float)st;
  if (!st) return;
  ck_i = ((ck_i + st) % 14 + 14) % 14; ck_until = vibe_frames() + (uint64_t)(SR * 3.0f);
}
static void ck_draw(int x, int y, int w, int h)
{
  int s[4], p[4], n = ck_notes(s, p), lo = 99, ww = w / 14; uint32_t lit = 0;
  for (int k = 0; k < n; k++) if (s[k] < lo) lo = s[k];
  for (int k = 0; k < n; k++) { int q = PUB.root % 12 + s[k] - (PUB.root % 12 + lo >= 12 ? 12 : 0); if (q >= 0 && q < 24) lit |= 1u << q; }
  static const uint8_t W[7] = { 0, 2, 4, 5, 7, 9, 11 }, B[5] = { 1, 3, 6, 8, 10 }, BX[5] = { 1, 2, 4, 5, 6 };
  vg_rect(x - 2, y - 1, w + 5, h + 2, WELL);
  for (int i = 0; i < 14; i++) vg_rect(x + i * ww, y, ww - 1, h, lit >> (W[i % 7] + 12 * (i / 7)) & 1 ? TEAL : TEXT2);
  for (int i = 0; i < 10; i++) { int bx = x + (BX[i % 5] + 7 * (i / 5)) * ww - 4; vg_rect(bx - 1, y, 9, h * 3 / 5 + 1, WELL); if (lit >> (B[i % 5] + 12 * (i / 5)) & 1) vg_rect(bx, y, 7, h * 3 / 5, TEAL); }
}
/* a lit pad plays the whole chord (one finger, or the mouse); it sounds until the last lit pad held goes up. Struck once for
 * all of them; another chord picked meanwhile: the next press changes it */
static uint16_t ck_held; static uint8_t ck_nt[4], ck_nn, ck_ln, ck_was;
static void ck_off(void) { for (int k = 0; k < ck_nn; k++) { cmd_send(C_NOTE_OFF, ck_ln, ck_nt[k], 0, 0.0f); sv_note(ck_ln, 0); } ck_nn = 0; }
static int ck_press(int pad, int down, float vel)
{
  uint16_t bit = (uint16_t)(1u << pad);
  if (!down) { if (!(ck_held & bit)) return 0; ck_held &= (uint16_t)~bit; if (!ck_held) ck_off(); return 1; }
  if (u_page == PG_PERF || !ck_on(u_sel) || !ck_pad(pad)) return 0;
  int same = ck_held && ck_nn && ck_ln == u_sel && ck_was == ck_i;
  ck_held |= bit;
  if (same) return 1;
  ck_off();
  int s[4], p[4], n = ck_notes(s, p), o = 4 + kb_octave() - 1; o = o < 0 ? 0 : o > 7 ? 7 : o;
  ck_ln = (uint8_t)u_sel; ck_was = (uint8_t)ck_i;
  for (int k = 0; k < n; k++) { int nt = 12 * (o + 1) + PUB.root % 12 + s[k]; if (nt > 127) nt -= 12; ck_nt[ck_nn++] = (uint8_t)nt; int src = ln_src; ln_src = -1; layer_note(nt, 1, vel > 0.0f ? vel : 0.8f); ln_src = src; }
  return 1;
}
static void pad_event(int pad, int down, float vel)
{
  if (pad >= 0 && pad < 16 && ck_press(pad, down, vel)) return;   /* (CHORD LIGHTS) */
  /* no pad modes (26 Nov): the page says what the pads do – the LIVE page the LIVE map, PATTERNS the patterns (of_songui.h),
     the GROOVE picked mute and solo, a lane picked plays it. SHIFT + a pad saves the band as that pattern (vibe_on_event). */
  if (u_page == PG_PERF) { df_pad(pad, down, vel); return; }
  if (!u_song && spg_lane(u_sel)) {                       /* a sample lane (28 Nov): an effect a pad, ENTER on SAMPLE the second bank */
    int fx = spg_bank ? SX_ROBOT + pad : pad;
    if (fx >= SX_N) return;
    if (down) spx_held = fx; else if (spx_held == fx) spx_held = -1;   /* (held: DATA sets it – 29 Nov) */
    if (down) { ln_take(u_sel, 0, fx + 1); cmd_send(C_SPAD, (uint8_t)u_sel, (uint8_t)fx, 0, vd_clamp(vel, 0.3f, 1.0f)); }   /* (up: ln_end) */
    if (down) toast(SX_NAME[fx]);
    return;
  }
  if (u_song) {
    if (!PUB.role[pad]) return;
    if (down) { u_pad_down[pad] = vibe_frames(); return; }
    uint64_t held = vibe_frames() - u_pad_down[pad];
    if (held > (uint64_t)(SR * 0.4f)) { u_solo[pad] = !u_solo[pad]; cmd_send(C_SOLO, (uint8_t)pad, u_solo[pad], 0, 0.0f); }
    else { u_mute[pad] = !u_mute[pad]; cmd_send(C_MUTE, (uint8_t)pad, u_mute[pad], 0, 0.0f); }
    return;
  }
  {
    int note;
    if (down) {
      int kt = PUB.engine[u_sel] == E_SAMPLE ? PUB.kit[u_sel] : 255, kk = -1;
      if (kt < KIT_MAX) { VIBE_ACQUIRE(); kk = KIT[kt].kind; }
      if (PUB.engine[u_sel] == E_DRUM || kk == SM_KIT) note = PAD_DRUM[pad];   /* drums, a sampled drum kit: the drums */
      else if (kk == SM_SLICE) note = 36 + pad;                                 /* a sliced loop: pad n, slice n */
      else {                                                                  /* a melody: OCT- / OCT+ move the pads as the keys (not drums) */
        int row = 3 - pad / 4, col = pad % 4, o = (PUB.role[u_sel] == R_BASS ? 2 : 4) + kb_octave() - 1;
        o = o < 0 ? 0 : o > 7 ? 7 : o;
        note = PUB.free ? 12 * (o + 1) + PUB.root % 12 + row * 4 + col : scale_note_ctl(row * 4 + col, o);   /* (FREE: all twelve) */
      }
      u_pad_note[pad] = note;
    } else note = u_pad_note[pad];
    layer_note(note, down, vel > 0.0f ? vel : 0.8f);
  }
}


/* RETURN held: from any page or overview straight back to the layers (a running CATCH take is left alone) */
static void go_home(void)
{
  u_help = 0; u_from_start = 0;
  if (CT.state == CT_REC || CT.state == CT_COUNT || CT.state == CT_WAIT) return;
  if (u_page == PG_CATCH) c_kill_preview();
  if (u_page == PG_SAMPLES) cmd_send(C_PREVIEW, 0, 255, 0, 0.0f);
  u_bt = -1; ml_state = ML_OFF;
  u_page = PG_MAIN; u_push_home = 0;
}

static void stage_event(const vibe_event *e);   /* (of_stage.h) */
/* GENERATE (HOME's F4): on a lane, its part written new – it is the composer's again (EVOLVE may vary it); on the
 * GROOVE lane, new chords and every part new. An empty groove's first GENERATE wakes the composer (holding: it waits) */
static void generate(void)
{
  if (!u_song && spg_lane(u_sel)) { toast("A SAMPLE: PLAY IT ON THE KEYS AND PADS"); return; }   /* (28 Nov: no notes to write for it) */
  int any = 0; for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE) any = 1;
  if (!any) { toast("ADD A TRACK FIRST (F1), THEN GENERATE"); return; }
  if (PUB.composer == CM_OFF) { cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f); PUB.composer = CM_HOLDS; }
  if (u_song) {
    if (PUB.pt_mode != PT_FREE) cmd_send(C_PAT, 0, PO_FREE, 0, 0.0f);   /* (a new groove from this part: the band leaves the chain) */
    cmd_send(C_PROG, 0, PO2_NEW, 0, 0.0f);                /* new chords, then every lane written new on them (a new take each) */
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE && PUB.comp[l] != LC_ANSWER) {
      cmd_send(C_LCOMP, (uint8_t)l, LC_AUTO, 0, 0.0f);
      cmd_send(C_WRITE, (uint8_t)l, 255, 0, (float)(wr_busy | (wr_oct + 2) << 4));
    }
    toast("GENERATED: NEW CHORDS, EVERY PART NEW");
    return;
  }
  int l = u_sel;
  if (sl_track(l)) { cmd_send(C_WRITE, (uint8_t)l, 255, 0, (float)(wr_busy | 2 << 4)); toast("SLICES: CHOPPED ANEW - BUSY: HOW WILD"); return; }   /* (2 Dec) */
  if (!PUB.role[l] || PUB.role[l] >= R_TAKE) { toast("A TAKE OR AN INPUT: NOTHING TO GENERATE"); return; }
  if (PUB.comp[l] == LC_ANSWER) { toast("IT ANSWERS WHAT YOU PLAY"); return; }
  cmd_send(C_LCOMP, (uint8_t)l, LC_AUTO, 0, 0.0f);
  cmd_send(C_WRITE, (uint8_t)l, 255, 0, (float)(wr_busy | (wr_oct + 2) << 4));   /* (all bars, its own notes replaced) */
  /* 26 Nov: in a chain the band stays in it – the new part is this part's (it sticks when the chain moves on); it left
     the chain before, and the part it was in looped for ever */
  toast(PUB.pt_mode == PT_SONG ? "GENERATED: A NEW PART, IN THIS PART OF THE CHAIN" : "GENERATED: A NEW PART - SHIFT + F4: HOW");
}
/* SHIFT + F4: the picked track's GENERATE page, on ALL BARS as F4 writes */
static void gen_page(void)
{
  int l = u_sel;
  if (u_song) { toast("PICK A TRACK FIRST (DATA)"); return; }
  if (!PUB.role[l] || PUB.role[l] >= R_TAKE) { toast("A TAKE OR AN INPUT: NOTHING TO GENERATE"); return; }
  u_page = PG_SEQ; sq_tab = 1; wr_all = 1; loop_hint();
}

/* SAVE (2 Dec, F2 with GROOVE picked): the band as it is into a pad – tap it (the pads show the taken ones in their
   colours); F2 again: the next free one; RETURN: not. Nothing else ever goes into a pattern. */
static int nx_free_pad(int after);
static void home_save(void)
{
  if (u_pt_arm && vibe_frames() < u_pt_arm) {
    u_pt_arm = 0; int k = nx_free_pad(-1);
    if (k < 0) { toast("16 PATTERNS: TAP ONE TO SAVE OVER IT"); u_pt_arm = vibe_frames() + (uint64_t)(SR * 8.0f); return; }
    pt_save(k); return;
  }
  u_pt_arm = vibe_frames() + (uint64_t)(SR * 8.0f);
  toast("SAVE: TAP A PAD - F2 AGAIN: THE NEXT FREE ONE");
}
/* NEXT (25 Nov; on PATTERNS' F3 since 2 Dec): the groove grows part by part. The part you're in is kept (a pad of its
   own, at the end of the chain, if it has none yet); the next part goes into the next free pad, at the end of the chain,
   as a copy – COPY, or VARY / BUILD / BREAK / NEW CHORDS of it – and you're in it: what you change sticks to it. */
static int sg_n(void);                    /* (of_songui.h) */
static int nx_open, nx_sel;
enum { NX_COPY, NX_VARY, NX_BUILD, NX_BREAK, NX_CHORDS, NX_N };
static const char *const NX_NAME[NX_N] = { "COPY", "VARY", "BUILD", "BREAK", "NEW CHORDS" };
static const char *const NX_WHAT[NX_N] = { "THE SAME, YOURS TO CHANGE", "THE SAME CHORDS, EVERY PART NEW", "FULLER: EVERY PART BUSIER",
                                           "DRUMS AND BASS OUT, THE REST PLAYS ON", "NEW CHORDS, EVERY PART NEW ON THEM" };
static int nx_free_pad(int after) { VIBE_ACQUIRE(); for (int k = after + 1; k < PT_N; k++) if (!PT[k].used) return k; return -1; }
static void nx_rewrite(void)                              /* every lane written new (the composer's, its own notes replaced) */
{
  for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE && PUB.comp[l] != LC_ANSWER) {
    cmd_send(C_LCOMP, (uint8_t)l, LC_AUTO, 0, 0.0f);
    cmd_send(C_WRITE, (uint8_t)l, 255, 0, (float)(wr_busy | (wr_oct + 2) << 4));
  }
}
static void nx_go(int how)
{
  int n = sg_n(), a = -1;
  int in_pat = PUB.pt_mode != PT_FREE && PUB.pt_cur >= 0;
  if (!in_pat) {                                          /* the part you're in: kept first */
    a = nx_free_pad(-1);
    if (a < 0) { toast("16 PARTS: THE GROOVE IS FULL"); return; }
    cmd_send(C_PAT, 0, PO_KEEP, (uint8_t)a, (float)n); n++;
  }
  int b = nx_free_pad(a);
  if (b < 0) { toast("16 PARTS: THE GROOVE IS FULL"); return; }
  if (PUB.composer == CM_EVOLVES) { cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f); PUB.composer = CM_HOLDS; }   /* (a part stays as you made it) */
  cmd_send(C_PAT, 0, PO_KEEP, (uint8_t)b, (float)n);       /* the next part: a copy, at the end of the chain – you're in it */
  switch (how) {
  case NX_VARY: nx_rewrite(); break;
  case NX_BUILD:
    for (int l = 0; l < OF_LAYERS; l++) if (PUB.role[l] && PUB.role[l] < R_TAKE) {
      cmd_send(C_FEEL, (uint8_t)l, F_DENSITY, 0, 0.85f); cmd_send(C_FEEL, (uint8_t)l, F_ENERGY, 0, 0.85f);
      if (u_mute[l]) { u_mute[l] = 0; cmd_send(C_MUTE, (uint8_t)l, 0, 0, 0.0f); }
    }
    nx_rewrite(); break;
  case NX_BREAK:
    for (int l = 0; l < OF_LAYERS; l++) { int r = PUB.role[l];
      if (r == R_DRUMS || r == R_PERC || r == R_BASS) { u_mute[l] = 1; cmd_send(C_MUTE, (uint8_t)l, 1, 0, 0.0f); } }
    break;
  case NX_CHORDS: cmd_send(C_PROG, 0, PO2_NEW, 0, 0.0f); nx_rewrite(); break;
  default: break;
  }
  { static char m[40]; int k = 0; for (const char *q = "PART "; *q; q++) m[k++] = *q;
    char nb[4]; vg_itoa(n + 1, nb); for (const char *q = nb; *q; q++) m[k++] = *q;
    m[k++] = ':'; m[k++] = ' '; for (const char *q = NX_NAME[how % NX_N]; *q; q++) m[k++] = *q; m[k] = 0; toast(m); }
}
static void nx_from_patterns(void) { u_page = PG_MAIN; u_song = 1; nx_open = 1; nx_sel = NX_COPY; }
static int nx_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_ENCODER) {
    if (e->id == VE_DATA || e->id == VE_1) { int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0; if (e->id == VE_DATA) d = wl(d);
      nx_sel += d; if (nx_sel < 0) nx_sel = 0; if (nx_sel >= NX_N) nx_sel = NX_N - 1; }
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if (e->id == VB_ENTER || e->id == VB_DATA_PUSH || e->id == VB_F2) { nx_open = 0; nx_go(nx_sel); return 1; }
  if (e->id == VB_RETURN || e->id == VB_HOME || (e->id >= VB_F1 && e->id <= VB_F6)) { nx_open = 0; return 1; }
  return 0;
}
static void draw_next(void)
{
  int x = 60, y = 52, w = 360, rh = 34, h = 44 + NX_N * rh + 24;
  vg_round(x, y, w, h, 8, PANEL); vg_round(x, y, w, 4, 2, TEAL);
  vg_text("NEXT PART", x + 16, y + 12, VG_BOLD, FOAM, VG_LEFT);
  vg_text("PUSH: GO  RETURN: BACK", x + w - 14, y + 14, VG_SMALL, FAINT, VG_RIGHT);
  for (int i = 0; i < NX_N; i++) {
    int yy = y + 40 + i * rh, sel = i == nx_sel;
    if (sel) { vg_rect(x + 8, yy, w - 16, rh - 3, PANEL2); vg_rect(x + 8, yy, 3, rh - 3, TEAL); }
    vg_text(NX_NAME[i], x + 20, yy + 2, VG_BOLD, sel ? FOAM : TEXT2, VG_LEFT);
    of_text_fit(NX_WHAT[i], x + 20, yy + 18, VG_SMALL, sel ? TEXT2 : DIM, VG_LEFT, w - 40);
  }
}

/* THE WORDMARK (docs/logo/logo.svg's "overfall": foam and teal) where the name goes – blended over what is there */
static int draw_wordmark(int x0, int y0)
{
  for (int y = 0; y < WM_H; y++) for (int x = 0; x < WM_W; x++) {
    int k = y * WM_W + x, a = (WM_IMG[k >> 1] >> ((k & 1) ? 0 : 4)) & 15;
    int X = x0 + x, Y = y0 + y;
    if (!a || X < 0 || Y < 0 || X >= of_w || Y >= of_h) continue;
    uint32_t c = x < WM_SPLIT ? FOAM : TEAL;
    uint16_t *d = of_fb + Y * of_w + X;
    int dr = (*d >> 11) << 3, dg = ((*d >> 5) & 63) << 2, db = (*d & 31) << 3;
    int r = dr + (((int)(c >> 16 & 255) - dr) * a) / 15, g = dg + (((int)(c >> 8 & 255) - dg) * a) / 15, b = db + (((int)(c & 255) - db) * a) / 15;
    *d = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
  }
  return WM_W;
}

/* THE BOOT SCREEN: docs/logo/bootscreen.svg at start-up, 2 s – any press skips it */
static uint8_t u_boot = 1;
static uint64_t u_demo_msg;             /* THE DEMO started: the big message until then (27 Nov) */
static void demo_msg(void) { u_demo_msg = vibe_frames() + (uint64_t)(SR * 5.0f); }
static void draw_demo_msg(void)
{
  if (!u_demo_msg || vibe_frames() >= u_demo_msg) return;
  vg_round(20, 96, 440, 104, 8, TEAL_D);
  of_text_fit("SONGS AT STARTUP CAN BE", 240, 108, VG_BIG, FOAM, VG_CENTER, 420);
  of_text_fit("TURNED OFF IN MENU > SYSTEM", 240, 150, VG_BIG, FOAM, VG_CENTER, 420);
}
/* the boot screen gone: with THE DEMO playing at start, 5 s to say where it is turned off (25 Nov) */
static void boot_done(void)
{
  u_boot = 0;
  if ((pw_mode == PW_DEMO && gs_demo) || (pw_mode == PW_SONG && ss_songboot)) demo_msg();
  else if (pw_mode == PW_TUNE) toast("SONGS AT STARTUP CAN BE TURNED OFF IN MENU > SYSTEM");   /* (small: the start page's list is under it) */
}
static void draw_boot(uint16_t *fb)
{
  for (int i = 0; i < 480 * 320; i++) fb[i] = 0;
  int x0 = (480 - BOOT_W) / 2, y0 = (320 - BOOT_H) / 2;
  for (int y = 0; y < BOOT_H; y++) for (int x = 0; x < BOOT_W; x++) {
    int k = y * BOOT_W + x, g = (BOOT_IMG[k >> 1] >> ((k & 1) ? 0 : 4)) & 15;
    if (g) fb[(y0 + y) * 480 + x0 + x] = (uint16_t)(((g * 31 / 15) << 11) | ((g * 63 / 15) << 5) | (g * 31 / 15));
  }
}

static void tz_push(void)                                /* (the DATA push, as if pressed) */
{
  vibe_event p = { 0 }; p.type = VIBE_EV_BUTTON; p.id = VB_DATA_PUSH; p.down = 1; vibe_on_event(&p); p.down = 0; vibe_on_event(&p);
}
static void tz_tap(int x, int y)
{
  for (int i = tz_n - 1; i >= 0; i--) {                  /* (the last drawn on top) */
    const of_tz *z = &TZ[i];
    if (x < z->x || x >= z->x + z->w || y < z->y || y >= z->y + z->h) continue;
    switch (z->kind) {
    case TZ_TRACK:                                       /* HOME: that track (the GROOVE track: -1); the one picked: its page */
      if (z->v < 0) { if (u_song) tz_push(); else u_song = 1; }
      else if (!u_song && u_sel == z->v) tz_push(); else { u_song = 0; u_sel = z->v; }
      return;
    case TZ_PAGE: { int l = u_sel; lt_tab t[LT_MAX]; int n = lt_build(l, t), c = lt_cur(l, t, n) + z->v;   /* the track's pages: < > */
      if (c >= 0 && c < n) lt_go(l, t[c]); return; }
    case TZ_ADD:   if (ad_sel == z->v) tz_push(); else ad_sel = z->v; return;
    case TZ_FILE:  if (sf_sel == z->v) tz_push(); else sf_sel = z->v; return;
    case TZ_MENU:  if (m_edit) return; if (m_sel == z->v) tz_push(); else m_sel = z->v; return;
    case TZ_INSTR: instr_pick(u_sel, z->v); return;
    case TZ_SNDPG: pg_row = z->v; return;                 /* (SOUND: that part of the sound) */
    case TZ_PICK:  u_sel = z->v; return;                  /* (a row of track letters: that track) */
    case TZ_LFO:   lf_tab = z->v; return;
    case TZ_STYLE: if (sty_sel == z->v) tz_push(); else sty_sel = z->v; return;
    case TZ_SLICE: sl_sel[u_sel] = (uint8_t)z->v; cmd_send(C_NOTE_ON, (uint8_t)u_sel, (uint8_t)(36 + z->v), 100, 0.0f); return;   /* (SLICES: that slice, heard) */
    }
  }
}
static void vibe_on_event_(const vibe_event *e);
/* (14 Dec) the keys below the host's lowest octave: the SDK keeps the keyboard at C2 and up (octave 0..7); OCT- at C2
   goes on down here, to C1, C0 and C-1 (note 0, MIDI's bottom), OCT+ back up. Only the VIBE's own keys (and the melody
   pads) move – MIDI in plays the notes it sends. A key keeps the shift it was pressed with until it is let go */
static uint8_t kb_low;                                   /* octaves below the host's 0 */
static uint8_t kb_prev = 1;                              /* the host's octave before this OCT press (it starts at 1) */
static uint8_t kb_off[128];                              /* a held key's shift, in semitones */
static int kb_octave(void) { return (int)vibe_keys_octave_get() - (int)kb_low; }   /* 0 = C2, -1 = C1 … */
static void kb_oct_button(const vibe_event *e)
{
  if (e->type != VIBE_EV_BUTTON || !e->down || (e->id != VB_OCT_DOWN && e->id != VB_OCT_UP)) return;
  int o = vibe_keys_octave_get();
  if (e->id == VB_OCT_DOWN && kb_prev == 0 && o == 0 && kb_low < 3) kb_low++;
  else if (e->id == VB_OCT_UP && kb_low) { kb_low--; vibe_keys_octave(0); }   /* (the host went up to 1: back to 0) */
  kb_prev = (uint8_t)vibe_keys_octave_get();
}
#include "of_nav.h"
void vibe_on_event(const vibe_event *e)                  /* (3 Dec: what was heard as it was touched – REC puts a note there) */
{
  uint32_t h0 = cmd_heard; uint8_t k0 = cmd_hk; uint64_t fr;
  if (vibe_event_heard(&fr)) { cmd_heard = (uint32_t)fr; cmd_hk = 1; } else cmd_hk = 0;
  kb_oct_button(e);
  if (u_page == PG_MAIN) nav_n = 0;           /* (RETURN held, or a page that closed itself) */
  nav_place was = nav_here(); int kept = nav_keeps(&was); unsigned nt = nav_turn;   /* (where this event finds you: RETURN's way back) */
  if (e->type == VIBE_EV_NOTE && e->midi[1] == VIBE_NOTE_KEYS && e->id < 128 && (kb_low || kb_off[e->id])) {
    vibe_event n = *e;
    if (e->down) kb_off[e->id] = (uint8_t)(12 * kb_low);
    int t = (int)e->id - kb_off[e->id];
    if (!e->down) kb_off[e->id] = 0;
    n.id = (uint8_t)(t < 0 ? 0 : t);
    vibe_on_event_(&n);
  } else vibe_on_event_(e);
  if (nt == nav_turn) nav_event(e, &was, kept);
  cmd_heard = h0; cmd_hk = k0;                           /* (an event made inside another keeps the outer one's) */
}
static void vibe_on_event_in(const vibe_event *e);
static void vibe_on_event_(const vibe_event *e)
{
  int s0 = ln_src, i0 = ln_id, u0 = ln_up;                /* (an event made inside another: K1-K6's notes) */
  ln_src = e->type == VIBE_EV_NOTE && e->midi[1] < LN_PAD && e->id < 128 ? e->midi[1] : e->type == VIBE_EV_PAD && e->id < 16 ? LN_PAD : -1;
  ln_id = e->id; ln_up = !e->down; ln_show = 0;
  int mine = 0;
  if (ln_src >= 0 && ln_up) {
    mine = ln_own[ln_src][ln_id].lane != 0; ln_end(ln_src, ln_id);
    if (ln_src == LN_PAD) { if (spx_held == ln_id || spx_held == SX_ROBOT + ln_id) spx_held = -1; mine |= ck_press(ln_id, 0, 0.0f); }
  }
  if (!(mine && ln_src == LN_PAD)) vibe_on_event_in(e);  /* (a pad that played has nothing else to do as it goes up: it muted a track, GROOVE picked meanwhile) */
  ln_src = s0; ln_id = i0; ln_up = u0;
}
static void vibe_on_event_in(const vibe_event *e)
{
  if (e->type == VIBE_EV_PARAM) { daw_param(e->id, e->value); return; }   /* SDK 11: the mixer from outside */
  if (e->type == VIBE_EV_ENCODER && u_toast_knob >= 0 && e->id == u_toast_knob) { u_toast_until = 0; u_toast_knob = -1; }   /* (the hint done) */
  if (e->type == VIBE_EV_TOUCH) { if (e->id == VIBE_TOUCH_DOWN && !u_boot) tz_tap(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e)); return; }   /* (SDK 29) */
  daw_sync();                                            /* (what the last event changed: to the DAW) */
  if (u_boot) {                                          /* the boot screen: a press only ends it */
    int press = (e->type == VIBE_EV_BUTTON || e->type == VIBE_EV_PAD || e->type == VIBE_EV_NOTE) && e->down;
    if (press || e->type == VIBE_EV_ENCODER) { boot_done(); return; }
  }
  { static uint8_t held;                                 /* F1–F4 under the knobs (2 Dec): an F-key with nothing of its own steps the knob over it (SHIFT: back) */
    if (e->type == VIBE_EV_BUTTON && e->id >= VB_F1 && e->id <= VB_F4) {
      int i = e->id - VB_F1;
      if (!e->down) { if (held >> i & 1) { held &= (uint8_t)~(1u << i); return; } }
      else if (!(u_fk >> i & 1) && (u_kn >> i & 1)) {
        held |= (uint8_t)(1u << i);
        vibe_event k; memset(&k, 0, sizeof k); k.type = VIBE_EV_ENCODER; k.id = VE_1 + i; k.value = u_shift ? -1 : 1;
        vibe_on_event(&k); return;
      }
    } }
  if (e->type == VIBE_EV_PAD && u_shift && e->id < 16 && !(u_page == PG_SONG && u_sg_view == 1)) {   /* SHIFT + a pad: the band now saved as that pattern (26 Nov) */
    if (e->down) pt_save(e->id);
    return;
  }
  { static int sv_pad = -1;                              /* after SAVE (F2 on GROOVE): the pad tapped gets the band (its release too) */
    if (e->type == VIBE_EV_PAD && !e->down && e->id == sv_pad) { sv_pad = -1; return; }
    if (e->type == VIBE_EV_PAD && e->down && u_page == PG_MAIN && e->id < 16 && u_pt_arm && vibe_frames() < u_pt_arm) { u_pt_arm = 0; sv_pad = e->id; pt_save(e->id); return; } }
  if (u_page == PG_EDIT && edit_event(e)) return;       /* EDIT: the pads are the steps (of_editui.h) */
  u_sync();
  /* a touch of yours (not PLAY, STOP, the way round – HOME, MENU, RETURN, < >, DATA): a loaded demo or song file is yours now */
  if ((e->type == VIBE_EV_BUTTON && e->down && e->id != VB_PLAY && e->id != VB_STOP && e->id != VB_HOME && e->id != VB_MENU && e->id != VB_RETURN
       && e->id != VB_LEFT && e->id != VB_RIGHT && e->id != VB_DATA_PUSH && e->id != VB_SHIFT && e->id != VB_ENTER && u_page != PG_SAMPLES && u_page != PG_START)
      || (e->type == VIBE_EV_ENCODER && e->id != VE_DATA) || (e->type == VIBE_EV_PAD && e->down) || (e->type == VIBE_EV_NOTE && e->down)) gs_user = 1;
  e = lt_rewrite(e);                                     /* inside a layer's tab: DATA is the framed knob */
  if (e->type == VIBE_EV_STAGE) { if (e->id <= VIBE_STAGE_WHEEL) stage_event(e); return; }   /* the stage (of_stage.h) */
  if (!(e->type == VIBE_EV_BUTTON && e->id == VB_SHIFT)) { int id; if (vf_event(e, &id) != VF_NO) return; }   /* FOCUS took it */
  if (e->type == VIBE_EV_BUTTON && e->id == VB_SHIFT) { u_shift = e->down; return; }
  /* PLAY KEYS (SDK 28): SHIFT + K1-K6 play the first six steps of the groove's KEY and SCALE (all thirteen – the VIBE's
     own list has ten, so Overfall plays them itself: vibe_play_keys(0)), as notes from the keys – on the lane picked,
     recorded, followed, answered as any; SHIFT + RETURN locks them (K1-K6 play without SHIFT), again: back */
  { static int lock; static uint8_t held[6];
    if (e->type == VIBE_EV_BUTTON && e->id == VB_RETURN && u_shift) {
      if (e->down) { lock = !lock; toast(lock ? "PLAY KEYS: K1-K6 PLAY THE KEY (SHIFT + RETURN: BACK)" : "PLAY KEYS OFF: K1-K6 ARE THE PAGES AGAIN"); }
      return; }
    if (e->type == VIBE_EV_BUTTON && e->id >= VB_K1 && e->id <= VB_K6 && (u_shift || lock || held[e->id - VB_K1])) {
      int k = e->id - VB_K1;
      if (e->down) held[k] = (uint8_t)scale_note_ctl(k, 4); else if (!held[k]) return;
      vibe_event n = { VIBE_EV_NOTE, held[k], (uint8_t)e->down, { 0, VIBE_NOTE_KEYS, 0 }, 0.8f };
      if (!e->down) held[k] = 0;
      vibe_on_event(&n);
      return; } }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_HOME) {   /* HOME: the layers first, always; there: the controls, the scopes, the mixer */
    if (u_page != PG_MAIN) { go_home(); return; }
    if (u_help == 3 && CT.state != CT_REC && CT.state != CT_COUNT && CT.state != CT_WAIT) { u_help = 0; u_page = PG_MENU; m_sec = -1; return; }   /* (10 Dec: MENU is the round's last stop – the VIBE FM Mk1 has no MENU key) */
    u_help = (u_help + 1) % 4;
    return;
  }
  /* SHIFT + STOP: UNDO, SHIFT + REC: REDO, on every page (19 Dec: SHIFT + DATA never came here, the SDK walks the soft keys with it,
     and the VIBE FM Mk1 has no < >; SHIFT + < > still do it where there are). Not while something records: STOP stops that. */
  { static uint8_t held;
    if (e->type == VIBE_EV_BUTTON && (e->id == VB_STOP || e->id == VB_REC)) {
      uint8_t m = e->id == VB_STOP ? 1 : 2;
      if (!e->down) { if (held & m) { held &= (uint8_t)~m; return; } }
      else if (u_shift && !PUB.rec_state && CT.state == CT_IDLE && u_page != PG_START && u_page != PG_NAME && u_page != PG_WIZ && u_page != PG_EXPORT) { held |= m; ud_ask(m == 2); return; }
    } }
  if (u_page == PG_TRIM && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && trim_event(e)) return;
  if (u_page == PG_SLICE && e->type != VIBE_EV_NOTE && slice_event(e)) return;   /* SLICES (2 Dec) */   /* TRIM: A and B are the cut */
  if (u_page == PG_NAME && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && name_event(e)) return;   /* NAME: the keyboard has every button */
  /* the global buttons: the same on every page and over the scopes and the mixer */
  if (e->type == VIBE_EV_BUTTON && !e->down && e->id == VB_PLAY) u_play_at = 0;
  if (e->type == VIBE_EV_BUTTON && !e->down && e->id == VB_REC) u_rec_at = 0;
  if (e->type == VIBE_EV_BUTTON && e->id == VB_RETURN) u_ret_down = e->down ? vibe_frames() | 1u : 0;   /* (held: go_home) */
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_PLAY && u_shift) {   /* SHIFT + PLAY: LOOP this section / pattern */
    int on = !PUB.sec_loop;
    cmd_send(C_PAT, 0, PO_LOOPSEC, 0, on ? 1.0f : 0.0f); PUB.sec_loop = (uint8_t)on;
    toast(on ? "LOOP: THIS PATTERN HOLDS AS IT IS - TAKE YOUR TIME (SHIFT + PLAY: GO ON)" : "LOOP OFF: THE GROOVE GOES ON");
    return;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_PLAY || e->id == VB_STOP)) {
    if (u_page == PG_START) u_page = PG_MAIN;          /* PLAY on the start page: as it is */
    if (u_roll_play && e->id == VB_PLAY && !u_playing) {   /* power-on's random groove: rolled when you press (COMPOSE: from intro to outro) */
      new_groove();
      if (u_roll_play == 2) { cmd_send(C_ARC, 0, 0, 0, (float)FORM_AUTO); PUB.composer = CM_EVOLVES; }
    }
    u_roll_play = 0;
    if (e->id == VB_STOP && (PUB.rec_state || CT.state == CT_COUNT || CT.state == CT_WAIT || CT.state == CT_REC)) {
      /* (14 Dec) STOP during a count-in or a recording: the click and the recording stop, and the band – a count-in is
         thrown away (nothing was played yet), a take running keeps what it has */
      ln_play(0); u_playing = 0; cmd_send(C_PLAY, 0, 0, 0, 0.0f);   /* (first: the take then ends now, not at a bar line) */
      if (PUB.rec_state) cmd_send(C_REC, (uint8_t)(PUB.rec_layer < OF_LAYERS ? PUB.rec_layer : 0), RO_STOP, 0, 0.0f);
      if (CT.state == CT_COUNT || CT.state == CT_WAIT) cmd_send(C_CT_CANCEL, 0, 0, 0, 0.0f);
      else if (CT.state == CT_REC) cmd_send(C_CT_STOP, 0, 0, 0, 0.0f);
      toast("REC STOPPED");
      return;
    }
    if (e->id == VB_STOP && (XM_PLAYING || XM_REQ || xm_wait >= 0)) {   /* (5 Dec) the power-on jingle: STOP stops it (it only bowed out to PLAY) */
      XM_REQ = 2;
      if (!u_playing && !PUB.playing) return;
    }
    if ((a_host_led || a_host_lost) && !PUB.playing) u_playing = 0;   /* (the host or the session stopped it, not a key here) */
    a_host_lost = 0;
    if (e->id == VB_STOP && PUB.playing) u_playing = 1;   /* (5 Dec) the band runs, whatever the view thought: STOP pauses it, not back to the top */
    if (e->id == VB_STOP && !u_playing) {               /* STOP when stopped: back to the top */
      cmd_send(C_PLAY, 0, 2, 0, 0.0f); toast("BACK TO THE START");
      return;
    }
    ln_play(e->id != VB_STOP && !PUB.playing);           /* (the session's start and stop, by what sounds) */
    if (e->id == VB_STOP) u_playing = 0; else u_playing = !u_playing;
    if (u_playing) { play_start(); u_play_at = vibe_frames() | 1u; } else cmd_send(C_PLAY, 0, 0, 0, 0.0f);
    if (!u_playing) toast("PAUSED: PLAY GOES ON, STOP AGAIN: BACK TO THE START");
    /* (26 Nov: the pads no longer turn to MUTE when the band runs – the GROOVE picked mixes, a lane picked plays it) */
    return;
  }
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_REC) {
    u_help = 0;
    if (u_page == PG_CATCH) catch_event(e);         /* recording, the review: stop, RETRY */
    else if (CT.state == CT_REC || CT.state == CT_COUNT || CT.state == CT_WAIT) lane_rec(-1);   /* (elsewhere: stops it) */
    /* (29 Nov) on a lane: its notes – a count-in, then the keys, pads or MIDI (REC SET: how); a sample lane's SAMPLE page:
       its sample. Elsewhere: nothing to record into (a take: ADD › A TAKE) – a running REC still stops */
    else if (PUB.rec_state) sq_rec_toggle();
    else if (u_page == PG_LAYER && spg_lane(u_sel)) lane_rec(u_sel);
    else if (u_on_layer_page() || u_page == PG_SEQ) { sq_rec_toggle(); u_rec_at = vibe_frames() | 1u; }
    /* (19 Dec) HOME: the track picked, as on its pages; a sample track only while it is empty – a press here never takes a sample away */
    else if (u_page == PG_MAIN && !u_song && u_sel >= 0 && u_sel < OF_LAYERS && PUB.role[u_sel]) {
      if (!spg_lane(u_sel)) { sq_rec_toggle(); u_rec_at = vibe_frames() | 1u; }
      else if (smp_silent(PUB.smp[u_sel])) lane_rec(u_sel);
      else toast("IT HAS A SAMPLE: A NEW ONE ON ITS PAGE (DATA PUSH), REC");
    }
    else toast("REC: PICK A TRACK (DATA), THEN REC");
    return;
  }
  /* Mk1: HOME on HOME goes round to MENU (the round's last stop) */
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_MENU) {
    if (u_help) { u_help = 0; u_page = PG_MENU; m_sec = -1; return; }
    if (u_page == PG_MENU) u_page = PG_MAIN;
    else if (CT.state != CT_REC && CT.state != CT_COUNT && CT.state != CT_WAIT) { c_kill_preview(); if (u_page == PG_SAMPLES) cmd_send(C_PREVIEW, 0, 255, 0, 0.0f); u_page = PG_MENU; m_sec = -1; }
    return;
  }
  if (e->type == VIBE_EV_MEDIA) { sb_media(e); return; }
  if (e->type == VIBE_EV_PEDAL) { pedal_event(e); return; }
  if (e->type == VIBE_EV_CLOCK) { ck_pulse_seen(e->value); cmd_send(C_CLK_PULSE, 0, 0, 0, e->value); return; }
  if (e->type == VIBE_EV_MIDI) { midi_in_raw(e); return; }
  if (e->type == VIBE_EV_SAVE) { ss_host_save(); return; }
  if (e->type == VIBE_EV_NOTE && midi_in_note(e)) return;
  if (e->type == VIBE_EV_BUTTON && e->down && e->id == VB_RETURN) {
    if (ml_state != ML_OFF) { ml_arm(); return; }        /* MIDI LEARN armed: RETURN cancels it (10 Dec: the Mk1 has no ENTER) */
    if (u_page == PG_SONG && u_pt_arm && vibe_frames() < u_pt_arm) { u_pt_arm = 0; toast("NOT SAVED"); return; }   /* (PATTERNS' SAVE: not after all) */
    if (u_page == PG_SOUND && ps_on) { ps_close(u_sel, 0); return; }   /* PRESETS: your sound back, still on SOUND */
    if (u_page == PG_LAYER && ipop_on(u_sel)) { ipop_back(); return; }   /* the INSTRUMENT list: the one you had, as it was (29 Nov) */
    if (u_help) u_help = 0;
    else if (u_from_start && (u_page == PG_MENU || u_page == PG_WIZ)) { u_from_start = 0; m_edit = 0; m_sec = -1; u_page = PG_START; }   /* (came from the start page: back there) */
    else if (u_page == PG_CLKIN && md_sel == MD_PPQ && u_ret_from_midi) { u_ret_from_midi = 0; u_page = PG_MIDI; }
    else if (u_page == PG_MIDI || u_page == PG_PEDAL || u_page == PG_CLKIN || u_page == PG_CREDITS) u_page = PG_MENU;
    else if (u_page == PG_HAND) u_page = PG_SONGSET;    /* (HAND PLAY: on the GROOVE lane now, its TEMPO page) */
    else if (u_page == PG_BROWSE) br_back(0);
    else if (u_page == PG_WIZ) u_page = PG_MENU;
    else if (u_page == PG_EXPORT) u_page = PG_MENU;
    else if (lt_page(u_page) && lt_ok(u_sel) && u_pick < 0 && !sv_open) { go_home(); u_bt = -1; }   /* a layer's tabs: back to the layers */
    else if (u_page == PG_SOUND || u_page == PG_ARP || u_page == PG_LFO || u_page == PG_SEQ) u_page = PG_LAYER;
    else if (u_page == PG_REC) u_page = u_rec_from_seq ? PG_SEQ : PG_MENU;
    else if (u_page == PG_FEEL || u_page == PG_TRACKER || u_page == PG_SPACE || u_page == PG_LAYER) u_page = PG_MAIN;
    else if (u_page == PG_MENU && m_edit) m_edit = 0;           /* out of the value, back to walking the menu */
    else if (u_page == PG_LIVE && u_pick >= 0) u_pick = -1;     /* ADD's chooser closes, nothing added */
    else if (u_page == PG_LIVE && u_bt >= 0) { u_bt = -1; u_page = u_fx_back; }
    else if (u_page == PG_SAMPLES) { if (!sb_up()) { cmd_send(C_PREVIEW, 0, 255, 0, 0.0f); u_page = sb_songs && u_from_start ? PG_START : sb_songs ? PG_MENU : PG_MAIN; if (sb_songs) u_from_start = 0; sb_songs = 0; } else sf_sel = 0; }
    else if (u_page == PG_CHORDS) u_page = ch_from_menu ? PG_MENU : PG_MAIN;
    else if (u_page == PG_START && sp_gen) sp_gen = 0;         /* (GENERATE's settings: back to the list) */
    else if (u_page == PG_START) go_home();                     /* the start page: as it is */
    else if (u_page == PG_MENU && m_sec >= 0) { m_hsel = m_sec; m_sec = -1; }   /* a section: back to the list */
    else if (u_page == PG_MENU || u_page == PG_SONG || u_page == PG_TLINE || u_page == PG_ADD || u_page == PG_PERF || (u_page == PG_LIVE && u_bt < 0)) u_page = PG_MAIN;
    else if (u_page == PG_CATCH && c_lane_mode) { if (CT.state == CT_DONE && A.stage == 2) c_lane_leave(0); }   /* (the review: kept) */
    else if (u_page == PG_CATCH) { if (CT.state != CT_REC && CT.state != CT_COUNT && CT.state != CT_WAIT) { c_kill_preview(); u_page = PG_MAIN; } }
    return;
  }
  if (u_help == 3 && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD) { mixer_event(e); return; }
  if ((u_help == 2 || u_help == 1) && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD) return;
  /* the same on every page: the layer with < > (a lane's pages: the pages; TAPE: TAPE / STRETCH), tempo on A, swing on B */
  /* Mk1: SHIFT + STOP undo, SHIFT + REC redo */
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_LEFT || e->id == VB_RIGHT) && u_shift) {   /* SHIFT + < UNDO, SHIFT + > REDO */
    ud_ask(e->id == VB_RIGHT);
    return;
  }
  /* < > the same everywhere: the page before / after where there are pages (a lane's tabs, TAPE / STRETCH, LIVE 1 /
     LIVE 2, a sample layer's SOUND, NEW SONG's steps); the lane where the page is a lane's (HOME, FEEL, SPACE,
     TRACKER); elsewhere a step through the list, as DATA – never a lane changed out of sight */
  /* Mk1: DATA (pages, tabs, lists), F5 / F6 on NEW SONG's steps, A picks the track */
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_LEFT || e->id == VB_RIGHT) && lt_page(u_page) && lt_ok(u_sel) && !sv_open && u_pick < 0) { lt_event(e); return; }
  if (e->type == VIBE_EV_BUTTON && (e->id == VB_LEFT || e->id == VB_RIGHT) && !nav_lane_page()) {   /* Mk1: as above */ if (e->down) nav_pages(e->id == VB_RIGHT ? 1 : -1); return; }
  if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_LEFT || e->id == VB_RIGHT)) {   /* Mk1: A */
    int list[OF_LAYERS], n = active_list(list), at = 0;
    for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
    at += e->id == VB_RIGHT ? 1 : -1;
    if (at < 0) at = 0;
    if (at >= n) at = n - 1;
    if (n) u_sel = list[at];
    return;
  }
  if (e->type == VIBE_EV_ENCODER && e->id == VE_DATA && spx_held >= 0 && !u_song && spg_lane(u_sel)) {   /* a sample pad held + DATA: its setting */
    int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    sxp_set(spx_held, u_sxp[spx_held] + d * (u_shift ? 8 : 1)); int v = u_sxp[spx_held];
    { static char t[48]; int n = 0; const char *q = SX_NAME[spx_held]; while (*q && n < 24) t[n++] = *q++; t[n++] = ':'; t[n++] = ' '; sx_text(spx_held, v, t + n); toast(t); }
    return;
  }
  if (e->type == VIBE_EV_ENCODER && (e->id == VE_A || e->id == VE_B) && u_page == PG_LAYER && !u_song && spg_lane(u_sel) && spg_event(e)) return;   /* (28 Nov: the SAMPLE page's A and B are its cut – they went to TEMPO and SWING) */
  /* UI-GUIDE (SDK 29, 30 Nov): A the track, B its sound – as on every Vibe; SHIFT + A the tempo, SHIFT + B the swing.
     On SEQ: A the step, B the note, DATA pushed sets it (as knob 1, knob 2, ENTER) */
  if (u_page == PG_SEQ && !u_song && sq_tab == 0 && !u_shift && e->type == VIBE_EV_ENCODER && (e->id == VE_A || e->id == VE_B)) {
    vibe_event r = *e; r.id = e->id == VE_A ? VE_1 : VE_2; if (seq_event(&r)) return; }
  if (u_page == PG_SEQ && !u_song && sq_tab == 0 && e->type == VIBE_EV_BUTTON && e->id == VB_DATA_PUSH) {
    if (e->down) { vibe_event r = *e; r.id = VB_ENTER; seq_event(&r); } return; }
  if (u_page == PG_TRIM && e->type == VIBE_EV_ENCODER && (e->id == VE_A || e->id == VE_B)) { /* (TRIM: the cut's own) */ }
  else if (e->type == VIBE_EV_ENCODER && e->id == VE_A && u_shift) { user_tempo(bpm_step(e->value)); return; }
  else if (e->type == VIBE_EV_ENCODER && e->id == VE_B && u_shift) { cmd_send(C_SWING, 0, 0, 0, vd_clamp(PUB.swing + e->value * 0.01f, 0.0f, 1.0f)); return; }
  else if (e->type == VIBE_EV_ENCODER && e->id == VE_A) {   /* the track: the GROOVE on top, then the tracks */
    int list[OF_LAYERS], n = active_list(list), at = 0, d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0;
    for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
    if (u_song) { if (d > 0 && n) { u_song = 0; u_sel = list[0]; } }
    else if (d < 0 && at == 0 && u_page == PG_MAIN) u_song = 1;
    else { at += d; if (at < 0) at = 0; if (at >= n) at = n - 1; if (n) u_sel = list[at]; }
    return;
  }
  else if (e->type == VIBE_EV_ENCODER && e->id == VE_B && u_song) { b_skip(e->value); return; }   /* the GROOVE picked: B skips through the song */
  else if (e->type == VIBE_EV_ENCODER && e->id == VE_B) { int d = e->value > 0 ? 1 : e->value < 0 ? -1 : 0; if (d) instr_step(u_sel, d); return; }   /* its sound */
  /* K1-K6: the selected layer's pages, from wherever a layer is in view */
  if (e->type == VIBE_EV_BUTTON && e->down && e->id >= VB_K1 && e->id <= VB_K6 && u_page != PG_PERF && u_page != PG_MENU && u_page != PG_CATCH && u_page != PG_SAMPLES && u_page != PG_SONG && u_page != PG_TLINE
      && u_page != PG_MIDI && u_page != PG_PEDAL && u_page != PG_CLKIN && u_page != PG_HAND && u_page != PG_REC && u_page != PG_ADD && u_page != PG_CREDITS && u_page != PG_CHORDS && u_page != PG_WIZ && u_page != PG_EXPORT && lpage_key(e->id)) return;
  if (u_page == PG_ADD && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && add_event(e)) return;
  if (u_page == PG_SONGSET && sty_open && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && songset_event(e)) return;   /* (STYLE's list: DATA is its) */
  if (lt_event(e)) return;                               /* a layer's (or the SONG lane's) tabs: DATA turns them */
  if (u_page == PG_CHORDS && e->type != VIBE_EV_NOTE && chords_event(e)) return;
  if (u_page == PG_SONG && e->type != VIBE_EV_NOTE && song_event(e)) return;
  if (u_page == PG_TLINE && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && tline_event(e)) return;
  if (u_page == PG_LAYER && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && layer_event(e)) return;
  if (u_page == PG_MIX && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && mix_event(e)) return;
  if (u_page == PG_SOUND && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && sound_event(e)) return;
  if (u_page == PG_ARP && e->type != VIBE_EV_NOTE && arp_event(e)) return;
  if (u_page == PG_LFO && e->type != VIBE_EV_NOTE && lfo_event(e)) return;
  if (u_page == PG_BROWSE && e->type != VIBE_EV_NOTE && browse_event(e)) return;
  if (u_page == PG_WIZ && e->type != VIBE_EV_NOTE && wiz_event(e)) return;
  if (nx_open && (u_page != PG_MAIN || nx_event(e))) { if (u_page != PG_MAIN) nx_open = 0; else return; }   /* NEXT's choice */
  if (u_pt_arm && u_page == PG_MAIN && e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_RETURN || e->id == VB_HOME)) { u_pt_arm = 0; toast("NOT SAVED"); return; }
  if (u_page == PG_START && e->type != VIBE_EV_NOTE && start_event(e)) return;
  if (u_page == PG_SONGSET && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && songset_event(e)) return;
  if (u_page == PG_EXPORT && e->type != VIBE_EV_NOTE && export_event(e)) return;
  if (u_page == PG_MENU && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && menu_event(e)) return;
  if (u_page == PG_LIVE && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && live_event(e)) return;
  if (u_page == PG_SPACE && e->type != VIBE_EV_NOTE && space_event(e)) return;
  if (u_page == PG_TRACKER && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && tracker_event(e)) return;
  if (u_page == PG_FEEL && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && feel_event(e)) return;
  if (u_page == PG_PEDAL && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && pedal_page_event(e)) return;
  if (u_page == PG_CLKIN && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && clkin_event(e)) return;
  if (u_page == PG_HAND && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && hand_event(e)) return;
  if (u_page == PG_REC && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && rec_event(e)) return;
  if (u_page == PG_SEQ && e->type != VIBE_EV_NOTE && seq_event(e)) return;
  if (u_page == PG_MIDI && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && midi_event(e)) return;
  if (u_page == PG_SAMPLES && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && sample_event(e)) return;
  if (u_page == PG_CATCH && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && catch_event(e)) return;
  if (u_page == PG_CREDITS && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && credits_event(e)) return;
  if (u_page == PG_PERF && e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PAD && perf_event(e)) return;
  /* one rule for the DATA push on a lane's pages (27 Nov): the page's own (ARP on, a SEQ step, SPACE's lanes...) – else
     the next page, after the last HOME, as turning DATA would page (LAYER and SOUND did it, LFO, FX, FEEL, MIX... did nothing) */
  if (lt_page(u_page) && lt_ok(u_sel) && e->type == VIBE_EV_BUTTON && e->id == VB_DATA_PUSH && !u_shift) {
    if (e->down) { lt_tab t[LT_MAX]; int n = lt_build(u_sel, t), c = lt_cur(u_sel, t, n) + 1; if (c >= n) go_home(); else lt_go(u_sel, t[c]); }
    return;
  }
  /* what a page did not take is not HOME's: its F keys, ENTER, DATA and knobs work on HOME only (the keys, the pads and
     OCT stay everywhere) – else an F key on CREDITS opened LIVE, a knob there changed the picked lane's sound unseen */
  if (u_page != PG_MAIN && ((e->type == VIBE_EV_BUTTON && e->id != VB_OCT_DOWN && e->id != VB_OCT_UP) || e->type == VIBE_EV_ENCODER)) return;
  /* on a layer's or the GROOVE lane's tabs, ENTER and a DATA push the page did not take are not the main page's */
  if (lt_page(u_page) && lt_ok(u_sel) && e->type == VIBE_EV_BUTTON && (e->id == VB_ENTER || e->id == VB_DATA_PUSH)) return;
  switch (e->type) {
  case VIBE_EV_NOTE:
    u_note_midi = e->midi[1] == VIBE_NOTE_MIDI || e->midi[1] == VIBE_NOTE_HOST;
    layer_note(e->id, e->down, e->value);
    u_note_midi = 0;
    break;
  case VIBE_EV_PAD:
    if (ml_state == ML_PICK && e->id < OF_LAYERS) { if (e->down) { ml_pick(e->id, MLP_MUTE); ml_pad_held = e->id + 1; } break; }   /* MIDI LEARN: a layer's mute */
    if (!e->down && ml_pad_held == e->id + 1) { ml_pad_held = 0; break; }   /* (and that pad's release) */
    if (e->id < 16) pad_event(e->id, e->down, e->value);
    break;
  case VIBE_EV_ENCODER: {
    float t = e->value;
    if (e->id == VE_DATA) {                              /* the lanes: SONG on top, then the layers */
      int list[OF_LAYERS], n = active_list(list), at = 0;
      for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
      int d = wl(t > 0 ? 1 : (t < 0 ? -1 : 0));
      if (u_song) { if (d > 0 && n) { u_song = 0; u_sel = list[0]; } }
      else if (d < 0 && at == 0) u_song = 1;
      else {
        at += d;
        if (at < 0) at = 0;
        if (at >= n) at = n - 1;
        if (n) u_sel = list[at];
      }
    } else if (u_song && e->id == VE_1) {                /* HOME takes a direction: knob 1 alone – on the GROOVE, the master volume */
      static float acc; acc += t;                         /* (a knob may turn in fractions: they add up) */
      int st = (int)acc; acc -= (float)st;
      if (st) { int v = (int)PUB.mvol - st; if (v < 0) v = 0; if (v > 200) v = 200;
        cmd_send(C_MASTER, 0, (uint8_t)v, 0, 0.0f); PUB.mvol = (uint8_t)v; }
    } else if (ml_state == ML_PICK && e->id >= VE_1 && e->id <= VE_4) {
      static const uint8_t P[4] = { MLP_LEVEL, MLP_INSTR, MLP_PUMP, MLP_ENERGY };
      ml_pick(u_sel, P[e->id - VE_1]);                 /* MIDI LEARN: this knob of the selected layer */
    } else if (e->id == VE_1 && !u_song) set_level(u_sel, u_level[u_sel] + t * 0.01f);   /* on a lane, its volume; the rest is in the lane (ENTER) */
    /* (15 Dec) knobs 2–4 on HOME – on a track as on a mixer channel: PLACE (Siren Space's angle), REVERB, DELAY; on the
       GROOVE: TEMPO, SWING, ENERGY (the whole band's) */
    else if (!u_song && u_sel >= 0 && u_sel < OF_LAYERS && PUB.role[u_sel] && e->id >= VE_2 && e->id <= VE_4) {
      int l = u_sel;
      if (e->id == VE_2) { float a = PUB.spb_az[l] + t * 3.0f; while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; PUB.spb_az[l] = a; sp_set(l, 0, a);
        int d = (int)(a + (a < 0 ? -0.5f : 0.5f)); home_knob_toast(d < 0 ? "PLACE L " : d > 0 ? "PLACE R " : "PLACE CENTRE", d < 0 ? -d : d, d ? "" : 0); }
      else if (e->id == VE_3) { PUB.rev[l] = vd_clamp(PUB.rev[l] + t * 0.01f, 0.0f, 1.0f); cmd_send(C_SEND, (uint8_t)l, 0, 0, PUB.rev[l]); home_knob_toast("REVERB ", (int)(PUB.rev[l] * 100.0f + 0.5f), " %"); }
      else if (ck_on(l) && !u_shift) ck_turn(t);                     /* (an empty groove's chords track: the chord the pads show; SHIFT: its DELAY) */
      else { PUB.dly[l] = vd_clamp(PUB.dly[l] + t * 0.01f, 0.0f, 1.0f); cmd_send(C_SEND, (uint8_t)l, 1, 0, PUB.dly[l]); home_knob_toast("DELAY ", (int)(PUB.dly[l] * 100.0f + 0.5f), " %"); }
    } else if (u_song && e->id == VE_2) { float b = bpm_step(e->value); user_tempo(b); home_knob_toast("TEMPO ", (int)(b + 0.5f), " BPM"); }
    else if (u_song && e->id == VE_3) { float s = vd_clamp(PUB.swing + t * 0.01f, 0.0f, 1.0f); cmd_send(C_SWING, 0, 0, 0, s); home_knob_toast("SWING ", (int)(s * 100.0f + 0.5f), " %"); }
    else if (u_song && e->id == VE_4) {
      float sum = 0.0f; int k = 0;
      for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && PUB.role[i] != R_INPUT && PUB.role[i] != R_AUDIO) { float v = vd_clamp(fl_to(i, F_ENERGY) + t * 0.01f, 0.0f, 1.0f); fl_set(i, F_ENERGY, v); sum += v; k++; }
      if (k) home_knob_toast("ENERGY ", (int)(sum / k * 100.0f + 0.5f), " %");
    }
    break; }
  case VIBE_EV_BUTTON:
    if (!e->down) break;
    switch (e->id) {
    case VB_F2: if (u_shift) ud_ask(0); else if (u_song) home_save(); else if (ed_ok(u_sel)) ed_open(); else toast("A TAKE OR AN INPUT: NO STEPS TO EDIT"); break;   /* NEXT on GROOVE (TAKE gone, 25 Nov: it only made a new lane – REC does that) */
    case VB_F1:
      if (u_shift) new_groove();
      else u_page = PG_ADD;                              /* ADD: any kind of layer */
      break;
    case VB_F3: if (u_shift) { ud_ask(1); break; } u_page = PG_PERF; break;                 /* LIVE: fills, builds, drops, fades (its page gives the pads its map; the mode stays) */
    case VB_F4:
      if (u_shift) { gen_page(); break; }                  /* SHIFT + F4 (18 Dec): how it is written – the GENERATE page, 17 pages along before */
      generate(); break;                       /* GENERATE: the lane's part new (on the GROOVE lane: the whole band, new chords too) */
    case VB_F5:                                          /* EVOLVE: the band keeps varying as it plays – or stays as it is */
      if (u_shift) { u_page = PG_MENU; m_sec = -1; break; }   /* SHIFT + F5: the MENU (the Box has no MENU key) */
      if (PUB.composer == CM_EVOLVES && PUB.pt_mode == PT_FREE) { cmd_send(C_COMPOSER, 0, CM_HOLDS, 0, 0.0f); PUB.composer = CM_HOLDS; toast("EVOLVE OFF: THE BAND STAYS AS IT IS"); }
      else { if (PUB.pt_mode != PT_FREE) cmd_send(C_PAT, 0, PO_FREE, 0, 0.0f); cmd_send(C_COMPOSER, 0, CM_EVOLVES, 0, 0.0f); PUB.composer = CM_EVOLVES; toast(PUB.pt_mode != PT_FREE ? "EVOLVE: THIS PART VARIES, THE CHAIN STOPS (F6, F1: THE CHAIN AGAIN)" : "EVOLVE: THE BAND KEEPS VARYING (YOUR OWN TRACKS STAY)"); }
      break;
    case VB_ENTER: case VB_DATA_PUSH:                    /* the selected layer's page; SHIFT: ENTER learns, DATA cues */
      if (u_shift && e->id == VB_ENTER) { ml_arm(); break; }   /* SHIFT + ENTER: MIDI LEARN (Mk1: MENU › MIDI LEARN) */
      if (u_shift) { cue_toggle(); break; }              /* SHIFT + DATA push: CUE */
      if (u_song) { ss_tab = SS_TEMPO; u_page = PG_SONGSET; }   /* the SONG lane's tabs */
      else if (PUB.role[u_sel]) { u_page = PG_LAYER; u_push_home = e->id == VB_DATA_PUSH; }
      break;
    case VB_OCT_DOWN: case VB_OCT_UP: {                  /* the host moved the keys; say where they are */
      static char ob[24]; int o = kb_octave() + 2, n = 0;
      const char *p = "KEYS AND PADS FROM C"; while (*p) ob[n++] = *p++;
      if (o < 0) { ob[n++] = '-'; o = -o; }
      ob[n++] = (char)('0' + o % 10); ob[n] = 0;
      toast(ob);
      break; }
    case VB_F6:
      if (u_shift) {                                     /* SHIFT + F6: delete the selected layer – press twice */
        static uint64_t armed; static int armed_for = -1;
        int l = u_sel;
        if (!PUB.role[l]) break;
        if (armed_for == l && vibe_frames() - armed < (uint64_t)(SR * 2.0f)) {
          if (PUB.role[l] == R_INPUT) { if (LV2.on && LV2.slot == l) u_live_mode2 = -1; else u_live_mode = -1; }
          cmd_send(C_TAKE_KILL, (uint8_t)l, 1, 0, 0.0f); ml_drop_sound(l, -1);
          u_mute[l] = 0; u_solo[l] = 0; u_lboard_n[l] = 0;
          armed_for = -1;
          toast("TRACK DELETED");
          int list[OF_LAYERS], n = active_list(list);
          for (int i = 0; i < n; i++) if (list[i] != l) { u_sel = list[i]; break; }
        } else {
          static char msg[40]; int n = 0;
          const char *a = "SHIFT + F6 AGAIN: DELETE "; while (*a) msg[n++] = *a++;
          msg[n++] = (char)('0' + (l + 1) / 10); msg[n++] = (char)('0' + (l + 1) % 10); msg[n++] = ' ';
          for (const char *p = lane_rname(l); *p; p++) msg[n++] = *p;
          msg[n] = 0;
          toast(msg); armed = vibe_frames(); armed_for = l;
        }
        break;
      }
      u_song = 1; u_page = PG_SONG; u_sg_view = 1;       /* F6 CHAIN: the chain (3 Dec: it opened PATTERNS) */
      break;
    default: break;
    }
    break;
  default: break;
  }
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */
static void hbar(int x, int y, int w, int h, float v, uint32_t on, uint32_t off)
{
  vg_rect(x, y, w, h, off);
  int f = (int)(w * vd_clamp(v, 0.0f, 1.0f));
  if (f > 0) vg_rect(x, y, f, h, on);
}

/* chord name of a scale degree, e.g. "Am7" */
static void ch_name_in(int deg, int seventh, int root, int scale, char *out)
{
  const int8_t *sc = SCALE[scale % S_COUNT];
  int r = sc[deg % 7], t = sc[(deg + 2) % 7], f = sc[(deg + 4) % 7], sv = sc[(deg + 6) % 7];
  int third = (t - r + 12) % 12, fifth = (f - r + 12) % 12, sev = (sv - r + 12) % 12;
  const char *nm = NOTE_NAME[(root + r) % 12];
  int n = 0;
  while (*nm) out[n++] = *nm++;
  if (fifth == 6 && seventh && sev == 10) { const char *q = "m7b5"; while (*q) out[n++] = *q++; out[n] = 0; return; }   /* (half-diminished) */
  if (fifth == 6) { out[n++] = 'd'; out[n++] = 'i'; out[n++] = 'm'; }
  else if (third == 3) out[n++] = 'm';
  if (seventh) {
    if (sev == 11 && third == 4) { out[n++] = 'm'; out[n++] = 'a'; out[n++] = 'j'; }
    out[n++] = '7';
  }
  out[n] = 0;
}
static void chord_name(int deg, int seventh, char *out) { ch_name_in(deg, seventh, PUB.root, PUB.scale, out); }

/* a bar's chord, colour and all: Ebm11, E7, Abmaj7, Bb, Cm9 */
static int bar_semi(int bar) { bar %= OF_MAXBARS; return PUB.hx[bar] ? PUB.hx[bar] - 1 : SCALE[PUB.scale % S_COUNT][PUB.prog[bar] % 7]; }
static int bar_kind(int bar)
{
  bar %= OF_MAXBARS;
  int k = PUB.hq[bar] & 15;
  if (k && k < CQ_COUNT) return k;
  if (PUB.hx[bar]) return CQ_MAJ;
  const int8_t *sc = SCALE[PUB.scale % S_COUNT]; int d = PUB.prog[bar] % 7, r = sc[d];
  int t = (sc[(d + 2) % 7] - r + 12) % 12, f = (sc[(d + 4) % 7] - r + 12) % 12, sv = (sc[(d + 6) % 7] - r + 12) % 12;
  { int e = PUB.hq[bar] >> 4; return f == 6 ? CQ_DIM : t == 3 ? CQ_MIN : (e > CE_TRIAD && e != CE_ADD9 && sv == 10) ? CQ_DOM : CQ_MAJ; }   /* (V9 in a major key: a dominant) */
}
static void bar_name(int bar, char *out)
{
  bar %= OF_MAXBARS;
  int x = PUB.hx[bar], k0 = PUB.hq[bar] & 15, e = PUB.hq[bar] >> 4, sev = PUB.seventh, plain = !ext_bar_ok(PUB.prog, bar);
  if (plain) {                      /* a plain bar: as the composer plays it (of_comp.h chord_notes) */
    int kk = k0 ? k0 : x ? CQ_MAJ : -1;
    if (!PUB.puser && e != CE_AUTO && kk != CQ_DOM) e = CE_AUTO;
    if (e == CE_AUTO) sev = 0;
  }
  if (!x && !k0 && e == CE_AUTO && sev < 2) { chord_name(PUB.prog[bar] % 7, sev, out); return; }
  if (!x && !k0 && e == CE_AUTO) e = ext_up(PUB.prog[bar] % 7, sev, SCALE[PUB.scale % S_COUNT]);   /* (the CHORDS knob: 9THS and up) */
  int k = bar_kind(bar);
  if (plain && !k0 && !x && k == CQ_DOM && !PUB.puser) k = CQ_MAJ;   /* (its ninth taken: no longer a dominant – a plain V) */
  if (e == CE_AUTO) e = (sev || k == CQ_DOM) ? CE_7 : CE_TRIAD;
  if (!x && !k0 && e == CE_7) { chord_name(PUB.prog[bar] % 7, 1, out); return; }   /* (the scale's own seventh) */
  static const char *const SUF[CQ_COUNT][CE_COUNT] = {
    { "", "", "maj7", "maj9", "maj7#11", "maj13", "add9" }, { "", "", "maj7", "maj9", "maj7#11", "maj13", "add9" },
    { "m", "m", "m7", "m9", "m11", "m13", "madd9" }, { "7", "7", "7", "9", "9", "13", "7" },
    { "dim", "dim", "m7b5", "m7b5", "m7b5", "m7b5", "dim" }, { "sus4", "sus4", "7sus4", "9sus4", "11", "13sus4", "sus2" } };
  const char *nm = NOTE_NAME[(PUB.root + bar_semi(bar)) % 12], *sf = SUF[k][e];
  int n = 0; while (*nm) out[n++] = *nm++; while (*sf) out[n++] = *sf++; out[n] = 0;
}
/* its roman numeral: IV, bVII, iv, II7 (lower case: minor) */
/* a chord's numeral as a degree of the key (24 Nov): the key's own I-VII whatever the mode (PHRYGIAN's second is II, not
   bII); one from outside the key: a degree sharpened or flattened (#II, bV). Lower case: minor, o: diminished */
static void roman_in_key(int semi, int kind, char *out)
{
  static const char *const RN[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
  static const char *const RL[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
  const int8_t *sc = SCALE[PUB.scale % S_COUNT];
  int s = (semi % 12 + 12) % 12, d = -1, acc = 0, n = 0;
  for (int k = 0; k < 7; k++) if (sc[k] % 12 == s) d = k;
  if (d < 0) for (int k = 0; k < 7; k++) if ((sc[k] + 1) % 12 == s) { d = k; acc = 1; }   /* #: a degree raised … */
  if (d < 0) for (int k = 0; k < 7; k++) if ((sc[k] + 11) % 12 == s) { d = k; acc = -1; } /* … else b: one lowered */
  if (d < 0) { d = 0; }
  if (acc) out[n++] = acc > 0 ? '#' : 'b';
  for (const char *q = (kind == CQ_MIN || kind == CQ_DIM) ? RL[d] : RN[d]; *q; q++) out[n++] = *q;
  if (kind == CQ_DIM) out[n++] = 'o';
  out[n] = 0;
}
static void bar_roman(int bar, char *out) { roman_in_key(bar_semi(bar), bar_kind(bar), out); }

/* The step line, on every screen just under the top: the bar's 16 steps across the full width (the step now lit, the
 * steps played this bar dim teal, the beats marked), and under it a hairline with how far we are in the pattern – the
 * 4-bar loop, the song section's bars when a form runs, the pattern's when one holds. Stopped: the steps unlit. y: the steps' top line. */
static void draw_stepline(int y)
{
  int step = PUB.step;
  int cur = step < 0 ? -1 : step % g_bl, cw = 480 / g_bl;  /* (the METER's bar: its sixteenths, its beats) */
  for (int s = 0; s < g_bl; s++) {
    uint32_t c = s == cur ? FOAM : (cur >= 0 && s < cur) ? TEAL_D : (mt_beat(s) ? FAINT : LINE);
    vg_rect(s * 480 / g_bl + 1, y, cw - 2, s == cur ? 3 : 2, c);
  }
  if (step < 0) return;
  int pat = PUB.pt_mode != PT_FREE && PUB.pt_cur >= 0;
  int bars = pat ? (PUB.pt_len ? PUB.pt_len : OF_BARS) : PUB.form ? (PUB.sec_len > 0 ? PUB.sec_len : 1) : OF_BARS;
  int bar = pat ? PUB.pt_bar % bars : PUB.form ? PUB.sec_bar % bars : (step / g_bl) % OF_BARS;
  int pos = bar * g_bl + cur + 1, len = bars * g_bl;
  vg_rect(0, y + 4, 480, 1, LINE);
  vg_rect(0, y + 4, 480 * pos / len, 1, TEAL);
  for (int b = 1; b < bars; b++) vg_rect(480 * b / bars, y + 3, 1, 2, DIM);   /* the bar lines in the pattern */
}

static void draw_topbar(void)
{
  char buf[24];
  vg_rect(0, 0, 480, 26, PANEL);
  const int Y = 3;
  if (u_page == PG_START || (u_page == PG_NAME && nm_then >= 0)) { draw_wordmark(8, 5); return; }   /* (the start page: nothing set up yet – no key, tempo, song) */
  /* from the right: the samples' memory, the load, the beat, the tempo */
  int xr = 476;
  float ld = PUB.load;                                     /* two small bars, one over the other: the load (amber when */
  hbar(xr - 24, 6, 24, 5, ld, ld > 0.85f ? WARN : TEAL, LINE);   /* high), the samples' memory (MENU > SYSTEM: the numbers) */
  hbar(xr - 24, 14, 24, 5, (float)sm_top / (float)SM_POOL, FOAM, LINE);
  xr -= 32;
  int step = PUB.step;
  int nbt = 0, beat = -1;                                 /* the METER's beats, the one now lit */
  for (int s = 0; s < g_bl; s++) if (mt_beat(s)) { if (step >= 0 && s <= step % g_bl) beat = nbt; nbt++; }
  for (int b = nbt - 1; b >= 0; b--) { xr -= 6; vg_rect(xr, 10, 4, 6, b <= beat ? TEAL : LINE); }
  xr -= 14;
  if (PUB.playing) vg_tri(xr, 7, xr, 19, xr + 9, 13, TEAL); else vg_rect(xr, 8, 9, 9, DIM);
  xr -= 6;
  xr -= vg_text(vg_itoa((int)(PUB.bpm + 0.5f), buf), xr, Y, VG_BOLD, FOAM, VG_RIGHT) + 6;
  vg_rect(xr, 6, 1, 14, LINE);
  /* from the left: the name, the key, the chord, where the song is */
  int x = 8;
  x += draw_wordmark(x, 5) + 6;
  vg_rect(x, 6, 1, 14, LINE); x += 7;
  x += vg_text(NOTE_NAME[PUB.root % 12], x, Y, VG_BOLD, FOAM, VG_LEFT) + 4;
  x += vg_text(SCALE_NAME[PUB.scale % S_COUNT], x, Y, VG_BOLD, FOAM, VG_LEFT) + 8;
  int chords_on = PUB.composer != CM_OFF;                  /* (the composer off: no chord of its own to show) */
  if (chords_on) { bar_name(PUB.chord_bar, buf); x += vg_text(buf, x, Y, VG_BOLD, TEAL, VG_LEFT) + 6; }
  vg_rect(x, 6, 1, 14, LINE); x += 7;
  int psect = 255; if (PUB.pt_mode == PT_SONG && PUB.pt_cur >= 0) { VIBE_ACQUIRE(); psect = PT[PUB.pt_cur % PT_N].sect; }
  if (psect < SC_COUNT) {
    /* the groove's sequence: the section its pattern is, and its bar */
    int n = 0; for (const char *p = SECT_NAME[psect]; *p; p++) buf[n++] = *p;
    buf[n++] = ' '; buf[n] = 0;
    x += vg_text(buf, x, Y, VG_BOLD, WARN, VG_LEFT);
    char b2[8]; vg_itoa(PUB.pt_bar + 1, b2); n = (int)strlen(b2); b2[n++] = '/'; vg_itoa(PUB.pt_len, b2 + n);
    if (x + vg_text_width(b2, VG_SMALL) < xr - 4) x += vg_text(b2, x, Y, VG_SMALL, FOAM, VG_LEFT) + 6;
    if (PUB.sec_loop && x + 34 < xr) vg_text("LOOP", x, Y, VG_BOLD, WARN, VG_LEFT);
  } else if (PUB.pt_mode != PT_FREE && PUB.pt_cur >= 0) {
    /* a pattern holds or the song runs: which, and its bar */
    int n = 0;
    if (PUB.pt_mode == PT_SONG) { buf[n++] = 'S'; buf[n++] = (char)('0' + (PUB.sg_slot + 1) / 10 % 10); buf[n++] = (char)('0' + (PUB.sg_slot + 1) % 10); buf[n++] = ' '; }
    buf[n++] = 'P'; buf[n++] = (char)('0' + (PUB.pt_cur + 1) / 10); buf[n++] = (char)('0' + (PUB.pt_cur + 1) % 10); buf[n] = 0;
    x += vg_text(buf, x, Y, VG_BOLD, TEAL, VG_LEFT);
    if (PUB.pt_dirty) vg_round(x + 1, Y + 6, 6, 6, 3, WARN);   /* (3 Dec) changed, not saved */
    x += 10;
    char b2[8]; vg_itoa(PUB.pt_bar + 1, b2); n = (int)strlen(b2); b2[n++] = '/'; vg_itoa(PUB.pt_len, b2 + n);
    if (x + vg_text_width(b2, VG_SMALL) < xr - 4) vg_text(b2, x, Y, VG_SMALL, FOAM, VG_LEFT);
  } else if (PUB.form) {
    /* the song form: the section and its bar */
    int n = 0; for (const char *p = SECT_NAME[PUB.sec_type % SC_COUNT]; *p; p++) buf[n++] = *p;
    buf[n++] = ' '; buf[n] = 0;
    x += vg_text(buf, x, Y, VG_BOLD, WARN, VG_LEFT);
    char b2[8]; vg_itoa(PUB.sec_bar + 1, b2); n = (int)strlen(b2); b2[n++] = '/'; vg_itoa(PUB.sec_len, b2 + n);
    if (x + vg_text_width(b2, VG_SMALL) < xr - 4) x += vg_text(b2, x, Y, VG_SMALL, FOAM, VG_LEFT) + 6;
    if (PUB.sec_loop && x + 34 < xr) vg_text("LOOP", x, Y, VG_BOLD, WARN, VG_LEFT);
  } else {
    if (chords_on) {
      bar_name(PUB.next_bar, buf);
      x += vg_text(">", x, Y, VG_SMALL, DIM, VG_LEFT) + 3;
      x += vg_text(buf, x, Y, VG_SMALL, DIM, VG_LEFT) + 8;
    }
    buf[0] = (char)('1' + (step < 0 ? 0 : (step / g_bl) % OF_BARS)); buf[1] = '/'; buf[2] = (char)('0' + OF_BARS); buf[3] = 0;
    if (x + 24 < xr) vg_text(buf, x, Y, VG_BOLD, FOAM, VG_LEFT);
    x += 24;
  }
  xmas_topbar(x + 4, xr);                                /* HOLIDAY: holly and bells, or a small firework, where there is room */
  draw_stepline(21);
}

/* a layer's row on the home screen: 30 px, the role big, six rows in view (DATA scrolls) */
#define ROW_H 30
#define ROWS_SHOWN (u_song ? 6 : 5)                      /* layers in view under the SONG lane: the picked one two rows tall */
#define LANE_H (2 * ROW_H)
/* the picked layer's lane, two rows tall: what it is and what it plays – the role and the instrument under each other,
 * the bar it plays (drums: kick, snare and hats on rows of their own; the rest: the notes at their pitch) with the
 * playhead, the note or chord under the playhead, and its state (PLAYS, RESTS, MUTED, SOLO, HAND) */
/* an input lane's name: which input and which jack (INPUT 1 IN 1, INPUT 2 IN 2) */
static const char *live_lane_name(int l)
{
  static char b[2][16];
  int two = LV2.on && LV2.slot == l;
  const of_livepub *c = two ? &LV2 : &LV;
  if (!c->on || c->slot != l) return "AUDIO IN";
  char *o = b[two]; int n = 0;
  for (const char *q = two ? "INPUT 2  " : "INPUT 1  "; *q; q++) o[n++] = *q;
  for (const char *q = c->mode == 0 ? "IN 1" : c->mode == 1 ? "IN 2" : "IN 1+2"; *q; q++) o[n++] = *q;
  o[n] = 0;
  return o;
}
static const char *live_lane_short(int l) { return LV2.on && LV2.slot == l ? (LV2.follow ? "INPUT 2 FOLLOWED" : "INPUT 2") : LV.on && LV.slot == l ? (LV.follow ? "INPUT 1 FOLLOWED" : "INPUT 1") : "AUDIO IN"; }
static const char *lane_sound(int l)
{
  int role = PUB.role[l];
  if (role == R_AUDIO) return "AUDIO TAKE";
  if (role == R_INPUT) return live_lane_name(l);
  if (role == R_PERC && PUB.engine[l] != E_SAMPLE && PUB.pk[l] && PUB.pk[l] < PK_COUNT) return PK_UI[PUB.pk[l]];   /* (the instrument in the kit) */
  if (PUB.kit[l] < KIT_MAX) return kit_name[PUB.kit[l]];
  if (PUB.smp[l] < SM_MAX) return sm_name[PUB.smp[l]];
  return snd_ok(PUB.preset[l]) ? snd_name(PUB.preset[l]) : ENGINE_NAME[PUB.engine[l] % E_COUNT];
}
/* does the layer's step pstep (its own, 0 .. bars x 16) play in this section? – the song's thinning (of_song.h song_step),
 * so the lanes show only the notes that sound */
static int lane_plays(int li, int role, int pstep)
{
  if (PUB.form == FORM_LOOP || !S.nsec || role >= R_TAKE) return 1;
  float keep = SECT_KEEP[PUB.sec_type % SC_COUNT];
  if (keep < 1.0f && pstep % 4) {
    uint32_t h = (uint32_t)(pstep * 2654435761u) ^ (uint32_t)(li * 40503u) ^ (uint32_t)(S.sec * 97u);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    if ((h & 1023) / 1023.0f > keep) return 0;
  }
  return 1;
}
/* ONE LAYER A CHANNEL (MENU > MIDI): this layer is the one its channel's keyboard plays now – only where the channel
 * has more than one layer to pick from */
static int lane_keys(int li)
{
  if (MS.in_mode != MI_CH_ONE || !PUB.role[li]) return 0;
  int ch = MS.lay_ch[li] & 15;
  return mi_lane_n(ch, 1) >= 0 && mi_active(ch) == li;
}
/* a lane's volume as HOME shows it, at the lane's end */
static void lane_db(int li, char *a)
{
  if (u_level[li] <= 0.001f) { a[0] = '-'; a[1] = 'I'; a[2] = 'N'; a[3] = 'F'; a[4] = 0; return; }
  vg_ftoa(of_db(u_level[li] * u_level[li] * 1.4f), 1, a); int n = (int)strlen(a); a[n] = ' '; a[n + 1] = 'd'; a[n + 2] = 'B'; a[n + 3] = 0;
}
/* a new groove (24 Nov): the control flow's side of nothing going on from the one before – what the lanes' pages kept
 * (tape, pedals), the INPUT lanes' boards, the lane picked, a take, the pages' own cursors */
static int u_bsk = -1;                    /* (b_skip, below: the slot just picked) */
static uint64_t u_bsk_t;
static void ui_groove_clean(void)
{
  for (int l = 0; l < OF_LAYERS; l++) { tape_ui_new(l); u_lboard_n[l] = 0; memset(u_lboard[l], 0, sizeof u_lboard[l]); }
  u_board_n = u_board2_n = 0; u_pedal_sel = 0; u_live_mode = u_live_mode2 = -1; u_bt = -1; u_pick = -1;
  u_sel = 0; u_song = 0; u_top = 0; u_peek = -1;
  if (u_padmode == PM_MUTE) u_padmode = PM_PLAY;
  c_lane_mode = 0; A.stage = 0; c_kill_preview();
  u_bsk = -1; u_ipop_l = -1; tp_n = 0;
}

/* B on the GROOVE (24 Nov): through the song a section at a time – the sequence's slot before or after, from the next
 * bar; turned fast, on from the one just picked. A loop has no song; a composed form without a sequence: onward only */
static void b_skip(int v)
{
  int d = v > 0 ? 1 : v < 0 ? -1 : 0;
  if (!d) return;
  VIBE_ACQUIRE();
  int n = SG.n;
  if (PUB.pt_mode != PT_SONG || n < 2) {
    if (PUB.form != FORM_LOOP && d > 0) { cmd_send(C_NEXTSEC, 0, 0, 0, 0.0f); toast("ON TO THE NEXT SECTION"); }
    else toast(PUB.form != FORM_LOOP ? "THIS GROOVE SKIPS ONWARD ONLY" : "A LOOP: NO SECTIONS TO SKIP THROUGH");
    return;
  }
  int cur = u_bsk >= 0 && vibe_frames() - u_bsk_t < (uint64_t)(SR * 2.0f) ? u_bsk : PUB.sg_slot;
  int s = cur + d; if (s < 0) s = 0; if (s >= n) s = n - 1;
  u_bsk = s; u_bsk_t = vibe_frames();
  cmd_send(C_PAT, 0, PO_LOCATE, (uint8_t)s, 0.0f);
  static char t[40]; int k = 0; const char *q;          /* (the toast keeps the text: not on the stack) */
  for (q = "SKIP: "; *q; q++) t[k++] = *q;
  vg_itoa(s + 1, t + k); k = (int)strlen(t); t[k++] = '/'; vg_itoa(n, t + k); k = (int)strlen(t); t[k++] = ' ';
  for (q = SECT_NAME[PT[SG.s[s].pat % PT_N].sect % SC_COUNT]; *q; q++) t[k++] = *q; t[k] = 0;
  toast(t);
}
static void master_db(char *a)                           /* the master volume as the GROOVE lane shows it */
{
  if (PUB.mvol >= 200) { a[0] = '-'; a[1] = 'I'; a[2] = 'N'; a[3] = 'F'; a[4] = 0; return; }
  vg_ftoa(-0.5f * PUB.mvol, 1, a); int n = (int)strlen(a); a[n] = ' '; a[n + 1] = 'd'; a[n + 2] = 'B'; a[n + 3] = 0;
}
#define HW 472                                           /* HOME's lanes: the whole width */
/* a sample lane's wave, small (28 Nov): worked out once a cut, drawn as it plays (reversed: turned round); 0: silence */
static int spg_thumb(int li, int x0, int y0, int w, int h, uint32_t col)
{
  static struct { uint32_t off, len; uint8_t smp; int8_t lo[160], hi[160]; } th[OF_LAYERS];
  int sm = PUB.smp[li]; const of_smp *s = &SMP[sm]; const int W = 160;
  if (th[li].off != s->off || th[li].len != s->len || th[li].smp != sm) {
    th[li].off = s->off; th[li].len = s->len; th[li].smp = (uint8_t)sm;
    static int16_t L[160], Hh[160]; int pk = 0;           /* (29 Nov) scaled to its loudest: a soft sample fills the height too */
    for (int x = 0; x < W; x++) {
      uint32_t a = (uint32_t)((uint64_t)s->len * x / W), b = (uint32_t)((uint64_t)s->len * (x + 1) / W), st = b - a > 64 ? (b - a) / 64 : 1;
      int lo = 0, hi = 0; for (uint32_t i = a; i < b && i < s->len; i += st) { int v = sm_pool[s->off + i]; if (v < lo) lo = v; if (v > hi) hi = v; }
      L[x] = (int16_t)lo; Hh[x] = (int16_t)hi; if (-lo > pk) pk = -lo; if (hi > pk) pk = hi;
    }
    if (pk < 33) pk = 0;                                   /* below -60 dB: silence, not hiss blown up */
    for (int x = 0; x < W; x++) { th[li].lo[x] = (int8_t)(pk ? L[x] * 127 / pk : 0); th[li].hi[x] = (int8_t)(pk ? Hh[x] * 127 / pk : 0); }
  }
  int rev = PUB.role[li] == R_AUDIO ? u_tp[li].rev : u_am[li].rev, some = 0;
  for (int x = 0; x < w; x++) {
    int src = x * W / w; if (rev) src = W - 1 - src;
    int lo = th[li].lo[src] * (h / 2 - 1) / 127, hi = th[li].hi[src] * (h / 2 - 1) / 127;
    if (hi > lo) some = 1;
    vg_rect(x0 + x, y0 + h / 2 - hi, 1, hi - lo + 1, col);
  }
  return some;
}
static void draw_lane(int y, int li, int step)
{
  int role = PUB.role[li], mute = u_mute[li], solo = u_solo[li];
  int sits_out = role < R_TAKE && !(PUB.arr & (1u << role));
  uint32_t rc = role ? ROLE_COLOUR[role % R_COUNT] : LINE;
  vg_rect(4, y, HW, LANE_H - 2, PANEL2);
  vg_rect(4, y, 3, LANE_H - 2, rc);
  char t[24];
  t[0] = (char)('0' + (li + 1) / 10); t[1] = (char)('0' + (li + 1) % 10); t[2] = 0;
  int kb = lane_keys(li);                                /* the layer a keyboard's channel plays now: its number lit */
  if (kb) vg_round(10, y + 5, 24, 22, 4, WARN);
  vg_text(t, 12, y + 6, VG_MED, kb ? 0x070D12 : TEAL, VG_LEFT);
  /* what it is: the role, the instrument under it */
  vg_text(lane_rname(li), 36, y + 1, OF_SEL(VG_BIG, 1), (mute || sits_out) ? FAINT : FOAM, VG_LEFT);
  of_text_fit(lane_sound(li), 36, y + 35, VG_BOLD, TEXT2, VG_LEFT, 150);
  /* what it plays: this bar */
  const int X0 = 188, SW = 10, Y0 = y + 5, H = 48;
  vg_rect(X0 - 2, Y0 - 1, 16 * SW + 3, H + 2, WELL);
  int cur = step < 0 ? -1 : (step % g_bl) * OF_STEPS / g_bl, bars = ul_for == li ? layer_bars(&UL) : 1;   /* (16 places, whatever the bar) */
  int bar = step < 0 ? 0 : (step / g_bl) % (bars > 0 ? bars : 1);
  for (int s = 0; s < 16; s += 4) vg_rect(X0 + s * SW - 1, Y0, 1, H, LINE);   /* the beats */
  if (cur >= 0) vg_rect(X0 + cur * SW, Y0, SW - 1, H, PANEL);                  /* the playhead */
  uint32_t on = mute ? FAINT : rc, now = FOAM;
  int drums = role == R_DRUMS || role == R_PERC, last_note = -1, last_n = 0, any = 0;
  if (spg_lane(li) && PUB.smp[li] < sm_n) {             /* a sample lane (28 Nov): its sample's wave, as it is cut (reversed: as it plays) */
    any = spg_thumb(li, X0, Y0, 16 * SW - 2, H, on);
    if (!any) vg_text("EMPTY: REC", X0 + 8 * SW, Y0 + H / 2 - 7, VG_SMALL, FAINT, VG_CENTER);
  } else if (sits_out) {                                       /* resting in this section: nothing plays, so nothing is drawn */
    for (int x = X0; x < X0 + 16 * SW - 4; x += 8) vg_rect(x, Y0 + H / 2, 4, 1, FAINT);   /* a dotted line: silence */
  } else if (ul_for == li && role < R_TAKE && !UL.rate && g_bl == OF_STEPS) {   /* (another grid: the steps that play, below) */
    const of_step *bp = &UL.part[(bar * OF_STEPS) % (OF_STEPS * OF_MAXBARS)];
    int lo = 127, hi = 0;
    if (!drums) for (int s = 0; s < 16; s++) for (int k = 0; k < bp[s].n && k < OF_POLY; k++) { if (bp[s].note[k] < lo) lo = bp[s].note[k]; if (bp[s].note[k] > hi) hi = bp[s].note[k]; }
    /* notes from bars before still sounding (a chord held over two bars): drawn from the bar's start */
    uint8_t hn[8]; int hend[8], nh = 0, tot = (bars > 0 ? bars : 1) * OF_STEPS;
    if (!drums) for (int b = 1; b <= 64 && nh < 8; b++) {
      int s0 = ((bar * OF_STEPS - b) % tot + tot) % tot;
      const of_step *st = &UL.part[s0];
      if (!st->n) continue;
      int end = (st->len + 1) / 4 - b;                     /* steps into this bar it still sounds */
      if (end <= 0 || !lane_plays(li, role, s0)) continue;
      for (int k = 0; k < st->n && k < OF_POLY && nh < 8; k++) { hn[nh] = st->note[k]; hend[nh++] = end > 16 ? 16 : end; if (st->note[k] < lo) lo = st->note[k]; if (st->note[k] > hi) hi = st->note[k]; }
    }
    if (hi - lo < 12) { int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
    for (int i = 0; i < nh; i++) {
      int py = Y0 + H - 4 - (hn[i] - lo) * (H - 6) / (hi - lo > 0 ? hi - lo : 1);
      vg_rect(X0, py, hend[i] * SW - 1, 3, on); any = 1;
      if (last_note < 0 || hn[i] < last_note) { last_note = hn[i]; } last_n = nh;
    }
    for (int s = 0; s < 16; s++) {
      const of_step *st = &bp[s];
      if (!st->n || !lane_plays(li, role, bar * OF_STEPS + s)) continue;
      any = 1;
      uint32_t c = s == cur ? now : on;
      if (s <= cur) { last_n = st->n; last_note = st->note[0]; for (int k = 1; k < st->n && k < OF_POLY; k++) if (st->note[k] < last_note) last_note = st->note[k]; }
      for (int k = 0; k < st->n && k < OF_POLY; k++) {
        int nt = st->note[k];
        if (drums) {                                     /* the hats up top, the snare in the middle, the kick below */
          int row = (nt == 35 || nt == 36 || nt == 41 || nt == 43 || nt == 45) ? 2 : (nt == 38 || nt == 40 || nt == 39 || nt == 37 || nt == 47 || nt == 48 || nt == 50) ? 1 : 0;
          vg_rect(X0 + s * SW, Y0 + 2 + row * 16, SW - 2, 12, c);
        } else {
          int py = Y0 + H - 4 - (nt - lo) * (H - 6) / (hi - lo > 0 ? hi - lo : 1);
          int w = st->len ? st->len * SW / 4 : SW - 2; if (w < 3) w = 3; if (X0 + s * SW + w > X0 + 16 * SW) w = X0 + 16 * SW - (X0 + s * SW);
          vg_rect(X0 + s * SW, py, w, 3, c);
        }
      }
    }
  } else {                                               /* (not in hand yet, or a take: the steps that play) */
    uint16_t mask = PUB.bar_mask[li];
    for (int s = 0; s < 16; s++) if ((mask >> s) & 1) vg_rect(X0 + s * SW, Y0 + H / 2 - 4, SW - 2, 8, s == cur ? now : on);
    any = mask != 0;                                     /* (another grid: these are its steps – it plays) */
  }
  int has = any;                                         /* (notes in another of its bars: not EMPTY, this bar is only still – 19 Dec) */
  if (!has && ul_for == li && role < R_TAKE) for (int s = 0; s < OF_STEPS * OF_MAXBARS && !has; s++) has = UL.part[s].n != 0;
  int ck = ck_on(li) && !mute && (!has || PUB.rec_state || vibe_frames() < ck_until);   /* (nothing in it yet, REC, or knob 4 turned: the chord to play) */
  if (ck) ck_draw(X0, Y0, 16 * SW - 2, H);
  /* its state, the note or chord now */
  if (!(ul_for == li && role < R_TAKE)) any = PUB.bar_mask[li] != 0;
  const char *state = spg_lane(li) && ul_for == li && UL.byhand == 1 ? "BY HAND" : PUB.hand[li] ? "HAND" : mute ? "MUTED" : solo ? "SOLO" : PUB.once[li] ? (PUB.once_on[li] == 1 ? "ONCE" : "WAITS") : sits_out ? "RESTS" : any || has ? "PLAYS" : "EMPTY";
  int rec = PUB.rec_state && li == PUB.rec_layer;         /* (REC runs, on HOME too – 19 Dec) */
  if (rec) state = "REC";
  vg_text(state, 400, y + 4, VG_SMALL, rec ? HOT : mute ? WARN : solo ? TEAL : sits_out ? FAINT : DIM, VG_RIGHT);
  t[0] = 0;
  if ((role == R_CHORDS || role == R_PAD || (last_n >= 3 && !drums)) && PUB.composer != CM_OFF) bar_name(PUB.chord_bar, t);   /* (composer off: the note played) */
  else if (!drums && last_note >= 0) note_name(last_note, t);   /* (of_catchui.h) */
  if (ck) { char cn[16]; chord_name(ck_i % 7, ck_i >= 7, cn); of_text_fit(cn, 400, y + 20, VG_BOLD, TEAL, VG_RIGHT, 46); }
  else if (t[0] && !mute && !sits_out && any) of_text_fit(t, 400, y + 20, VG_BOLD, FOAM, VG_RIGHT, 30);
  { char db[16]; lane_db(li, db); vg_text(db, 470, y + 18, VG_BOLD, mute ? FAINT : FOAM, VG_RIGHT); }   /* its volume: knob 1 */
}

static void draw_row(int y, int li, int sel, int step)
{
  char num[4];
  int role = PUB.role[li], mute = u_mute[li], solo = u_solo[li];
  if (sel) vg_rect(4, y, HW, ROW_H - 2, PANEL2);
  vg_rect(4, y + (sel ? 0 : 6), 3, sel ? ROW_H - 2 : 16, role ? (sel ? ROLE_COLOUR[role % R_COUNT] : (ROLE_COLOUR[role % R_COUNT] & 0xFEFEFE) >> 1) : LINE);   /* the role's colour */
  num[0] = (char)('0' + (li + 1) / 10); num[1] = (char)('0' + (li + 1) % 10); num[2] = 0;
  int kb = lane_keys(li);                                /* the layer a keyboard's channel plays now: its number lit */
  if (kb) vg_round(10, y + 5, 24, 22, 4, WARN);
  vg_text(num, 12, y + 6, OF_SEL(VG_MED, sel), kb ? 0x070D12 : sel ? TEAL : FAINT, VG_LEFT);
  int sits_out = role < R_TAKE && !(PUB.arr & (1u << role));   /* resting in this section of the song */
  vg_text(lane_rname(li), 36, y + 3, OF_SEL(VG_BIG, sel), (mute || sits_out) ? FAINT : FOAM, VG_LEFT);
  if (PUB.hand[li]) {                                    /* HAND PLAY: yours for so many bars */
    char hb[12] = "HAND "; vg_itoa(PUB.hand[li], hb + 5);
    vg_text(hb, 140, y + 7, VG_BOLD, WARN, VG_LEFT);
  } else {
    const char *el = role == R_INPUT ? live_lane_short(li) : lane_sound(li);   /* the sound (REEL STRINGS, TIGHT KIT …), not its engine */
    int big = vg_text_width(el, VG_MED) <= 86;
    of_text_fit(el, 140, y + (big ? 7 : 8), big ? VG_MED : VG_SMALL, DIM, VG_LEFT, 88);
  }
  uint16_t mask = sits_out ? 0 : PUB.bar_mask[li];       /* (resting in this section: no notes shown) */
  if (mask && step >= 0 && PUB.comp[li] != LC_ANSWER) { int bars = layer_bars(&S.L[li]), b = (step / g_bl) % bars;   /* (thinned by the section: not shown) */
    for (int s = 0; s < 16; s++) if (((mask >> s) & 1) && !lane_plays(li, role, b * OF_STEPS + s)) mask &= (uint16_t)~(1u << s); }
  int cur = step < 0 ? -1 : (step % g_bl) * OF_STEPS / g_bl;
  if (sits_out) { for (int x = 232; x < 390; x += 6) vg_rect(x, y + 14, 3, 1, FAINT); }   /* resting in this section: not empty, waiting */
  else if (spg_lane(li) && PUB.smp[li] < sm_n) {         /* a sample lane: its wave, small (28 Nov – the steps showed notes it has not) */
    if (!spg_thumb(li, 232, y + 4, 158, 21, mute ? FAINT : TEAL)) for (int x = 232; x < 390; x += 6) vg_rect(x, y + 14, 3, 1, LINE);
  }
  else for (int s = 0; s < 16; s++) {
    int hit = (mask >> s) & 1;
    uint32_t c = hit ? (mute ? FAINT : (s == cur ? FOAM : TEAL)) : (s == cur ? FAINT : LINE);
    vg_rect(232 + s * 10, y + 5, 8, 19, c);   /* as tall as the role's name (from 232: room for the sound's name) */
  }
  if (mute) vg_text("M", 408, y + 6, VG_BOLD, WARN, VG_RIGHT);
  else if (solo) vg_text("S", 408, y + 6, VG_BOLD, TEAL, VG_RIGHT);
  if (PUB.cue[li] && PH_PRIVATE) vg_text("C", mute || solo ? 398 : 408, y + 6, VG_BOLD, FOAM, VG_RIGHT);
  { char db[16]; lane_db(li, db); vg_text(db, 470, y + 7, VG_BOLD, mute ? FAINT : DIM, VG_RIGHT); }   /* its volume: knob 1 */
}

static void draw_meters_at(int x0, int y0)
{
#define MX(v) ((v) - 354 + x0)
#define MY(v) ((v) - 30 + y0)
  vg_rect(MX(354), MY(30), 122, 202, PANEL);
  vg_text("STEREO", MX(362), MY(33), VG_SMALL, DIM, VG_LEFT);
  int cx = MX(415), cy = MY(104), R = 52;
  vg_frame(cx - R, cy - R, 2 * R, 2 * R, 1, LINE);
  vg_line(cx - R, cy, cx + R, cy, 1, LINE);
  vg_line(cx, cy - R, cx, cy + R, 1, LINE);
  vg_line(cx - R + 6, cy + R - 6, cx + R - 6, cy - R + 6, 1, FAINT);
  vg_line(cx - R + 6, cy - R + 6, cx + R - 6, cy + R - 6, 1, FAINT);
  /* the phase scope: the newest points, rotated 45 degrees (mono = vertical) */
  uint32_t w = scope_w;
  VIBE_ACQUIRE();
  float pk = vd_maxf(PUB.peak_l, PUB.peak_r);
  float sg = 0.9f / vd_maxf(pk, 0.2f);                   /* auto gain: the figure fills the square */
  for (int i = 0; i < 360; i++) {
    uint32_t k = (w - 1 - (uint32_t)i) % SCOPE_N;
    float l = scope_l[k] / 127.0f, r = scope_r[k] / 127.0f;
    float mid = (l + r) * 0.7071f, side = (r - l) * 0.7071f;
    int x = cx + (int)(side * R * sg), y = cy - (int)(mid * R * sg);
    if (x > cx - R && x < cx + R && y > cy - R && y < cy + R) vg_rect(x, y, 1, 1, i < 120 ? TEAL : TEAL_D);
  }
  /* correlation */
  vg_text("-1", MX(362), MY(162), VG_SMALL, FAINT, VG_LEFT);
  vg_text("+1", MX(468), MY(162), VG_SMALL, FAINT, VG_RIGHT);
  vg_rect(MX(380), MY(168), 66, 4, LINE);
  vg_rect(MX(412), MY(165), 1, 10, FAINT);
  float c = vd_clamp(PUB.corr, -1.0f, 1.0f);
  vg_rect(MX(412) + (int)(c * 32.0f) - 1, MY(165), 3, 10, c < 0.0f ? HOT : TEAL);
  /* VU */
  vg_text("L", MX(362), MY(184), VG_SMALL, DIM, VG_LEFT);
  vg_text("R", MX(362), MY(202), VG_SMALL, DIM, VG_LEFT);
  for (int ch = 0; ch < 2; ch++) {
    float pk = ch ? PUB.peak_r : PUB.peak_l;
    float db = of_db(pk);                                  /* -40 .. 0 dB over 20 segments */
    float v = vd_clamp((db + 40.0f) / 40.0f, 0.0f, 1.0f);
    int yy = MY(189) + ch * 18;
    for (int s = 0; s < 20; s++) {
      float p = s / 20.0f;
      uint32_t col = p < v ? (p > 0.85f ? HOT : p > 0.7f ? WARN : TEAL) : LINE;
      vg_rect(MX(374) + s * 5, yy, 4, 6, col);
    }
  }
  vg_text("dB", MX(468), MY(218), VG_SMALL, FAINT, VG_RIGHT);
#undef MX
#undef MY
}

static void draw_softkeys(void)
{
  const char *F[6] = { "ADD", u_song ? "SAVE" : ed_ok(u_sel) ? "EDIT" : 0, "LIVE", "GENERATE", "EVOLVE", "CHAIN" };   /* (GROOVE picked: NEXT; a lane: none – TAKE gone, 25 Nov: REC records) */
  static const char *const FS[6] = { "NEW", "UNDO", "REDO", "HOW", "MENU", "DELETE" };   /* (MENU: the Box has no MENU key) */   /* SHIFT: what the keys do then */
  int evo = PUB.composer == CM_EVOLVES && PUB.pt_mode == PT_FREE;   /* EVOLVE lit: the band keeps varying */
  for (int i = 0; i < 6; i++) {
    int x = i * 80, sh = u_shift && FS[i], lit = i == 4 && evo && !sh;
    if (!F[i] && !sh) { vg_round(x + 3, 287, 74, 28, 4, PANEL); continue; }
    vg_round(x + 3, 287, 74, 28, 4, sh || lit ? TEAL_D : PANEL2);
    of_text_fit(sh ? FS[i] : F[i], x + 40, 293, VG_BOLD, sh ? (i == 5 ? WARN : FOAM) : lit ? FOAM : DIM, VG_CENTER, 72);   /* (DELETE: twice, the layer goes) */
  }
}

static void draw_padmode(void)
{
  vg_rect(4, 30, HW, 24, BG);                            /* (one line: the pads lit as the patterns) */
  vg_text("SHIFT + PAD: THE BAND SAVED AS THAT PATTERN", 8, 31, VG_SMALL, DIM, VG_LEFT);
}

static float u_flash[OF_LAYERS];         /* each lane's flash: 1 on a note, fading (~0.15 s) */
static int c_input, c_target; static uint8_t c_smp;   /* (of_catchui.h: the input REC takes, the lane it records into) */
/* a SAMPLE lane recording, or picked while still empty: its line open – you hear what you play before and during REC
   (26 Nov). Once it holds a sample the line is shut: it is a recorded sample now (29 Nov) */
static void mon_sync(void)
{
  int rec = CT.state == CT_WAIT || CT.state == CT_COUNT || CT.state == CT_REC;
  int pk = !u_song && u_sel >= 0 && u_sel < OF_LAYERS && PUB.role[u_sel] && PUB.smp[u_sel] < SM_MAX && PUB.engine[u_sel] != E_GRAIN ? u_sel : -1;
  if (pk >= 0) {                                         /* (it has its sample: empty is at most 960 samples of silence, as the SAMPLE page has it) */
    int sm = PUB.smp[pk], empty = sm < (int)sm_n && SMP[sm].len <= 960;
    if (empty) for (uint32_t i = 0; i < SMP[sm].len; i++) if (sm_pool[SMP[sm].off + i]) { empty = 0; break; }
    if (!empty) pk = -1;
  }
  int l = c_smp && c_target >= 0 && rec ? c_target : pk;
  static int was = -2, was_in = -1; static uint8_t fb_seen;
  if (PUB.fb_cut != fb_seen) { fb_seen = PUB.fb_cut; toast("FEEDBACK: THE LINE TURNED DOWN (HEADPHONES, OR LESS LOUD)"); }
  if (l != was || c_input != was_in) { was = l; was_in = c_input; cmd_send(C_MONITOR, 0, (uint8_t)(l < 0 ? 255 : l), 2, (float)c_input); }
}
static void update_leds(void)
{
  mon_sync();
  { static uint8_t seen[OF_LAYERS]; static uint64_t at; uint64_t now = vibe_frames();
    float k = vd_exp2(-(float)(now - at) / (SR * 0.05f)); at = now;   /* (by the time gone, whatever the frame rate) */
    for (int p = 0; p < OF_LAYERS; p++) { u_flash[p] *= k; uint8_t h = PUB.hits[p]; if (h != seen[p]) { seen[p] = h; u_flash[p] = 1.0f; } } }
  if (u_page == PG_CHORDS && !u_shift) { ch_leds(); vibe_led_button(VB_PLAY, PUB.sec_loop ? WARN : TEAL, PUB.playing ? 1.0f : 0.15f); return; }
  if (u_page == PG_EDIT && !u_shift) { edit_leds(); vibe_led_button(VB_PLAY, TEAL, PUB.playing ? 1.0f : 0.15f); return; }
  if (u_page == PG_SEQ && !u_shift) { sq_leds(); vibe_led_button(VB_PLAY, PUB.sec_loop ? WARN : TEAL, PUB.playing ? 1.0f : 0.15f); return; }
  if (u_page == PG_SONG || u_shift || (u_page == PG_MAIN && u_pt_arm && vibe_frames() < u_pt_arm)) {                    /* (SHIFT held: the patterns – where SHIFT + a pad saves) */ pt_leds(); vibe_led_button(VB_PLAY, PUB.sec_loop ? WARN : TEAL, PUB.playing ? 1.0f : 0.15f); return; }
  for (int p = 0; p < 16; p++) {
    uint32_t c = 0; float lv = 0.0f;
    if (u_page == PG_PERF) { c = LV_COL[lv_bank % 3][p / 4]; lv = df_held[p] || df_lit(p) ? 1.0f : 0.3f; }
    else if (u_song) {   /* (as pad_event: the GROOVE picked, the pads mute) */   /* (the GROOVE picked: the pads mute and solo,
                                                            so they show it – each lane's own colour; 26 Nov) */
      int any = 0; for (int q = 0; q < OF_LAYERS; q++) any |= PUB.role[q] && u_solo[q];
      if (PUB.role[p]) { c = ROLE_COLOUR[PUB.role[p] % R_COUNT];
        if (u_solo[p]) lv = (vibe_frames() / (uint64_t)(SR * 0.4f)) & 1 ? 1.0f : 0.6f;   /* soloed: pulses */
        else if (u_mute[p] || any) lv = 0.1f;            /* muted, or out for another's solo: dim */
        else lv = 0.3f + 0.7f * u_flash[p]; }            /* plays: a flash on every note, fading */
    } else if (spg_lane(u_sel)) {                        /* a sample lane: its effects, a colour a row (bank 2: its six) */
      static const uint32_t RC[4] = { 0x4FC3F7, 0xB388FF, 0xFF8A65, 0xFFD54F };
      if (!spg_bank) { c = RC[p / 4]; lv = 0.4f; } else if (p < SX_N - SX_ROBOT) { c = 0x80CBC4; lv = 0.45f; }
    } else { c = ROLE_COLOUR[PUB.role[u_sel] % R_COUNT]; lv = !ck_on(u_sel) ? 0.35f : ck_pad(p) ? 1.0f : 0.07f; }   /* (the chord's pads lit) */
    vibe_led_pad(p, c, lv);
  }
  vibe_led_button(VB_PLAY, PUB.sec_loop ? WARN : TEAL, PUB.playing ? 1.0f : 0.15f);
}

static void draw_frame(void);
/* FOCUS (SDK 10): every knob value and soft key on the display is a stop – ENTER or DATA held 0.6 s (or SHIFT + DATA)
 * shows the frame, DATA walks, ENTER presses a key or turns a knob with DATA, RETURN ends */
#if __has_include("of_mkdemo_on.h")                         /* the demo's maker: never in a release (of_mkdemo.h) */
#define OF_MKDEMO 1
#include "of_mkdemo_on.h"                                 /* (empty: make the demo; OF_MKMON: check it) */
#include "of_mkdemo.h"
#endif
void vibe_on_draw(uint16_t *fb)
{
  daw_sync();                                            /* SDK 11: the lanes' mix to the DAW */
  tz_n = 0;                                              /* (TOUCH: this frame's places) */
  u_fk = u_fk_now; u_kn = u_kn_now; u_fk_now = u_kn_now = 0;   /* (F1–F4 under the knobs: the last frame's) */
  for (int i = 0; i < 4; i++) { int n = 0; if (u_kn >> i & 1) for (const char *q = u_kn_nm[i]; q && *q && n < 15; q++) u_kn_txt[i][n++] = *q; u_kn_txt[i][n] = 0; }
  if (u_boot) { if (vibe_frames() < (uint64_t)(SR * 2.0f)) { draw_boot(fb); return; } boot_done(); }
#ifdef OF_MKDEMO
  mk_tick();
#endif
  of_fb = fb; of_w = 480; of_h = 320;
  { int list = u_pick >= 0 || ps_on || sv_open || u_page == PG_ADD || u_page == PG_BROWSE || u_page == PG_SAMPLES || u_page == PG_START
             || u_page == PG_MENU || u_page == PG_NAME || u_page == PG_WIZ || u_page == PG_EXPORT;
    vf_enable(!list);                                    /* FOCUS (a long DATA / ENTER press): not over a list – DATA is the list's (24 Nov: it walked the knobs, the list stuck) */
    static int was = -1; int now = vf_active();
    if (was >= 0 && now != was && !list && vibe_frames() > (uint64_t)(SR * 2.0f)) toast(now ? "FOCUS: DATA WALKS THE SCREEN - HOLD DATA OR RETURN: OFF" : "FOCUS OFF");   /* (a long press turned it, or 6 s untouched: say so – not over a list, it waits there) */
    was = now; }
  vf_begin(); of_vf_on = 1;
  memset(of_fklab, 0, sizeof of_fklab);
  draw_frame();
  { static char sent[6][8]; static int first = 1;          /* the physical F keys: what the page's key row says (sent when it changes) */
    for (int i = 0; i < 6; i++) if (first || strcmp(sent[i], of_fklab[i])) { memcpy(sent[i], of_fklab[i], 8); vibe_label(VB_F1 + i, sent[i]); }
    first = 0; }
  of_vf_on = 0; vf_end(0xFF8A1F);
  ny_draw(u_page == PG_PERF || (u_page == PG_MAIN && u_help != 1), 240, 160, 0);   /* NEW YEAR: the countdown, over HOME and LIVE */
#ifdef OF_MKDEMO
  mk_after(fb);
#endif
}

static void draw_frame(void)
{
  tuner_guard();                                         /* (the TUNER closes when you leave its board) */
  u_sync();
  { static int last_sec = -1, last_form = -1;            /* a section starts: say what it is (on HOME, while playing) */
    int now = PUB.form ? PUB.sec_type : -1;
    if (now != last_sec && last_form == PUB.form && now >= 0 && PUB.playing && u_page == PG_MAIN) {
      static char sb[72]; int n = 0;
      for (const char *q = SECT_NAME[now % SC_COUNT]; *q; q++) sb[n++] = *q;
      sb[n++] = ':'; sb[n++] = ' ';
      for (const char *q = SECT_DESC[now % SC_COUNT]; *q && n < 70; q++) sb[n++] = *q;
      sb[n] = 0; toast(sb); u_toast_until = vibe_frames() + (uint64_t)(SR * toast_secs(3.0f));   /* (a little longer: it is read while playing) */
    }
    last_sec = now; last_form = PUB.form; }
  update_leds();
  pedal_work();
  sb_work();
  pk_work();
  df_tick();
  xu_work();
  xi_work();
  ss_work();
  if (u_page != PG_SOUND) ps_on = 0;                   /* (PRESETS left another way: what you heard last stays) */
  { static uint8_t seen; if (PUB.an_idle != seen) { seen = PUB.an_idle; toast("PRESS PLAY: ANSWER LISTENS WHILE THE BAND RUNS"); } }
  ud_work();
  ss_autosave(xu_busy() || XI.on || PUB.rec_state || (CT.state != CT_IDLE && CT.state != CT_DONE));   /* (AUTOSAVE, of_session.h) */
  mi_follow_sel();                                       /* (ONE LAYER A CHANNEL: the selected one is its channel's) */
  tk_work();
  sampling_work();
  pt_ui_work();
  sq_work();
  me_held();
  if (u_ret_down && vibe_frames() - u_ret_down > (uint64_t)(SR * 0.6f)) { u_ret_down = 0; go_home(); }   /* RETURN held */
  { static int in_init; if (!in_init) { inputs_load(); inputs_apply(); sp_room_load(); hs_load(); rcs_load(); { of_metro c; if (vibe_store_read("metro", &c, sizeof c) == (int)sizeof c) { ME.pre = c.pre % 3; ME.run = c.run % 3; ME.vol = c.vol < 10 ? 10 : c.vol > 200 ? 200 : c.vol; me_gain(); } } us_load_file(); pbk_load(); { uint8_t v = 1; if (vibe_store_read("cue", &v, 1) == 1) u_cue_en = v & 1; } in_init = 1; } }
  if (u_playing && u_toast == U_PLAY_HINT) u_toast = 0;
  if (u_page != PG_LIVE) u_pick = -1;                   /* (ADD's chooser belongs to its board) */
  if (u_page != PG_MENU) m_edit = 0;   /* the band plays: the hint has done its work */
  vg_clear(BG);
  ul_sync();
  if (u_help == 1) {                                     /* HOME on the lanes: what the controls do (SDK house rule 5) – the main ones; RETURN or HOME on */
    static const char *const ROWS[] = {
      "KEYS", "PLAY THE TRACK",      "PADS", "PLAY / MUTE",
      "DATA", "PICK A TRACK",        "DATA PUSH", "ITS PAGES",
      "SHIFT + STOP", "UNDO (+ REC: REDO)", "KNOBS 1-4", "VOL PLACE REV DLY",
      "A / B", "TRACK / SOUND",     "F1", "ADD A TRACK",
      "F2", "SAVE / EDIT",              "F3", "LIVE",
      "F4", "GENERATE",             "F5", "EVOLVE",
      "F6", "CHAIN",                "K1-K6", "SOUND ... SEQ",
      "REC", "INTO THE TRACK",       "PLAY / STOP", "THE BAND",
      "RETURN", "BACK (HELD: HOME)", "SHIFT + PLAY", "LOOP",
      "HOME", "SCOPES, MIX, MENU", "HOME 4X", "START PAGE, MORE",   /* (the Mk1 has no MENU key; both fit the column – 15 Dec) */
      "SHIFT + A / B", "TEMPO / SWING", "SHIFT + F4", "HOW IT GENERATES" };
    vg_controls("OVERFALL", ROWS, (int)(sizeof ROWS / sizeof ROWS[0] / 2));
    return;
  }
  if (u_help == 2) { draw_scopes_all(); draw_stepline(21); return; }
  if (u_help == 3) { draw_mixer(); draw_stepline(21); return; }
  if (u_page != PG_MAIN) {
    if (!u_on_layer_page()) ml_state = ML_OFF;          /* MIDI LEARN lives on the main and the layer's pages */
    draw_topbar();
    if (u_page == PG_CHORDS) draw_chords(); else if (u_page == PG_PERF) draw_perf(); else if (u_page == PG_CREDITS) draw_credits(); else if (u_page == PG_ADD) draw_add(); else if (u_page == PG_SONG) draw_song(); else if (u_page == PG_TLINE) draw_tline(); else if (u_page == PG_LAYER) draw_layer(); else if (u_page == PG_SOUND) draw_sound(); else if (u_page == PG_ARP) draw_arp(); else if (u_page == PG_LFO) draw_lfo(); else if (u_page == PG_BROWSE) draw_browse(); else if (u_page == PG_WIZ) draw_wiz(); else if (u_page == PG_EXPORT) draw_export(); else if (u_page == PG_START) draw_start(); else if (u_page == PG_NAME) draw_name(); else if (u_page == PG_SONGSET) draw_songset(); else
    if (u_page == PG_SLICE) draw_slice(); else if (u_page == PG_EDIT) draw_edit(); else if (u_page == PG_CATCH) draw_catch(); else if (u_page == PG_LIVE) draw_live(); else if (u_page == PG_SAMPLES) draw_samples(); else if (u_page == PG_MIDI) draw_midi(); else if (u_page == PG_CLKIN) draw_clkin(); else if (u_page == PG_HAND) draw_hand(); else if (u_page == PG_SEQ) draw_seq(); else if (u_page == PG_REC) draw_rec(); else if (u_page == PG_PEDAL) draw_pedal_page(); else if (u_page == PG_FEEL) draw_feel(); else if (u_page == PG_MIX) draw_mix(); else if (u_page == PG_TRACKER) draw_tracker(); else if (u_page == PG_SPACE) draw_space(); else if (u_page == PG_TRIM) draw_trim(); else draw_menu();
    draw_ltabs();                                        /* a layer's tabs over its page's title */
    if (ml_state != ML_OFF) draw_learn();
    else if (u_toast && vibe_frames() < u_toast_until) {
      int w = vg_text_width(u_toast, VG_BOLD) + 28;
      vg_round(240 - w / 2, 140, w, 30, 5, TEAL_D);
      vg_text(u_toast, 240, 147, VG_BOLD, FOAM, VG_CENTER);
    }
    draw_demo_msg();
    return;
  }

  draw_topbar();
  int list[OF_LAYERS], n = active_list(list), at = 0;
  for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
  if (at < u_top) u_top = at;
  if (at >= u_top + ROWS_SHOWN) u_top = at - (ROWS_SHOWN - 1);
  if (u_top > n - ROWS_SHOWN) u_top = n - ROWS_SHOWN < 0 ? 0 : n - ROWS_SHOWN;
  if (u_peek >= 0) {                                     /* (the new lane in view too, the picked one kept if both fit) */
    if (u_sel != u_peek_sel) u_peek = -1;
    else for (int i = 0; i < n; i++) if (list[i] == u_peek) {
      if (i >= u_top + ROWS_SHOWN) { u_top = i - (ROWS_SHOWN - 1); if (at < u_top) u_top = at; }   /* (both don't fit: the picked one, its keys feed the answer) */
      if (i < u_top) u_top = i;
      u_peek = -1; break;
    }
  }
  int hdr_end = 12;                                      /* (no header line: the GROOVE lane says it) */
  if (!n) {                                              /* an empty band: the GROOVE lane, and just that */
    u_song = 1;
    vg_text("NO TRACKS", 240, 152, VG_BIG, DIM, VG_CENTER);
  }
  if (pd_seen) { char pc[48]; pedal_caption(pc); of_text_fit(pc, 470, 268, VG_SMALL, WARN, VG_RIGHT, 470 - hdr_end); }   /* (the pedal, under the lanes) */
  int step = PUB.step;
  { int y = 30;
    tz_add(0, y, 476, LANE_H, TZ_TRACK, -1);
    draw_song_lane(y, u_song, step); y += LANE_H;        /* the GROOVE lane, always on top, always two rows */
    for (int r = 0; r < ROWS_SHOWN && u_top + r < n; r++) {
      int l = list[u_top + r];
      int h = l == u_sel && !u_song ? LANE_H : ROW_H; tz_add(0, y, 476, h, TZ_TRACK, l);
      if (l == u_sel && !u_song) { draw_lane(y, l, step); y += LANE_H; } else { draw_row(y, l, 0, step); y += ROW_H; }
    } }
  if (n > ROWS_SHOWN) {                                  /* the scroll bar, beside the layers */
    int Y = 30 + LANE_H, H = ROWS_SHOWN * ROW_H + (u_song ? 0 : ROW_H) - 2;
    vg_rect(477, Y, 2, H, LINE);
    vg_rect(477, Y + H * u_top / n, 2, H * ROWS_SHOWN / n, TEAL);
  }
  if (u_shift) draw_padmode();
  draw_softkeys();                                       /* (HOME is the overview: the knobs' strip and the meters live elsewhere) */
  if (nx_open && u_page == PG_MAIN) draw_next();         /* NEXT's choice, over the lanes */

  if (ml_state != ML_OFF) draw_learn();
  else if (u_toast && vibe_frames() < u_toast_until) {
    int w = vg_text_width(u_toast, VG_BOLD) + 28;
    vg_round(240 - w / 2, 140, w, 30, 5, TEAL_D);
    vg_text(u_toast, 240, 147, VG_BOLD, FOAM, VG_CENTER);
  }
  draw_demo_msg();
}

#include "of_stage.h"

#endif
