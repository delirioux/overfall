/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – DROP / FILL (the LIVE page's pads), the audio flow's part. The pads:
 *   FILL         a fill on the drums, another one every press (a snare roll, toms, a kick stutter, an open hat, a gap,
 *                a 32nd roll, a tom roll), soft ones in the soft styles; the next bar's 1 sometimes with a crash
 *   DROP DRUMS / DROP BASS / DROP BOTH / DROP BAND (all but the pads and textures)
 *                from the next bar: a tap one bar, held as long as held, a double tap until tapped again. The drums
 *                come back with a fill on the last beat and a crash on the 1
 *   RISER  a noise riser over 4 bars   SWEEP  the band's filter closes over a bar   TAPE  held: a tape stop
 *   1/4, 1/8, 1/16, 1/32   held: the beat repeats (the slice that comes when pressed, round and round)
 *   the bottom row: one-shots (the control flow plays them on the layers: kick, snare, clap, a stab of the band)
 */
#ifndef OF_DROPFILL_H
#define OF_DROPFILL_H

enum { DF_FILL, DF_DDRUMS, DF_DBASS, DF_DBOTH, DF_RISER, DF_SWEEP, DF_TAPE, DF_DALL, DF_REP4, DF_REP8, DF_REP16, DF_REP32,
       DF_FROLL, DF_FTOMS, DF_FKICKS, DF_FOHAT, DF_BUILD2, DF_BUILD4, DF_CUT, DF_FADE, DF_INTER, DF_DRAMA, DF_END };   /* (LIVE, 23 Nov: a fill picked, a build-up, a drum part out, a lane faded) */
enum { DG_DRUMS, DG_BASS, DG_ALL, DG_N };

static int df_fill, df_fill_from; static uint32_t df_fill_bar, df_crash_bar;
static struct { uint32_t from, to; uint8_t held, latch, skip_up; } df_g[DG_N];   /* a drop: bars [from, to) */
#define DF_OPEN 0xFFFFFFFFu                              /* (to: as long as held, or until tapped again) */
static uint32_t df_auto_bar = DF_OPEN; static int df_auto;   /* the fill the drums come back with */
static float df_gain[OF_LAYERS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
static uint32_t df_ris_t, df_ris_len; static float df_bp1, df_bp2, df_ris_g; static int df_ris_out; static uint32_t df_nz = 22222u;
static int df_swp; static uint32_t df_swp_t, df_swp_len, df_swp_bar; static float df_lp[4], df_cut = 1.0f;
#define DF_RING 131072                           /* frames: about 2.7 s at 48 kHz (the beat repeat, the tape stop) */
static float df_ring[DF_RING * 2]; static uint32_t df_w;
static int df_rep; static uint32_t df_rep_len, df_rep_start, df_rep_pos, df_rep_rel, df_rep_reln;   /* (rel: let go, fading back) */
static int df_tape; static double df_tp_read; static float df_tp_speed = 1.0f;

/* LIVE (23 Nov): a build-up – the snare faster and louder over 2 or 4 bars, the kick on the beats, the rest out, a crash
 * on the 1 after; a drum part out (KICK, SNARE / CLAP, HATS, PERC) from the next beat; a lane faded out or in */
static uint32_t df_bld_from = DF_OPEN, df_bld_len; static float df_bld_amt = 0.7f;
static uint8_t df_cutmask, df_cutwant;                   /* (the parts out now; asked for, from the next beat) */
static float df_lf[OF_LAYERS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, df_lt[OF_LAYERS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, df_lr[OF_LAYERS];
/* LIVE's song moves (27 Dec, from the FM-1 firmwares), from the next bar, on F1-F3 of the LIVE page – pressed again: off.
 *   INTER  the band out in a beat but one track (the drums, else the bass), for two bars; back in over two more
 *   DRAMA  the band out but the pads and textures (a drone), two bars; on the line after, in again – a whole tone up
 *   END    the band out over two bars but the bass (else the drums); two bars of it alone, out over one: the band stops */
static int df_mv; static uint32_t df_mv_bar; static int df_mv_keep = -1, df_mv_keyed;
static uint8_t df_mv_ends;
static void band_key(int d);                             /* (overfall.c: the band d semitones up, as KEY) */
static int df_mv_lane(int pref1, int pref2)              /* the track a move keeps: the first of role pref1, else pref2 */
{
  for (int p = 0; p < 2; p++) for (int i = 0; i < OF_LAYERS; i++) if (S.L[i].role == (p ? pref2 : pref1) && !S.L[i].mute) return i;
  return -1;
}
static float df_mv_gain(int i, float p)                  /* a lane's level in the move, p bars into it */
{
  int role = S.L[i].role;
  if (p < 0.0f || !df_mv) return 1.0f;
  if (df_mv == DF_INTER) {
    if (i == df_mv_keep) return 1.0f;
    return p < 0.25f ? 1.0f - p * 4.0f : p < 2.0f ? 0.0f : p < 4.0f ? (p - 2.0f) * 0.5f : 1.0f;
  }
  if (df_mv == DF_DRAMA) {
    if (role == R_PAD || role == R_TEXTURE || role == R_INPUT) return 1.0f;
    return p < 0.25f ? 1.0f - p * 4.0f : p < 2.0f ? 0.0f : 1.0f;
  }
  /* END */
  if (i == df_mv_keep) return p < 4.0f ? 1.0f : p < 5.0f ? 5.0f - p : 0.0f;
  return p < 2.0f ? 1.0f - p * 0.5f : 0.0f;
}
static void df_live_reset(void)                          /* (a new groove, a load: everything in – 24 Nov: and every LIVE effect off) */
{
  df_mv = 0; df_mv_keep = -1;
  df_bld_from = DF_OPEN; df_cutmask = df_cutwant = 0;
  for (int i = 0; i < OF_LAYERS; i++) { df_lf[i] = df_lt[i] = 1.0f; df_lr[i] = 0.0f; df_gain[i] = 1.0f; }
  for (int g = 0; g < DG_N; g++) { df_g[g].from = df_g[g].to = 0; df_g[g].held = df_g[g].latch = df_g[g].skip_up = 0; }
  df_fill = 0; df_auto = 0; df_auto_bar = DF_OPEN;
  df_ris_len = 0; df_ris_out = 0; df_swp = 0; df_cut = 1.0f; df_rep = 0; df_rep_rel = 0; df_tape = 0; df_tp_speed = 1.0f;
}
static int df_part(int note)                             /* a drum note's part: KICK 1, SNARE / CLAP 2, HATS 4, the rest PERC 8 */
{
  if (note == 35 || note == 36) return 1;
  if (note >= 37 && note <= 40) return 2;
  if (note == 42 || note == 44 || note == 46) return 4;
  return 8;
}

static uint32_t df_rand(void) { df_nz = df_nz * 1664525u + 1013904223u; return df_nz >> 8; }
static int df_soft(void) { int t = S.style; return t == ST_CALM || t == ST_GLASS || t == ST_SLOWHAND || t == ST_BOSSA || t == ST_LOUNGE || t == ST_AMBIENT || t == ST_JAZZ || t == ST_CHAMBER || t == ST_COSMIC || t == ST_DOWNTEMPO || t == ST_NUBALLAD || t == ST_SCORE || t == ST_SCIFI; }

/* the kinds of fill and the step each starts on; soft styles keep to the gentle ones */
enum { FT_ROLL, FT_TOMS, FT_KICKS, FT_OHAT, FT_GAP, FT_ROLL32, FT_TOMROLL, FT_N };
static const uint8_t FT_FROM[FT_N] = { 12, 8, 12, 12, 8, 12, 8 };
/* where a fill starts in the bar's last steps (counted so that the last is 15): a short one takes the last beat –
 * three eighths in 6/8, 12/8 and 7/8 */
static int ft_from(int t) { int f = FT_FROM[t % FT_N]; return f == 12 && mt_eighths(g_meter) ? 10 : f; }
static int df_pick(void)
{
  static int last = -1;
  int t;
  do { t = df_soft() ? (int[]){ FT_ROLL, FT_OHAT, FT_GAP }[df_rand() % 3] : (int)(df_rand() % FT_N); } while (t == last);
  last = t;
  return t;
}

/* is drop group g on in this bar? */
static int df_on(int g) { return a_playing && a_barno >= df_g[g].from && a_barno < df_g[g].to; }
static int df_drums_out(void) { return df_on(DG_DRUMS) || df_on(DG_ALL); }

static void df_drop(int g, int down)
{
  if (down == 2) { df_g[g].latch = 1; df_g[g].to = DF_OPEN; df_g[g].held = 0; df_g[g].skip_up = 1; return; }   /* a double tap */
  if (down) {
    if (df_g[g].latch || (df_g[g].to && a_barno < df_g[g].to)) {   /* pressed again – waiting, dropped or held by a double tap:
                                                                      gone at once, not on the next bar (25 Nov) */
      if (df_crash_bar == df_g[g].to) df_crash_bar = 0;
      df_g[g].from = df_g[g].to = 0; df_g[g].latch = 0; df_g[g].held = 0; df_g[g].skip_up = 1; return; }
    df_g[g].from = a_barno + 1; df_g[g].to = DF_OPEN; df_g[g].held = 1; df_g[g].skip_up = 0;
    return;
  }
  if (df_g[g].skip_up) { df_g[g].skip_up = 0; return; }
  if (!df_g[g].held) return;
  df_g[g].held = 0;                                      /* let go: a tap is one bar, a hold back on the next line */
  df_g[g].to = a_barno + 1 > df_g[g].from + 1 ? a_barno + 1 : df_g[g].from + 1;
}

/* C_DF: a = the action, b = down (1) / up (0) / a double tap (2); sps: the step's frames now; lane, f: CUT the parts
   (b), FADE lane's target (b) over f seconds (0: a cut), BUILD its strength (f) */
static void df_cmd(int act, int down, float sps, int lane, float f)
{
  int step = ((int)a_pos) % g_bl + OF_STEPS - g_bl;     /* (the step in the bar, counted so that its last is 15) */
  switch (act) {
  case DF_FILL:
    if (down != 1) break;
    df_fill = 1 + df_pick(); df_fill_from = ft_from(df_fill - 1);
    df_fill_bar = a_barno + (step >= df_fill_from - 1 ? 1 : 0);
    if (!df_soft() && (df_rand() & 1)) df_crash_bar = df_fill_bar + 1;
    break;
  case DF_FROLL: case DF_FTOMS: case DF_FKICKS: case DF_FOHAT: {   /* a fill picked: on this bar's end (or the next, too late for it) */
    static const uint8_t T[4] = { FT_ROLL, FT_TOMS, FT_KICKS, FT_OHAT };
    if (down != 1) break;
    int t = T[act - DF_FROLL];
    if (df_fill == 1 + t && a_barno <= df_fill_bar) { df_fill = 0; if (df_crash_bar == df_fill_bar + 1) df_crash_bar = 0; break; }   /* the same again: off (25 Nov) */
    df_fill = 1 + t; df_fill_from = ft_from(t);
    df_fill_bar = a_barno + (step >= df_fill_from - 1 ? 1 : 0);
    if (!df_soft() && t != FT_OHAT) df_crash_bar = df_fill_bar + 1;
    break; }
  case DF_BUILD2: case DF_BUILD4:                        /* from the next bar; pressed while one runs: it stops */
    if (down != 1) break;
    if (df_bld_from != DF_OPEN && a_barno < df_bld_from + df_bld_len) { df_bld_from = DF_OPEN; if (df_ris_t < df_ris_len) { df_ris_out = 1; df_ris_g = 1.0f; } break; }   /* (its riser out too) */
    df_bld_from = a_playing ? a_barno + 1 : 0; df_bld_len = act == DF_BUILD2 ? 2 : 4; df_bld_amt = vd_clamp(f, 0.0f, 1.0f);
    if (df_bld_amt > 0.5f && a_playing) { df_ris_t = 0; df_ris_out = 0; df_ris_len = (uint32_t)(sps * (g_bl - step % g_bl + g_bl * (int)df_bld_len)); }   /* (strong: the riser with it, to the line after) */
    break;
  case DF_CUT: df_cutwant = (uint8_t)(down & 15); if (!a_playing) df_cutmask = df_cutwant; break;
  case DF_INTER: case DF_DRAMA: case DF_END:              /* a song move: from the next bar; the same again (or another): off */
    if (down != 1) break;
    if (df_mv) { int was = df_mv; df_mv = 0; df_mv_keep = -1; if (was == act) break; }
    if (!a_playing) break;
    df_mv = act; df_mv_bar = a_barno + 1; df_mv_keyed = 0;
    df_mv_keep = act == DF_INTER ? df_mv_lane(R_DRUMS, R_BASS) : act == DF_END ? df_mv_lane(R_BASS, R_DRUMS) : -1;
    break;
  case DF_FADE:
    if (lane < 0 || lane >= OF_LAYERS) break;
    df_lt[lane] = down ? 1.0f : 0.0f;
    df_lr[lane] = 1.0f / ((f > 0.01f ? f : 0.012f) * SR);   /* (0: a cut – 12 ms, no click) */
    break;
  case DF_DDRUMS: df_drop(DG_DRUMS, down); break;
  case DF_DBASS: df_drop(DG_BASS, down); break;
  case DF_DBOTH: df_drop(DG_DRUMS, down); df_drop(DG_BASS, down); break;
  case DF_DALL: df_drop(DG_ALL, down); break;
  case DF_RISER:                                         /* pressed while it rises: it fades out at once (25 Nov) */
    if (down != 1) break;
    if (df_ris_t < df_ris_len && !df_ris_out) { df_ris_out = 1; df_ris_g = 1.0f; break; }
    df_ris_t = 0; df_ris_len = (uint32_t)(sps * g_bl * 4); df_ris_out = 0; break;
  case DF_SWEEP:                                         /* pressed while it closes (or waits): open again at once */
    if (down != 1) break;
    if (df_swp) { df_swp = 0; break; }
    df_swp = 1; df_swp_t = 0; df_swp_len = (uint32_t)(sps * g_bl); df_swp_bar = a_barno + 1; break;
  case DF_REP4: case DF_REP8: case DF_REP16: case DF_REP32:
    if (down) { df_rep = 1; df_rep_rel = 0; df_rep_len = (uint32_t)(sps * (act == DF_REP4 ? 4.0f : act == DF_REP8 ? 2.0f : act == DF_REP16 ? 1.0f : 0.5f)); if (df_rep_len >= DF_RING / 2) df_rep_len = DF_RING / 2; if (df_rep_len < 64) df_rep_len = 64; df_rep_start = df_w; df_rep_pos = 0; }
    else { if (df_rep && df_rep_pos >= df_rep_len) { df_rep_reln = df_rep_len / 4 < 256 ? df_rep_len / 4 : 256; df_rep_rel = df_rep_reln; } df_rep = 0; }
    break;
  case DF_TAPE:
    if (down) { df_tape = 1; df_tp_read = (double)df_w; df_tp_speed = 1.0f; } else df_tape = 0;
    break;
  default: break;
  }
}

/* step s of a fill of kind t on layer li (r: how far into it, 0..1) */
static void df_fill_notes(int t, int s, int li, int32_t base, float sps)
{
  int from = ft_from(t);
  float r = (float)(s - from) / (float)(OF_STEPS - from);
  int soft = df_soft(), sn = soft ? 37 : 38;
  int vel = (int)((70 + 55 * r) * (soft ? 0.7f : 1.0f));
  int32_t g = (int32_t)(sps * 0.5f);
  switch (t) {
  case FT_ROLL: schedule(li, sn, vel, base, g); break;
  case FT_TOMS: {
    static const uint8_t T[8] = { 48, 48, 47, 47, 45, 45, 43, 38 };
    schedule(li, T[s - 8], vel, base, (int32_t)(sps * 0.6f));
    if (s >= 14) schedule(li, 38, vel, base, g);
    if (s == 15) schedule(li, 36, 120, base, g);
    break; }
  case FT_KICKS: if (s < 15) schedule(li, 36, 90 + (s - 12) * 10, base, g); else { schedule(li, 38, 120, base, g); schedule(li, 39, 110, base, g); } break;
  case FT_OHAT: if (s == 12) schedule(li, sn, soft ? 70 : 105, base, g); if (s == 14) schedule(li, 46, soft ? 70 : 100, base, (int32_t)(sps * 2.0f)); if (s == 13 && !soft) schedule(li, 36, 90, base, g); break;
  case FT_GAP: if (s >= 14) { schedule(li, sn, soft ? 75 : 115, base, g); if (!soft) schedule(li, 39, 100, base, g); } break;   /* the silence is the fill */
  case FT_ROLL32: schedule(li, 38, vel, base, (int32_t)(sps * 0.25f)); schedule(li, 38, vel - 10, base + (int32_t)(sps * 0.5f), (int32_t)(sps * 0.25f)); break;
  case FT_TOMROLL: {
    static const uint8_t T[8] = { 50, 48, 48, 47, 47, 45, 43, 41 };
    schedule(li, T[s - 8], vel, base, (int32_t)(sps * 0.6f));
    if (s == 8 || s == 12) schedule(li, 36, 100, base, g);
    break; }
  default: break;
  }
}

/* a drum layer's step: 1 = DROP / FILL took it (a fill, or the drums out) */
static int df_fill_step(int li, int gstep, int32_t base, float sps)
{
  int s0 = gstep % g_bl, s = s0 + OF_STEPS - g_bl;      /* (counted so that the bar's last step is 15: the fills end on it) */
  int first = -1;                                        /* the fills play on the first drum layer only */
  for (int i = 0; i < OF_LAYERS && first < 0; i++) if (S.L[i].role == R_DRUMS) first = i;
  for (int i = 0; i < OF_LAYERS && first < 0; i++) if (S.L[i].role == R_PERC) first = i;
  if (df_cutwant != df_cutmask && mt_beat(s0)) df_cutmask = df_cutwant;   /* (a part out or back: on the beat) */
  if (df_crash_bar && a_barno == df_crash_bar && s0 == 0) { if (li == first) schedule(li, 49, 112, base, (int32_t)(sps * 4.0f)); }
  if (df_bld_from != DF_OPEN && a_barno >= df_bld_from + df_bld_len) { df_bld_from = DF_OPEN; PUB.df_end++; }
  if (df_bld_from != DF_OPEN && a_barno >= df_bld_from) {   /* the build-up: the snare 4ths, 8ths, 16ths, the last beat 32nds; louder; the kick on the beats */
    if (li != first) return 1;
    int at = (int)(a_barno - df_bld_from) * g_bl + s0, tot = (int)df_bld_len * g_bl;
    float r = (float)at / (float)tot, a = df_bld_amt;
    int every = r < 0.25f ? 4 : r < 0.5f ? 2 : 1, last = at >= tot - (g_bl >= 4 ? 4 : g_bl);
    if (df_bld_len == 2) every = r < 0.5f ? 2 : 1;
    int vel = (int)(60 + (35 + 30 * a) * r), sn = df_soft() ? 37 : 38;
    if (at % every == 0) schedule(li, sn, vel, base, (int32_t)(sps * 0.5f));
    if (last) schedule(li, sn, vel - 8, base + (int32_t)(sps * 0.5f), (int32_t)(sps * 0.25f));
    if (mt_beat(s0) && (a > 0.3f || r < 0.75f)) schedule(li, 36, (int)(85 + 30 * r * a), base, (int32_t)(sps * 0.5f));
    if (a > 0.6f && r > 0.5f && (s0 & 1) == 0) schedule(li, 39, (int)(50 + 50 * r), base, (int32_t)(sps * 0.5f));   /* (hard: claps join in) */
    if (at == tot - 1) df_crash_bar = a_barno + 1;
    return 1;
  }
  if (df_crash_bar && a_barno > df_crash_bar) df_crash_bar = 0;
  if (df_drums_out()) {
    /* the bar they come back after: a fill on its end, a crash on the 1 */
    int g = df_on(DG_DRUMS) ? DG_DRUMS : DG_ALL;
    uint32_t back = df_g[g].to;
    if (g == DG_DRUMS && df_on(DG_ALL) && df_g[DG_ALL].to > back) back = df_g[DG_ALL].to;
    if (back != DF_OPEN && a_barno + 1 == back) {
      if (df_auto_bar != a_barno) { df_auto_bar = a_barno; df_auto = df_pick(); if (df_auto == FT_GAP) df_auto = FT_ROLL; df_crash_bar = df_soft() ? 0 : back; }
      if (s >= ft_from(df_auto) && li == first) df_fill_notes(df_auto, s, li, base, sps);
    }
    return 1;
  }
  if (!df_fill) return 0;
  if (a_barno > df_fill_bar) { df_fill = 0; return 0; }
  if (a_barno != df_fill_bar || s < df_fill_from) return 0;
  if (li == first) df_fill_notes(df_fill - 1, s, li, base, sps);
  return 1;
}

/* ---- the groove's own transitions: into a drop or a chorus (from another kind of section) a riser over the last two
 * bars, before a drop the beat and the bass out for the last half bar, and on the new section's 1 a crash and a sub
 * hit. Not in the soft styles, not in AMBIENT. In a sequence: the next slot's pattern; free: the form's next section */
static uint32_t tx_gap_bar = DF_OPEN; static int tx_gap_from = 16;
static uint32_t df_imp_t = 0xFFFFFFFFu; static float df_imp_ph;
static int tx_last = -1;

/* the kind of section that comes next (-1: none, or the same goes on) and the bars left in this one, this bar too */
static int tx_next(int *left)
{
  if (sec_loop) return -1;                               /* (LOOP: nothing comes next) */
  if (pt_mode == PT_SONG && SG.n && pt_cur >= 0) {
    int sl = sg_slot % SG.n, reps = SG.s[sl].reps ? SG.s[sl].reps : 1, pb = pt_bars_of(pt_cur);
    *left = (reps - sg_rep - 1) * pb + (pb - (pt_bar >= pb ? 0 : pt_bar));
    int nx = sl + 1;
    if (nx >= SG.n) { if (!SG.loop) return -1; nx = SG.n > 1 && PT[SG.s[0].pat % PT_N].sect == SC_INTRO ? 1 : 0; }
    int q = sg_next_used(nx % SG.n);
    return q < 0 ? -1 : PT[SG.s[q].pat % PT_N].sect;
  }
  if (pt_mode != PT_FREE || S.form == FORM_LOOP || !S.nsec || S.composer >= CM_HOLDS) return -1;
  *left = S.sec_len[S.sec % S.nsec] - S.sec_bar;
  int nx = S.sec + 1;
  if (nx >= S.nsec) nx = S.nsec > 1 && S.sec_type[0] == SC_INTRO ? 1 : 0;
  return S.sec_type[nx % S.nsec];
}

static void tx_bar_line(int sec_new, float sps)
{
  int cur = S.form == FORM_LOOP || !S.nsec ? -1 : S.sec_type[S.sec % S.nsec];
  int prev = tx_last; tx_last = cur;
  if (!a_started || amb() || df_soft()) return;
  if (sec_new && (cur == SC_DROP || cur == SC_CHORUS) && prev != cur && prev >= 0) {   /* the 1 of a drop or a chorus */
    df_crash_bar = a_barno; df_imp_t = 0; df_imp_ph = 0.0f;
  }
  int left = 0, nx = tx_next(&left);
  if (nx != SC_DROP && nx != SC_CHORUS) return;
  if (nx == cur) return;
  if (left == 2 && cur != SC_BUILD) { df_ris_t = 0; df_ris_out = 0; df_ris_len = (uint32_t)(sps * g_bl * 2); }   /* (a build has its own roll) */
  if (left == 1 && nx == SC_DROP) { tx_gap_bar = a_barno; { static const uint8_t GF[MT_COUNT] = { 8, 8, 6, 12, 12, 8, 4, 6, 12, 10, 10, 10 }; tx_gap_from = GF[g_meter % MT_COUNT]; } }   /* (the bar's last group: 3/4 its last beat, 5/4 the two, 7/8 the three) */
}

/* once a sub-block: where each layer's gain is going (the drop, the break) */
static int mt_count(int s) { int n = 0; for (; s < g_bl; s++) n += mt_beat(s); return n; }   /* the bar's beats from step s on */
static void df_block(int m)
{
  int all = df_on(DG_ALL), bass = df_on(DG_BASS);
  float k = 1.0f - vd_exp2(-m / (0.008f * SR) * 1.4427f);
  float mp = -1.0f;                                      /* (a song move: the bars into it, to the step) */
  if (df_mv && !a_playing) { df_mv = 0; df_mv_keep = -1; }
  if (df_mv && a_barno >= df_mv_bar) {
    mp = (float)(a_barno - df_mv_bar) + (float)(PUB.step < 0 ? 0 : PUB.step % g_bl) / (float)g_bl;
    if (df_mv == DF_DRAMA && mp >= 2.0f && !df_mv_keyed) { df_mv_keyed = 1; band_key(2); }   /* (the break-in: a tone up) */
    if ((df_mv == DF_INTER && mp >= 4.0f) || (df_mv == DF_DRAMA && mp >= 2.0f)) { df_mv = 0; df_mv_keep = -1; mp = -1.0f; }
    else if (df_mv == DF_END && mp >= 5.0f && !df_mv_keyed) { df_mv_keyed = 1; df_mv_ends++; }   /* (out: it stays out until the band stops – the view stops it) */
  }
  PUB.mv_now = (uint8_t)df_mv; PUB.mv_end = df_mv_ends;
  for (int i = 0; i < OF_LAYERS; i++) {
    int role = S.L[i].role;
    float to = df_mv_gain(i, mp);                        /* (the drums: their notes are left out, their tails ring) */
    if (all && role != R_PAD && role != R_TEXTURE && role != R_INPUT && role != R_DRUMS && role != R_PERC) to = 0.0f;
    if (bass && role == R_BASS) to = 0.0f;
    df_gain[i] += (to - df_gain[i]) * k;
  }
  if (df_swp && a_barno >= df_swp_bar) df_swp = 0;    /* open again on the line */
  { uint16_t out = 0;                                    /* LIVE's fades: a straight line to where each lane goes */
    for (int i = 0; i < OF_LAYERS; i++) {
      float st = df_lr[i] * m;
      if (df_lf[i] < df_lt[i]) { df_lf[i] += st; if (df_lf[i] > df_lt[i]) df_lf[i] = df_lt[i]; }
      else if (df_lf[i] > df_lt[i]) { df_lf[i] -= st; if (df_lf[i] < df_lt[i]) df_lf[i] = df_lt[i]; }
      if (df_lt[i] < 0.5f) out |= (uint16_t)(1u << i);
    }
    PUB.lv_out = out; }
  PUB.df_cut = (uint8_t)(df_cutmask | df_cutwant << 4); PUB.df_build = df_bld_from != DF_OPEN;
  { int left = 0;                                        /* HOLIDAY's countdown (15 Dec): the METER's beats to the build-up's end */
    if (df_bld_from != DF_OPEN && a_playing && a_barno >= df_bld_from && a_barno < df_bld_from + df_bld_len) {
      int s = PUB.step < 0 ? 0 : PUB.step % g_bl;
      left = 1 + (int)(df_bld_from + df_bld_len - 1 - a_barno) * mt_count(0);
      left += mt_count(s + 1);
    }
    PUB.df_left = (uint8_t)(left > 255 ? 255 : left); }
  for (int g = 0; g < DG_N; g++) if (df_g[g].to != DF_OPEN && a_barno >= df_g[g].to) df_g[g].from = df_g[g].to = 0;
  VIBE_RELEASE();
  PUB.df_on = (uint8_t)((df_on(DG_DRUMS) || (df_g[DG_DRUMS].to && a_barno < df_g[DG_DRUMS].from) ? 1 : 0) | (df_on(DG_BASS) || (df_g[DG_BASS].to && a_barno < df_g[DG_BASS].from) ? 2 : 0)
                        | (all || (df_g[DG_ALL].to && a_barno < df_g[DG_ALL].from) ? 4 : 0) | (df_g[DG_DRUMS].latch ? 8 : 0) | (df_g[DG_BASS].latch ? 16 : 0) | (df_g[DG_ALL].latch ? 32 : 0));
}

/* a frame of the band, before the master: the riser, the sweep, the beat repeat, the tape stop */
static inline void df_frame(float *L, float *R)
{
  float l = *L, r = *R;
  if (df_ris_t < df_ris_len) {                        /* a noise riser, brighter and louder to the line */
    float t = (float)df_ris_t / (float)df_ris_len; df_ris_t++;
    df_nz = df_nz * 1664525u + 1013904223u; float n = (float)(int32_t)df_nz * (1.0f / 2147483648.0f);
    float fc = 400.0f * vd_exp2(t * 4.5f); float g = 2.0f * 3.14159f * fc / SR; if (g > 0.9f) g = 0.9f;
    df_bp1 += g * (n - df_bp1 - 0.5f * df_bp2); df_bp2 += g * df_bp1;   /* (a state-variable band) */
    float a = t * t * 0.35f;
    if (df_ris_out) { a *= df_ris_g; df_ris_g -= 1.0f / (0.04f * SR); if (df_ris_g <= 0.0f) { df_ris_len = 0; df_ris_out = 0; } }   /* (cancelled: 40 ms out) */
    l += df_bp1 * a; r += df_bp1 * a * 0.9f;
  }
  if (df_imp_t < (uint32_t)(SR * 1.2f)) {              /* the impact: a sub that drops in pitch and dies away */
    float t = (float)df_imp_t / SR; df_imp_t++;
    float f = 32.0f + 70.0f * vd_exp2(-t * 14.0f);
    df_imp_ph += f / SR; if (df_imp_ph >= 1.0f) df_imp_ph -= 1.0f;
    float a = vd_exp2(-t * 4.5f) * 0.45f * (t < 0.003f ? t / 0.003f : 1.0f);
    float v = vd_sin(df_imp_ph) * a;
    l += v; r += v;
  }
  float cut = 1.0f;
  if (df_swp) { float t = df_swp_len ? (float)df_swp_t / (float)df_swp_len : 1.0f; if (t > 1.0f) t = 1.0f; df_swp_t++; cut = vd_exp2(-t * 6.3f); }
  df_cut += (cut - df_cut) * 0.002f;
  if (df_cut < 0.995f) {                              /* the band's filter, 24 dB, from 20 kHz down to 250 Hz */
    float fc = 20000.0f * df_cut; float g = 1.0f - vd_exp2(-6.2832f * fc / SR * 1.4427f);
    df_lp[0] += g * (l - df_lp[0]); df_lp[1] += g * (df_lp[0] - df_lp[1]); l = df_lp[1];
    df_lp[2] += g * (r - df_lp[2]); df_lp[3] += g * (df_lp[2] - df_lp[3]); r = df_lp[3];
  } else { df_lp[0] = df_lp[1] = l; df_lp[2] = df_lp[3] = r; }
  /* the ring: what played, for the repeat and the tape */
  /* 26 Nov: no clicks. Each round crossfades (equal power, up to 5 ms) from what came right after the slice into its start
     – no dip to silence, no jump; letting go crossfades back to the band; and the ring stops once the slice and that
     tail are in it, so a long hold keeps its slice (it was overwritten after 2.7 s) */
  uint32_t xf = df_rep_len / 4 < 256 ? df_rep_len / 4 : 256; if (xf < 16) xf = 16;
  if (!((df_rep || df_rep_rel) && df_rep_pos >= df_rep_len + xf)) {
    uint32_t w = df_w & (DF_RING - 1);
    df_ring[w * 2] = l; df_ring[w * 2 + 1] = r; df_w++;
  }
  if (df_rep || df_rep_rel) {                         /* the slice that came after the press, round and round */
    if (df_rep_pos >= df_rep_len) {
      uint32_t ph = df_rep_pos % df_rep_len, at = (df_rep_start + ph) & (DF_RING - 1);
      float sl = df_ring[at * 2], sr = df_ring[at * 2 + 1];
      if (ph < xf) {                                    /* the round's seam */
        uint32_t ct = (df_rep_start + df_rep_len + ph) & (DF_RING - 1);
        float g = ((float)ph + 0.5f) / (float)xf, a = vd_sin(g * 0.25f), c = vd_sin((1.0f - g) * 0.25f);
        sl = sl * a + df_ring[ct * 2] * c; sr = sr * a + df_ring[ct * 2 + 1] * c;
      }
      if (df_rep_rel) {                                 /* let go: back to the band */
        float g = (float)df_rep_rel / (float)df_rep_reln, a = vd_sin(g * 0.25f), c = vd_sin((1.0f - g) * 0.25f);
        l = l * c + sl * a; r = r * c + sr * a; df_rep_rel--;
      } else { l = sl; r = sr; }
    }
    df_rep_pos++;
  }
  if (df_tape) {                                      /* slower and slower, as a tape that stops */
    df_tp_speed -= 1.0f / (0.8f * SR); if (df_tp_speed < 0.0f) df_tp_speed = 0.0f;
    df_tp_read += df_tp_speed;
    if ((double)df_w - df_tp_read > DF_RING - 8) df_tp_read = (double)df_w - (DF_RING - 8);
    uint32_t i0 = (uint32_t)df_tp_read; float fr = (float)(df_tp_read - i0);
    uint32_t a = i0 & (DF_RING - 1), b = (i0 + 1) & (DF_RING - 1);
    float g = df_tp_speed;
    l = (df_ring[a * 2] + (df_ring[b * 2] - df_ring[a * 2]) * fr) * g;
    r = (df_ring[a * 2 + 1] + (df_ring[b * 2 + 1] - df_ring[a * 2 + 1]) * fr) * g;
  }
  *L = l; *R = r;
}

#endif
