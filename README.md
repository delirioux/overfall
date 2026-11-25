# Overfall

![Overfall](docs/logo/header.png)

**A live mixing groovebox for VIBE FM, churned where the currents meet.**

![Overfall playing its demo](docs/screenshot.png)

An overfall is the rough water where two currents run into each other. In Overfall the two currents are a band the
machine generates and you: on the keys and pads, and through the audio input – sing or play a part and it becomes notes,
an audio layer you can reshape, or the seed the band builds on. Any music, no genre built in. The design is in
[docs/DESIGN.md](docs/DESIGN.md).

Overfall is a native VIBE FM firmware: one `.wasm` that runs in the VIBE FM Playground in the browser, as a plugin in
your DAW through VIBE FM VST, and on the VIBE FM hardware. Built with the VIBE FM SDK.

## Status

In development, for the VIBE Box Challenge (submissions close 18 December 2026, 23:59 CET). Version 0.5 has:

- **The band suggests, you keep:** up to 16 lanes; GENERATE writes a lane (or the whole band, new chords too), EVOLVE
  lets it keep varying; you SAVE what you like on a pad and play your pads in order as the song. 13 scales, eight feel controls per layer (HUMANIZE the eighth); engines analog, FM, drum, PHYS (modelled strings,
  bars, bells, flutes, and nature for the SFX lane: rain, a waterfall, droplets, rolling thunder), WAVE (wavetables), GRAIN, REELTAPE (tape keys) and samples.
- **Your input:** CATCH turns a sung or played phrase – your voice, an instrument, chords on a keyboard, the keys or a MIDI
  keyboard – into notes, key and chords the band follows, an audio layer or a sample; an INPUT lane (two at most) puts
  the input in the mix through ten pedals (autotune, harmoniser, vocoder among them) and FOLLOW lets the band take its
  key and chords from you.
- **Samples** from your media: loops, slices, hits, kits, multisamples, grain clouds; GRAB, RESAMPLE, tracker tricks.
- **Siren Space:** every layer a place around you, still or moving – safe on speakers as on headphones.
- **Patterns and the song:** the whole band – sounds, mix, effects, feel, space – caught on a pad, then chained into a
  song (pattern 1 twice, then pattern 3 ...) that plays as saved.
- **NEW SONG, step by step:** pick a style (house, tech house, deep house, French disco, eurodance, trance, ambient
  techno, oldskool, 80s pop, synthwave, lo-fi, Latin, jazz, chamber, drum & bass, big band, fanfare, lounge, ambient,
  cosmic synth, bossa nova), then tempo
  and key, the song form, the parts and their sounds, the beat and the bass line, the chords – built in one go, or kept
  as a template of your own.
- **Drums, all synthesised:** fourteen kits, from 909 and 808 to SESSION DRUMS, RHYTHM BOX, JAZZ BRUSHES, BIG BAND and MARCHING; a
  TYPE per kick, snare and hats; a ride and a crash; beats from four-on-the-floor to SWING, MARCH and BOSSA.
- **Easy to drive:** the GROOVE lane on top for the song (tempo, chords, form, patterns), one row of tabs per layer
  (DATA turns them, RETURN goes home), the picked layer's lane showing what it plays; the TIMELINE shows the whole
  groove slot after slot, a row per layer.
- **Beyond 4/4:** a TIME SIGNATURE per groove (4/4, 3/4, 6/8, 12/8, 5/4, 7/8) and a GRID per layer (1/8, 1/8 triplets, 1/16,
  quintuplets, 1/16 triplets, 1/32), every step its own note.
- **Christmas** (on by default, MENU > SYSTEM > CHRISTMAS turns it off): the first phrase of Jingle Bells at
  power-on, alone and slow – a celesta and its echo over chords that don't resolve, a bell and a sleigh far off –
  the CHRISTMAS look, and holly with two golden bells in the top bar that swing to the beat. Four new modelled
  instruments to play: SLEIGH BELLS, HANDBELLS, CHURCH BELL, CELESTA.
- **Looks:** ten themes (OVERFALL, DAYLIGHT, AMBER, CONTRAST, NEON, NIGHTFALL, DISCOBALL, ROMANTIC, CHRISTMAS, THEONE); the
  picked layer's lane shows what it is and what it plays; a 1280 x 720 mixer on the big screen (the stage) in the plugin
  and the browser.
- **A start page** at power-on: a new empty groove, load a groove (the demo, your grooves, song files), or compose a whole song (intro to outro, on an ARC you can shape afterwards), or generate
  one (at once or step by step); **the demo** is a five-minute tour – eight styles, eight keys, 4/4, 7/8, 3/4, 6/8 and 5/4, tempo glides,
  a key change – built in ([songs/](songs/)).
- **Sounds:** the built-in ones plus 222 made ones ("DARK MELODY SAW", "DREAMY PAD GLASS"), found by mood, kind, style
  and part on the SOUNDS page; two LFOs per layer; and the **Overfall Pack** ([pack/](pack/)): Steinway, upright piano,
  brass, strings, winds, sax, harp, upright bass and four drum kits, CC0 / CC BY, put on the card or a stick.
- **UNDO / REDO** (SHIFT + ◀ / ▶) for everything you change, 24 steps, while the band plays on.
- **Sessions:** every groove kept on the device by name with its samples and takes (up to 50; AUTOSAVE every 45 s when something changed), back at power-on, kept with your DAW project;
  **EXPORT** and **IMPORT** (MENU): EXPORT writes the whole groove as one studio-quality WAV (32-bit float), one push; IMPORT takes a WAV from the media as a new audio lane (a loop of 1, 2, 4 or 8 bars, then TRIM).
- **Connections:** MIDI in and out per layer ([docs/MIDI.md](docs/MIDI.md): a controller works as on the FM-1 firmwares, MIDI learn included), clock in and out, CV and gate, a pedal set per layer, private headphones.

## What of the VIBE it uses

All seven things the FM-1 can't do:

- **Audio inputs:** INPUT lanes (an input as a lane through ten pedals, two at most), CATCH (a phrase sung or played becomes notes, chords
  or an audio layer), FOLLOW, GRAB and RESAMPLE.
- **The 480 x 320 screen:** the lanes, the tabs, TIMELINE, TAPE and STRETCH, Siren Space; and a 1280 x 720 stage in the
  plugin and the browser.
- **Pads:** mutes and solos, scenes, patterns, LIVE (fills, build-ups, drum parts out, drops, repeats, fades), the keys.
- **Four knobs:** every tab is a set of four.
- **CV:** CV and gate out per layer, clock in and out.
- **DAW song position:** in the plugin Overfall follows the host's tempo and position, bar for bar.
- **Extra memory:** 16 MB of samples, audio takes and 16 layers of 16 bars each.

The road from here is in [docs/ROADMAP.md](docs/ROADMAP.md); the controls at a glance in
[overfall/cheatsheet.html](overfall/cheatsheet.html) (the emulator shows it under **Cheat sheet**); where its 64 MB go in
[docs/MEMORY.md](docs/MEMORY.md); the test plan to 1.0 in [docs/TESTPLAN.md](docs/TESTPLAN.md).

## Try it

On your own computer, with the VIBE FM SDK's emulator in your browser:

- **Windows:** double-click `Try-Overfall.cmd` (needs Git for Windows and Python 3; no admin rights).
- **Linux, macOS:** run `./Try-Overfall.sh` (or double-click it, if your file manager runs scripts)

Both update the clone, build Overfall and open the emulator on it with its cheat sheet; press the power button, then
PLAY – the band waits for it, so you can set things first.
The emulator is free to use on your own computer, but not to be hosted for others – so there is no web link yet: once
Overfall is on The Firmware Hub, it can be tried in the Playground straight from a link.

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
