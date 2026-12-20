/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SPACE page (F4): Siren Space seen from above – the listener in the middle, the front up, every layer a
 * dot in its role's colour where it is now; the height on the bar beside it. Knobs: angle, distance, height, width;
 * with SHIFT: speed, depth. The pads are a floor plan: a pad puts the selected layer there (front row at the top).
 * ROOM turns the knobs to the room: size, tone, AMOUNT (how strong the cues are: 0 = plain panning). Control flow.
 */
#ifndef OF_SPACEUI_H
#define OF_SPACEUI_H

static int sp_room;                     /* the knobs work the room */
/* (6 Dec) shown where they act: SPEED with a MOVE, DEPTH with SWAY or FLY-BY (an ORBIT goes all round), HEIGHT with the room's AMOUNT */
static int sp_spd_ok(int l) { return PUB.spb_move[l] % MV_COUNT != MV_STILL; }
static int sp_dep_ok(int l) { int m = PUB.spb_move[l] % MV_COUNT; return m == MV_SWAY || m == MV_FLYBY; }
static int sp_h_ok(void) { return SP_AMT > 0.005f; }
static int sp_clip_has; static float sp_clip[6];

static void sp_set(int l, int what, float v) { cmd_send(C_SPACE, (uint8_t)l, (uint8_t)what, 0, v); }
static float u_width_get(int l) { return PUB.width[l]; }
static void u_width_set(int l, float t) { float w = vd_clamp(PUB.width[l] + t * 0.01f, 0.0f, 1.0f); PUB.width[l] = w; sp_set(l, 6, w); }

static void sp_room_save(void) { float r[3] = { ROOM_SIZE, ROOM_TONE, SP_AMT }; vibe_store_write("room", r, sizeof r); }
static void sp_room_load(void) { float r[3]; if (vibe_store_read("room", r, sizeof r) == (int)sizeof r && of_real(&r[0]) && of_real(&r[1]) && of_real(&r[2])) { ROOM_SIZE = vd_clamp(r[0], 0, 1); ROOM_TONE = vd_clamp(r[1], 0, 1); SP_AMT = vd_clamp(r[2], 0, 1); } }


static int sp_only = 1;                 /* only this track in the room (14 Dec: from the start), or all of them (SHIFT + F2) */
static int space_event(const vibe_event *e)
{
  int l = u_sel;
  /* (14 Dec) the pads play the track here as everywhere – try it in its place; the knobs place it */
  if (e->type == VIBE_EV_ENCODER) {
    float t = e->value; int d = t > 0 ? 1 : (t < 0 ? -1 : 0);
    if (e->id == VE_DATA) {
      int list[OF_LAYERS], n = active_list(list), at = 0;
      for (int i = 0; i < n; i++) if (list[i] == u_sel) at = i;
      at += wl(d); if (at < 0) at = 0; if (at >= n) at = n - 1; if (n) u_sel = list[at];
      return 1;
    }
    if (sp_room) {
      if (e->id == VE_1) ROOM_SIZE = vd_clamp(ROOM_SIZE + t * 0.01f, 0.0f, 1.0f);
      else if (e->id == VE_2) ROOM_TONE = vd_clamp(ROOM_TONE + t * 0.01f, 0.0f, 1.0f);
      else if (e->id == VE_3) { float a = vd_clamp(SP_AMT + t * 0.01f, 0.0f, 1.0f); SP_AMT = a < 0.0005f ? 0.0f : a; }   /* (the steps' rounding left a speck of it at 0) */
      else return 0;
      sp_room_save();
      return 1;
    }
    if (!PUB.role[l]) return 1;
    if (u_shift) {
      if (e->id == VE_1 && d && sp_spd_ok(l)) { int r = 0; for (int q = 0; q < 8; q++) if (SP_ORDER[q] == PUB.spb_bars[l] % 8) r = q;   /* (right: faster) */
        r += d; if (r < 0) r = 0; if (r > 7) r = 7; sp_set(l, 4, (float)SP_ORDER[r]); }
      else if (e->id == VE_2 && sp_dep_ok(l)) sp_set(l, 5, PUB.spb_depth[l] + t * 0.01f);
      else return 0;
      return 1;
    }
    if (e->id == VE_1) sp_set(l, 0, PUB.spb_az[l] + t * 2.0f);
    else if (e->id == VE_2) sp_set(l, 1, PUB.spb_dist[l] + t * 0.01f);
    else if (e->id == VE_3 && sp_h_ok()) sp_set(l, 2, PUB.spb_h[l] + t * 0.02f);
    else if (e->id == VE_4) { u_width_set(l, t); }
    else return 0;
    return 1;
  }
  if (e->type != VIBE_EV_BUTTON || !e->down) return 0;
  if ((e->id == VB_ENTER && !u_shift) || (e->id == VB_F2 && u_shift)) { sp_only = !sp_only;   /* (SHIFT + F2: the Mk1 has no ENTER, 10 Dec) */ toast(sp_only ? "ONLY THIS TRACK" : "ALL TRACKS"); return 1; }
  switch (e->id) {
  case VB_F1: if (PUB.role[l]) { int mv = (PUB.spb_move[l] + 1) % MV_COUNT; sp_set(l, 3, (float)mv); toast(MOVE_NAME[mv]); } return 1;
  case VB_F2: sp_room = !sp_room; return 1;
  case VB_DATA_PUSH: if (u_shift) { cue_toggle(); return 1; } return 0;   /* (a push pages – 27 Nov) */
  case VB_F3: sp_set(l, 0, 0.0f); sp_set(l, 1, 0.2f); sp_set(l, 2, 0.0f); sp_set(l, 3, 0.0f); toast("IN THE MIDDLE, STILL"); return 1;
  case VB_F4:
    if (!sp_clip_has || u_shift) { sp_clip[0] = PUB.spb_az[l]; sp_clip[1] = PUB.spb_dist[l]; sp_clip[2] = PUB.spb_h[l]; sp_clip[3] = PUB.spb_move[l]; sp_clip[4] = PUB.spb_bars[l]; sp_clip[5] = PUB.spb_depth[l]; sp_clip_has = 1; toast("PLACE COPIED"); }
    else { for (int k = 0; k < 6; k++) sp_set(l, k, sp_clip[k]); sp_clip_has = 0; toast("PLACE PASTED"); }
    return 1;
  case VB_F5: {                                          /* SPREAD: everyone placed by role again, a fresh layout */
    uint32_t r = (uint32_t)vibe_frames() * 2654435761u;
    for (int i = 0; i < OF_LAYERS; i++) {
      int ro = PUB.role[i]; if (!ro) continue;
      float a = (ro == R_DRUMS || ro == R_BASS) ? 0.0f : (of_rf(&r) - 0.5f) * 160.0f;
      if (ro == R_TEXTURE || ro == R_PAD) a = (of_rf(&r) - 0.5f) * 300.0f;
      sp_set(i, 0, a);
    }
    toast("A NEW LAYOUT");
    return 1; }
  case VB_F6: SP_AMT = SP_AMT > 0.05f ? 0.0f : 0.8f; sp_room_save(); toast(SP_AMT > 0.0f ? "SIREN SPACE ON" : "PLAIN PANNING"); return 1;
  default: return 0;
  }
}

static void draw_space(void)
{
  char b[32];
  int tx = 12 + vg_text("SPACE", 12, 31, VG_BOLD, FOAM, VG_LEFT) + 8;
  tx += vg_text("SIREN SPACE", tx, 31, VG_SMALL, DIM, VG_LEFT) + 10;
  tx += vg_text("ROOM", tx, 31, VG_SMALL, DIM, VG_LEFT) + 5;
  { static const char *const RN[4] = { "STUDIO", "ROOM", "HALL", "CATHEDRAL" };
    int r = (int)(ROOM_SIZE * 3.99f); int n = 0; for (const char *p = RN[r]; *p; p++) b[n++] = *p; b[n++] = ' ';
    vg_itoa(4 + (int)(ROOM_SIZE * ROOM_SIZE * 60.0f), b + n); n = (int)strlen(b); b[n++] = ' '; b[n++] = 'm'; b[n] = 0;
    vg_text(b, tx, 31, VG_SMALL, TEXT2, VG_LEFT); }
  int l = u_sel;
  b[0] = (char)('0' + (l + 1) / 10); b[1] = (char)('0' + (l + 1) % 10); b[2] = ' '; b[3] = 0;
  { int n = 3; for (const char *p = lane_rname(l); *p; p++) b[n++] = *p; b[n] = 0; }
  vg_text(b, 468, 31, VG_BOLD, TEAL, VG_RIGHT);

  /* from above */
  int cx = 132, cy = 140, R = 84;
  vg_rect(4, 48, 252, 186, PANEL);
  vg_circle(cx, cy, R, 0x14242E); vg_circle(cx, cy, R - 2, PANEL);
  vg_circle(cx, cy, R / 2, 0x14242E); vg_circle(cx, cy, R / 2 - 1, PANEL);
  vg_line(cx - R, cy, cx + R, cy, 1, LINE); vg_line(cx, cy - R, cx, cy + R, 1, LINE);
  vg_text("FRONT", cx, 50, VG_SMALL, DIM, VG_CENTER);
  vg_text("L", 14, cy - 6, VG_SMALL, DIM, VG_LEFT); vg_text("R", 246, cy - 6, VG_SMALL, DIM, VG_RIGHT);
  vg_circle(cx, cy, 7, 0x6F8A96); vg_circle(cx, cy, 4, PANEL2);                 /* the listener */
  #define SPX(a, r) (cx + vd_sin((a) / 360.0f) * (r))
  #define SPY(a, r) (cy - vd_sin((a) / 360.0f + 0.25f) * (r))
  { /* (14 Dec) this track's settings drawn: its movement's path (MOVE, DEPTH) faint, its WIDTH as an arc around it */
    float az = PUB.spb_az[l], rr = 14.0f + PUB.spb_dist[l] * (R - 16), dep = 0.2f + 0.8f * PUB.spb_depth[l];
    uint32_t pc = 0x2A4652;
    if (PUB.role[l] && PUB.spb_move[l] == MV_ORBIT) for (int k = 0; k < 360; k += 6) vg_line(SPX(k, rr), SPY(k, rr), SPX(k + 6, rr), SPY(k + 6, rr), 2, pc);
    else if (PUB.role[l] && PUB.spb_move[l] == MV_SWAY) for (float k = -70.0f * dep; k < 70.0f * dep; k += 5.0f) vg_line(SPX(az + k, rr), SPY(az + k, rr), SPX(az + k + 5.0f, rr), SPY(az + k + 5.0f, rr), 2, pc);
    else if (PUB.role[l] && PUB.spb_move[l] == MV_FLYBY) {
      float r2 = 14.0f + vd_clamp(PUB.spb_dist[l] + 0.6f, 0.0f, 1.0f) * (R - 16);
      vg_line(SPX(-90.0f * dep, r2), SPY(-90.0f * dep, r2), SPX(0, rr), SPY(0, rr), 2, pc); vg_line(SPX(0, rr), SPY(0, rr), SPX(90.0f * dep, r2), SPY(90.0f * dep, r2), 2, pc);
    }
  }
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < OF_LAYERS; i++) {
    if (!PUB.role[i] || (pass == 1) != (i == l) || (sp_only && i != l)) continue;
    int moving = PUB.playing && PUB.spb_move[i];          /* (14 Dec: still or stopped – where it is set, so a knob shows at once) */
    float az = moving ? PUB.sp_az[i] : PUB.spb_az[i], d = moving ? PUB.sp_dist[i] : PUB.spb_dist[i];
    float rr = 14.0f + d * (R - 16);
    int x = cx + (int)(vd_sin(az / 360.0f) * rr), y = cy - (int)(vd_sin(az / 360.0f + 0.25f) * rr);
    uint32_t col = ROLE_COLOUR[PUB.role[i] % R_COUNT];
    if (i == l) {                                         /* WIDTH: how far it spreads to both sides, an arc through it */
      float sp = 6.0f + PUB.width[i] * 50.0f;
      for (float k = -sp; k < sp; k += 3.0f) vg_line(SPX(az + k, rr), SPY(az + k, rr), SPX(az + k + 3.0f, rr), SPY(az + k + 3.0f, rr), 5, col);
    }
    if (i == l) { vg_circle(x, y, 11, FOAM); vg_circle(x, y, 9, col); }
    else vg_circle(x, y, 8, u_mute[i] ? FAINT : col);
    char nb[4]; vg_itoa(i + 1, nb);
    vg_text(nb, x, y - 6, VG_SMALL, BG, VG_CENTER);
  }
  vg_text(sp_only ? "SHIFT+F2: ALL" : "SHIFT+F2: ONLY THIS", 12, 220, VG_SMALL, FAINT, VG_LEFT);
  /* the height */
  vg_rect(262, 48, 36, 186, PANEL);
  vg_text("UP", 280, 50, VG_SMALL, DIM, VG_CENTER); vg_text("DOWN", 280, 218, VG_SMALL, DIM, VG_CENTER);
  vg_rect(279, 66, 2, 148, LINE);
  for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && (!sp_only || i == l)) {
    int y = 140 - (int)((PUB.playing && PUB.spb_move[i] ? PUB.sp_h[i] : PUB.spb_h[i]) * 70.0f);
    vg_rect(i == l ? 268 : 274, y, i == l ? 24 : 12, i == l ? 3 : 2, i == l ? FOAM : ROLE_COLOUR[PUB.role[i] % R_COUNT]);
  }
  /* the layer's settings */
  vg_rect(304, 48, 172, 186, PANEL);
  int y = 54;
  #define ROWV(k, v) do { vg_text(k, 312, y, VG_SMALL, DIM, VG_LEFT); vg_text(v, 468, y, VG_SMALL, FOAM, VG_RIGHT); y += 20; } while (0)
  if (sp_room) {
    char v1[12], v2[12], v3[12];
    vg_itoa((int)(ROOM_SIZE * 100), v1); vg_itoa((int)(ROOM_TONE * 100), v2); vg_itoa((int)(SP_AMT * 100), v3);
    vg_text("THE ROOM", 312, y, VG_BOLD, TEAL, VG_LEFT); y += 22;
    ROWV("SIZE", v1); ROWV("TONE", v2); ROWV("AMOUNT", v3);
    vg_text("AMOUNT 0 = PLAIN PANNING", 312, 200, VG_SMALL, FAINT, VG_LEFT);
  } else {
    char va[12], vd2[12], vh[12], vs[12], vp[12], vw[12];
    int mv = PUB.spb_move[l] % MV_COUNT != MV_STILL;      /* moving: where it is now (the knobs set the centre of it; 26 Nov) */
    float az = mv ? PUB.sp_az[l] : PUB.spb_az[l];
    while (az > 180.0f) az -= 360.0f; while (az < -180.0f) az += 360.0f;   /* (an orbit goes round) */
    if (az > -0.5f && az < 0.5f) { va[0] = 'C'; va[1] = 0; }
    else { int n = 0; float aa = az; const char *side = aa < 0 ? "L " : "R "; if (aa < 0) aa = -aa;
      while (*side) va[n++] = *side++; vg_itoa((int)(aa + 0.5f), va + n); n = (int)strlen(va); if (aa > 90.0f) { const char *bk = " BACK"; while (*bk) va[n++] = *bk++; } va[n] = 0; }
    vg_itoa((int)((mv ? PUB.sp_dist[l] : PUB.spb_dist[l]) * 100.0f + 0.5f), vd2); { int n = (int)strlen(vd2); vd2[n++] = ' '; vd2[n++] = '%'; vd2[n] = 0; }
    { float h = mv ? PUB.sp_h[l] : PUB.spb_h[l]; int n = 0; if (h > 0.005f) vh[n++] = '+'; vg_itoa((int)(h * 100.0f), vh + n); n = (int)strlen(vh); vh[n++] = ' '; vh[n++] = '%'; vh[n] = 0; }
    { int n = 0; for (const char *q = SP_BNAME[PUB.spb_bars[l] % 8]; *q; q++) vs[n++] = *q; vs[n] = 0; }
    vg_itoa((int)(PUB.spb_depth[l] * 100.0f + 0.5f), vp); { int n = (int)strlen(vp); vp[n++] = ' '; vp[n++] = '%'; vp[n] = 0; }
    vg_itoa((int)(u_width_get(l) * 100.0f + 0.5f), vw); { int n = (int)strlen(vw); vw[n++] = ' '; vw[n++] = '%'; vw[n] = 0; }
    ROWV("MOVE", MOVE_NAME[PUB.spb_move[l] % MV_COUNT]);
    ROWV("ANGLE", va); ROWV("DISTANCE", vd2); if (sp_h_ok()) ROWV("HEIGHT", vh); ROWV("WIDTH", vw);
    if (sp_spd_ok(l)) ROWV("SPEED", vs); if (sp_dep_ok(l)) ROWV("DEPTH", vp);
    vg_text("PADS, KEYS: LISTEN", 312, 196, VG_SMALL, FAINT, VG_LEFT);
    vg_text("SHIFT: SPEED, DEPTH", 312, 213, VG_SMALL, mv ? TEXT2 : FAINT, VG_LEFT);
  }
  #undef ROWV
  #undef SPX
  #undef SPY
  /* knobs, keys */
  char k1[16], k2[16], k3[16], k4[16];
  const char *K[4], *Vv[4] = { k1, k2, k3, k4 };
  if (sp_room) {
    K[0] = "ROOM SIZE"; K[1] = "TONE"; K[2] = "AMOUNT"; K[3] = "";
    vg_itoa((int)(ROOM_SIZE * 100), k1); vg_itoa((int)(ROOM_TONE * 100), k2); vg_itoa((int)(SP_AMT * 100), k3); k4[0] = 0;
  } else if (u_shift) {
    K[0] = sp_spd_ok(l) ? "SPEED" : ""; K[1] = sp_dep_ok(l) ? "DEPTH" : ""; K[2] = ""; K[3] = "";
    { int n = 0; for (const char *q = SP_BNAME[PUB.spb_bars[l] % 8]; *q; q++) k1[n++] = *q; k1[n] = 0; }
    vg_itoa((int)(PUB.spb_depth[l] * 100.0f), k2); k3[0] = k4[0] = 0;
    if (!*K[0]) k1[0] = 0; if (!*K[1]) k2[0] = 0;
  } else {
    K[0] = "ANGLE"; K[1] = "DISTANCE"; K[2] = sp_h_ok() ? "HEIGHT" : ""; K[3] = "WIDTH";
    vg_itoa((int)PUB.spb_az[l], k1); vg_itoa((int)(PUB.spb_dist[l] * 100), k2); vg_itoa((int)(PUB.spb_h[l] * 100), k3); vg_itoa((int)(u_width_get(l) * 100), k4);
    if (!*K[2]) k3[0] = 0;
  }
  c_encoders(K, Vv);
  static const char *const F[6] = { "MOVE", "ROOM", "CENTER", "COPY", "SPREAD", "ON / OFF" };
  static const char *const FP[6] = { "MOVE", "ROOM", "CENTER", "PASTE", "SPREAD", "ON / OFF" };
  for (int i = 0; i < 6; i++) {
    int x = i * 80, lit = (i == 1 && sp_room) || (i == 5 && SP_AMT > 0.05f) || (i == 0 && PUB.spb_move[l]);
    vg_round(x + 3, 287, 74, 28, 4, lit ? TEAL_D : PANEL2);
    vg_text((sp_clip_has ? FP : F)[i], x + 40, 293, VG_BOLD, lit ? FOAM : DIM, VG_CENTER);
    fk_mark(i, F[i]);                                    /* (14 Dec: an F-key of its own – it stepped the knob over it, COPY turned WIDTH) */
  }
}

#endif
