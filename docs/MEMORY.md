# Overfall in memory

![Overfall's memory map](memory.svg)

## The whole machine

The VIBE FM is a quad-core ARM Cortex-A53 with 1 GB of RAM, running Linux.[^device] Linux, the VIBE's
own host and the firmware share it; the host compiles the firmware to native ARM code ahead of time (WAMR AOT).

A firmware is a WebAssembly module, and the SDK's build gives it 64 MB at most (`--max-memory=67108864`).[^limit] WebAssembly itself could go to 4 GB, and the SDK documents no reason for 64; it is the SDK's
choice, and Overfall follows the SDK: a firmware built any other way is not one the VIBE, the plugin and the hub are
known to take. So 64 MB is the wall Overfall works against, not the 1 GB.

## How Overfall uses its 64 MB

Overfall allocates nothing while it runs. Every buffer is a static array, sized when it is built, so what the build lays
out is all it will ever use: no allocation can fail in the middle of a song, and nothing fragments over a long set. The
price is that every feature's room is taken whether it is used or not.

The table is measured from the build (`llvm-nm` on the objects), not estimated:

<!-- MEMMAP -->
| Part | Size | Share | What it holds |
|---|---:|---:|---|
| Audio takes | 17.58 MB | 27.5 % | three takes of up to 64 s each (CATCH kept as audio, the input recorded) |
| Samples | 16.02 MB | 25.0 % | the pool for the pack, your own samples and RESAMPLE's results (16 MB) |
| Recording | 9.39 MB | 14.7 % | CATCH and REC's working buffer, RESAMPLE, GRAB, the pitch analysis |
| Export | 6.07 MB | 9.5 % | song files, WAV and stems: the rings and the import buffer |
| UNDO | 2.74 MB | 4.3 % | 24 steps of the session, 40 patterns' room |
| Screens | 2.40 MB | 3.8 % | the device's 480 x 320, the stage's 1280 x 720, the fonts |
| Effects | 2.27 MB | 3.5 % | delay, reverb, ENERGY, DROP / FILL's ring |
| Pedalboards | 3.65 MB | 5.7 % | LIVE 1, LIVE 2 and eleven tracks' boards (pitch shifters, springs, vocoders), three DELAYs |
| Session and patterns | 0.95 MB | 1.5 % | the session, 16 patterns, saving and loading, the demo |
| Sound engines | 0.77 MB | 1.2 % | voices, the physical models, wavetables, the presets and kits |
| Everything else | 0.66 MB | 1.0 % | tables, state, small buffers, the Christmas jingle |
| Stack | 0.25 MB | 0.4 % | the C stack (fixed by the build) |
| **Used** | **62.74 MB** | **98.0 %** | |
| **Free** | **1.26 MB** | **2.0 %** | room for what comes |
<!-- /MEMMAP -->

## Reading it

**Audio is most of it.** Takes, samples and recording are 43 MB together, two thirds of the whole. Sound at 48 kHz costs
96 KB a second in 16 bits: a 64-second take is 6 MB, and there are three of them. The synth engines, the sequencer and the
whole session, the parts that make Overfall what it is, fit in under 2 MB.

**The big three are the levers.** If a feature ever needs room, it comes from here, not from shaving tables:

- one take slot fewer frees 5.9 MB;
- a 12 MB sample pool instead of 16 frees 4 MB;
- the longest take (`REC_MAX`, 64 s) sizes the takes, recording's working buffer and the export's import buffer at
  once: 32 s instead of 64 would free about 14 MB in all.

Each is a trade the player hears: fewer takes, fewer samples, shorter recordings.

**UNDO is cheap for what it does.** 24 full steps back cost 2.7 MB because a step keeps only the session (about 43 KB) and
shares the patterns' copies from one pool of 40, instead of copying all 16 patterns every step.

**The pedalboards are fixed.** Thirteen boards (LIVE 1, LIVE 2, eleven tracks) at about 220 KB each (SPRING's tank
included). Heavy pedals (VOCODER, HARMONY) are limited to two in the session for the CPU, not the memory: their room is
already there. DELAY is the other way round: cheap to run, but 1.36 s of stereo echo is 256 KB, so there are three
buffers in the session (LIVE's boards first, then the tracks), not one per board – a fourth DELAY plays dry.

**The free 1.3 MB** is the margin for what is still to come and for the SDK growing between versions. A new feature that
needs a buffer should be measured against it before it is written, not after.

## Keeping this up to date

After a build:

```sh
sh tools/build.sh && python3 tools/memmap.py
```

`tools/memmap.py` reads the objects of the build, groups the buffers, redraws `docs/memory.svg` and rewrites the table
above between its markers. A new big buffer lands in "Everything else" until it is named in the script's `GROUPS`; if that
row grows past half a megabyte, something new deserves its own row.

## Sources

[^device]: VIBE FM SDK, `README.md` line 431, the hardware table's "Brain" row: "a quad-core ARM Cortex-A53 (1.5 GHz,
1 GB RAM) running Linux". [https://github.com/Vibe-FM-SDK/vibe-fm-sdk/blob/2ac234088ee5e2da4503f380f3a167d253cc75d4/README.md#L431](https://github.com/Vibe-FM-SDK/vibe-fm-sdk/blob/2ac234088ee5e2da4503f380f3a167d253cc75d4/README.md#L431) (SDK commit 2ac2340, 13 Nov 2026).

[^limit]: VIBE FM SDK, `tools/build.sh` line 27, the link step: `--shared-memory --max-memory=67108864 -z stack-size=262144`.
[https://github.com/Vibe-FM-SDK/vibe-fm-sdk/blob/2ac234088ee5e2da4503f380f3a167d253cc75d4/tools/build.sh#L27](https://github.com/Vibe-FM-SDK/vibe-fm-sdk/blob/2ac234088ee5e2da4503f380f3a167d253cc75d4/tools/build.sh#L27) (same commit).

The table's sizes: `llvm-nm -S` on the objects of Overfall's own build, by `tools/memmap.py`.
