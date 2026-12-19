// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 delirioux
/*
 * Overfall – RETURN goes back to the page you came from (19 Dec; it went to the tracks from everywhere).
 * The pages you left are kept here, the newest last; HOME, or the tracks reached any other way, forgets them. Paging on
 * (DATA, its push, < >) is one step however far it goes: RETURN is back where the paging began, not seventeen presses.
 */
#define NAV_MAX 16
typedef struct { int page, sub, row, arp, ped, ss, sq, sg, fl, lf, bt, lc, sel, song; } nav_place;
static nav_place nav_st[NAV_MAX];
static int nav_n, nav_walk;              /* how many; the newest began a walk that still goes on */
static unsigned nav_turn;                /* (an event made inside another: the outer one has nothing left to do) */

static nav_place nav_here(void)
{
  nav_place p = { u_page, 0, pg_row, arp_row, u_pedal_sel, ss_tab, sq_tab, u_sg_view, fl_bank, lf_tab, u_bt, u_lc, u_sel, u_song };
  switch (u_page) {                                      /* the pages that are several */
  case PG_SOUND: p.sub = pg_row; break;
  case PG_ARP: p.sub = arp_row; break;
  case PG_LIVE: p.sub = u_pedal_sel; break;
  case PG_SONGSET: p.sub = ss_tab; break;
  case PG_SEQ: p.sub = sq_tab; break;
  case PG_SONG: p.sub = u_sg_view; break;
  case PG_FEEL: p.sub = fl_bank; break;
  default: break;
  }
  return p;
}
static int nav_same(const nav_place *a, const nav_place *b) { return a->page == b->page && a->sub == b->sub; }
/* a page to come back to (not a question, a list or a recording) */
static int nav_keeps(const nav_place *p)
{
  if (lt_page(p->page)) return 1;
  return p->page == PG_EDIT || p->page == PG_PERF || p->page == PG_CHORDS || p->page == PG_SONG || p->page == PG_TLINE || p->page == PG_SLICE || p->page == PG_MENU;
}
static void nav_drop(void) { if (nav_n) nav_n--; nav_walk = 0; }
/* back to the newest place that still is there; 0: none (the tracks) */
static int nav_back(void)
{
  while (nav_n) {
    nav_place p = nav_st[--nav_n];
    if (!p.song && (p.sel < 0 || p.sel >= OF_LAYERS || (!PUB.role[p.sel] && p.page != PG_MENU && p.page != PG_PERF))) continue;   /* (its track is gone) */
    if (p.page == PG_SLICE && !sl_track(p.sel)) continue;
    if (p.page == PG_EDIT && !ed_ok(p.sel)) continue;
    u_song = p.song; u_sel = p.sel; pg_row = p.row; arp_row = p.arp; ss_tab = p.ss; sq_tab = p.sq; u_sg_view = p.sg; fl_bank = p.fl; lf_tab = p.lf;
    if (p.page == PG_LIVE) { int n; u_bt = p.bt; u_lc = p.lc; u_pick = -1; lt_board(p.sel, &n); u_pedal_sel = p.ped < n ? p.ped : n ? n - 1 : 0; } else u_bt = -1;
    u_page = p.page; nav_walk = 0;
    return 1;
  }
  return 0;
}
static void nav_event(const vibe_event *e, const nav_place *was, int kept)   /* after an event: where it went */
{
  nav_place now = nav_here();
  nav_turn++;
  if (nav_same(was, &now)) return;
  int btn = e->type == VIBE_EV_BUTTON;
  if (btn && (e->id == VB_RETURN || (e->id == VB_F6 && (was->page == PG_CHORDS || was->page == PG_PERF)))) {   /* (F6 there: BACK) */
    if (u_page == PG_MAIN && was->page != PG_NAME && was->page != PG_START && was->page != PG_WIZ && was->page != PG_EXPORT && nav_back()) return;
    if (u_page == PG_MAIN) nav_n = nav_walk = 0;
    else if (nav_n && nav_same(&nav_st[nav_n - 1], &now)) nav_drop();
    return;
  }
  if (u_page == PG_MAIN || was->page == PG_MAIN) { nav_n = nav_walk = 0; return; }
  if (nav_n && nav_same(&nav_st[nav_n - 1], &now)) { nav_drop(); return; }   /* (there again, another way) */
  int walk = kept && lt_page(now.page) && ((e->type == VIBE_EV_ENCODER && e->id == VE_DATA) || (btn && (e->id == VB_DATA_PUSH || e->id == VB_LEFT || e->id == VB_RIGHT)));
  if (walk && nav_walk) return;
  if (!kept) return;
  if (nav_n == NAV_MAX) { for (int i = 1; i < NAV_MAX; i++) nav_st[i - 1] = nav_st[i]; nav_n--; }   /* (full: the oldest goes) */
  nav_st[nav_n++] = *was; nav_walk = walk;
}
