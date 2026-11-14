# Overfall

![Overfall](docs/logo/wordmark.png)

**A live mixing groovebox for VIBE FM, churned where the currents meet.**

An overfall is the rough water where two currents run into each other. In Overfall the two currents are a band the
machine generates and you: on the keys and pads, and through the audio input – sing or play a part and it becomes notes,
an audio layer you can reshape, or the seed the band builds on. Any music, no genre built in. The design is in
[docs/DESIGN.md](docs/DESIGN.md).

Overfall is a native VIBE FM firmware: one `.wasm` that runs in the VIBE FM Playground in the browser, as a plugin in
your DAW through VIBE FM VST, and on the VIBE FM hardware. Built with the VIBE FM SDK.

## Status

In development, for the VIBE Box Challenge (submissions close 15 December 2026). Version 0.1 plays: a fresh band at every
start (up to 16 layers, analog-style, FM and drum synthesis), the composer, and the main screen. The road from here is in [docs/ROADMAP.md](docs/ROADMAP.md).

## Try it

On your own computer, with the VIBE FM SDK's emulator in your browser:

- **Windows:** double-click `Try-Overfall.cmd` (needs Git for Windows and Python 3; no admin rights).
- **Linux, macOS:** run `./Try-Overfall.sh` (or double-click it, if your file manager runs scripts)

Both update the clone, build Overfall and open the emulator; choose OVERFALL in its top bar and press the power button.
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
