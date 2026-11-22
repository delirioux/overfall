/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the Overfall sample pack (pack/Overfall Pack in the source, on the card or a stick as "Overfall Pack"):
 * pianos, brass, strings, winds, a harp and drum kits, found by itself and loaded when a sound asks for one. Overfall
 * carries no samples (the SDK's rule): without the pack these sounds say so, and every synth sound works as before.
 * Control flow only; the loading itself is the SAMPLES page's (of_sampleui.h: the kit job, a file a frame).
 */
#ifndef OF_PACK_H
#define OF_PACK_H

typedef struct { const char *folder; uint8_t multi, role; float att, rel; } of_pki;
static const of_pki PK[] = {
  { "STEINWAY",     1, R_CHORDS,  0.001f, 0.35f },
  { "UPRIGHT",      1, R_CHORDS,  0.001f, 0.30f },
  { "TRUMPET",      1, R_LEAD,    0.020f, 0.22f },
  { "TROMBONE",     1, R_LEAD,    0.030f, 0.25f },
  { "HORN",         1, R_PAD,     0.060f, 0.40f },
  { "VIOLINS",      1, R_PAD,     0.120f, 0.70f },
  { "CELLOS",       1, R_PAD,     0.100f, 0.60f },
  { "FLUTE",        1, R_LEAD,    0.040f, 0.25f },
  { "CLARINET",     1, R_LEAD,    0.030f, 0.25f },
  { "TENOR SAX",    1, R_LEAD,    0.020f, 0.25f },
  { "HARP",         1, R_PLUCK,   0.001f, 0.80f },
  { "UPRIGHT BASS", 1, R_BASS,    0.001f, 0.20f },
  { "CRISP KIT",    0, R_DRUMS,   0.0f, 0.0f },
  { "GATED KIT",    0, R_DRUMS,   0.0f, 0.0f },
  { "BOX KIT",      0, R_PERC,    0.0f, 0.0f },
  { "LATIN PERC",   0, R_PERC,    0.0f, 0.0f },
};
#define PK_N (int)(sizeof PK / sizeof PK[0])
#define PK_NAME "Overfall Pack"

static char pk_root[VIBE_MEDIA_PATH];   /* where the pack is ("<source>/Overfall Pack"), "" = not found (yet) */
static int pk_state;                    /* 0 look, 1 found, -1 not on any source (looked again when sources change) */
static int pk_src;                      /* the source being looked at */
static struct { int on, which, slot, fresh, skip, started; } PKQ;   /* the load asked for */

/* the kit already loaded for a pack folder, or -1 */
static int pk_kit_of(int which)
{
  for (uint32_t k = 0; k < kit_n; k++) { const char *a = kit_name[k], *b = PK[which].folder; while (*a && *a == *b) { a++; b++; } if (!*a && !*b) return (int)k; }
  return -1;
}

/* look for the pack on the sources, a step a frame */
static void pk_find(void)
{
  static char buf[4096];
  int r = vibe_media_sources(buf, (int)sizeof buf - 1);
  if (r == VIBE_MEDIA_PENDING) return;
  if (r <= 0) { pk_state = -1; return; }
  buf[r < (int)sizeof buf ? r : (int)sizeof buf - 1] = 0;
  int i = 0;
  for (char *l = buf; *l; i++) {
    char *e = l; while (*e && *e != '\n') e++;
    if (i == pk_src) {
      char p[VIBE_MEDIA_PATH]; int n = 0;
      for (char *q = l; q < e && *q != '\t' && n < 200; q++) p[n++] = *q;
      p[n++] = '/'; for (const char *q = PK_NAME; *q; q++) p[n++] = *q; p[n] = 0;
      uint64_t by; int64_t mt;
      int st = vibe_media_stat(p, &by, &mt);
      if (st == VIBE_MEDIA_PENDING) return;
      if (st == 2) { for (int k = 0; k <= n; k++) pk_root[k] = p[k]; pk_state = 1; return; }
      pk_src++;
      return;
    }
    l = *e ? e + 1 : e;
  }
  pk_state = -1;                        /* every source looked at */
}

/* the kit job is done: the kit onto the layer (a new one, or the sound of one) */
static void pk_built(int k)
{
  const of_pki *p = &PK[PKQ.which];
  if ((uint32_t)k >= kit_n) { KIT[k].att = p->att; KIT[k].rel = p->rel; kit_publish(k); }   /* (a new one) */
  int slot = kb_target; kb_target = -1;
  PKQ.on = 0; PKQ.started = 0;
  if (PKQ.fresh) {
    static const int8_t CODE[R_COUNT] = { 0, 0, 2, 3, 4, 5, 6, 0, 7, 0, 0, 0 };   /* the role as AS_ROLE2 knows it */
    int code = CODE[p->role % R_COUNT];
    cmd_send(C_SAMPLE_MAKE, (uint8_t)slot, (uint8_t)k, (uint8_t)((p->multi ? 9 : 8) | (code << 4)), 0.0f);
    u_sel = slot;
  } else cmd_send(C_KIT_SOUND, (uint8_t)slot, (uint8_t)k, 0, 0.0f);
  toast(p->folder);
}

/* a pack sound for layer `slot`: fresh = 1 a new layer there (it must be empty), else that layer's sound */
static int pk_request(int which, int slot, int fresh)
{
  if (which < 0 || which >= PK_N) return 0;
  int k = pk_kit_of(which);
  if (k >= 0) {                                         /* loaded already */
    PKQ.which = which; PKQ.fresh = fresh; kb_target = slot;
    pk_built(k);
    return 1;
  }
  if (pk_state != 1) { toast(pk_state < 0 ? "THE OVERFALL PACK IS NOT ON THE CARD" : "LOOKING FOR THE OVERFALL PACK"); return 0; }
  if (LD.state != LD_IDLE || kb_active || PKQ.on) { toast("STILL LOADING"); return 0; }
  PKQ.on = 1; PKQ.which = which; PKQ.slot = slot; PKQ.fresh = fresh; PKQ.skip = 0;
  int n = 0; for (const char *q = pk_root; *q; q++) kb_folder[n++] = *q;
  kb_folder[n++] = '/'; for (const char *q = PK[which].folder; *q; q++) kb_folder[n++] = *q; kb_folder[n] = 0;
  kb_n = 0;
  toast("LOADING FROM THE PACK");
  return 1;
}

/* the frame's work: find the pack; list the folder asked for, then hand it to the kit job */
static void pk_queue_work(void);
static void pk_work(void)
{
  if (pk_state == 0) pk_find();
  pk_queue_work();
  if (!PKQ.on || kb_active) return;
  if (PKQ.started) { PKQ.on = 0; PKQ.started = 0; return; }   /* the kit job ended without a kit */
  static char buf[8193];
  for (int pages = 0; pages < 4; pages++) {
    int r = vibe_media_list(kb_folder, PKQ.skip, buf, (int)sizeof buf - 1);
    if (r == VIBE_MEDIA_PENDING) return;
    if (r < 0) { PKQ.on = 0; toast("THIS PART OF THE PACK IS MISSING"); return; }
    if (r == 0) break;
    buf[r < (int)sizeof buf ? r : (int)sizeof buf - 1] = 0;
    for (char *l = buf; *l; ) {
      char *e = l; while (*e && *e != '\n') e++;
      PKQ.skip++;
      if (l[0] == 'f') {
        char *t = l + 1; if (*t == '\t') t++; while (t < e && *t != '\t') t++; if (t < e) t++;
        int k = 0; char nm[112]; for (char *q = t; q < e && k < 111; q++) nm[k++] = *q; nm[k] = 0;
        if (kb_n < KIT_E && sb_is_wav(nm)) { for (int i = 0; i <= k; i++) kb_file[kb_n][i] = nm[i]; kb_n++; }
      }
      l = *e ? e + 1 : e;
    }
  }
  if (!kb_n) { PKQ.on = 0; toast("THIS PART OF THE PACK IS EMPTY"); return; }
  kb_multi = PK[PKQ.which].multi;
  kb_target = PKQ.slot;
  kb_active = 1; kb_i = 0; PKQ.started = 1;
  kb_next();
}

/* NEW SONG: pack sounds waiting for their layers (loaded one after the other, once the layer is there) */
#define PKW_N 12
static struct { uint8_t which, slot; } PKW[PKW_N];
static int pkw_n;
static uint64_t pkw_from;
static void pk_queue(int which, int slot)
{
  if (pkw_n < PKW_N) { PKW[pkw_n].which = (uint8_t)which; PKW[pkw_n].slot = (uint8_t)slot; pkw_n++; }
  pkw_from = vibe_frames() + (uint64_t)(SR * 0.15f);       /* (the new layers are published by then) */
}
static void pk_queue_work(void)
{
  if (!pkw_n || vibe_frames() < pkw_from || PKQ.on || kb_active || LD.state != LD_IDLE) return;
  if (pk_state == 0) return;                               /* still looking */
  int w = PKW[0].which, sl = PKW[0].slot;
  for (int i = 1; i < pkw_n; i++) PKW[i - 1] = PKW[i];
  pkw_n--;
  if (pk_state == 1 && PUB.role[sl] && PUB.role[sl] < R_TAKE) pk_request(w, sl, 0);
}

static void pk_sources_changed(void) { if (pk_state != 1) { pk_state = 0; pk_src = 0; } }

#endif
