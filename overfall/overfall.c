/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * OVERFALL – a live mixing groovebox for VIBE FM. Built with the VIBE FM SDK.
 *
 * 0.0.x is the skeleton: the repository, the build and vibe-check work end to end. It plays a plain polyphonic saw
 * on the keys until the engine moves in (docs/ROADMAP.md).
 */
#include "vibe.h"
#include "vibe_gfx.h"
#include "vibe_dsp.h"

VIBE_PARALLEL_AUDIO

#define VOICES 8
#define QN 64
#define C_SEA 0x1FB8C9
#define C_FOAM 0xE8F4F2
#define C_DEEP 0x07131A
#define C_DIM 0x5B7A86

typedef struct { int note; float freq, phase; vd_env env; float vel; uint32_t age; } voice;

/* the audio flow's own */
static float SR;
static voice V[VOICES];
static vd_svf filt;
static vd_svf_c filt_c;
static uint32_t clock_age;

/* notes from the control flow to the audio flow: one writer, one reader */
static struct { int note; float vel; } q[QN];
static volatile uint32_t qw, qr;

/* the control flow's own */
static int help, last_note = -1, held;

static const char *const HELP[] = { "KEYS / MIDI / DAW", "play a saw (8 voices)", "HOME", "this overview",
  "RETURN", "back" };

static void queue_note(int note, float vel)
{
  uint32_t w = qw;
  if (w - qr >= QN) return;
  q[w % QN].note = note; q[w % QN].vel = vel;
  VIBE_RELEASE();
  qw = w + 1;
}

static void note_on(int note, float vel)
{
  int best = 0;
  for (int i = 0; i < VOICES; i++) {
    if (!V[i].env.stage) { best = i; break; }
    if (V[i].age < V[best].age) best = i;
  }
  voice *v = &V[best];
  v->note = note; v->freq = vd_mtof((float)note); v->vel = vel; v->age = ++clock_age;
  vd_env_set(&v->env, 0.005f, 0.3f, 0.6f, 0.25f, SR);
  vd_env_gate(&v->env, 1);
}

static void note_off(int note)
{
  for (int i = 0; i < VOICES; i++)
    if (V[i].note == note && V[i].env.stage && V[i].env.stage != 3) vd_env_gate(&V[i].env, 0);
}

void vibe_on_init(float sample_rate)
{
  SR = sample_rate;
  vibe_notes(VIBE_NOTES);
  for (int i = 0; i < VOICES; i++) V[i].note = -1;
  vd_svf_set(&filt_c, 2400.0f, 0.2f, SR);
}

void vibe_on_event(const vibe_event *e)
{
  if (e->type == VIBE_EV_BUTTON && e->down) {
    if (e->id == VB_HOME) help = !help;
    else if (e->id == VB_RETURN) help = 0;
    return;
  }
  if (e->type == VIBE_EV_NOTE) {
    queue_note(e->id, e->down ? (e->value > 0.0f ? e->value : 0.01f) : 0.0f);
    if (e->down) { last_note = e->id; held++; } else if (held > 0) held--;
  }
}

void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames)
{
  (void)in;
  uint32_t w = qw;
  VIBE_ACQUIRE();
  for (uint32_t k = qr; k != w; k++) {
    if (q[k % QN].vel > 0.0f) note_on(q[k % QN].note, q[k % QN].vel); else note_off(q[k % QN].note);
  }
  VIBE_RELEASE(); qr = w;
  for (int n = 0; n < frames; n++) {
    float mix = 0.0f;
    for (int i = 0; i < VOICES; i++) {
      voice *v = &V[i];
      if (!v->env.stage) continue;
      float dt = v->freq / SR;
      mix += vd_saw(v->phase, dt) * vd_env_next(&v->env) * v->vel;
      v->phase += dt; if (v->phase >= 1.0f) v->phase -= 1.0f;
    }
    float s = vd_tanh(vd_svf_tick(&filt, &filt_c, mix * 0.25f).lp);
    out_l[n] = out_r[n] = s;
  }
}

void vibe_on_draw(uint16_t *fb)
{
  char buf[16];
  (void)fb;
  vg_clear(C_DEEP);
  if (help) { vg_controls("OVERFALL", HELP, sizeof HELP / sizeof HELP[0] / 2); return; }
  vg_text("OVERFALL", 240, 96, VG_HUGE, C_SEA, VG_CENTER);
  vg_text("where the currents meet", 240, 150, VG_MED, C_FOAM, VG_CENTER);
  vg_text("skeleton 0.0.1 - the engine is on its way", 240, 200, VG_SMALL, C_DIM, VG_CENTER);
  vg_text(last_note < 0 ? "play the keys" : vg_itoa(last_note, buf), 240, 240, VG_BOLD, held ? C_SEA : C_DIM, VG_CENTER);
  vg_text("HOME = controls", 240, 296, VG_SMALL, C_DIM, VG_CENTER);
}
