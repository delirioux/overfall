/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the stage (SDK 23): in the plugin and the browser, a second, bigger picture, 1280 x 720, for playing live
 * from a computer: the band as a mixing desk (every layer a lane – its name and sound, an LED meter, a fader, MUTE and
 * SOLO), the song's form with where it is, the chords with the one that plays, the tempo and PLAY. Every element is one
 * of the device's own controls, and everything it does the device does too (the VIBE shows no stage):
 *   a lane's head -> DATA (the layer chosen)   its fader (drag, wheel) -> LEVEL (encoder 1 on home)
 *   M / S -> MUTE pads (tap, hold)   PLAY -> PLAY / STOP
 * Whatever changes on the device shows on the stage and the other way round: both draw from the same state.
 */
#ifndef OF_STAGE_H
#define OF_STAGE_H

#define STW 1280
#define STH 720
static uint16_t st_fb[STW * STH];        /* the stage's picture: ours, RGB565 */
static int st_n, st_lw, st_x0, st_li[OF_LAYERS], st_drag = -1;
static const int ST_FT = 170, ST_FB = 470;   /* a fader's travel: top, bottom */

static void st_init(void) { vibe_stage(st_fb, STW, STH, BG, 0); }

static float st_db_text(int li, char *o)
{
  float g = u_level[li] * u_level[li] * 1.4f;
  if (u_level[li] <= 0.001f) { o[0] = '-'; o[1] = 'I'; o[2] = 'N'; o[3] = 'F'; o[4] = 0; return 0.0f; }
  vg_ftoa(of_db(g), 1, o); int n = (int)strlen(o); o[n] = ' '; o[n + 1] = 'd'; o[n + 2] = 'B'; o[n + 3] = 0;
  return g;
}

static void st_mute(int li) { u_mute[li] = !u_mute[li]; cmd_send(C_MUTE, (uint8_t)li, u_mute[li], 0, 0.0f); }
static void st_solo(int li) { u_solo[li] = !u_solo[li]; cmd_send(C_SOLO, (uint8_t)li, u_solo[li], 0, 0.0f); }

/* the stage's input: clicks, drags, the wheel – each one a control the device has */
static void stage_event(const vibe_event *e)
{
  int x = VIBE_STAGE_X(e), y = VIBE_STAGE_Y(e);
  if (e->id == VIBE_STAGE_UP) { st_drag = -1; return; }
  int lane = -1, li = -1;
  if (st_n && st_lw > 0 && x >= st_x0 && x < st_x0 + st_n * st_lw) { lane = (x - st_x0) / st_lw; li = st_li[lane]; }
  if (e->id == VIBE_STAGE_WHEEL) { if (li >= 0 && y >= 90 && y < 560) set_level(li, u_level[li] + e->value * 0.02f); return; }
  if (e->id == VIBE_STAGE_MOVE) { if (st_drag >= 0) set_level(st_drag, (float)(ST_FB - y) / (float)(ST_FB - ST_FT)); return; }
  if (e->id != VIBE_STAGE_DOWN) return;
  if (x >= STW - 190 && y < 72) {                        /* PLAY / STOP */
    vibe_event p = { VIBE_EV_BUTTON, VB_PLAY, 1, { 0, 0, 0 }, 1.0f }; vibe_on_event(&p); p.down = 0; vibe_on_event(&p);
    return;
  }
  if (li < 0) return;
  int lx = st_x0 + lane * st_lw;
  if (y >= 90 && y < 160) { u_sel = li; return; }       /* the lane's head: the layer chosen */
  if (y >= ST_FT - 20 && y < ST_FB + 20 && x < lx + st_lw * 0.62f) { u_sel = li; st_drag = li; set_level(li, (float)(ST_FB - y) / (float)(ST_FB - ST_FT)); return; }
  if (y >= 505 && y < 548) { if (x < lx + st_lw / 2) st_mute(li); else st_solo(li); }
}

void vibe_on_stage(uint16_t *fb, int w, int h)
{
  of_fb = fb; of_w = w; of_h = h;
  vg_clear(BG);
  char b[48];
  /* the head: name, key, chord, where the song is, tempo, PLAY */
  vg_rect(0, 0, STW, 72, PANEL);
  int x = 28;
  { char nm[16]; const char *g = gname_or_style(nm); int f = of_text_width(g, VG_BIG | VG_X2) > 440 ? VG_MED | VG_X2 : VG_BIG | VG_X2;   /* the groove's NAME (none: its style); long: a size smaller */
    x += vg_text(g, x, f == (VG_BIG | VG_X2) ? 10 : 18, f, TEAL, VG_LEFT) + 36; }
  { int n = 0; for (const char *q = NOTE_NAME[PUB.root % 12]; *q; q++) b[n++] = *q; b[n++] = ' '; for (const char *q = SCALE_NAME[PUB.scale % S_COUNT]; *q; q++) b[n++] = *q; b[n] = 0; }
  x += vg_text(b, x, 18, VG_MED | VG_X2, FOAM, VG_LEFT) + 36;
  bar_name(PUB.chord_bar, b);
  x += vg_text(b, x, 10, VG_BIG | VG_X2, TEAL, VG_LEFT) + 36;
  if (PUB.form) {
    int n = 0; for (const char *q = SECT_NAME[PUB.sec_type % SC_COUNT]; *q; q++) b[n++] = *q;
    { int sg = PUB.pt_mode == PT_SONG; b[n++] = ' '; vg_itoa((sg ? PUB.pt_bar : PUB.sec_bar) + 1, b + n); n = (int)strlen(b); b[n++] = '/'; vg_itoa(sg ? PUB.pt_len : PUB.sec_len, b + n); }
    vg_text(b, x, 18, VG_MED | VG_X2, WARN, VG_LEFT);
  }
  vg_round(STW - 190, 12, 166, 48, 8, PUB.playing ? TEAL : PANEL2);
  vg_text(PUB.playing ? "STOP" : "PLAY", STW - 107, 20, VG_BOLD | VG_X2, PUB.playing ? BG : FOAM, VG_CENTER);
  vg_itoa((int)(PUB.bpm + 0.5f), b); { int n = (int)strlen(b); const char *q = " BPM"; while (*q) b[n++] = *q++; b[n] = 0; }
  vg_text(b, STW - 214, 18, VG_MED | VG_X2, FOAM, VG_RIGHT);
  /* the band: a lane per layer */
  int list[OF_LAYERS], n = active_list(list);
  st_n = n;
  if (!n) {
    vg_text("NO TRACKS YET", STW / 2, 260, VG_BIG | VG_X2, FOAM, VG_CENTER);
    vg_text("ADD ONE ON THE DEVICE (F1), OR MENU > NEW GROOVES", STW / 2, 330, VG_MED | VG_X2, DIM, VG_CENTER);
  }
  st_lw = n ? (STW - 48) / n : 0; if (st_lw > 160) st_lw = 160;
  st_x0 = (STW - st_lw * n) / 2;
  for (int k = 0; k < n; k++) {
    int li = list[k], lx = st_x0 + k * st_lw, w = st_lw - 8, sel = li == u_sel, role = PUB.role[li];
    uint32_t rc = ROLE_COLOUR[role % R_COUNT];
    st_li[k] = li;
    vg_round(lx, 88, w, 464, 8, sel ? PANEL2 : PANEL);
    if (sel) vg_rect(lx, 88, w, 4, TEAL);
    vg_rect(lx + 6, 96, 6, 54, rc);
    char nb[4] = { (char)('0' + (li + 1) / 10), (char)('0' + (li + 1) % 10), 0, 0 };
    of_text_fit(nb, lx + 20, 96, VG_SMALL | VG_X2, sel ? TEAL : DIM, VG_LEFT, w - 24);
    of_text_fit(lane_rname(li), lx + 20, 122, VG_BOLD | VG_X2, u_mute[li] ? FAINT : rc, VG_LEFT, w - 24);
    const char *snd = role == R_PERC && PUB.engine[li] != E_SAMPLE && PUB.pk[li] && PUB.pk[li] < PK_COUNT ? PK_UI[PUB.pk[li]] : PUB.kit[li] < KIT_MAX ? kit_name[PUB.kit[li]] : PUB.smp[li] < SM_MAX ? sm_name[PUB.smp[li]] : role == R_INPUT ? live_lane_name(li) : role == R_AUDIO ? "AUDIO TAKE" : snd_name(PUB.preset[li]);
    of_text_fit(snd, lx + 8, 154, VG_SMALL, TEXT2, VG_LEFT, w - 12);
    /* the fader, the meter */
    int fx = lx + (int)(w * 0.30f);
    vg_rect(fx - 3, ST_FT, 6, ST_FB - ST_FT, LINE);
    int cy = ST_FB - (int)(u_level[li] * (ST_FB - ST_FT));
    vg_round(fx - 24, cy - 12, 48, 24, 4, st_drag == li ? TEAL : FOAM);
    vg_rect(fx - 18, cy - 1, 36, 2, BG);
    vu_leds(li, lx + (int)(w * 0.62f), ST_FT - 10, w * 0.2f < 26 ? (int)(w * 0.2f) : 26, ST_FB - ST_FT + 10, 1);
    st_db_text(li, b);
    of_text_fit(b, lx + w / 2, 478, VG_SMALL | VG_X2, FOAM, VG_CENTER, w - 8);
    /* MUTE, SOLO */
    int bw = (w - 18) / 2;
    vg_round(lx + 6, 506, bw, 40, 6, u_mute[li] ? WARN : PANEL2);
    vg_text("M", lx + 6 + bw / 2, 512, VG_BOLD | VG_X2, u_mute[li] ? BG : DIM, VG_CENTER);
    vg_round(lx + 12 + bw, 506, bw, 40, 6, u_solo[li] ? TEAL : PANEL2);
    vg_text("S", lx + 12 + bw + bw / 2, 512, VG_BOLD | VG_X2, u_solo[li] ? BG : DIM, VG_CENTER);
  }
  /* the song's form, where it is */
  int y = 574;
  vg_text("FORM", 28, y + 6, VG_SMALL | VG_X2, DIM, VG_LEFT);
  if (PUB.form && S.nsec) {
    int tot = 0; for (int i = 0; i < S.nsec && i < 16; i++) tot += S.sec_len[i];
    int fx = 150, W = STW - 178;
    for (int i = 0; i < S.nsec && i < 16; i++) {
      int sw = tot ? W * S.sec_len[i] / tot : 0, cur = i == S.sec;
      vg_round(fx, y, sw - 4, 50, 6, cur ? TEAL_D : PANEL2);
      if (cur) { int px = fx + (sw - 4) * PUB.sec_bar / (PUB.sec_len ? PUB.sec_len : 1); vg_rect(px, y, 4, 50, TEAL); }
      of_text_fit(SECT_NAME[S.sec_type[i] % SC_COUNT], fx + (sw - 4) / 2, y + 10, VG_SMALL | VG_X2, cur ? FOAM : TEXT2, VG_CENTER, sw - 10);
      fx += sw;
    }
  } else vg_text("A LOOP: THE BAND EVOLVES ON ITS BARS", 150, y + 6, VG_SMALL | VG_X2, TEXT2, VG_LEFT);
  /* the chords */
  y = 640;
  vg_text("CHORDS", 28, y + 14, VG_SMALL | VG_X2, DIM, VG_LEFT);
  int L = PUB.plen == 8 || PUB.plen == 16 ? PUB.plen : 4;
  int cw = (STW - 178) / L, bar = PUB.step < 0 ? -1 : (PUB.step / g_bl) % L;
  for (int i = 0; i < L; i++) {
    int cx = 150 + i * cw, cur = i == bar;
    vg_round(cx, y, cw - 6, 66, 6, cur ? TEAL : PANEL2);
    bar_name(i, b);
    of_text_fit(b, cx + (cw - 6) / 2, y + 12, (L > 8 ? VG_BOLD : VG_MED) | VG_X2, cur ? BG : FOAM, VG_CENTER, cw - 12);
  }
  ny_draw(1, STW / 2, STH / 2, VG_X2);                   /* NEW YEAR: the countdown, here too */
}

#endif
