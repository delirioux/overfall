/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 delirioux
 *
 * Overfall – the SOUND page's PRESETS (22 Nov): a hundred sounds to start your own from, made by hand on the analog and FM
 * synths (so every page and its drawing works on them), in groups from soothing to alien. Numbered after the library
 * (SND_DSN): the numbers below stay as they were. The composer never picks them (RB_DESIGN); you do, here and on INSTR.
 */
#ifndef OF_DESIGN_H
#define OF_DESIGN_H

#define RB_DESIGN (1u << 13)
#define RB_LESLIE (1u << 12)                /* loading it sets the lane's two LFOs as a Leslie: the horn turning (pitch) and going round (place) */
static const of_preset DSN[] = {
  /* SOOTHING */
  { "WARM BLANKET", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.07f, 9.0f, 0.6f, 0.0f, 900.0f, 0.1f, 1.0f, 1.2f, 2.0f, 0.6f, 2.5f, 1.4f, 2.0f, 0.9f, 3.0f, 0.0f, 0.0f) },
  { "SOFT CLOUD", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(2, 3, 12.0f, 6.0f, 0.5f, 0.05f, 1400.0f, 0.0f, 0.6f, 2.0f, 2.0f, 0.8f, 3.0f, 2.2f, 1.0f, 1.0f, 4.0f, 0.0f, 0.0f) },
  { "MORNING MIST", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(3, 2, 7.0f, 4.0f, 0.4f, 0.12f, 2000.0f, 0.1f, 0.5f, 3.0f, 3.0f, 0.7f, 4.0f, 3.0f, 1.0f, 1.0f, 5.0f, 0.0f, 0.0f) },
  { "LULLABY", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(2, 2, 12.0f, 3.0f, 0.35f, 0.0f, 2600.0f, 0.0f, 0.3f, 0.6f, 1.5f, 0.7f, 2.0f, 0.8f, 1.5f, 0.85f, 2.5f, 0.0f, 0.0f) },
  { "SLOW TIDE", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, -12.0f, 12.0f, 0.5f, 0.03f, 700.0f, 0.15f, 1.6f, 2.5f, 3.5f, 0.3f, 4.0f, 2.5f, 2.0f, 0.9f, 4.5f, 0.05f, 0.0f) },
  { "VELVET HUM", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, FM(0, 1.0f, 1.0f, 2.0f, 1.0f, 1.0f, 0.18f, 0.0f, 0.0f, 3.0f, 2.0f, 1.0f, 1.0f, 0.9f, 0.5f, 1.0f, 1.0f, 0.0f, 1.0f, 2.5f, 0.1f) },
  { "SILK STRINGS", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.0f, 14.0f, 0.55f, 0.0f, 1800.0f, 0.05f, 0.4f, 0.8f, 1.5f, 0.8f, 2.0f, 0.9f, 1.0f, 0.9f, 2.2f, 0.0f, 0.0f) },
  { "CANDLELIGHT", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(3, 0, 12.0f, 5.0f, 0.25f, 0.0f, 1100.0f, 0.1f, 0.6f, 0.5f, 1.2f, 0.6f, 2.0f, 0.7f, 1.5f, 0.85f, 2.4f, 0.0f, 0.0f) },
  { "DEEP CALM", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(3, 3, 7.02f, 3.0f, 0.5f, 0.06f, 600.0f, 0.0f, 0.3f, 4.0f, 3.0f, 0.8f, 5.0f, 4.0f, 1.0f, 1.0f, 6.0f, 0.0f, 0.0f) },
  { "GLASS HALO", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, FM(1, 1.0f, 3.0f, 1.0f, 7.0f, 1.0f, 0.25f, 0.6f, 0.15f, 2.5f, 1.5f, 3.0f, 1.0f, 0.9f, 0.4f, 0.9f, 0.2f, 0.0f, 1.2f, 3.0f, 0.2f) },
  /* SMOOTH */
  { "BUTTER LEAD", RB(R_LEAD) | RB_DESIGN, AN(3, 2, 12.0f, 4.0f, 0.3f, 0.0f, 2200.0f, 0.05f, 0.8f, 0.02f, 0.6f, 0.5f, 0.4f, 0.02f, 0.5f, 0.85f, 0.5f, 0.05f, 0.08f) },
  { "CREAMY SAW", RB(R_LEAD) | RB_DESIGN, AN(0, 0, 0.0f, 7.0f, 0.5f, 0.0f, 1600.0f, 0.15f, 1.2f, 0.01f, 0.5f, 0.4f, 0.4f, 0.01f, 0.4f, 0.9f, 0.4f, 0.1f, 0.05f) },
  { "SMOOTH OPERATOR", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(1, 2, 12.0f, 5.0f, 0.4f, 0.0f, 1300.0f, 0.2f, 1.5f, 0.01f, 0.4f, 0.3f, 0.4f, 0.01f, 0.6f, 0.7f, 0.5f, 0.05f, 0.0f) },
  { "SATIN KEYS", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, FM(1, 1.0f, 14.0f, 1.0f, 1.0f, 1.0f, 0.25f, 0.9f, 0.3f, 1.8f, 0.4f, 2.0f, 1.5f, 0.3f, 0.0f, 0.4f, 0.2f, 0.0f, 0.01f, 0.6f, 0.5f) },
  { "HONEY PAD", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 2, 7.0f, 8.0f, 0.4f, 0.0f, 1500.0f, 0.1f, 0.8f, 0.4f, 1.5f, 0.6f, 1.5f, 0.5f, 1.0f, 0.85f, 1.8f, 0.0f, 0.0f) },
  { "SOFT SQUARE", RB(R_LEAD) | RB_DESIGN, AN(1, 1, 0.0f, 6.0f, 0.5f, 0.0f, 1900.0f, 0.05f, 0.6f, 0.01f, 0.4f, 0.5f, 0.3f, 0.01f, 0.4f, 0.85f, 0.4f, 0.0f, 0.04f) },
  { "LATE NIGHT", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 1, -12.0f, 10.0f, 0.45f, 0.02f, 1000.0f, 0.2f, 1.0f, 0.3f, 1.2f, 0.5f, 1.6f, 0.4f, 1.0f, 0.8f, 2.0f, 0.1f, 0.0f) },
  { "CHAMPAGNE", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, FM(0, 1.0f, 2.0f, 3.0f, 1.0f, 1.0f, 0.35f, 0.2f, 0.1f, 1.5f, 0.5f, 0.4f, 0.3f, 0.2f, 0.0f, 0.0f, 0.0f, 0.05f, 0.005f, 0.8f, 0.6f) },
  { "SUEDE BASS", RB(R_BASS) | RB_DESIGN, AN(2, 3, -12.0f, 0.0f, 0.5f, 0.0f, 600.0f, 0.05f, 1.0f, 0.01f, 0.3f, 0.4f, 0.2f, 0.005f, 0.4f, 0.9f, 0.2f, 0.1f, 0.03f) },
  { "LOUNGE LEAD", RB(R_LEAD) | RB_DESIGN, AN(2, 0, 0.0f, 4.0f, 0.3f, 0.0f, 2500.0f, 0.1f, 0.5f, 0.05f, 0.5f, 0.6f, 0.5f, 0.06f, 0.4f, 0.85f, 0.5f, 0.0f, 0.12f) },
  /* WIND & FLUTE */
  { "SYNTH PAN FLUTE", RB(R_LEAD) | RB_DESIGN, AN(3, 2, 12.0f, 2.0f, 0.15f, 0.18f, 3000.0f, 0.05f, 0.4f, 0.08f, 0.3f, 0.7f, 0.3f, 0.09f, 0.3f, 0.85f, 0.35f, 0.0f, 0.03f) },
  { "BREATHY FLUTE", RB(R_LEAD) | RB_DESIGN, AN(3, 3, 12.05f, 3.0f, 0.1f, 0.28f, 2600.0f, 0.1f, 0.6f, 0.06f, 0.2f, 0.6f, 0.2f, 0.07f, 0.3f, 0.8f, 0.3f, 0.0f, 0.02f) },
  { "WOODEN FLUTE", RB(R_LEAD) | RB_DESIGN, FM(0, 1.0f, 2.0f, 1.0f, 1.0f, 1.0f, 0.12f, 0.0f, 0.0f, 2.0f, 0.8f, 1.0f, 1.0f, 0.9f, 0.3f, 1.0f, 1.0f, 0.02f, 0.06f, 0.3f, 0.3f) },
  { "OCARINA", RB(R_LEAD) | RB_DESIGN, AN(3, 2, 0.0f, 2.0f, 0.3f, 0.05f, 1800.0f, 0.0f, 0.2f, 0.04f, 0.3f, 0.8f, 0.2f, 0.05f, 0.2f, 0.9f, 0.25f, 0.0f, 0.0f) },
  { "SHAKUHACHI", RB(R_LEAD) | RB_DESIGN, AN(2, 3, 12.0f, 8.0f, 0.2f, 0.35f, 1500.0f, 0.2f, 1.2f, 0.15f, 0.5f, 0.4f, 0.3f, 0.12f, 0.6f, 0.7f, 0.4f, 0.05f, 0.06f) },
  { "CLARINET", RB(R_LEAD) | RB_DESIGN, FM(0, 1.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.28f, 0.0f, 0.0f, 2.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.6f, 1.0f, 1.0f, 0.0f, 0.04f, 0.25f, 0.4f) },
  { "WHISTLE", RB(R_LEAD) | RB_DESIGN, AN(3, 3, 0.0f, 0.0f, 0.0f, 0.06f, 5000.0f, 0.0f, 0.0f, 0.03f, 0.3f, 1.0f, 0.2f, 0.03f, 0.2f, 0.95f, 0.2f, 0.0f, 0.05f) },
  { "WIND CHOIR", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(2, 0, 7.0f, 10.0f, 0.3f, 0.4f, 1200.0f, 0.3f, 0.8f, 1.5f, 2.0f, 0.5f, 2.5f, 1.5f, 1.0f, 0.9f, 3.0f, 0.0f, 0.0f) },
  /* 80S */
  { "JUNO PAD", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 1, 0.0f, 10.0f, 0.5f, 0.03f, 1700.0f, 0.15f, 1.0f, 0.3f, 1.5f, 0.5f, 1.0f, 0.4f, 1.0f, 0.85f, 1.2f, 0.0f, 0.0f) },
  { "JUMP BRASS", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.0f, 8.0f, 0.5f, 0.0f, 1200.0f, 0.2f, 2.0f, 0.03f, 0.4f, 0.4f, 0.3f, 0.02f, 0.3f, 0.85f, 0.3f, 0.15f, 0.0f) },
  { "DX ELECTRIC", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, FM(1, 1.0f, 14.0f, 1.0f, 1.0f, 1.0f, 0.35f, 0.9f, 0.4f, 2.0f, 0.3f, 2.5f, 1.2f, 0.2f, 0.0f, 0.3f, 0.2f, 0.0f, 0.005f, 0.7f, 0.7f) },
  { "SYNTHPOP STAB", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(0, 1, 12.0f, 6.0f, 0.4f, 0.0f, 900.0f, 0.25f, 3.0f, 0.005f, 0.25f, 0.1f, 0.2f, 0.005f, 0.4f, 0.3f, 0.3f, 0.1f, 0.0f) },
  { "MIAMI LEAD", RB(R_LEAD) | RB_DESIGN, AN(0, 1, 12.0f, 9.0f, 0.5f, 0.0f, 2400.0f, 0.15f, 1.0f, 0.01f, 0.5f, 0.5f, 0.4f, 0.01f, 0.5f, 0.85f, 0.5f, 0.1f, 0.06f) },
  { "POLY SIX", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.0f, 12.0f, 0.5f, 0.0f, 2000.0f, 0.1f, 0.8f, 0.05f, 1.0f, 0.5f, 0.8f, 0.05f, 1.0f, 0.85f, 1.0f, 0.0f, 0.0f) },
  { "FM MARIMBA", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, FM(1, 1.0f, 4.0f, 1.0f, 10.0f, 1.0f, 0.4f, 0.6f, 0.2f, 0.5f, 0.15f, 0.4f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.002f, 0.4f, 0.5f) },
  { "NEON BASS", RB(R_BASS) | RB_DESIGN, AN(0, 1, -12.0f, 6.0f, 0.5f, 0.0f, 700.0f, 0.3f, 2.5f, 0.005f, 0.25f, 0.2f, 0.2f, 0.005f, 0.3f, 0.8f, 0.2f, 0.2f, 0.0f) },
  { "SYNTHWAVE ARP", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(1, 0, 12.0f, 7.0f, 0.4f, 0.0f, 1100.0f, 0.3f, 2.5f, 0.003f, 0.18f, 0.1f, 0.15f, 0.003f, 0.3f, 0.2f, 0.25f, 0.1f, 0.0f) },
  { "VHS STRINGS", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.0f, 18.0f, 0.6f, 0.04f, 1300.0f, 0.05f, 0.5f, 0.6f, 1.5f, 0.6f, 1.5f, 0.7f, 1.0f, 0.85f, 1.8f, 0.05f, 0.0f) },
  { "ORCH HIT", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, FM(2, 1.0f, 1.5f, 2.0f, 3.0f, 1.0f, 0.6f, 0.5f, 0.4f, 0.4f, 0.3f, 0.25f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f, 0.002f, 0.4f, 0.8f) },
  { "SAW SYNC LEAD", RB(R_LEAD) | RB_DESIGN, AN(0, 0, 19.0f, 3.0f, 0.6f, 0.0f, 3000.0f, 0.35f, 2.0f, 0.01f, 0.6f, 0.3f, 0.4f, 0.01f, 0.4f, 0.9f, 0.4f, 0.3f, 0.04f) },
  /* SUPERSAW */
  { "HARDCORE SAW", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 0.0f, 50.0f, 0.7f, 0.02f, 6000.0f, 0.1f, 0.5f, 0.005f, 0.4f, 0.7f, 0.3f, 0.005f, 0.4f, 0.95f, 0.3f, 0.6f, 0.0f) },
  { "TRANCE ANTHEM", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 12.0f, 40.0f, 0.6f, 0.0f, 4500.0f, 0.15f, 1.0f, 0.01f, 0.8f, 0.6f, 0.5f, 0.01f, 0.6f, 0.9f, 0.6f, 0.3f, 0.0f) },
  { "HOOVER", RB(R_LEAD) | RB_DESIGN, AN(0, 1, -12.0f, 45.0f, 0.6f, 0.0f, 2200.0f, 0.25f, 2.0f, 0.02f, 0.6f, 0.4f, 0.3f, 0.01f, 0.5f, 0.9f, 0.4f, 0.5f, 0.15f) },
  { "RAVE STAB", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(0, 0, 7.0f, 35.0f, 0.6f, 0.0f, 2000.0f, 0.3f, 3.0f, 0.003f, 0.25f, 0.1f, 0.2f, 0.003f, 0.3f, 0.2f, 0.3f, 0.5f, 0.0f) },
  { "SUPERSAW LEAD", RB(R_LEAD) | RB_DESIGN, AN(0, 0, 0.0f, 30.0f, 0.6f, 0.0f, 5000.0f, 0.15f, 0.8f, 0.01f, 0.5f, 0.6f, 0.4f, 0.01f, 0.4f, 0.9f, 0.5f, 0.3f, 0.03f) },
  { "EUPHORIA", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, 7.0f, 38.0f, 0.55f, 0.03f, 3500.0f, 0.1f, 1.0f, 0.5f, 1.5f, 0.6f, 1.5f, 0.6f, 1.0f, 0.9f, 2.0f, 0.2f, 0.0f) },
  { "GABBER LEAD", RB(R_LEAD) | RB_DESIGN, AN(0, 1, 0.0f, 50.0f, 0.7f, 0.0f, 3000.0f, 0.5f, 2.5f, 0.002f, 0.3f, 0.5f, 0.2f, 0.002f, 0.3f, 0.95f, 0.2f, 1.0f, 0.0f) },
  { "FESTIVAL PLUCK", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(0, 0, 12.0f, 35.0f, 0.6f, 0.0f, 1500.0f, 0.3f, 3.5f, 0.002f, 0.22f, 0.0f, 0.2f, 0.002f, 0.35f, 0.0f, 0.35f, 0.3f, 0.0f) },
  /* BASS */
  { "PURE SUB", RB(R_BASS) | RB_DESIGN, AN(3, 3, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 0.0f, 0.0f, 0.01f, 0.3f, 1.0f, 0.2f, 0.005f, 0.3f, 1.0f, 0.15f, 0.1f, 0.0f) },
  { "ACID LINE", RB(R_BASS) | RB_DESIGN, AN(0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 500.0f, 0.75f, 3.0f, 0.002f, 0.25f, 0.1f, 0.15f, 0.002f, 0.3f, 0.8f, 0.15f, 0.4f, 0.06f) },
  { "REESE", RB(R_BASS) | RB_DESIGN, AN(0, 0, 0.0f, 28.0f, 0.5f, 0.0f, 900.0f, 0.15f, 0.5f, 0.01f, 0.5f, 0.8f, 0.3f, 0.005f, 0.4f, 0.95f, 0.3f, 0.4f, 0.0f) },
  { "MOOG ROUND", RB(R_BASS) | RB_DESIGN, AN(0, 1, -12.0f, 4.0f, 0.5f, 0.0f, 450.0f, 0.25f, 2.0f, 0.005f, 0.3f, 0.25f, 0.2f, 0.003f, 0.4f, 0.85f, 0.2f, 0.2f, 0.03f) },
  { "FM SLAP", RB(R_BASS) | RB_DESIGN, FM(0, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.3f, 0.0f, 0.8f, 0.15f, 0.1f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f, 0.1f, 0.002f, 0.2f, 0.8f) },
  { "DUB WOBBLE", RB(R_BASS) | RB_DESIGN, AN(1, 3, -12.0f, 8.0f, 0.5f, 0.0f, 350.0f, 0.5f, 3.0f, 0.15f, 0.35f, 0.3f, 0.3f, 0.01f, 0.4f, 0.9f, 0.3f, 0.3f, 0.0f) },
  { "SQUARE PUNCH", RB(R_BASS) | RB_DESIGN, AN(1, 1, -12.0f, 3.0f, 0.4f, 0.0f, 800.0f, 0.3f, 2.0f, 0.003f, 0.2f, 0.2f, 0.15f, 0.002f, 0.3f, 0.7f, 0.15f, 0.3f, 0.0f) },
  { "DIRTY SAW BASS", RB(R_BASS) | RB_DESIGN, AN(0, 0, -12.0f, 10.0f, 0.5f, 0.03f, 1200.0f, 0.4f, 1.5f, 0.005f, 0.3f, 0.5f, 0.2f, 0.002f, 0.3f, 0.9f, 0.2f, 0.8f, 0.0f) },
  { "DEEP FM", RB(R_BASS) | RB_DESIGN, FM(2, 1.0f, 2.0f, 1.0f, 0.5f, 1.0f, 0.35f, 0.2f, 0.2f, 1.0f, 0.4f, 1.0f, 1.0f, 0.8f, 0.1f, 0.5f, 0.5f, 0.05f, 0.003f, 0.25f, 0.4f) },
  { "GLIDE BASS", RB(R_BASS) | RB_DESIGN, AN(0, 3, -12.0f, 3.0f, 0.4f, 0.0f, 650.0f, 0.35f, 1.5f, 0.005f, 0.4f, 0.4f, 0.2f, 0.003f, 0.4f, 0.9f, 0.2f, 0.2f, 0.12f) },
  { "TECHNO RUMBLE", RB(R_BASS) | RB_DESIGN, AN(3, 0, 0.0f, 15.0f, 0.3f, 0.05f, 300.0f, 0.3f, 1.2f, 0.01f, 0.6f, 0.3f, 0.4f, 0.01f, 0.8f, 0.6f, 0.5f, 0.6f, 0.0f) },
  { "PLUCKY BASS", RB(R_BASS) | RB_DESIGN, AN(2, 0, 0.0f, 2.0f, 0.3f, 0.0f, 900.0f, 0.3f, 2.5f, 0.002f, 0.15f, 0.0f, 0.15f, 0.002f, 0.35f, 0.3f, 0.2f, 0.15f, 0.0f) },
  /* KEYS & PLUCKS */
  { "GOSPEL ORGAN", RB(R_CHORDS) | RB(R_PLUCK) | RB_LESLIE | RB_DESIGN, FM(3, 1.0f, 0.5f, 2.0f, 6.0f, 1.0f, 0.8f, 0.6f, 0.25f, 3.0f, 3.0f, 3.0f, 0.02f, 1.0f, 1.0f, 1.0f, 0.0f, 0.1f, 0.003f, 0.08f, 0.0f) },
  { "TINE PIANO", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, FM(1, 1.0f, 1.0f, 1.0f, 7.0f, 1.0f, 0.2f, 0.8f, 0.25f, 2.5f, 0.6f, 3.0f, 1.0f, 0.2f, 0.0f, 0.3f, 0.0f, 0.0f, 0.002f, 0.6f, 0.6f) },
  { "CLAVINET", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, FM(0, 1.0f, 3.0f, 1.0f, 5.0f, 1.0f, 0.5f, 0.3f, 0.2f, 0.6f, 0.2f, 0.3f, 0.2f, 0.3f, 0.0f, 0.0f, 0.0f, 0.2f, 0.002f, 0.15f, 0.8f) },
  { "HARPSI", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(0, 1, 12.0f, 4.0f, 0.5f, 0.0f, 3000.0f, 0.2f, 1.0f, 0.001f, 0.5f, 0.1f, 0.4f, 0.001f, 1.0f, 0.0f, 0.5f, 0.0f, 0.0f) },
  { "KOTO PLUCK", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(2, 0, 12.0f, 0.0f, 0.3f, 0.03f, 2000.0f, 0.3f, 2.0f, 0.001f, 0.25f, 0.0f, 0.3f, 0.001f, 0.8f, 0.0f, 0.6f, 0.0f, 0.0f) },
  { "KALIMBA FM", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, FM(1, 1.0f, 3.5f, 1.0f, 7.0f, 1.0f, 0.3f, 0.6f, 0.1f, 1.2f, 0.2f, 0.8f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.001f, 0.5f, 0.6f) },
  { "NYLON PLUCK", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(2, 3, 12.0f, 0.0f, 0.4f, 0.02f, 1800.0f, 0.15f, 1.5f, 0.001f, 0.3f, 0.0f, 0.3f, 0.001f, 1.2f, 0.0f, 0.8f, 0.0f, 0.0f) },
  { "ORGAN BARS", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(3, 3, 12.0f, 2.0f, 0.6f, 0.0f, 6000.0f, 0.0f, 0.0f, 0.01f, 0.1f, 1.0f, 0.1f, 0.005f, 0.1f, 1.0f, 0.1f, 0.1f, 0.0f) },
  { "FM VIBES", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, FM(1, 1.0f, 4.0f, 1.0f, 3.0f, 1.0f, 0.2f, 0.5f, 0.1f, 2.5f, 0.3f, 1.5f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.002f, 1.2f, 0.4f) },
  { "STACCATO STRINGS", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(0, 0, 0.0f, 12.0f, 0.5f, 0.0f, 1800.0f, 0.1f, 1.0f, 0.01f, 0.2f, 0.0f, 0.2f, 0.01f, 0.25f, 0.0f, 0.25f, 0.0f, 0.0f) },
  { "MUSIC BOX", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(3, 2, 24.0f, 0.0f, 0.3f, 0.0f, 5000.0f, 0.0f, 0.0f, 0.001f, 1.0f, 0.0f, 0.8f, 0.001f, 1.5f, 0.0f, 1.0f, 0.0f, 0.0f) },
  /* LEADS */
  { "CHIPTUNE", RB(R_LEAD) | RB_DESIGN, AN(1, 1, 12.0f, 0.0f, 0.2f, 0.0f, 9000.0f, 0.0f, 0.0f, 0.001f, 0.1f, 1.0f, 0.05f, 0.001f, 0.1f, 0.9f, 0.05f, 0.0f, 0.0f) },
  { "SCREAMER", RB(R_LEAD) | RB_DESIGN, AN(0, 1, 7.0f, 15.0f, 0.5f, 0.0f, 2800.0f, 0.55f, 1.5f, 0.01f, 0.5f, 0.5f, 0.3f, 0.005f, 0.4f, 0.95f, 0.3f, 0.9f, 0.05f) },
  { "MONO SAW GLIDE", RB(R_LEAD) | RB_DESIGN, AN(0, 0, 0.0f, 5.0f, 0.4f, 0.0f, 2000.0f, 0.3f, 1.5f, 0.01f, 0.4f, 0.5f, 0.3f, 0.005f, 0.4f, 0.9f, 0.3f, 0.2f, 0.18f) },
  { "FM SOLO", RB(R_LEAD) | RB_DESIGN, FM(0, 1.0f, 2.0f, 1.0f, 3.0f, 1.0f, 0.3f, 0.25f, 0.15f, 2.0f, 1.0f, 0.6f, 0.5f, 0.8f, 0.5f, 0.4f, 0.3f, 0.2f, 0.02f, 0.4f, 0.7f) },
  { "SQUARE WAIL", RB(R_LEAD) | RB_DESIGN, AN(1, 1, 12.1f, 10.0f, 0.4f, 0.0f, 2200.0f, 0.3f, 1.0f, 0.05f, 0.6f, 0.5f, 0.4f, 0.04f, 0.4f, 0.9f, 0.4f, 0.3f, 0.1f) },
  { "BRIGHT SYNC", RB(R_LEAD) | RB_DESIGN, AN(0, 0, 24.0f, 2.0f, 0.7f, 0.0f, 4000.0f, 0.4f, 2.5f, 0.005f, 0.4f, 0.3f, 0.3f, 0.003f, 0.3f, 0.9f, 0.3f, 0.4f, 0.03f) },
  { "FUNK LEAD", RB(R_LEAD) | RB_DESIGN, AN(1, 0, 0.0f, 6.0f, 0.5f, 0.0f, 1500.0f, 0.5f, 2.5f, 0.003f, 0.25f, 0.2f, 0.2f, 0.002f, 0.3f, 0.8f, 0.2f, 0.3f, 0.04f) },
  { "SINE WHISTLE", RB(R_LEAD) | RB_DESIGN, AN(3, 3, 12.0f, 4.0f, 0.2f, 0.0f, 4000.0f, 0.0f, 0.0f, 0.03f, 0.4f, 0.9f, 0.3f, 0.03f, 0.3f, 0.9f, 0.4f, 0.0f, 0.12f) },
  { "BRASS LEAD", RB(R_LEAD) | RB_DESIGN, FM(0, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.4f, 0.2f, 0.1f, 2.0f, 0.8f, 0.5f, 0.5f, 0.9f, 0.6f, 0.4f, 0.4f, 0.3f, 0.05f, 0.25f, 0.6f) },
  { "DISTORTED LEAD", RB(R_LEAD) | RB_DESIGN, AN(0, 1, 0.0f, 12.0f, 0.6f, 0.02f, 3500.0f, 0.35f, 1.0f, 0.005f, 0.5f, 0.6f, 0.3f, 0.003f, 0.4f, 0.95f, 0.3f, 1.0f, 0.0f) },
  /* DARK */
  { "BLACK VELVET", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(0, 0, -12.0f, 16.0f, 0.6f, 0.04f, 380.0f, 0.3f, 0.8f, 1.2f, 2.5f, 0.4f, 3.0f, 1.0f, 2.0f, 0.85f, 3.5f, 0.2f, 0.0f) },
  { "UNDERWORLD", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(0, 1, -24.0f, 20.0f, 0.5f, 0.1f, 250.0f, 0.4f, 1.0f, 2.0f, 3.0f, 0.5f, 4.0f, 2.0f, 2.0f, 0.9f, 5.0f, 0.5f, 0.0f) },
  { "IRON DRONE", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, FM(3, 1.0f, 1.41f, 2.83f, 0.5f, 1.0f, 0.4f, 0.3f, 0.6f, 4.0f, 3.0f, 3.0f, 4.0f, 0.8f, 0.6f, 0.5f, 0.7f, 0.35f, 1.5f, 3.0f, 0.3f) },
  { "COLD STEEL", RB(R_PAD) | RB(R_CHORDS) | RB_DESIGN, AN(1, 0, 6.0f, 22.0f, 0.5f, 0.06f, 700.0f, 0.5f, 1.5f, 0.8f, 2.0f, 0.3f, 2.0f, 0.6f, 1.5f, 0.8f, 2.5f, 0.4f, 0.0f) },
  { "ABYSS", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(3, 0, -12.0f, 25.0f, 0.4f, 0.12f, 200.0f, 0.2f, 2.0f, 3.0f, 4.0f, 0.2f, 4.0f, 3.0f, 2.0f, 0.9f, 6.0f, 0.6f, 0.0f) },
  { "NIGHT CRAWLER", RB(R_BASS) | RB_DESIGN, AN(0, 1, -12.0f, 18.0f, 0.5f, 0.0f, 400.0f, 0.6f, 2.0f, 0.05f, 0.8f, 0.2f, 0.5f, 0.02f, 0.6f, 0.85f, 0.5f, 0.7f, 0.08f) },
  { "SHADOW KEYS", RB(R_CHORDS) | RB(R_PLUCK) | RB_DESIGN, AN(2, 1, -5.0f, 8.0f, 0.4f, 0.05f, 700.0f, 0.4f, 1.5f, 0.01f, 0.6f, 0.1f, 0.8f, 0.01f, 1.2f, 0.3f, 1.2f, 0.3f, 0.0f) },
  /* SPOOKY */
  { "THEREMIN", RB(R_LEAD) | RB_DESIGN, AN(3, 3, 0.05f, 6.0f, 0.3f, 0.0f, 3000.0f, 0.0f, 0.0f, 0.2f, 0.4f, 1.0f, 0.6f, 0.25f, 0.4f, 0.95f, 0.8f, 0.0f, 0.35f) },
  { "HAUNTED CHOIR", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(2, 2, 7.03f, 24.0f, 0.5f, 0.3f, 1100.0f, 0.4f, 0.6f, 2.0f, 2.0f, 0.7f, 3.0f, 2.0f, 1.0f, 0.9f, 4.0f, 0.0f, 0.0f) },
  { "GHOST GLASS", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, FM(1, 1.0f, 2.76f, 1.0f, 5.4f, 1.0f, 0.3f, 0.5f, 0.25f, 3.0f, 2.0f, 2.0f, 1.5f, 0.7f, 0.4f, 0.6f, 0.3f, 0.1f, 2.0f, 4.0f, 0.2f) },
  { "CREAKING DOOR", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(0, 1, -17.0f, 50.0f, 0.5f, 0.4f, 600.0f, 0.85f, 2.5f, 1.5f, 1.0f, 0.3f, 1.5f, 1.0f, 0.5f, 0.8f, 2.0f, 0.6f, 0.5f) },
  { "MUSIC BOX DREAD", RB(R_PLUCK) | RB(R_LEAD) | RB_DESIGN, AN(3, 2, 23.0f, 30.0f, 0.4f, 0.0f, 2500.0f, 0.1f, 0.5f, 0.001f, 1.0f, 0.0f, 0.8f, 0.001f, 1.5f, 0.0f, 1.2f, 0.0f, 0.0f) },
  { "WHISPERS", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(3, 3, 0.0f, 0.0f, 0.0f, 0.9f, 1500.0f, 0.6f, 1.5f, 1.0f, 1.5f, 0.4f, 2.0f, 1.2f, 1.0f, 0.8f, 2.5f, 0.0f, 0.0f) },
  /* ALIEN */
  { "MOTHERSHIP", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, FM(0, 1.0f, 1.41f, 3.53f, 7.11f, 1.0f, 0.5f, 0.6f, 0.7f, 5.0f, 4.0f, 3.0f, 5.0f, 0.9f, 0.7f, 0.6f, 0.8f, 0.6f, 1.0f, 3.0f, 0.4f) },
  { "RING MOD", RB(R_LEAD) | RB_DESIGN, FM(3, 1.0f, 2.37f, 3.7f, 1.73f, 1.0f, 0.7f, 0.6f, 0.6f, 2.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.6f, 0.6f, 0.6f, 0.3f, 0.01f, 0.3f, 0.5f) },
  { "LASER", RB(R_LEAD) | RB_DESIGN, AN(1, 0, 31.0f, 50.0f, 0.5f, 0.0f, 9000.0f, 0.8f, -0.0f, 0.001f, 0.15f, 0.0f, 0.1f, 0.001f, 0.3f, 0.5f, 0.2f, 0.5f, 0.4f) },
  { "CRYSTAL CAVE", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, FM(1, 1.0f, 5.19f, 1.0f, 9.42f, 1.0f, 0.4f, 0.7f, 0.3f, 4.0f, 0.6f, 2.5f, 0.4f, 0.4f, 0.0f, 0.3f, 0.0f, 0.2f, 0.5f, 4.0f, 0.3f) },
  { "SIGNAL FROM MARS", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(1, 3, 19.0f, 50.0f, 0.5f, 0.25f, 1800.0f, 0.8f, 3.0f, 0.6f, 1.0f, 0.2f, 1.5f, 0.6f, 0.5f, 0.8f, 2.5f, 0.7f, 0.6f) },
  { "INSECT SWARM", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, FM(0, 1.0f, 7.13f, 11.3f, 13.7f, 1.0f, 0.6f, 0.5f, 0.5f, 3.0f, 3.0f, 3.0f, 3.0f, 0.9f, 0.8f, 0.8f, 0.8f, 0.8f, 0.6f, 1.5f, 0.2f) },
  { "WARP DRIVE", RB(R_TEXTURE) | RB(R_PAD) | RB_DESIGN, AN(0, 0, -24.0f, 50.0f, 0.6f, 0.3f, 300.0f, 0.7f, 6.0f, 3.0f, 1.0f, 0.6f, 3.0f, 2.0f, 1.0f, 0.9f, 4.0f, 0.8f, 0.0f) },
};
#define N_DSN (int)(sizeof DSN / sizeof DSN[0])
/* the groups: their names and where each begins */
static const char *const DSN_GROUP[] = { "SOOTHING", "SMOOTH", "WIND & FLUTE", "80S", "SUPERSAW", "BASS", "KEYS & PLUCKS", "LEADS", "DARK", "SPOOKY", "ALIEN" };
static const uint8_t DSN_AT[] = { 0, 10, 20, 28, 40, 48, 60, 71, 81, 88, 94 };
#define N_DSN_GROUP (int)(sizeof DSN_AT / sizeof DSN_AT[0])

#endif
