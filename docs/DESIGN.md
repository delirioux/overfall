# Overfall – design

The overall shape of Overfall. Details per part follow in their own documents as the work reaches them.

## The idea

Overfall is an instrument where two currents meet: a band that the machine generates, and you – through the keys, the
pads and the audio input. Any music: no genre is built in. It plays the moment it starts, and everything it does can be
steered by hand. The system never gets in the way of the player: whatever you play or edit by hand is heard as you meant
it.

## 1. The band

- Up to **16 layers** per session. **Free roles:** any layer can be drums, bass, chords, lead, pad, SFX (drones, atmospheres, effects) or audio.
- **Sound engines**, all synthesised (no samples in the firmware):
  - FM
  - analog-style (subtractive)
  - wavetable
  - granular
  - physical modelling (plucked and struck strings, mallets, keys)
  - drum synthesis
  - the **audio layer**: your own recorded input as a playable, changeable sound (see 3)
- **A choice at every start:** the start page asks – the last session (in LOAD A GROOVE), start clean, a random groove, NEW SONG
  step by step, or the demo (MENU › SESSIONS › AT POWER-ON can make one of them the start).

## 2. The composer

- Holds the key, the chord progression, the tempo and the song form; writes the parts; can change chord scheme and
  modulate.
- **How it writes is the player's choice:** evolve slowly, keep inventing, or write once and hold.
- **Song form is the player's choice:** run a whole song by itself (intro, build, break, drop, end) or loop until pushed on.
- **Harmony:** every key, major and minor, the church modes and exotic scales. By default it favours what sounds good.
- **Feel instead of genre, per layer:** energy, density, swing, groove, brightness, mood, complexity and (since 0.9)
  humanize. A change makes a short move there while playing (the whole way in a beat; the part written on it when it
  arrives), and lands at once when stopped (22 Nov; before: on the next bar line). TO ALL copies one layer's feel onto every layer.

## 3. Your input

- **Keys and pads** play like any instrument.
- **Catch:** record a take of 4, 8 or 16 bars from the audio input, after a one-bar count-in, on the band's bar lines –
  so the take is in the band's tempo, with the band playing along or silent with a click. Overfall works out the notes,
  the key and a chord per bar from the whole take, and names it. Before choosing, the key, the octave, the grid (1/16 or
  1/8) and any single note can be corrected, and PLAY lets you hear the take as a layer. Then you choose: **LAYER** (your
  notes play as a layer of their own, never rewritten by the composer), **SEED** (the band takes the take's key and
  chords) or **BOTH**.
- **Audio layer:** a take kept as audio and played as a layer, following the tempo. Change its sound: pitch and speed,
  chop and reverse, filter, tape (wow, flutter, saturation), and its own pedalboard, the same pedals as LIVE. STRETCH
  (K2) makes it longer or shorter with its pitch kept, the way the 90s samplers did it: in slices.
- **Input lanes (INPUT 1, INPUT 2 – ADD › INPUT; once LIVE):** the audio input as a lane in the mixer, like any layer – a synth, guitar, drum machine,
  phone or voice, processed and mixed. IN 1 and IN 2 as two mono channels or one stereo channel, the player's choice.
  Effects as a **pedalboard**: pedals in signal order, switched and reordered by hand – filter, overdrive, fuzz, chorus,
  flanger, tape, and for voices autotune (subtle to hard snap), harmoniser (harmonies that follow the chords) and vocoder
  (your voice shapes a synth layer); for a guitar (25 Nov) AMP (a valve amp and its speaker: CLEAN, CRUNCH, LEAD),
  SPRING (the amp's tank), TREMOLO and DELAY (both in time), COMP and WAH (AUTO, or on the expression pedal). Ten pedals
  on a board, each kind once. F6 TUNER: the input goes silent while you tune. Level, pump, delay and reverb sends, and a place in Siren Space. **FOLLOW** (on or
  off, on one input lane at most): the band listens to that input and plays along. The lane's LAYER page: INPUT
  (the jack), VOLUME, TYPE (LINE, MIC, HI-Z), HEARS; FOLLOW, GATE, FX, SPACE, DRY. **MONITOR**: processed, or DRY (the effects skipped).
- An input lane and CATCH are separate functions on the same input: the lane shapes and mixes the sound continuously, CATCH records
  one take. CATCH records the input dry, before the pedals, for the cleanest notes.
- One pitch detector serves both: careful for CATCH, quick for the input channel.
- CATCH also writes down the keys played during the take (the VIBE's keys, a MIDI keyboard, the DAW): with three or more,
  they are the take – exact notes, chords kept, no pitch tracking. A take the pitch detector mostly cannot follow is
  chords: then a chroma analysis (a 4096-point FFT at ~8 kHz, four frames a second, the spectrum's peaks folded into
  12 pitch classes, the lowest clear one the bass) gives each bar's chord, the key (Krumhansl, the first and last
  bass favoured) and a layer of those chords. All after the take, while the page says CALCULATING; the lane played
  into sounds during the take even with the band off.

## 3a. Samples

Overfall carries no samples: the SDK keeps samples and songs outside the firmware. They come from the player – the
VIBE's card or a USB stick, the emulator's Media folder, the plugin's media folder – and from Overfall itself.

- **Kinds:** one-shots and kits (up to 16 on the pads), loops that follow the tempo and can be sliced and rearranged,
  a playable instrument (one sample across the keys), and multisampled instruments (by key and velocity).
- **Sources:** WAV files from media; CATCH takes saved as samples; resampling Overfall's own output or one layer; and a
  quick grab of the live input on a pad press, without CATCH's analysis.
- **Processing:** everything the audio layer has (pitch, speed, chop, reverse, filter, tape, the pedalboard), plus
  Tracker-style extras: bit and rate crushing, ping-pong loops, tracker effects.
- **Names:** a new sample (a CATCH take, a grab, a resample) is named from what Overfall hears – kind, pitch or key,
  tempo – such as VOX_Am_122, BASS_A1, KICK_01, LOOP_92 or MIX_Dm_122. When unsure: TAKE_03 plus what it does know.
  Always editable with DATA.
- **Without samples** Overfall plays fully synthesised: sample layers are an extra, never a requirement.
- Samples share the firmware's 64 MB with everything else; they are held as 16-bit.

## 4. Mix and Siren Space

- **Siren Space** (screen label **SPACE**): every layer, the live input included, has a place and a movement around the
  listener. It sounds right on speakers and on headphones alike: time and level differences between the ears, gentle
  head shadow, distance (level, dulled highs, reverb) and movement, with the bass kept centred. The composer moves layers
  with the music; the player can take over any layer by hand.
- Per layer: level, mute, solo, pump, reverb and delay sends. A master section.
- **The reverb** (26 Nov: a hall): stereo send (each lane as Siren Space places it), a pre-delay with ROOM SIZE (0-40 ms),
  four diffusers a side, eight delay lines of 30-90 ms mixed by a Hadamard matrix, each losing just enough for one decay
  time (RT60 0.35-5.6 s, ROOM SIZE), the highs dying sooner (ROOM TONE), four lines moving slowly; the lows out of the
  send. Against the four-line room it replaced: 4.5x the density, a smoother tail, wider, as loud, +0.6 points CPU.
- **The master bus:** a stereo-linked glue compressor (3:1 above -16 dBFS, 8 ms attack, 180 ms release, +6.4 dB make-up),
  then the look-ahead limiter at -1 dBFS and a soft ceiling (below: No clipping). COMP is also a pedal, per lane or
  input (4:1, SUSTAIN, ATTACK, LEVEL, MIX for parallel compression).
- **Meters:** a vinyl-style stereo meter (phase scope, correlation from −1 to +1, VU for L and R) on the GROOVE's TEMPO
  tab (since 19 Nov; it was on the main screen), and a **LOAD** meter in the top bar.

## 5. Perform and keep

- **Pad modes (gone 26 Nov: the page decides; SHIFT + a pad saves that pattern):** hold SHIFT and the top row of pads picked the mode: PLAY (the selected layer in its scale, or a drum
  kit), MUTE (pad = layer; tap mutes, hold solos), LIVE (23 Nov, was DROP / FILL; its own page on HOME F3: DRUMS – the fills picked, BUILD 2 / 4 bars, KICK / SNARE / HATS / PERC out, one-shots; BAND – drops, riser, sweep, tape, repeats, fades of the lane, BASS, HARMONY, MELODY, everything over FADE: cut to 2 bars; and fills and risers, drops of 1, 2 or 4 bars and a break,
  beat repeats and tape stop, one-shots) and SCENE (the song sections). The pads light in role colours; the screen stays
  teal. SEQ (steps) and SPACE (floor plan) take the pads over while they are open.
- **Scenes are song sections** (intro, verse, build, chorus, break, drop, bridge, end), stored from the current state,
  on the pads, launched on the next bar, and chained into song orders that AUTO plays by itself.
- **Song form** by hand or left to run.
- **The DAW:** follows the song position, every main control is a parameter the DAW can automate, and each layer can
  send its notes out on its own MIDI channel.
- **Saving:** whole sessions on the device; audio takes as audio files through the host's media.

## The main screen

Studio-hardware look in sea teal and foam on deep blue-black. Top bar: key, chord and the next chord, song section,
tempo, play state, LOAD and sample memory (MEM). **HOME is the overview, where you take a direction, not fiddle** (19 Nov): the active layers as
a list across the whole width (name, engine, this bar's steps, mute and solo, the volume at the lane's end); knob 1 alone
(a lane's volume; on the GROOVE lane the master volume, after the bus, saved with the session), everything else in the lane (ENTER). Encoders 1–4 above F1–F6. A layer's own pages (SOUND · ENV · LFO · ARP ·
FX · SEQ) open from the list.

![Main screen](mockups/main.png)

CATCH while recording and after the take; LIVE, the input channel's pedalboard:

![CATCH recording](mockups/catch-rec.png) ![CATCH result](mockups/catch-result.png) ![LIVE](mockups/live.png)

The sample browser and the sample editor:

![Sample browser](mockups/sample-browser.png) ![Sample editor](mockups/sample-editor.png)

A layer's own pages: the same six for every engine (SOUND · ENV · LFO · ARP · FX · SEQ on K1–K6), their content per
engine. SOUND is a full synth panel, one page of four settings at a time, drawn big: DATA (or < >) turns the pages, encoders 1–4 turn the settings. FX is a pedalboard, the
same pedals as LIVE. SEQ shows the part as a piano roll with the pads as the bar's 16 steps; hand edits are kept when the
part evolves.

![Layer SOUND](mockups/layer-sound.png) ![Layer SEQ](mockups/layer-seq.png)

SPACE shows Siren Space from above: you in the centre, the layers as dots with trails, and a height bar beside it.
Movements: still, orbit, sway and fly-by (with a small Doppler bend). The room has free controls: size, damping, early
reflections. By hand, the 16 pads are a 4 × 4 floor plan: press a pad and the selected layer moves there; taking a layer
over turns its AUTO off.

![SPACE](mockups/space.png)

FEEL works on one layer: eight faders (HUMANIZE the eighth, since 0.9), four at a time on the knobs. SCENE shows the song order to scale and the
sections on the pads.

![FEEL](mockups/feel.png) ![SCENE](mockups/scene.png)

PLAY KEYS (SDK 28, Overfall's own): SHIFT + K1-K6 play the first six steps of the groove's key and scale on the lane picked; SHIFT + RETURN locks them.

The former pad modes (gone 26 Nov), with the DROP / FILL map (now the LIVE page's DRUMS and BAND banks):

![Pads](mockups/pads.png)

## The web face

A second, bigger face for Overfall: the same studio look, colours and names as the device, laid out for a computer
screen. Tabs: OVERVIEW (all 16 layers as a mixer, Siren Space to drag in, the stereo meters, the song order and its
sections), then SOUND, SEQ, SAMPLES, CATCH, LIVE and FEEL with more room and the mouse.

- **Before the contest:** as Overfall's own Editor page in VIBE FM VST and the browser emulator (SDK 16), talking to the
  firmware through `window.vibe`. Optional by the SDK's rules: Overfall stays fully playable without it.
- **Always in sync, both ways:** whatever is done on the web face shows on the device at once, and whatever is done
  on the device shows on the web face. One Overfall, two views: the web face just shows more at once, full screen if
  wanted.
- **After the contest:** the same page standalone, controlling the VIBE hardware over USB-MIDI with Web MIDI and SysEx
  (Chrome and Edge).

![Web face, OVERVIEW](mockups/web-overview.png)

## The logo

(25 Nov, new) Currents in a circle: foam, teal and one orange wave through the middle – the overfall where they meet.
The wordmark: "over" in foam, "fall" in teal, with VIBE FM in an orange block and "live mixing groovebox". Colours:
background #080D13, foam #EAF2F2, teal #1FB8CC, orange #FF5A1F. In `docs/logo/`:

- `logo.svg` – the emblem and the wordmark (the README, the hub page, the web face)
- `header.png` – the same for the GitHub Pages header (1512 × 498, cropped close)
- `github-logo.png` – the emblem alone, square (512 × 512): GitHub's avatar
- `bootscreen.svg` – black and white, 256 × 64: the boot screen

`overfall/icon.png` (960 × 540, made from `logo.svg`) is the tile in the VIBE's menu and the card on the hub. `overfall/overfall.ico` is made from `github-logo.png`, the cheat sheet carries the emblem, and the boot screen shows for 2 s at start-up (`tools/mkboot.py` turns `bootscreen.svg` into `overfall/of_boot.h`; any press skips it).

![Overfall](logo/header.png)

## The session format (frozen for 1.0)

From 0.5 on, what Overfall keeps – a session slot, a `.overfall` song file, patterns, your sounds – has
a fixed layout (format 100). The sizes are checked at build time (`_Static_assert` at the end of `overfall.c`) and
must not change: a new setting takes its bytes from a `spare[]` (in a layer, in the session, in a template, in a
kit) or from a patch's `room`, and a zero there means "as before", so an older file loads as it was. If the layout
ever has to change anyway, the format number goes up and the loader upgrades the older one – it never refuses it.
The sound numbers are fixed too: the built-in sounds below 128 (room for more), your own from 128, the library's
made sounds from 160 – new made sounds only at its end, so a session, a template or a MIDI program change keeps its
sound. (Sessions keep the sound itself as well, not only its number.)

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

## Decisions since the first design

- QUIET (29 Nov): a lane under -100 dB for 100 ms is skipped in the mix (no placing, widening, sends; its space
  worked out every 256 samples), and the delay, the room and the master rest after 6 s with nothing sent. Stopped,
  the audio costs a third of what it did (emulator: 4.7 % → 1.7 %); playing the same; THE DEMO differs by -90 dBFS.
  (Resting the lane pedalboards too was tried: it moved their LFOs' phases – dropped.)
- IDLE (29 Nov): stopped, no voice, pad, input, preview, click, recording or jingle, every lane quiet and the room
  rested – a block is silence and nothing else (the tuner still listens). Stopped: 0.05 % (emulator), was 4.7 %.

- **The band waits for PLAY** at start, so settings can come first (MENU › AT START can make it start by itself). The
  keys and pads sound at once (house rule 1): the pads start in PLAY mode, the keys on the first keyed layer.
- **MENU pages of their own:** MIDI, CLOCK & CV (clock source AUTO / INTERNAL / MIDI-DAW / CLK IN, clock out, notes and
  CC out per layer, thru, notes in by channel, CV + gate) and PEDAL (footswitch and expression set per layer; the pedal
  works on the selected layer, AUTO by role). The pedal's sustain and expression go out with the layer's notes.
- **Headphones:** MENU › HEADPHONES = PRIVATE CUE puts previews, the click and cued layers in the headphones only.
- **SOUND (K1)** opens the SAMPLE page on an audio layer (TAPE went, 29 Nov: the pad effects, PEDALS and the SAMPLE page
  had it all; a loop keeps its pitch at any tempo) and TRACKER on a sample layer, and the engine's panel on every other.
- **The layer's page** (15 Nov): DATA push opens it – the layer alone as a scope and a spectrum, INSTR · VOL · TRANSPOSE
  · VARIATION (17 Nov: the instrument first, then how loud – on the main page too: INSTR · LEVEL · PUMP · ENERGY). Cue left DATA push for SHIFT + DATA push, with its own switch (MENU › CUE) beside PRIVATE CUE. The place
  of a layer is SPACE's alone: main knob 2 became INSTR; PUMP and ENERGY stay on main (and FEEL).
- **ARP and GATE share K4**: the arp plays the part's chords and held keys on a grid in time; the trance gate opens and
  closes any layer (the audio and the input too). TAPE's CHOP is something else: it rearranges the take.
- **HOME** (15 Nov) from any page goes back to the layers; there it shows every layer's scope, again the mixer, again closes – the overview of the controls is gone
  (the cheat sheet has them). The VIBE's Protocol 3.2 asks HOME tapped to show the controls (a SHOULD); vibe-check
  passes as the display changes. RETURN closes from any of them.
- **Global buttons** (15 Nov): PLAY, STOP, REC and MENU work the same on every page and over the scopes and the mixer
  (REC opens CATCH, and on CATCH records); RETURN held 0.6 s goes back to the layers from anywhere (not while a CATCH
  take is running).
- **Export** (0.4): the song as a `.overfall` file and as WAV – the mix and stems – STUDIO (32-bit float, as it runs; the
  default), 24-BIT or 16-BIT (dithered), at the rate it runs or an industry standard (44.1, 48, 88.2, 96 kHz, converted
  with a windowed sinc). LOAD A GROOVE (the start page, MENU › SESSIONS) brings a `.overfall` back.
- **Siren Space** is speaker-safe by construction: the ear delay acts on the low band only; AMOUNT 0 is plain panning.
- **Patterns and the song** (15 Nov): instead of scenes stored as sections, a **pattern** is a whole snapshot of the band
  – every layer's part, sound, mix, feel, place in Siren Space, pedalboard, ARP / GATE and TAPE, with the chords and the
  section it was caught in (its fills and push replay too). 16 patterns, one per pad. The **song** is a list of slots,
  each a pattern and how many times it plays; F6 opens SONG to build it, the SCENE pads launch patterns live. While a
  pattern holds or the song runs, the composer writes nothing (FREE hands the band back). The tempo stays the session's,
  the live input stays plugged in (its mix and pedals are one throughout the composition, as every lane's sound). Patterns and the song are saved with the
  session. Edits to a playing pattern are heard at once and kept by saving it again (SHIFT + its pad).
  A lane's **sound is one throughout the composition** (19 Nov): its instrument and sound, mix, Siren Space, pedals,
  GATE, LFOs, TAPE / TRACKER / STRETCH settings are the same in every pattern of that composition, so a knob turned
  holds when the band moves on, and reaches the patterns not playing yet (even where the lane is silent). Notes, mutes,
  FEEL, ARP and TRANSPOSE stay each pattern's own; another composition (another NEW SONG, the demo's styles) keeps its
  own sounds.
- **The step line** (15 Nov): every screen shows the bar's 16 steps under the top bar and, as a hairline, the place in
  the pattern (the 4-bar loop, the section, or the pattern's own bars).
- **Easy to read** (15 Nov): settings are shown as pages of four big knobs, each over the encoder that turns it, with
  the pages as tabs on top (SOUND, ARP / GATE); the knob row under every page shows its values big where they fit; the
  layer list marks each layer with its role's colour.
- **HAND PLAY** (15 Nov): playing a layer yourself takes its part over for the rest of the bar plus two bars by default
  (it was only the rest of the bar); a page of its own in MENU sets how long, where the part comes back, a fade-in,
  drums, room from the other melodies and MIDI.
- **SEQ and REC** (15 Nov): REC on the SEQ page records the keys (and MIDI) into the selected layer's part – OVERDUB by
  default, REPLACE and CLEAN on the REC page; the part's grid is a 16th, so quantise is 1/16, 1/8 or 1/4 (no free
  timing, no triplets; since 17 Nov a layer's GRID can be finer or uneven, and REC then lands on the grid's own steps).
  Elsewhere REC opens CATCH as before. Recorded and pad-set steps carry the hand flag: the composer
  keeps them when it evolves the part. While recording, HAND PLAY leaves the part playing.
- **Your own sounds** (15 Nov, earlier planned for after the contest): the SOUND page is the synth to design on – INIT
  sounds to start from, the keys to try it, F5 SAVE with a name into 32 slots of your own ("sounds" on the device). They
  follow the built-in ones in INSTR; a layer keeps its own copy, so a session sounds the same whatever happens to them.
- **Synthesised, all of it** (16 Nov): no more work goes into samples (what is there stays). The drums got a TYPE per
  kick, snare and hats (909, 808, acoustic, hard, lo-fi, concert; brush, crack, marching; metal, dark, acoustic), a
  ride and a crash, thirteen kits and the beats SWING, MARCH and BOSSA; NEW SONG's LAYERS step picks any BEAT and BASS
  LINE. Kits a style owns (JAZZ BRUSHES, BIG BAND, MARCHING, LOUNGE) are never rolled into a random groove.
- **The lanes** (16–17 Nov): the picked layer's lane is two rows tall – what it is (the role, the instrument under it),
  what it plays this bar, the note or chord now, PLAYS / RESTS / MUTED / SOLO / HAND. A lane shows only the notes that
  sound: nothing while the layer rests in this section, nothing the section thins. TEXTURE is called SFX.
- **One row of tabs per layer** (17 Nov): everything about a synth or kit layer – LAYER, the sound's pages, LFO 1 / 2,
  ARP, GATE, a tab per FX pedal, SEQ, WRITE, PLAYS – is a tab of four knobs; DATA turns the tabs, a push holds the tab
  you are on (knobs 1-4 change it, DATA its own list where it has one, a push lets go), RETURN goes home, K1-K6 still
  jump. A take, a sample layer and the input keep TAPE, TRACKER and LIVE.
- **The GROOVE lane** (17 Nov): the song's own lane on top of the layers (not a layer: no slot, nothing saved) – tempo,
  key, the form and the chord at a glance; knobs TEMPO · SWING · MOOD · COMPOSER; tabs TEMPO · CHORDS · FORM · PATTERNS ·
  TIMELINE · NEW. SHIFT + F5 (CHORDS) and F6 (SONG) open its tabs.
- **SHIFT shows what it does** (17 Nov): the pads light only where SHIFT gives them a job (PLAY green, MUTE amber,
  DROP / FILL red, SCENE blue), the main page's F keys read NEW, CHORDS, DELETE, LIVE's F4 reads REMOVE.
- **Looks** (16 Nov): ten themes (THEONE, all greens, 18 Nov) (MENU › SYSTEM › THEME); the picked row of a list a step larger; the menu's sections
  big. ADD on a pedalboard is a chooser of all ten pedals.
- **No clipping** (16 Nov): a look-ahead limiter at -1 dBFS before the master's soft ceiling; a layer gone wild (NaN) is
  silenced on its own.
- **The demo is built in** (16 Nov; a tour since 22 Nov): it dresses to impress – eight styles in eight keys, every TIME SIGNATURE
  but 12/8, XFADE tempo glides, PUMP, pedals, ARP, LFOs, Siren Space, 9THS and 13THS, a KEY CHANGE – made by the firmware
  itself (overfall/of_mkdemo.h) and packed in (tools/mkdemo.py). songs/README.md lists it.
- **A pattern keeps its TIME SIGNATURE** (22 Nov): a song can change time signature. Caught, a pattern remembers its TIME SIGNATURE (in
  the harmony's spare byte: files keep their size); coming in with another, the bar count starts again on its bar 1.
  TIME SIGNATURE on the GROOVE changes the patterns in the TIME SIGNATURE playing, not the others. EXPORT, SONG's time and TIMELINE's AT
  count every slot in its own TIME SIGNATURE and tempo.
- **Tempo in whole BPM** (22 Nov): knobs step 1 BPM, files and glides land on whole numbers; a DAW's or a clock's tempo
  is followed exactly and shown rounded.
- **A groove is a sequence of patterns** (17 Nov): song form and patterns are one thing. The composer writes each kind of
  section (intro, verse, chorus, break, build, drop, bridge, outro) as a pattern of that kind and the sequence plays them
  in the form's order; your own patterns stay. F6 KEEP puts the band into the next pattern (held), NEXT copies the one
  you are in after it; what you change sticks to the pattern you are in. On PATTERNS a pad jumps to its pattern (while
  the sequence plays, the sequence jumps there).
- **The TIMELINE** (17 Nov): the GROOVE lane's tab with the whole groove slot after slot, a row per layer; F1 START,
  F2 / F3 a slot back / on, F4 GO HERE, F5 EDIT (that pattern loops, the layer's SEQ at that bar), F6 PLAY SEQ.
- **Transport** (17 Nov): STOP pauses, PLAY goes on from there, STOP when stopped goes back to the start. SHIFT + PLAY
  is LOOP: the section or pattern goes round until pressed again (off by default; the PLAY light turns orange).
- **Transitions** (17 Nov): into a drop or a chorus a riser over the last two bars, before a drop the beat and the bass
  out for the last half bar, on the new section's 1 a crash and a sub hit. Not in the soft styles, not in AMBIENT.
- **CHORD COLOUR is an amount** (17 Nov): OFF to 100 % on the FORM tab – how often a chord from outside the key, how
  many ninths; from 70 % elevenths and thirteenths. In-key chords keep the key's scale; the lead keeps to chord tones
  on chords from outside.
- **Beyond 4/4** (17 Nov): a TIME SIGNATURE per groove (4/4, 3/4, 6/8, 12/8, 5/4, 7/8, on the TEMPO tab and NEW SONG's TEMPO
  step; a random groove is mostly 4/4, now and then another; the styles start on 4/4). A GRID per layer (the PLAYS tab:
  1/8, 1/8T, 1/16, QUINT, 1/16T, 1/32), each step its own note; a new groove puts some layers on triplets by itself
  (jazz, big band and lo-fi percussion on 1/8T, latin percussion now and then, a drum & bass lead or pluck on 1/16T).
  Since 18 Nov the composer writes in the meter and in threes itself: a bar is a frame of beats – two pulses each, or
  three (6/8, 12/8, and a part on 1/8T or 1/16T in 4/4, 3/4, 5/4) – with its downbeat, its groups (5/4: three and two,
  7/8: two, two and three) and where the kick and the backbeat fall. Beats, bass lines (every NEW SONG bass style too),
  comping, arpeggios, the lead's phrases and the fills are written on it: a 3/4 waltz now and then oom-pah-pah, 12/8 a
  slow-blues shuffle, a triplet part's hats ding-a-ding. The song's fills, the build's roll, the DROP / FILL fills and
  the gap before a drop take the meter's last beat or group. 4/4 in sixteenths is written as before. A part on a grid it
  doesn't think in (1/8, 1/32, QUINT, triplets in 6/8 / 12/8 / 7/8) is written in the meter's sixteenths and moved
  onto it. Not yet: audio loops and samples off 4/4, polymeter.
  CATCH snaps a take onto the grid it was sung in – triplets found by themselves (SNAP, knob 3) – and its LAYER plays
  on that grid.
- **Every sound about as loud as the next** (18 Nov): a trim per sound (overfall/of_levels.h, measured and written by
  tools/mklevels.sh), applied to the layer before its fader. Tonal sounds sit around -15 dB RMS, within about 4 dB of
  each other (they were 22 dB apart); kits are evened out by kick and snare. A sound's own character stays (a pluck
  still has its attack); your own sounds take their engine's trim. Re-measured whenever a sound or an engine changes.
- **Nature in the SFX lane** (18 Nov): four more physical models – rain, a waterfall, droplets, rolling thunder – built
  the way nature makes them (a drop is a tiny bubble ringing up in pitch as it closes; thunder a crack and then the
  rumble from further along the bolt). A nature layer is one continuous voice: the composer's notes keep it going and
  move its pitch, a key played by hand brings a drop or a roll at once. ADD has them ready-made; a rolled groove leaves
  them be.
- **The gig setup travels with the session** (18 Nov): MIDI, CLOCK & CV (the channel of every layer, notes in and out,
  clock, CV), the MIDI LEARN bindings, CLK IN and PEDAL stay the device's, but saving a session keeps a copy of them in
  it (and in its song file), and loading it – or the last session at power-on – puts them back. Someone playing Overfall
  from external keyboards and controllers loads the song and the rig is set. A song without them (the demo) leaves the
  device's as they are.
- **One keyboard, a few sounds** (18 Nov): NOTES IN has three ways, as synths have them – BY CHANNEL, ALL ITS LAYERS
  (every layer on the channel plays: layered, like a multitimbral synth's parts), BY CHANNEL, ONE LAYER (of the layers
  on a channel one plays; Program Change, the stage keyboard's patch buttons, picks the n-th, or selecting it on HOME
  does; switching is seamless – held notes ring on in their sound), and OMNI (the selected layer).
- **Three ways to play** (18 Nov): the start page asks how you play today – GIG (a saved setup back, with its MIDI),
  LIVE SET (the band plays, you steer), MANUAL (every note yours: what you ADD starts empty, the composer only writes
  when asked). The cheat sheet opens with a workflow for each.
- **XFADE** (18 Nov): a live set of several compositions moves from one to the next as a band changes songs, with two
  patterns made in between (GROOVE › XFADE): OUT keeps the first one's drums and bass, fades the rest out and glides
  the tempo to the next one's; IN brings the new drums and bass and fades the rest in. Each composition knows itself
  (a number kept with its patterns), and a pattern of another composition brings its own tempo; within one composition
  the tempo stays the session's, as you set it.
- **COMPOSER ANSWERS** (18 Nov): besides AUTO and ON REQUEST, a layer's composer can answer – a partner for the one who
  plays by hand, as in call and response, the Continuator and the canon. It listens to what you play (any other layer,
  one layer, or itself) and plays it back: ECHO, REVERSE, CONTINUE (your idea carried on: your rhythm, your intervals,
  in the key, on the chords) or CANON (a round, behind you), in turn (in the gap after you stop) or behind, moved within
  the key if asked. On a layer of its own by default (ADD › ANSWER): its own sound and place, never in your way.
- **REELTAPE as the real one** (18 Nov): 35 keys from G2 to F5, as on the M400 (other notes are played an octave or two
  in); each key's tape springs back when let go, so a key played again quickly starts where its tape got to; the sound
  stops soon after the key is let go. The sound itself stays synthesised.
- **Repeats that vary** (18 Nov): a section of 16 bars is a 4-bar pattern going round four times; on its repeats the
  composer's pattern keeps its fill for the end of each 8-bar phrase and of the section, and the passes in between
  breathe – a few notes off the beat rest (not the kick or the snare, not a note set by hand). Your own patterns, and a
  pattern on LOOP, play exactly as saved.
- **STRETCH, the 90s way** (18 Nov): an audio layer or a sample loop made 1/2x to 8x as long with its pitch kept, as an
  Akai or an ASR did it: the sound cut into slices of a few milliseconds, each read at its own speed, repeated or skipped.
  The cut between slices is the sound – short slices buzz (the "modem" voice of jungle and hardcore), longer ones
  stutter; SMOOTH crossfades them for a cleaner stretch; BITS adds the sampler's 12 or 8 bits at a lower rate. Not on the
  live input, which can't be read ahead.
- **Christmas** (18 Nov): the voting runs 19 to 26 December, so Overfall dresses for it – on by default, one switch
  off. Jingle Bells at power-on plays on voices of its own, never in the session: nothing to undo, and the band
  starting is enough to end it. The instruments are new and modelled like the bars and bells: sleigh bells (a strap of
  small bells, each its own pitch, rung by pellets a dozen times in a shake), handbells (the fundamental and the twelfth
  above), a church bell (hum, prime, the minor third, nominal) and a celesta (a steel bar whose resonator keeps the
  fundamental). Their DECAY is the time to -60 dB, worked out exactly.
- **Reliability first** (18 Nov): what makes it a workstation is that it never lets you down. A stress test plays random
  hands on every control for hours (no crash, no NaN, no slow frame), a save test saves, switches on again and saves
  (the same bytes); AUTOSAVE keeps a changed session every 45 s in slot AUTO, quietly, writing only what changed.
- **Undo everywhere** (18 Nov): the audio flow keeps the session before every command that changes it – a gesture is
  one step (the same knob, the same layer, within 1.5 s) – and a NEW, NEW SONG, TIME SIGNATURE or pattern edit keeps the patterns
  in use too. Memory decided the shape: the SDK's 64 MB leaves room for 24 sessions and 40 patterns, not for whole
  copies of all 16 patterns. Restoring keeps the band running: the notes stop, the bar and section stay.
- **PUMP, a real sidechain** (19 Nov): measured, it was a 10-60 ms blip (the duck fell away exponentially, squared) and
  only the drum synth's kick set it off. Now any kick on the drum lane starts it (the synth's or a sample kit's), also
  while the drum lane is muted (a breakdown still breathes), and the lane comes back up over 0.45 of a beat in time
  with the tempo (the duck: the PUMP amount times the square of a straight fall).
- **ABOUT** (19 Nov): CREDITS became ABOUT, with the device's lines (VERSION, DEVICE, AUDIO, LOAD, VOICES, MEMORY –
  now the whole of it, from the build's own end of memory –, SAMPLES, LICENCE) before the credits, one list that
  scrolls; the menu's SYSTEM keeps only what you set.
- **The GROOVE lane, plainer** (19 Nov): no header line over it any more (LAYERS, the sound, n / 16), no "A LOOP: NO
  FORM"; the key, scale and tempo bigger, the chord now big; at its end the master volume (knob 1), as a lane has its
  volume. The band's MOOD left it, and the menu: the GROOVE's own FEEL pages (FEEL 1-4, FEEL 5-8, after TEMPO) work
  the whole band – each control the lanes' average, turned: every lane moves by as much, keeping their differences;
  RANDOM nudges, RESET, a push puts the last one back to the middle. Each lane's FEEL stays for the fine work.
- **The start page, one list** (19 Nov): PLAY FREELY (once MANUAL / BY HAND) · LOAD A GROOVE > · COMPOSE START CLEAN
  (empty, the composer ON) · COMPOSE A GROOVE (once A RANDOM GROOVE) · COMPOSE A GROOVE STEP BY STEP > (once NEW SONG,
  STEP BY STEP) · PLAY THE DEMO; no groups, no CONTINUE (20 Nov: the band starts empty – the last session is
  LOAD A GROOVE › THE LAST SESSION; a DAW's project still comes back as it kept it); '>' where a page
  of its own comes next. The menu and AT POWER-ON use the same names.
- **COMPOSE A SONG** (23 Nov): the one place the composer makes a whole song – intro, verse, chorus, build, drop, break,
  bridge, outro – from a fresh band; GENERATE A GROOVE and STEP BY STEP stay loops. The song plays as the composer's
  sequence of patterns, a section each; a section that comes back is a step further (the band evolved once before it
  is caught), the last chorus a tone up (KEY CHANGE). The GROOVE lane gets an ARC tab (only for such a song): SHAPE
  (POP, CLUB, HIP HOP, AMBIENT, JAM), LENGTH (SHORT, MEDIUM, LONG: sections on 4, 8, 16 or 16s of bars), PEAK (how much
  harder and fuller the chorus and drop are than the quiet parts), KEY CHANGE; the song drawn above them – the
  sections as blocks as high as they go, the curve over them, where it is now. The filters move with the sections,
  subtly: a touch darker in the intro, a break and the outro, a touch brighter in a chorus and a drop, the build rising
  – gliding there over seconds, scaled by PEAK. A song keeps itself as one (arc_on); older grooves still load as loops.
- **Grooves, not slots** (22 Nov): one way to keep a groove. Every groove gets its own place on the device (50; 0 stays
  a DAW's, 9 EXPORT's) the first time AUTOSAVE keeps it; unnamed it gets the next GrooveNNN. Starting another groove or
  loading one saves this one first ("SAVING THIS GROOVE FIRST"). LOAD A GROOVE lists PLAY THE DEMO, the grooves by name,
  the last used on top (key, scale, tempo), then the song files; F2 DELETE (twice) on a groove. At 50 the one not opened
  longest makes room, said in a toast. MENU › SESSIONS lost SAVE TO and LOAD; EMPTY needs no second push any more.
  Old slots 1–8 are grooves now; the old autosave (place 0) shows as THE LAST SESSION until it is saved as a groove.
  AT POWER-ON › THE LAST SESSION opens the groove used last.
- **LOAD A GROOVE, one screen** (20 Nov): PLAY THE DEMO, the filled saved slots (SLOT 1–8, with key and tempo), then
  the song files; a push loads it at once; RETURN goes back to the start page. MENU › SESSIONS › LOAD A GROOVE is the
  same screen (once LOAD A SONG FILE). The slots stay: they live in the firmware's own storage (in the DAW project in
  the plugin), the song files on the card, stick or media folder.
- **The Christmas sounds stay in the joke** (22 Nov): SLEIGH BELLS, HANDBELLS, CHURCH BELL and CELESTA play only in
  PLAY JINGLE BELLS – never in a groove (rolled, a style's, EVOLVE), not in ADD, the SOUND page or STEP BY STEP. An old
  session that has one keeps it.
  The plain bells (BELLS, STAR BELLS) neither: the composer never picks them (FANFARE lost its bells, AMBIENT plays a
  HARP); you still may, in ADD and on the SOUND page.
- **A lane shows its sound** (22 Nov): HOME's rows name the sound (REEL STRINGS, TIGHT KIT, a sample's or a kit's name,
  LIVE 1, AUDIO TAKE), not its engine – two REELTAPE lanes looked the same; the step grid starts a little later for
  it. A new groove's lanes get two different sounds (a kit may be shared by DRUMS and PERC).
- **The band listens** (22 Nov, of_band.h): the composer still writes lane by lane, then fits each lane to the others –
  1 the bass onto the drum lane's real kick (a note a 16th or two off moves onto it); 2 each melodic lane in its own
  register by octaves (bass E2, pad A3, chords D4, pluck A4, lead D5; a second lane of a role an octave up), the lead
  on top of the others; 3 the lead in the gaps (a note where another melodic lane starts one moves next to it, or rests
  off the beat); 4 one busy melodic lane at a time (the others keep their beats and every other place; the bass is the
  floor). After a lane is written and after the whole band is; only the composer's lanes, never a hand-set step; every
  TIME SIGNATURE (a bar's 16ths), a triplet lane keeps out. Measured on ten random grooves (of_mkdemo.h, OF_BANDCHK):
  bass on the kick 4-8 of ~25 → 12-20, lead clashes ~40 % → 0 (but over a 16th arp, which fills every place).
- **TIME SIGNATURE, and KEY on TEMPO** (22 Nov): METER is called TIME SIGNATURE (TIME SIG over its knob); the TEMPO
  page's knob 4 is KEY: the whole band a semitone up or down, every note (your own lanes too), the chords with it.
- **XFADE into a loaded groove** (27 Nov): no longer two compositions in one chain – F1 fades this groove out to its
  drums and bass (the tempo gliding) and on the bar line the saved groove picked takes over, playing on; its samples,
  takes and patterns load after the switch (those lanes wait). Two whole grooves never sit in memory at once.
- **SEGUE is XFADE** (22 Nov): the GROOVE's page that crossfades two grooves (the tempo gliding along) is named as DJs
  know it.
- **The band suggests, you keep** (22 Nov, replaces the composer modes): three things – lanes, your patterns on the pads,
  the song (your pads in order). The composer is no mode any more but an action: **F4 GENERATE** on HOME (the lane's part
  new; on the GROOVE lane new chords and every lane new) and **F5 EVOLVE** (on: the band keeps varying as it plays; off:
  it stays). A lane you edit by hand is yours (EVOLVE leaves it; GENERATE gives it back). Gone: COMPOSER EVOLVES / SONG
  ONLY / HOLDS / OFF, a lane's AUTO / ON REQUEST, FREE / KEEP / NEXT, FORM, sections, KEY CHANGE (a groove is a loop;
  nothing of the composer's on the pads). The lane's WRITE page is its GENERATE page; the GROOVE's FORM page is KEY (KEY, SCALE, CHORD COLOUR, CHORDS – before CHORDS, 23 Nov)
  (CHORD COLOUR, CHORDS). ANSWERS is a lane you ADD. The start page: NEW EMPTY GROOVE, LOAD A GROOVE, GENERATE A GROOVE,
  GENERATE A GROOVE STEP BY STEP (no FORM step); a generated groove starts with EVOLVE off. Old files load: a free-running
  song form becomes a loop, SONG ONLY becomes EVOLVE; a song of patterns plays as it was (the demo).
- **PATTERNS: SAVE is a key** (22 Nov; F1 since the band suggests): F3 SAVE, the pads blink, the pad tapped gets the band – also over the
  composer's own sections (INTRO, VERSE … that COMPOSE puts on pads 1-6). A plain tap still plays a pattern; F3 again or
  RETURN: not saved.
- **A groove has a name** (22 Nov): a new groove from the start page is named first (the NAME page: a keyboard on the
  display, Groove001, Groove002 … filled in, its DONE key picked: one push keeps it; DATA / ◀ ▶ / knob 1 along the keys, knob 2 a row, ENTER types, F1 DELETE,
  F2 SPACE, F3 abc / ABC, F5 CLEAR, F6 DONE); renamed on the GROOVE's TEMPO page (F1 NAME). The GROOVE lane shows it big
  (none: its style) with key, chord now and tempo small under it (no big chord any more); the stage's head shows it,
  LOAD A GROOVE's slots are listed by it, EXPORT names song files after it. In the session's spare bytes (files keep
  their size); a new groove made another way starts without one.
- **The start page, quiet** (19 Nov): no key, chord, section or tempo in the top bar before anything is set up; GIG,
  LIVE SET and MANUAL big in their colours; no explanations. MENU › THE START PAGE opens it any time (the GROOVE's NEW
  page is gone). MENU › SYSTEM › MESSAGES: how long a message stays on screen, 1 to 10 s (1.6 s as before).
- **Pages, not tabs** (19 Nov): every lane but the live input, and the GROOVE, is a row of pages – LAYER, the sound's
  pages (or TAPE / STRETCH, TRACKER), LFOs, ARP, GATE, a page per pedal, LEVELS, SPACE, FEEL 1-4 / 5-8, SEQ, WRITE,
  PLAYS; the GROOVE: TEMPO, CHORDS, FORM, PATTERNS, TIMELINE, XFADE. No tab row: a header names the lane, the page
  and n / N; DATA and < > page, always – a page's bar, slot or cursor is on its knobs (CHORDS: knob 1 the bar, 2-4 the
  chord, kind, extension; SHIFT + knob 4 the save / load slot); no push into a page any more.
- **One way to move** (19 Nov): DATA chooses on the page (a row, a lane); < > go to the page before /
  after wherever there are pages (a lane's pages – held: the first / the last –, TAPE / STRETCH, LIVE 1 / LIVE 2, NEW
  SONG's steps), pick the lane where the page is a lane's (HOME, FEEL, SPACE, TRACKER), and elsewhere step through the
  list as DATA does (the MENU, the start page, ADD, the browsers) – never a lane changed out of sight; ENTER or a push opens or does what is chosen; RETURN goes one level up, held: HOME; the F keys are the page's actions, not its pages.
- **The jingle, lonely** (19 Nov): not the whole song but its first phrase, remembered rather than played – a celesta
  with a faint echo, slowing as it goes, over borrowed chords (Em9, Cmaj7, Am7, Cmaj7) that end on the major seventh,
  unresolved; a bell and a sleigh far off, once at the start and once more at the end. Quiet on purpose (about -24 dB).
