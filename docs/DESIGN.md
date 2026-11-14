# Overfall – design

The overall shape of Overfall. Details per part follow in their own documents as the work reaches them.

## The idea

Overfall is an instrument where two currents meet: a band that the machine generates, and you – through the keys, the
pads and the audio input. Any music: no genre is built in. It plays the moment it starts, and everything it does can be
steered by hand. The system never gets in the way of the player: whatever you play or edit by hand is heard as you meant
it.

## 1. The band

- Up to **16 layers** per session. **Free roles:** any layer can be drums, bass, chords, lead, pad, texture or audio.
- **Sound engines**, all synthesised (no samples in the firmware):
  - FM
  - analog-style (subtractive)
  - wavetable
  - granular
  - physical modelling (plucked and struck strings, mallets, keys)
  - drum synthesis
  - the **audio layer**: your own recorded input as a playable, changeable sound (see 3)
- **Fresh at every start:** a new groove at power-on. Sessions you saved are there to load.

## 2. The composer

- Holds the key, the chord progression, the tempo and the song form; writes the parts; can change chord scheme and
  modulate.
- **How it writes is the player's choice:** evolve slowly, keep inventing, or write once and hold.
- **Song form is the player's choice:** run a whole song by itself (intro, build, break, drop, end) or loop until pushed on.
- **Harmony:** every key, major and minor, the church modes and exotic scales. By default it favours what sounds good.
- **Feel instead of genre:** energy, density, swing, groove, brightness, mood and complexity.

## 3. Your input

- **Keys and pads** play like any instrument.
- **Catch:** record a take of up to 16 bars from the audio input. Overfall works out its tempo, key, chords and notes from
  the whole take. After each take you choose: **LAYER** (your notes play as a layer), **SEED** (the band builds around
  the take's key, chords and tempo) or **BOTH**.
- **Audio layer:** a take kept as audio and played as a layer, following the tempo. Change its sound: pitch and speed,
  chop and reverse, filter, tape (wow, flutter, saturation), and the stomp box chain (overdrive, fuzz, chorus, flanger).
- **Live layer:** the audio input straight into the mix while the band plays, with autotune (subtle to hard snap),
  harmoniser (harmonies that follow the chords), vocoder (your voice shapes a synth layer), delay throws and pump.
- One pitch detector serves both: careful for Catch, quick for the live layer.

## 4. Mix and Siren Space

- **Siren Space** (screen label **SPACE**): every layer, the live input included, has a place and a movement around the
  listener. It sounds right on speakers and on headphones alike: time and level differences between the ears, gentle
  head shadow, distance (level, dulled highs, reverb) and movement, with the bass kept centred. The composer moves layers
  with the music; the player can take over any layer by hand.
- Per layer: level, mute, solo, pump, reverb and delay sends. A master section.
- **Meters, always on the main screen:** a vinyl-style stereo meter (phase scope, correlation from −1 to +1, VU for L and
  R) and a **LOAD** meter (the firmware's estimated processing load).

## 5. Perform and keep

- **Pad modes:** play, mute, drop/fill and scene.
- **Song form** by hand or left to run.
- **The DAW:** follows the song position, every main control is a parameter the DAW can automate, and each layer can
  send its notes out on its own MIDI channel.
- **Saving:** whole sessions on the device; audio takes as audio files through the host's media.

## The main screen

Studio-hardware look in sea teal and foam on deep blue-black. Top bar: key, chord and the next chord, song section,
tempo, play state, LOAD. The active layers as a list (name, engine, this bar's steps, level, place in Siren Space, mute
and solo). The stereo meter always on the right. Encoders 1–4 above F1–F6. A layer's own pages (SOUND · ENV · LFO · ARP ·
FX · SEQ) open from the list.

![Main screen](mockups/main.png)

## Rules over everything

- It plays at once: no setup, sound on the keys and pads straight away, music without any input.
- The VIBE house layout on the full 480 × 320 screen; every function reachable on the base VIBE (25 keys, 16 pads, the
  encoders and buttons) and with DATA + ENTER.
- Two flows: the sound is never interrupted by drawing, saving or analysis. Heavy analysis (Catch) runs beside the sound.
- Within budget on the weakest host: the browser on a modest laptop.
- Memory: the SDK gives a firmware 64 MB in all. Audio takes are 16-bit; a 16-bar take at 120 BPM is about 3 MB.

## Not in the first version

- Saving single layers and sounds for use in other sessions.
- Rendering Siren Space to more than two speakers, once the hosts offer more outputs.
- A real CPU meter, if the SDK adds a way to measure it (LOAD is an estimate until then).
