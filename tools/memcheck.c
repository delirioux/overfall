/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall's memory check: the whole firmware built for this computer with clang's AddressSanitizer and bounds checks,
 * played by random hands – every event type, every page, damaged saves, damaged media files, any block size and rate.
 * A read or a write outside an array is reported with its line. tools/memcheck.sh builds and runs it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include "../overfall/overfall.c"

extern void vibe_wasm_init(float), vibe_wasm_event(int, int, int, float, int), vibe_wasm_audio(int, int), vibe_wasm_param_set(int, float);
extern int vibe_wasm_param_count(void);
extern void mc_frames(uint32_t);
extern float *vibe_wasm_io(void);
extern uint16_t *vibe_wasm_draw(void), *vibe_wasm_stage_draw(void);
extern void *vibe_wasm_time(void), *vibe_wasm_transport(void), *vibe_wasm_outputs(void);

static uint64_t rs = 1;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)(rs >> 16); }
static int ri(int n) { return (int)(rnd() % (uint32_t)n); }
static float rf(void) { return (float)(rnd() & 0xFFFFFF) / 16777216.0f; }

/* ---- files: the store, and the media (read from folders on the command line) ---- */
typedef struct { char name[256]; uint8_t *d; int n; } file;
static file st[4096], md[4096]; static int nst, nmd;
static int ready, ndev;
static int find(file *f, int n, const char *s) { for (int i = 0; i < n; i++) if (!strcmp(f[i].name, s)) return i; return -1; }
static void put(file *f, int *n, const char *s, const void *d, int len)
{
  int i = find(f, *n, s); if (i < 0) { if (*n >= 4096) return; i = (*n)++; snprintf(f[i].name, sizeof f[i].name, "%s", s); f[i].d = 0; }
  free(f[i].d); f[i].d = malloc((size_t)len + 1); memcpy(f[i].d, d, (size_t)len); f[i].n = len;
}
static void load(file *f, int *n, const char *dir, const char *pre)
{
  DIR *D = opendir(dir); struct dirent *e; if (!D) return;
  while ((e = readdir(D))) {
    if (e->d_name[0] == '.') continue;
    char p[1024], q[512]; struct stat s; snprintf(p, sizeof p, "%s/%s", dir, e->d_name); snprintf(q, sizeof q, "%s%s", pre, e->d_name);
    if (stat(p, &s)) continue;
    if (S_ISDIR(s.st_mode)) { strcat(q, "/"); load(f, n, p, q); continue; }
    FILE *h = fopen(p, "rb"); uint8_t *b = malloc((size_t)s.st_size + 1); int g = (int)fread(b, 1, (size_t)s.st_size, h); fclose(h); put(f, n, q, b, g); free(b);
  }
  closedir(D);
}
static void hurt(file *f, int hits)
{
  if (!f->n) return;
  if (!ri(8)) { f->n = ri(f->n + 1); return; }
  for (int i = 0; i < hits; i++) {
    int at = ri(3) ? ri(f->n) : ri(f->n < 64 ? f->n : 64);
    if (f->n > 4096 && at < 20 && ri(20)) at += 20;         /* (the head mostly whole: else it is turned away at once) */
    static const uint8_t V[] = { 0, 1, 127, 128, 255, 254, 16, 64 };
    if (ri(2)) f->d[at] = ri(2) ? (uint8_t)rnd() : V[ri(8)];
    else { at &= ~3; uint32_t v = ri(2) ? rnd() : (uint32_t[]){ 0xFFFFFFFFu, 0x7FC00000u, 0x7F800000u, 0x80000000u, 0x7FFFFFFFu, 0xC2C80000u, 0x4B000000u, 0x00010000u }[ri(8)]; if (at + 4 <= f->n) memcpy(f->d + at, &v, 4); }
  }
}
void vibe_host_log(const char *s, int len) { (void)s; (void)len; }
void vibe_host_request(int w) { (void)w; }
static struct { int on; char name[200]; int n; } wh[9];
int vibe_host_store(int op, const char *np, int nl, void *dp, int len)
{
  char nm[1200]; int i;
  if (op == 11 || op == 12) {
    if (nl < 1 || nl > 8 || !wh[nl].on) return -1;
    if (op == 11) { volatile uint8_t x = 0; for (int k = 0; k < len; k++) x ^= ((uint8_t *)dp)[k]; wh[nl].n += len; return ri(400) ? 0 : -1; }
    wh[nl].on = 0; ndev = nl; return 0;
  }
  if (nl > 1100) return -1;
  memcpy(nm, np, (size_t)nl); nm[nl] = 0;
  switch (op) {
  case 0: if ((i = find(st, nst, nm)) < 0) return -1; { int n = len < st[i].n ? len : st[i].n; memcpy(dp, st[i].d, (size_t)n); return n; }
  case 1: if (!ri(500)) return -1; put(st, &nst, nm, dp, len); return 0;
  case 2: i = find(st, nst, nm); return i < 0 ? -1 : st[i].n;
  case 3: if ((i = find(st, nst, nm)) < 0) return -1; free(st[i].d); st[i] = st[--nst]; st[nst].d = 0; return 0;
  case 4: { int w = 0; for (i = 0; i < nst; i++) { int k = (int)strlen(st[i].name); if (w + k + 1 > len) break; memcpy((char *)dp + w, st[i].name, (size_t)k); w += k; ((char *)dp)[w++] = '\n'; } return w; }
  case 5: { if ((i = find(st, nst, nm)) < 0) return -1; uint32_t off; memcpy(&off, dp, 4); if (off >= (uint32_t)st[i].n) return 0; int n = st[i].n - (int)off; if (n > len) n = len; memcpy(dp, st[i].d + off, (size_t)n); return n; }
  case 6: { const char *s = "usb-1\tu\tSTICK\nsd\tw\tCARD\n"; int n = (int)strlen(s); if (n > len) return 0; memcpy(dp, s, (size_t)n); return n; }
  case 7: {
    if (len < 4) return -1; if (!ri(3)) { ready = 1; return -2; } if (!ri(60)) return -1;
    uint32_t skip; memcpy(&skip, dp, 4); if (!strncmp(nm, "sd", 2)) return 0;
    const char *sub = nm + 5; if (*sub == '/') sub++; size_t L = strlen(sub); if (L && sub[L - 1] == '/') L--;
    int w = 0; char last[256] = ""; uint32_t k = 0;
    for (int pass = 0; pass < 2; pass++) for (i = 0; i < nmd; i++) {
      const char *q = md[i].name; if (L && (strncmp(q, sub, L) || q[L] != '/')) continue;
      q += L ? L + 1 : 0; const char *sl = strchr(q, '/'); char ln[400]; int n;
      if (!pass) { if (!sl) continue; char d[256]; snprintf(d, sizeof d, "%.*s", (int)(sl - q), q); if (!strcmp(d, last)) continue; strcpy(last, d); n = snprintf(ln, sizeof ln, "d\t\t%s\n", d); }
      else { if (sl) continue; n = snprintf(ln, sizeof ln, "f\t%d\t%s\n", md[i].n, q); }
      if (k++ < skip) continue; if (w + n > len) return w; memcpy((char *)dp + w, ln, (size_t)n); w += n;
    }
    return w; }
  case 8: { if (len < 16) return -1; memset(dp, 0, 16); if (!ri(4)) { ready = 1; return -2; } if (strncmp(nm, "usb-1/", 6)) return 2; i = find(md, nmd, nm + 6); if (i < 0) return 2; uint64_t n = (uint64_t)md[i].n; memcpy(dp, &n, 8); return 1; }
  case 9: { if (len < 8 || strncmp(nm, "usb-1/", 6)) return -1; if (!ri(5)) { ready = 1; return -2; } if (!ri(800)) return -1; i = find(md, nmd, nm + 6); if (i < 0) return -1;
    uint64_t off; memcpy(&off, dp, 8); if (off >= (uint64_t)md[i].n) return 0; int n = md[i].n - (int)off, e = 65536 - (int)(off % 65536); if (n > len) n = len; if (n > e) n = e; memcpy(dp, md[i].d + off, (size_t)n); return n; }
  case 10: { if (!ri(4)) { ready = 1; return -2; } for (i = 1; i < 9; i++) if (!wh[i].on) { char p[300]; int n = snprintf(p, sizeof p, "sd/VIBE FM/overfall/%.150s", nm) + 1; if (n > len) return -1; memcpy(dp, p, (size_t)n); wh[i].on = 1; wh[i].n = 0; return i; } return -1; }
  case 14: { static int kind = -1; if (kind < 0) kind = ri(4); if (!kind || len < 52) return -1; uint8_t *b = dp; memset(b, 0, 52); static const uint8_t D[4][8] = { {0}, { 25, 16, 0, 0, 0, 0, 0, 0 }, { 61, 64, 8, 9, 16, 1, 8, 8 }, { 25, 128, 4, 4, 4, 1, 16, 8 } }; memcpy(b, D[kind], 8); b[16] = 480 & 255; b[17] = 1; b[18] = 320 & 255; b[19] = 1; strcpy((char *)b + 20, "memcheck"); return 1; }
  case 13: { if (len < 12 || !nmd || ri(400)) return 0; uint8_t *b = dp; int n = snprintf((char *)b + 12, (size_t)len - 12, "usb-1/%s", md[ri(nmd)].name); memset(b, 0, 12); b[0] = (uint8_t)ri(17); (void)n; return 1; }
  case 17: case 18: return 0;
  default: return -1;
  }
}

unsigned char __heap_base;   /* (the linker gives it on wasm) */
enum { PG_N_ = PG_SLICE + 1 };
static int seen[256];
static void ev(int t, int id, int d, float v, int m) { vibe_wasm_event(t, id, d, v, m); }
static void press(int b) { ev(3, b, 1, 0, 0); ev(3, b, 0, 0, 0); }
static int held[64], nheld;
/* a page worked as a hand does it: its keys, its knobs, some notes, and time to let it happen */
static int focus = -1, fleft; static float quiet;            /* quiet: seconds without hands, so that a take can end */
static void act_page(void)
{
  if (!ri(60) && focus != PG_TRIM) u_page = focus;
  int k = ri(100);
  if (k < 30) { static const uint8_t B[] = { VB_F1, VB_F2, VB_F3, VB_F4, VB_F5, VB_F6, VB_ENTER, VB_DATA_PUSH, VB_LEFT, VB_RIGHT, VB_REC, VB_PLAY, VB_K1, VB_K2, VB_K3, VB_K4 }; int sh = !ri(5); if (sh) ev(3, 6, 1, 0, 0); press(B[ri(16)]); if (sh) ev(3, 6, 0, 0, 0); }
  else if (k < 60) { int e = ri(3) ? ri(4) : 6, n = 1 + ri(12); float v = ri(2) ? 1.f : -1.f; while (n--) ev(4, e, 0, v, 0); }
  else if (k < 75) { int p = ri(16); ev(1, p, 1, 0.5f + 0.5f * rf(), 0); if (ri(2)) ev(1, p, 0, 0, 0); }
  else if (k < 85) { int p = ri(25); ev(2, p, ri(2), 0.8f, 0); }
  else if (k < 90) { ev(16, 0, 1, (float)(ri(320) * 512 + ri(480)), 0); ev(16, 2, 0, 0, 0); }
}
/* what takes many steps to get to, straight */
static void act_far(void)
{
  int l = ri(OF_LAYERS), s = sm_n ? ri((int)sm_n) : -1; char p[400]; p[0] = 0;
  if (nmd) snprintf(p, sizeof p, "usb-1/%s", md[ri(nmd)].name);
  switch (ri(58)) {
  case 0: xmas_set(ri(HO_N)); break;
  case 1: if (s >= 0) kit_slices(s); break;
  case 2: u_sel = l; if (PUB.role[l] && PUB.smp[l] < sm_n) slices_make(l); break;
  case 3: sl_recut(l); break;
  case 4: pk_request(ri(PK_N), l, ri(2)); break;
  case 5: catch_to_sample(); break;
  case 6: grab(); break;
  case 7: resample_start(ri(3) ? l : OF_LAYERS); break;
  case 8: if (!xu_busy()) { xu_what = ri(XW_N); xu_len = ri(3); xu_fmt = ri(3); xu_rate = ri(3); xu_start(); } break;
  case 9: song_start(); break;
  case 10: demo_start(); break;
  case 11: empty_groove(); break;
  case 12: wz_open(); break;
  case 13: gs_delete(ri(SS_SLOTS)); break;
  case 14: if (PUB.role[l] && spg_lane(l)) spg_show(l); break;
  case 15: if (PUB.role[l]) { u_sel = l; trim_open(l); if (u_page == PG_TRIM) tr_auto(); } break;
  case 16: nx_rewrite(); break;
  case 17: settings_save(); break;
  case 18: if (sb_is_wav(p)) ld_start(p, THEN_PREVIEW); break;
  case 19: if (sb_is_wav(p)) { u_sel = l; ld_start(p, THEN_LAYER); } break;
  case 20: u_page = PG_SAMPLES; sb_open(); break;
  case 21: if (s >= 0) pv_start(s, rf() * 4 - 2, 1.0f); break;
  case 22: case 26: case 27: case 28: u_sel = l; u_page = PG_CATCH; c_open(); press(VB_REC); quiet = 6 + ri(14); break;
  case 29: case 30: if (A.stage == 2) { c_apply(); if (A.nn) c_fit_band(); } break;
  case 31: case 32: { int a = in_add(); if (a >= 0) { u_sel = a; in_use(a); in_type_step(a, 1); in_mode_step(a, ri(2) ? 1 : -1); if (!ri(3)) in_follow(a); if (!ri(4)) in_dry(a); } break; }
  case 33: case 34: live_open(); live_set_mode(ri(3)); tuner_set(ri(3) - 1); break;
  case 35: case 36: { int b = ri(OF_PEDALS); cmd_send(C_PEDAL_PUT, (uint8_t)ri(3), (uint8_t)b, (uint8_t)(0x80 | ri(PD_COUNT)), 0.0f); for (int k = 0; k < 4; k++) cmd_send(C_PEDAL_PARAM, (uint8_t)ri(3), (uint8_t)b, (uint8_t)k, rf()); break; }
  case 37: case 38: if (PUB.role[l] && PUB.role[l] < R_TAKE) { cmd_send(C_LCOMP, (uint8_t)l, LC_ANSWER, 0, 0.0f); for (int k = 0; k < 5; k++) cmd_send(C_ANSWER, (uint8_t)l, (uint8_t)k, 0, (float)ri(5)); } break;
  case 39: { int a = sample_lane_add(); if (a >= 0) { u_sel = a; u_page = PG_LAYER; } break; }
  case 42: case 43: case 44: if (s >= 0 && SMP[s].len > 4000) import_lane(s); else if (sb_is_wav(p)) ld_start(p, THEN_PREVIEW); break;
  case 45: case 46: case 47: case 48: for (int i = 0; i < OF_LAYERS; i++) if (PUB.role[i] && PUB.smp[i] < sm_n && SMP[PUB.smp[i]].len > 4000) { u_sel = i; slices_make(i); break; } break;
  case 49: case 50: for (int i = 0; i < OF_LAYERS; i++) if (sl_track(i)) { u_sel = i; u_page = PG_SLICE; sl_recut(i); focus = PG_SLICE; fleft = 60; break; } break;
  case 51: u_help = ri(4); break;
  case 52: MS.in_mode = (uint8_t)ri(3); MS.cv_layer = (uint8_t)l; MS.gate_mode = (uint8_t)ri(4); for (int i = 0; i < OF_LAYERS; i++) { MS.lay_ch[i] = (uint8_t)ri(ri(2) ? 2 : 16); MS.lay_out[i] = (uint8_t)ri(2); } break;
  case 53: if (A.stage == 2) c_make_audio(); break;
  case 54: go_home(); u_song = ri(2); break;
  case 55: ss_load(ri(SS_SLOTS)); break;
  case 56: ev(3, VB_PLAY, 1, 0, 0); ev(3, VB_PLAY, 0, 0, 0); quiet = 3; break;
  case 57: { int a = ri(12); cmd_send(C_DF, (uint8_t)l, (uint8_t)a, 1, rf()); cmd_send(C_DF, (uint8_t)l, (uint8_t)a, (uint8_t)(ri(2) * 2), rf()); break; }
  case 40: nx_go(ri(NX_N)); break;
  case 41: if (ri(2)) { cmd_send(C_STYLE, 0, (uint8_t)ri(ST_COUNT), 0, 0.0f); } else if (PUB.role[l] && PUB.role[l] < R_TAKE) instr_abs(l, rf()); break;
  case 23: scene_pad(ri(16), ri(2)); break;
  case 24: us_save_file(); break;
  default: cmd_send(C_PEDAL_PUT, (uint8_t)l, (uint8_t)ri(OF_PEDALS), (uint8_t)(0x80 | ri(PD_COUNT)), 0.0f); break;
  }
}
static void act(void)
{
  if (fleft > 0) { fleft--; act_page(); return; }
  if (!ri(150)) { focus = ri(3) ? ri(PG_N_) : (int[]){ PG_CATCH, PG_REC, PG_SLICE, PG_SAMPLES }[ri(4)]; if (focus != PG_TRIM) u_page = focus; fleft = 40 + ri(160); return; }
  if (!ri(25)) { act_far(); return; }
  int k = ri(1015);   /* (the last: straight to a page) */
  if (k < 330) { int b = ri(25), sh = !ri(4); if (sh) ev(3, 6, 1, 0, 0); press(b); if (sh) { if (ri(2)) press(ri(25)); ev(3, 6, 0, 0, 0); } }
  else if (k < 360) { int b = ri(25); if (nheld < 8) { held[nheld++] = b; ev(3, b, 1, 0, 0); } else ev(3, held[--nheld], 0, 0, 0); }
  else if (k < 600) { int e = ri(7), n = ri(3) ? 1 : 1 + ri(40), sh = !ri(4); float v = ri(8) ? (ri(2) ? 1.f : -1.f) : (rf() * 60 - 30); if (sh) ev(3, 6, 1, 0, 0); while (n--) ev(4, e, 0, v, 0); if (sh) ev(3, 6, 0, 0, 0); }
  else if (k < 720) { int p = ri(20) ? ri(16) : ri(128); ev(1, p, ri(3) != 0, rf(), 0); }
  else if (k < 790) ev(2, ri(61), ri(3) != 0, rf(), 0);
  else if (k < 860) ev(5, 0, 0, 0, (int)((uint32_t)(128 + ri(128)) | (uint32_t)ri(128) << 8 | (uint32_t)ri(128) << 16));
  else if (k < 880) ev(6, ri(2), ri(2), rf(), 0);
  else if (k < 890) ev(7, 0, 1, rf() * 0.6f, 0);
  else if (k < 900) ev(8, ri(2), ri(2), ri(3) ? 60 + rf() * 140 : 0, 0);
  else if (k < 945) ev(16, 0, 1, (float)(ri(320) * 512 + ri(480)), 0), ev(16, 2, 0, 0, 0);
  else if (k < 960) ev(19, ri(4), ri(2), (float)(ri(720) * 4096 + ri(1280)), ri(10) | ri(8) << 8);
  else if (k < 965) ev(19, 8 + ri(2), 1, 0, 0);
  else if (k < 975) { int n = vibe_wasm_param_count(); if (n) vibe_wasm_param_set(ri(n), rf() * (ri(2) ? 1 : 200) - (ri(2) ? 0 : 60)); }
  else if (k < 978) ev(18, 0, 0, 0, 0);
  else if (k < 981) ss_load(ri(SS_SLOTS));
  else if (k < 983 && nmd) { int i = ri(nmd); char p[400]; snprintf(p, sizeof p, "usb-1/%s", md[i].name); if (xi_is_song(p)) xi_start(p); }
  else if (k < 990) ev(12, ri(3), ri(2), (float)ri(8), 0);
  else if (k < 992) {                                    /* MIDI LEARN, as a hand does it: armed, a knob (here or on SOUND / ARP) or a pad, a CC */
    static const uint8_t P[] = { PG_MAIN, PG_SOUND, PG_ARP, PG_LAYER }; go_home(); ev(3, 6, 1, 0, 0); press(VB_ENTER); ev(3, 6, 0, 0, 0); if (ri(2)) u_page = P[ri(4)];
    if (ri(3)) ev(4, ri(4), 0, 1, 0); else { int q = ri(16); ev(1, q, 1, 0.8f, 0); ev(1, q, 0, 0, 0); }
    int cc = ri(128); for (int i = ri(6); i >= 0; i--) ev(5, 0, 0, 0, (0xB0 | ri(16)) | cc << 8 | ri(128) << 16); }
  else if (k < 993) { int i = ri(ML_N); if (ML[i].param) ev(5, 0, 0, 0, 0xB0 | ML[i].cc << 8 | ri(128) << 16); if (!ri(40)) ml_clear(i); }
  else if (k < 994) { uint32_t *q = vibe_wasm_time(); q[0] = rnd(); q[1] = 0; q[2] = (uint32_t)ri(20000); q[3] = (uint32_t)ri(20000); q[4] = (uint32_t)ri(2); }
  else if (k < 996) { uint8_t *q = vibe_wasm_transport(); int on = ri(2), pl = ri(2), l = ri(2); float b = 40 + rf() * 200; double at = ri(400) + rf(), ls = ri(16), le = ls + 1 + ri(16), bs = 4 * (int)(at / 4);
    int nu = 1 + ri(12), de = 1 << ri(5); memcpy(q, &on, 4); memcpy(q + 4, &pl, 4); memcpy(q + 8, &b, 4); memcpy(q + 12, &nu, 4); memcpy(q + 16, &de, 4); memcpy(q + 24, &at, 8); memcpy(q + 32, &bs, 8); memcpy(q + 40, &l, 4); memcpy(q + 48, &ls, 8); memcpy(q + 56, &le, 8); }
  else { int p = ri(PG_N_); if (p != PG_TRIM) u_page = p; }   /* (TRIM needs its sample picked) */
}
static void tables(void)                                 /* every setting lies where it says, inside the layer */
{
  for (int t = 0; t < 256; t++) { int n; const of_prow *r = ptab(t, &n, 0); for (int i = 0; r && i < n; i++) for (int k = 0; k < 4; k++) {
    const of_par *p = &r[i].p[k]; if (!p->name || p->ty == PT_FEEL) continue;
    int z = p->ty == PT_F ? 4 : p->ty == PT_U16 ? 2 : 1; if (p->off + z > sizeof(of_layer)) printf("runtime error: setting %s of table %d at %d\n", p->name, t, (int)p->off); } }
}
int main(int c, char **v)
{
  tables(); if (c > 1 && atoi(v[1]) % 2) mc_frames(0xFFFFFFFFu - 48000u * 10u);   /* (the device on for a day already: the frames pass 32 bits) */
  int seed = c > 1 ? atoi(v[1]) : 1, secs = c > 2 ? atoi(v[2]) : 30, rate = c > 3 ? atoi(v[3]) : 48000, hits = c > 4 ? atoi(v[4]) : 0;
  rs = (uint64_t)seed * 0x9E3779B97F4A7C15ull | 1;
  if (c > 5) load(md, &nmd, v[5], "");
  if (c > 6) load(st, &nst, v[6], "");
  if (hits) { for (int i = 0; i < nst; i++) if (ri(3)) hurt(&st[i], 1 + ri(hits)); for (int i = 0; i < nmd; i++) if (ri(3)) hurt(&md[i], 1 + ri(hits)); }
  ((int32_t *)vibe_wasm_outputs())[1] = ri(2);
  vibe_wasm_init((float)rate);
  float *io = vibe_wasm_io(); double ph = 0; long done = 0, total = (long)secs * rate, next = 0, draw = 0; int in = 3, bad = 0;
  if (hits) { for (int s = 0; s < SS_SLOTS; s++) if (ri(SS_SLOTS) < 3) { ss_load(s); break; } }
  while (done < total) {
    while (next <= done) { act(); next += (long)(rate * (ri(60) ? (float[]){ 0, 0.002f, 0.01f, 0.03f, 0.1f }[ri(5)] : fleft ? 4.0f : 0.5f)); if (quiet > 0) { next += (long)(rate * quiet); quiet = 0; } }
    if (ready && ri(2)) { ready = 0; ev(12, 2, 1, 0, 0); }
    if (!hits && ss_repaired) { static int said; if (!said++) printf("runtime error: a clean groove (place %d) was put right\n", ss_slot); }
    if (ndev) { int h = ndev; ndev = 0; ev(12, 1, 1, (float)h, 0); }
    int n = ri(3) ? 128 : 1 + ri(256); if (!ri(200)) in = ri(4);
    for (int i = 0; i < n; i++) { ph += (110 + 50 * (done / rate % 7)) / (double)rate; ph -= (int)ph; io[i] = (float)(ph - 0.5) * 0.5f; io[768 + i] = rf() * 0.4f - 0.2f; if (!ri(20000)) io[i] = 8.0f; }
    vibe_wasm_audio(n, in);
    for (int i = 0; i < n; i++) if (!(io[256 + i] - io[256 + i] == 0) || !(io[512 + i] - io[512 + i] == 0)) bad++;
    done += n;
    if (done >= draw) { draw = done + rate / 24; if (u_page >= 0 && u_page < 256) seen[u_page]++; vibe_wasm_draw(); if (!ri(4)) vibe_wasm_stage_draw(); }
  }
  int np = 0; for (int i = 0; i < PG_N_; i++) np += seen[i] > 0;
  printf("seed %d rate %d: done, %d of %d pages, %d store files, NaN %d\n", seed, rate, np, PG_N_, nst, bad);
  if (c > 7) for (int i = 0; i < nst; i++) { char p[600]; snprintf(p, sizeof p, "mkdir -p '%s/%s'; rmdir '%s/%s'", v[7], st[i].name, v[7], st[i].name); if (system(p)) {} snprintf(p, sizeof p, "%s/%s", v[7], st[i].name); FILE *f = fopen(p, "wb"); if (f) { fwrite(st[i].d, 1, (size_t)st[i].n, f); fclose(f); } }
  return 0;
}
