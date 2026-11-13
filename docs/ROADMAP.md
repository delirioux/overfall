# Overfall roadmap

The road to the VIBE Box Challenge entry (submissions close 15 December 2026, 23:59 CET).

## 0.0 Skeleton (done)

- [x] Repository, licence, build script with the SDK pinned in `tools/sdk.rev`
- [x] CI: build and vibe-check on every push to main and dev
- [x] A firmware that plays on the keys and passes vibe-check (two flows, HOME overview)

## 0.1 The engine

- [ ] Move [Sardine](https://github.com/delirioux/sardine)'s layer engine in: lead, chord, bass, drums, the styles
- [ ] Rate tables from the host's sample rate (no fixed 44.1 kHz)
- [ ] Notes, knob values and style changes from the control flow to the audio flow through queues and swaps
- [ ] All synthesised: no samples in the firmware
- [ ] Felucca and its ports credited (`CREDITS.md`, `LICENSING.md`)

## 0.2 The VIBE

- [ ] Pages on the full 480 × 320 screen in the house layout (SOUND · ENV · LFO · ARP · FX · SEQ where it fits)
- [ ] The 16 pads: drops, mutes and fills, with their colours
- [ ] Audio in as a live layer: pumped and spaced with the mix
- [ ] The DAW's song position and an external MIDI clock
- [ ] FOCUS: every control reachable with DATA + ENTER
- [ ] Parameters and an Editor layout for the plugin
- [ ] Saving grooves with `vibe_store_*`

## 0.3 The entry

- [ ] Logo and `icon.png` (16:9)
- [ ] A GitHub release with the `.wasm` and a screenshot
- [ ] Submitted on The Firmware Hub with "Enter it in the VIBE Box Challenge" ticked
- [ ] Manual and cheat sheet
