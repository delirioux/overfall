# Overfall

![Overfall](docs/logo/header.png)

**A live mixing groovebox for VIBE FM, churned where the currents meet.**

## [▶ Try Overfall in your browser](https://play.thefirmwarehub.com/?fw=overfall-vibe)

Nothing to install. More on [its page on The Firmware Hub](https://thefirmwarehub.com/firmware/overfall/).

> **Overfall works now that it is v1, however the workflow may change drastically in future updates.**

<p align="center"><img src="docs/img/overfall.gif" alt="Overfall: MENU, THE START PAGE, a SCI-FI groove made step by step"></p>

**[From an empty groove to the drop, in a minute](docs/video/overfall-minute.mp4)** (1:16, with sound; the video on the hub card)

One take, no cuts: drums, bass, an arpeggio, chords and a lead at 124 BPM, each a part of its own that fits the chords, then
the build-up and the drop on LIVE.

**The screen, step by step** (75 s, with sound)

https://github.com/user-attachments/assets/b486baa8-5148-46ee-a1ba-013023b6e374

**Overfall on a VIBE FM** (75 s, with sound)

https://github.com/user-attachments/assets/214e9f44-7462-441f-acf4-d85fa08d417d

**From an empty groove to this** (4:53, with sound)

https://github.com/user-attachments/assets/12129985-8956-4113-8f05-0a1591a9c5a3

One take, no cuts, every sound made by Overfall: from an empty groove to a synthwave band of five – drums, bass, chords, an
arpeggio and a lead – with the keys to press on the screen at every step, so you can follow along. On the way: picking
sounds, filter sweeps, chorus, delay and drive pedals and the trance gate. Then live: fills, drops, stutters, a sweep, the
build-up and the drop. The groove itself is [in songs/](songs/OVERFALL_FROM_EMPTY.overfall), to load and play with.

**How hard can it go?** (1:59, with sound – mind your volume)

https://github.com/user-attachments/assets/a94d1912-5fc8-403e-a0ae-85c4b4d8e6c4

The dark side of the same box: 180 BPM in F# Phrygian, one take, no cuts. A techno kick driven through a fuzz until it is a
wall, a growling bass with a screaming filter, gated saw stabs and a hard sync lead, then a build-up and no mercy: stutters,
drops and a dead stop. With the keys to press on the screen here too. (The picture shakes and tears, without strobing.)

**A long way from home** (3:48, with sound – best in the dark)

https://github.com/user-attachments/assets/c3c7a41d-4800-4fe3-b9ec-ad4a3cf11361

And the quiet side: science fiction at 60 BPM in D minor, one take, no cuts, eleven tracks. A cold drone and a sub bass, dark
glass pads, slow brass with the filter opening up, worn tape strings, far-off signals, an organ and a lonely gliding lead, then
rain, thunder and bells, until the master lets it all go. Behind it a flight past planets, nebulae, a galaxy and a black hole.

An overfall is the rough water where two currents run into each other. In Overfall the two currents are a band the
machine generates and you: on the keys and pads, and through the audio input – sing or play a part and it becomes notes,
an audio track you can reshape, or the seed the band builds on. The design is in
[docs/DESIGN.md](docs/DESIGN.md).

Overfall is a native VIBE FM firmware: one `.wasm` that runs in the VIBE FM Playground in the browser, as a plugin in
your DAW through VIBE FM VST, and on the VIBE FM hardware. Built with the VIBE FM SDK.

## Status

Released, and entered in the VIBE Box Challenge (submissions close 27 December 2026, 23:59 CET).

- **A band that writes itself:** up to 16 tracks, GENERATE and EVOLVE, a lead that moves on phrase by phrase, patterns chained into a groove
- **You in it:** CATCH turns a phrase you sing or play into notes, chords or an audio track; LIVE with sixteen pedals (vocoder, harmoniser, a guitar amp and more) and a tuner
- **Sound engines:** analog, FM, drums, PHYS, WAVE, GRAIN, REELTAPE and samples
- **Sounds:** the built-in ones plus 222 made ones, two LFOs and an arpeggiator (twelve modes, from UP to STRUM) per track, and the Overfall Pack (piano, brass, strings, winds, drum kits)
- **Drums:** synthesised kits, from 909 and 808 to SESSION DRUMS, JAZZ BRUSHES and METAL KIT
- **Styles:** over twenty, from house and trance to jazz, bossa nova, nu-metal, trap, melodic EDM, an epic film score and sci-fi
- **Beyond 4/4:** 3/4, 6/8, 12/8, 5/4, 7/8 and odd groupings (5/8 as 2+3 or 3+2, 8/8 as 3+3+2 or 3+2+3, 7/8 three ways), triplet and quintuplet grids
- **Siren Space:** every track a place around you, on speakers and headphones
- **The mix:** a stereo hall reverb, a tempo delay, PUMP as a sidechain, a glue compressor and a limiter on the master
- **Samples:** loops, slices, hits, kits and grain clouds from your media
- **A start page:** a new groove, generated, step by step, or the demo (nearly seven minutes)
- **The Overfall Song:** the firmware's own song, 3:25 – the demo's opening grown into a whole song (LOAD A GROOVE)
- **Undo / redo:** 24 steps, while the band plays on
- **Grooves kept by name**, back at power-on; **EXPORT** a studio WAV, **IMPORT** a WAV as a track or an `.overfall` groove file
- **Connections:** MIDI in and out, MIDI learn, clock, CV and gate, a pedal, headphones; the tracks' mix automatable in your DAW and on a mixer controller
- **Made for the VIBE FM Mk1:** everything on the controls it has – no ◀ MENU ▶ or ENTER needed (a controller that has them still works)
- **Looks:** eleven themes, and a HOLIDAY mode: New Year (Auld Lang Syne, fireworks, a countdown on the build-up) or
  Christmas (Jingle Bells)

Every feature, a few lines each: [docs/MANUAL.md](docs/MANUAL.md). The quick how-to: the cheat sheet.
Where each button takes you, on one page: the
[Overfall button map basic](docs/button-map-basic.png).

## What of the VIBE it uses

All seven things the FM-1 can't do:

- **Audio inputs:** INPUT tracks (an input as a track through up to ten pedals, two at most), CATCH (a phrase sung or played becomes notes, chords
  or an audio track), FOLLOW, GRAB and RESAMPLE.
- **The 480 x 320 screen:** the tracks, the tabs, TIMELINE, Siren Space – and touch: tap a track, a page, a list row;
  and a 1280 x 720 stage in the plugin and the browser.
- **Encoders A and B:** A picks the track, B its sound; with SHIFT the tempo and the swing.
- **Pads:** the track's notes, mutes and solos (on GROOVE), patterns (SHIFT + a pad saves one, coloured by tempo), LIVE
  (fills, build-ups, drum parts out, drops, repeats, fades).
- **Four knobs:** every tab is a set of four.
- **CV:** CV and gate out per track, clock in and out.
- **DAW song position:** in the plugin Overfall follows the host's tempo and position, bar for bar.
- **Extra memory:** 16 MB of samples, audio takes and 16 tracks of 16 bars each.

The road from here is in [docs/ROADMAP.md](docs/ROADMAP.md); the controls at a glance in
[overfall/cheatsheet.html](overfall/cheatsheet.html) (the emulator shows it under **Cheat sheet**); where its 64 MB go in
[docs/MEMORY.md](docs/MEMORY.md); the test plan to 1.0 in [docs/TESTPLAN.md](docs/TESTPLAN.md).

## Try it

In your browser, nothing to install: [the Playground on The Firmware Hub](https://play.thefirmwarehub.com/?fw=overfall-vibe).

On your own computer, with the VIBE FM SDK's emulator in your browser:

- **Windows:** double-click `Try-Overfall.cmd` (needs Git for Windows and Python 3; no admin rights).
- **Linux, macOS:** run `./Try-Overfall.sh` (or double-click it, if your file manager runs scripts)

Both update the clone, build Overfall and open the emulator on it with its cheat sheet, laid out as the VIBE FM Mk1
(no ◀ MENU ▶ or ENTER keys); press the power button, then
PLAY – the band waits for it, so you can set things first.
The emulator is free to use on your own computer, but not to be hosted for others.

## Build

You need git, Node.js 22 and Zig 0.13.0 (`zig` on the PATH, or `pip install ziglang==0.13.0`).

```sh
sh tools/build.sh
```

This fetches the VIBE FM SDK at the commit in `tools/sdk.rev` into `.sdk/`, builds `build/overfall.wasm` and
`build/overfall.zip` and runs `vibe-check`. Drop the `.wasm` onto the device in the VIBE FM Playground, or the `.zip`
onto the VIBE FM VST window.

## Licence

Overfall is free software under the GNU General Public License, version 3 only (`GPL-3.0-only`, see [LICENSE](LICENSE)).
The VIBE FM SDK it builds with is Apache-2.0 by Sven Trogus (zvenson) and is fetched at build time, not kept here.
"VIBE FM" is a registered trademark of its owner.
