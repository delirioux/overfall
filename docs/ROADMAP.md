# Overfall roadmap

The road to the VIBE Box Challenge entry (submissions close 27 December 2026, 23:59 CET; voting 28 December to 10 January, the winners on 11 January). The design is in
[DESIGN.md](DESIGN.md).

## 0.0 Skeleton (done)

- [x] Repository, licence, build script with the SDK pinned in `tools/sdk.rev`
- [x] CI: build and vibe-check on every push to main and dev
- [x] A firmware that plays on the keys and passes vibe-check (two flows, HOME overview)

## 0.1 It plays

- [x] Voice pool and track structure (16 tracks, free roles)
- [x] First engines: analog-style, FM, drum synthesis
- [x] The composer: key, chords, tempo, parts, a fresh groove at every start
- [x] Feel: all seven controls on the FEEL page (F5): parts change at the next bar line, sound and timing glide there; MOOD
  colours the chords (tense: ninths and sevenths, warm: triads with the root below); TO ALL, COPY / PASTE, RANDOM, RESET
- [x] Main screen in the house layout with the stereo and LOAD meters

## 0.2 Your input

- [x] Pitch detector (careful and quick modes)
- [x] Catch: record 4, 8 or 16 bars on the band's bar lines, find the notes, the key and the chords; TRACK, SEED or BOTH
- [x] Audio track: a CATCH take kept as sound (SHIFT + TRACK), locked to the bar, varispeed with the tempo, 3 at a time
- [x] TAPE page (went 29 Nov: TUNE and PLAYS TUNE on the SAMPLE page) (K1 on an audio track or a sample loop): pitch -24..+24 with or without the speed (KEEP PITCH), half or
  double speed, reverse, chop (shuffle, stutter, reversed slices), filter low-pass .. open .. high-pass, and PEDALS:
  the track's own pedalboard with every LIVE pedal
- [x] STRETCH (K2 on an audio track or a sample loop, 18 Nov): the 90s sampler's time-stretch – 1/2x to 8x longer, the
  pitch kept; GRAIN 5-80 ms (short slices buzz, the "modem" sound), SMOOTH from a hard cut to crossfaded slices, BITS
  full / 12-bit / 8-bit with the rate lowered
- [x] Input channel (LIVE): IN 1, IN 2 or IN 1 + 2 stereo as a track; pedalboard with filter, drive, fuzz, chorus,
  flanger, tape (add, remove, reorder, bypass); MONITOR (dry or through the pedals)
- [x] LIVE pedals for voices: autotune (snaps to the band's scale), harmoniser (third + fifth in key), vocoder (14 bands on the band's chord)
- [x] FOLLOW: the band listens to the input – what you sing or play over 4 bars becomes the key and chords of the next 4
- [x] MENU: the starting groove's settings, the system, the credits; < > step the tracks, A tempo, B swing
- [x] A bolder mix: glue compressor and ceiling on the master, width on the harmonic tracks, a ping-pong delay
- [x] PEDAL page (MENU): footswitch and expression set per track, working on the selected track; AUTO by role (keys:
  sustain + expression, drums: mute + energy, input: CATCH kept as audio hands-free + wah); also solo, bypass, follow,
  tap tempo, play / stop, density, bright, mood, pump
- [x] PHONES: MENU > HEADPHONES = PRIVATE CUE puts previews, the CATCH click and cued tracks (ENTER on the main page; a
  muted track plays on for the phones only) in the headphones alone; OCT - / + shows where the keys are
- [x] Input type per input on LIVE (SHIFT + INPUT): LINE, MIC or HI-Z, and IN 1 + 2 linked as one stereo input
- [x] Pitch bend (2 semitones), mod wheel (vibrato) and aftertouch (brightness) from MIDI on the tracks, out again with their notes
- [x] MENU: a row that opens the VIBE's firmware library
- [x] MIDI as on the FM-1 firmwares (docs/MIDI.md): bend over RPN 0's range, smoothed, drums not bent; CC 1, 7, 10,
  11, 64, 74, 91, 93, 94, 120, 121, 123; aftertouch; Program Change picks the track's sound
- [x] MIDI learn, as on the FM-1 firmwares: SHIFT + ENTER, a knob (level, pan, pump, energy) or a pad (mute), then
  the controller; 16 CCs on any channel, saved; listed and cleared on the MIDI page
- [x] Delete a track: SHIFT + F6, twice (any track: synth, sample, audio, the input); muting an audio track or the
  input fades it out (it played on before)
- [x] Played by hand (keys, pads, MIDI in), a track's own part rests for the rest of the bar, and for every bar a
  key is still held at its line
- [x] HAND PLAY page (MENU): a track you play rests its own part for the rest of the bar and then 0 (plays along), 1,
  2 (default), 4, 8 or 16 bars after your last note; it comes back at the next bar line, 4-bar line or section /
  pattern, at once or fading in; pads on drums take the beat over or play along; the other melodies play on, softer or
  rest; notes from MIDI / the DAW take over or play along; the track list shows HAND and the bars left
- [x] At start the band waits for PLAY (MENU > AT START), so settings come first; the keys and pads play at once
  (house rule 1): the pads start in PLAY mode and the keys on the first keyed track
- [x] Samples: media browser (ADD), WAV 8/16/24/32-bit and float, preview in tempo, load as LOOP (bar-locked), HIT, or PLAYed as a role (pitch found by itself)
- [x] Samples, more: KIT loads a folder as a drum kit (drums known by name) or, with note names, as a multisampled
  instrument; SLICED cuts a loop where it hits and plays the slices on their steps at any tempo; favourites; sort
  by name or size; drag & drop onto the plugin or browser window
- [x] Sampling: CATCH takes as samples (SHIFT + SEED), RESAMPLE 4 bars of the mix (SHIFT: the selected track) into a
  loop track, GRAB the input's last seconds (silence trimmed) – each named by what Overfall hears and saved as a WAV
- [x] Tracker-style extras: the TRACKER page on sample tracks (bits, rate, arpeggio 0xy, slide, ping-pong while held,
  retrigger) and a CRUSH pedal for every board

## 0.3 The rest of the band

- [x] Engines: PHYSICAL (plucked string, marimba, vibraphone, bells, kalimba, flute and pan flute – modelled) and
  WAVE (8 wavetables of 8 frames, made at start: basic, pulse, vowel, digital, organ, glass, sync, growl); 18 new
  sounds; SHIFT + knob 4 picks another sound for the selected track
- [x] Engine: GRAIN – clouds of up to 8 grains a voice from three sources made at start (voices, glass, breath:
  CLOUD PAD, CHOIR, GLASS DUST, BREATH) or from a sample (LOAD AS GRAIN)
- [x] Composer: the song form – LOOP or a form (AUTO, POP, CLUB, HIP HOP, AMBIENT, JAM) of sections (intro, verse,
  pre, chorus, break, build, drop, bridge, outro), each with its players, push, chords and a drum fill into the next;
  the build's roll and sweep; a key change on the last chorus; 13 scales (curated or all); MENU: FORM, SECTION (ENTER:
  next), KEY CHANGE; the top bar shows the section; resting tracks dim
- [x] Song form by hand: patterns on the pads and the song's slots (SONG, SCENE pads – 0.4)
- [x] Siren Space (SPACE, F4): angle, distance, height and width per track, moving still / orbit / sway / fly-by in
  time with the bars; placed by role when a groove starts, by hand on the knobs or the pads as a floor plan; ROOM size,
  tone and AMOUNT; speaker-safe (the ear delay on the low band only: the mono sum within 0.05 dB of plain panning)

## 0.4 Perform and keep (0.4.0: 15 November 2026)

- [x] The track's page (DATA push): its sound alone as a scope and a spectrum; VOL, INSTR, TRANSPOSE (octaves),
  VARIATION (other notes from the same sound); links to SOUND, ARP/GATE, FX, SPACE, FEEL
- [x] SOUND (K1): every engine's panel as pages of four big knobs (DATA or < > the page, knobs 1-4 its settings,
  DATA push the page as the sound had it); ENV (K2) is its envelope row; TAPE on an audio track, TRACKER on a sample track
- [x] ARP / GATE (K4): an arpeggiator (up, down, up + down, random, as played, chord; 1/4 .. 1/32 and triplets; 1-4
  octaves; length) on the part's chords and on held keys, and a trance gate (a 4-16 step pattern on the pads, 1/8 ..
  1/32, depth, smooth) on any track, the audio and the input too
- [x] FX (K5): every track's own pedalboard (LIVE's pedals), not only the audio tracks'
- [x] LFO (K3): two per track – sine, triangle, ramps, square, random, drift; in time (1/16 to 8 bars, locked to the bar) or free (Hz); to the level, the place, the pitch or any SOUND setting; kept in sessions and patterns
- [x] Mixer: LED meters (green / amber / red, peak hold, clip LED)
- [x] CHORDS page (SHIFT + F5, MENU > NOW PLAYING): the progression by hand, a chord per bar within the key (I-VII),
  4 / 8 / 16 bars; pads 1-7 put a chord in and step on; yours once changed (LOCK: nothing rewrites it, every section
  plays it), SEVENTHS, COPY 1-4, NEW (an idea), 16 slots to SAVE / LOAD; the chords' tracks as long as the progression
- [x] ADD (F1) for any track: ready-made ones that play along at once (string bed, reeltape flutes / choir, brass
  stabs, organ, keys, pizzicato, arpeggio, gated pad, marimba, bell and flute melodies, sub / busy bass, shakers, drone,
  choir cloud), the eight roles, your own synth (INIT, no notes), a sample, a take, the live input
- [x] REELTAPE engine (a tape keyboard in the spirit of the 1960s ones): tapes of strings, flute, choir, brass; TONE, WOBBLE (wow and flutter), AGE (hiss, duller,
  drifting), ATTACK, LENGTH (the tape runs out, 8 s as the real one), RELEASE; four sounds and INIT REELTAPE
- [x] Sound design: INIT ANALOG / FM / WAVE / PHYS / GRAIN / DRUMS as plain starts (in INSTR, or SHIFT + F5 on SOUND;
  never picked by the composer); SAVE (F5 on SOUND) keeps the track's sound as one of 32 of your own, with a name –
  in INSTR on every track it suits, saved on the device; SHIFT + ENTER twice deletes one
- [x] SEQ (K6): the part as a piano roll (yours bright, the composer's dim), the pads as one bar's 16 steps (empty: the
  pen note goes in, with notes: cleared), knobs bar / note / length / velocity; REC records the keys into the part
- [x] REC page (MENU, F5 on SEQ): OVERDUB (default) / REPLACE / CLEAN, quantise 1/16 / 1/8 / 1/4, length (the part's
  or 1-16 bars), count-in 0-2 bars with a click, LOOP (each pass adds; UNDO takes the last pass back); recorded notes
  are the player's – the composer never rewrites them
- [x] Cue on SHIFT + DATA push, with its own switch (MENU > CUE); main knob 2 is INSTR, the place is SPACE's
- [x] HOME again: every track's scope; again: the mixer (level, pump, energy, width; pads mute)
- [x] The step line on every screen: the bar's 16 steps under the top bar (the step now lit), and a hairline with
  the place in the pattern (the 4-bar loop, or the section's bars in a song form)
- [x] MIDI learn for INSTR, TRANSPOSE, VARIATION and every SOUND and ARP / GATE knob (TONE included)
- [x] The wheel: faster on long lists; TAPE: the loop points (DATA moves, SHIFT + DATA sets the length); TRACKER:
  walks the steps (DATA push plays one); DATA push on SPACE (back to the middle), FEEL (the last control to the
  middle), LIVE (the pedal on / off)

- [x] Patterns and the song (F6 SONG): a pattern is the whole band as it is – parts, sounds, mix, feel, Siren Space,
  pedalboards, ARP / GATE, TAPE – with its chords and the section it was caught in; 16, one per pad. The song: slots of
  a pattern and how many times it plays (P01 x2, P03, ...), insert, delete, LOOP or stop at the end; a held pattern or
  the song is never rewritten by the composer (FREE gives the band back to it); saved with the session
- [x] Building a groove pattern by pattern: F6 KEEP (the band into the next pattern, in the sequence, held), NEXT (a
  copy after it, to change), changes stick to the pattern you're in, pads on PATTERNS jump between them
- [x] SCENE pads (SHIFT + pad 4): a saved pad plays its pattern from the next bar line, an empty one saves, hold saves over
- [x] NEW SONG (MENU > STARTING GROOVE): a song set up step by step – STYLE (15 styles: house, tech house, deep house,
  French disco, eurodance, trance, ambient techno, oldskool, 80s pop, synthwave, lo-fi, Latin, jazz, chamber, drum &
  bass; SURPRISE; your templates) -> TEMPO & KEY -> FORM (ready forms, sections inserted, deleted, retyped, any length)
  -> TRACKS (parts and sounds) -> CHORDS (4 / 8 / 16 bars) -> DONE (build it, or keep it as TEMPLATE01 ...); each
  style has its own beat and bass line (four to the floor, disco, breakbeat, 80s with tom fills, son clave and tumbao,
  sparse, drum & bass; offbeat, octave, rolling, anticipated, sustained and walking bass)
- [x] A NEW EMPTY GROOVE (MENU > STARTING GROOVE, ENTER twice): no tracks, the key, scale, tempo and chords that
  played stay – a song of your own from nothing, track by track with ADD
- [x] The Overfall Pack (pack/, on the card or a stick): Steinway, upright piano, trumpet, trombone, horn, violins,
  cellos, flute, clarinet, tenor sax, harp, upright bass (looped where they sustain), four drum kits; CC0 and CC BY,
  found by itself, loaded when a sound asks for it
- [x] The sound library: 222 made sounds (6 moods x 6 parts x their kinds: "DARK MELODY SAW") on top of the built-in
  ones; SOUNDS (TRACK F6) finds any sound by mood, kind, style and part and plays each one as DATA walks the list
- [x] Bigger text on every screen (Overfall's own sizes, 16 / 18 / 25 px)
- [x] Sessions saved on the device (MENU > SESSIONS): 8 slots and the host's own, everything a session is – tracks,
  parts, sounds, feel, form, Siren Space, pedalboards – with the samples it uses and its audio takes kept whole, so it
  plays again without the stick they came from; AT POWER-ON: the last session or a new groove
- [x] EXPORT (MENU > SESSIONS): the song as a file of its own (".overfall": the whole session with its patterns, song,
  samples and takes) and as WAV to finish the mix elsewhere – the whole song (its form played once, or the song of
  patterns) or N bars, then a 3 s tail; the stereo mix (after the master) and stems (a stereo WAV per track as it sits
  in the mix, plus FX: the room and the delay; together they make the mix before the master), all the same length;
  STUDIO (32-bit float), 24-bit or 16-bit (dithered); played once in real time from the top, more passes when there
  are more than 7 files (each pass the same song); into "VIBE FM/overfall/" on the media, a piece per frame
- [x] IMPORT: a ".overfall" song back, picked in the sample browser or dropped onto the window (MENU > LOAD: IMPORT)
- [x] Ableton Link, leading (16 Dec; SDK 31): PLAY, STOP and the tempo go to the session – only what is pressed, turned or
  tapped, never THE DEMO's or a groove's tempo. Clock source LINK: a session that shares only its tempo is followed
  too. A session that left or a clock unplugged no longer leaves PLAY dead. Simulated; not yet on a VIBE
- [x] MIDI, CLOCK & CV page (MENU): clock source AUTO / INTERNAL / MIDI-DAW / CLK IN / LINK, MIDI clock out
  with START / STOP, notes out per track on its own channel, knobs as CC, MIDI thru, notes in by channel or OMNI,
  one track on CV + GATE (1 V/oct) or GATE as a clock
- [x] CLK IN page (MENU): the sync standards – 1, 2 (Korg volca, Pocket Operators), 4 (16th steps, Eurorack), 8, 12
  (Roland CR-78), 24 (DIN Sync24), 48 (Sync48: Korg DIN, Linn), 96 PPQ; tempo half / as is / double; started by the
  pulses or by PLAY on the next pulse; stopped after AUTO (4 pulses missed) or 0.5-4 s; a new run at bar 1 or keeping
  the place; tempo tight / normal / smooth; the pulses shown as they come (light, tempo, count, who leads)
- [x] Saved with the DAW: the session kept in the project when the host asks (VIBE_EV_SAVE), back when the project
  opens (and on the VIBE, when it saves before switching off)

## 0.5 Feature freeze (by 22 November; 0.5.0: 19 November 2026)

Overfall has its features; from here it is testing and fine-tuning. Only what is cheap still goes in.

- [x] The session format frozen for 1.0 (format 100, docs/DESIGN.md): fixed sizes with room to grow, fixed sound
  numbers; from here older sessions are upgraded, not refused
- [x] MOOD (EVERY TRACK) under NOW PLAYING; STARTING GROOVE is NEW GROOVES, its settings marked NEW:
- [x] A controller's BANK - / +: the host steps K1-K6, F1, F5, F6 and MENU by itself (no vibe_areas needed)
- [x] DROP / FILL (SHIFT + pad 3): FILL (another kind every press: a snare roll, toms, a kick stutter, an open hat, a
  gap, a 32nd roll, a tom roll; soft ones in the soft styles); DROP DRUMS / BASS / BOTH / THE BAND (pads and SFX stay)
  from the next bar – a tap one bar, held as long as held, a double tap until tapped again, the drums back with a fill
  and a crash; RISER (noise over 4 bars), SWEEP (the band's filter down over a bar), TAPE stop (held); held: beat repeat
  1/4, 1/8, 1/16, 1/32; one-shots KICK, SNARE, CLAP and STAB (the band's chord)
- [x] FOCUS (SDK 10): every knob value and every soft key on a page is a stop – ENTER or DATA held 0.6 s (or SHIFT +
  DATA turned) shows the frame, DATA walks, ENTER presses the key or takes the knob (DATA turns it), RETURN ends; in the
  plugin and the browser a click on a key or a knob does the same – for small controllers such as an MPK mini
- [x] EXPORT's RATE (knob 4): as it runs, or an industry standard – 44.1 kHz (music, CD, streaming), 48 kHz (video,
  broadcast), 88.2 / 96 kHz (high resolution) – converted with a Kaiser-windowed sinc (32 taps, images below -95 dB)
- [x] The stage (SDK 23): a 1280 x 720 live mixing view of its own in the plugin and the browser – key, chord,
  section, BPM and PLAY / STOP; every track as a channel strip (name, sound, fader, meter, dB, MUTE, SOLO); the FORM
  with its playhead and the chord row; click a track to select it, drag or wheel a fader, click M / S / PLAY
- [x] CATCH from keys and chords (19 Nov): the keys or a MIDI keyboard played during a take are the take (exact,
  chords kept); chords played into the input are heard as chords (chroma per bar); CALCULATING after the take; the
  key and a chord per bar, TRACK / SEED / BOTH as ever, the track an E PIANO for keys
- [x] CHORDS on the GROOVE's FORM tab (19 Nov), once SEVENTHS on / off: TRIADS · 7THS · 9THS · 11THS · 13THS, each as
  far as the chord takes it in its scale (no b9, an 11th on minor chords or as #11, a 13th only as the major sixth);
  pads and plucks a seventh at most; the composer never goes past 7THS by itself
- [x] One sound per track throughout a composition (19 Nov): sound, mix and effects go into every pattern of the
  composition when the band moves on and before a save; notes, mutes, FEEL, ARP, TRANSPOSE stay per pattern
- [x] DAW parameters and song position, the mixer convention (level, pan, mute, solo, select per track as parameters
  for a Mackie Control): 249 parameters (daw_init, of_ui.h); the position from vibe_transport() – more inputs and
  outputs on an audio interface: after the contest

## 0.6 Sound (until 29 November)

- [x] Every sound about as loud as the next: tools/mklevels.sh plays each made sound on its own (C2-C6, a kit's six
  drums) and writes a trim per sound into overfall/of_levels.h – tonal sounds to -15 dB RMS (their three loudest notes),
  no single note's peak past -3 dBFS, kits kick and snare to -9 dB; PHYS was about 10 dB hot (bells, mallets and
  plucked strings peaked to +8.5 dBFS on one note), drones, soft pads and the tapes up to 9 dB quiet; your own sounds
  take their engine's trim. Run it again after a sound changes
- [x] Nature for the SFX track, modelled in PHYS (MODEL RAIN, DROPS, WATERFALL, THUNDER): RAIN (hundreds of tiny drops
  over the spray's hiss, gusts, the roof below), WATERFALL (three noise bands churning on their own, bubbles in it),
  DROPLETS (drips ringing two octaves over the key, a cave's echo), ROLLING THUNDER (the crack, then swells rolling in;
  held, another roll now and then). One voice a track, carried over from note to note; AMOUNT / HOW MANY / OFTEN,
  DEPTH / ECHO / SUB, BRIGHT, SPREAD, DROP / ROLL, RELEASE. Ready-made in ADD; a rolled groove never picks them

## 0.7 Hands-on (until 3 December)

- [x] The LIVE workflow overhauled (asked 24 Nov; done with the one-map LIVE of 25 Nov, see 0.9): the LIVE page (DRUMS / BAND / SCENES, HOME F3) as a whole; e.g. FADE
  and THE TRACK show on DRUMS, where they do nothing, and THE TRACK is not where the one-shots go

## 0.8 Polish (until 6 December)

- [x] 29–30 Nov: tracks (were lanes / layers); touch (tap a track, a page, a list row); A and B as the SDK's UI-GUIDE
  (A the track, B its sound, SHIFT: tempo and swing); REC on a track records notes (not on HOME); SLICES; a sample
  track's TUNE, PLAYS TUNE and ON STEPS (TAPE went); the INSTRUMENT list (ENTER keeps, RETURN puts back); the classic
  sounds in tune; IDLE: next to no CPU while stopped; the videos
- [x] 1 Dec: controls that did next to nothing gone (measured per style and track, OF_KNOBCHK): FEEL's MOOD and COMPLEX
  (the styles keep them inside), DENSITY / BUSY not on a pad or SFX; a bass's BUSY now writes pickups
- [x] 2 Dec: a pattern is what you saved – no edits that stick, no sounds carried between patterns; SAVE is F2 on GROOVE
  (NEXT to PATTERNS' F3); a pattern is what plays – sound and mix are the track's, as Ableton and the MPC (another
  style's pattern: as saved, so THE DEMO stays); later: motion recording per pattern; STYLE on GROOVE's first page (knob 4, F6: a list), KEY on the KEY page only; F1–F4 with nothing of their own step the knob over them (SHIFT: back)
- [x] 2 Dec: SLICES page – SENSITIVITY, CUT (hits, 8, 16, 32), per slice PITCH, LEVEL, REVERSE; CHOKE; CHOP (a slice on
  the keys); GENERATE chops a SLICES track anew
- [x] 3 Dec: DENSITY on the drums of every style (the fixed ones too: 80s, synthwave, jazz, big band, fanfare, nu-metal –
  hats, ghosts, comping, the cadence, the double kick); measured 13–60 %, was 0 in seven
- [x] 3 Dec: warm before harsh – a new track or groove picks its sound with warm ones six times as likely, harsh ones
  (BRIGHT, SYNC, VOWEL, WOBBLE, DIGI, PPG, DIST, METAL…) at 0.15; a style's own named sounds as they are
  – STEP BY STEP too: a track's sound picked so (it took the list's first), and turning SOUND shows the warm ones first
  – SURPRISE picks the same way (it picked evenly); ADD's KEYS now on E PIANO (was PPG KEYS), ARPEGGIO on HARP (was DIGI PLUCK)
- [x] 4 Dec: TRUGSCHLUSS – the deceptive cadence before the last chorus and at the song's end (V vi IV V), more with COMPLEX
- [x] 4 Dec: THE OVERFALL SONG – THE DEMO's opening arranged into a whole song of 3:25 (68 bars of 5/4 at 100, ending by
  itself), built in (packed in 12 KB beside THE DEMO), second in LOAD A GROOVE, a groove of yours once in
- [x] 7 Dec: COMP on the MIXER (SHIFT + knob 1) – the bus's glue, 50 % as always, never louder; FM: OP 1's LEVEL, DECAY, SUSTAIN work (they were worked out and then left out – GRAND PIANO, FM PLUCK, MALLET now die away as meant)
- [x] 10 Dec: LEAD PHRASES (a composed LEAD moves on in 4-bar phrases from PLAY, over the CHAIN too; only what plays) and
  six ARP modes (DOWN + UP, CONVERGE, DIVERGE, THUMB, PINKY, STRUM; ADD's ARP by ENERGY and DENSITY), from Overfall FM;
  ARC's LENGTH starts SHORT
- [x] 10 Dec: playable on the VIBE FM Mk1 – no ◀ MENU ▶ or ENTER needed (MENU on HOME's round, UNDO / REDO on SHIFT +
  DATA, the ENTER-only actions on a push or a named F key, PUSH on the screens); Try-Overfall's emulator drawn as the Mk1
  (tools/emu.py); MANUAL, cheat sheet, MIDI.md, DESIGN, README
- [x] 6 Dec: a setting that depends on another shows when that one lets it (SOUND: BLEND, ENV > CUT, FM levels,
  WAVE's envelope and LFO, GLIDE / TIE by VOICES, PHYS VIBRATO and BODY; SPACE: SPEED, DEPTH, HEIGHT)
- [x] 6 Dec: YOURS NOW – a composer's track edited by hand says it turned ON REQUEST (and how to give it back)
- [x] 6 Dec: settings shown where they do something – no DENSITY on TAKE/ANSWERS, no BRIGHT/TONE on a drum kit, a
  sample, grains, no SWING on triplets/fives/32nds, nothing on INPUT/AUDIO, PUMP only with a kick; DENSITY in a
  pattern rewrites the composer's track (NOT SAVED); SWING in 6/8, 12/8, 5/8, 7/8 (and eighths in 3/4, 5/4);
  GENERATE gives a little HUMAN per role
- [x] 5 Dec: STOP at power-on – it stops the Christmas jingle (only PLAY did), and it pauses a band that runs even when the view thought it stopped (it went back to the top and played on)
- [x] 4 Dec: the SCOPES' bars fall when the music stops (resting, the engine left them as they were: they hung)
- [x] 4 Dec: the LEAD sits on top – the composer gives it 0.70 (was 0.58: +3.3 dB; ~3 dB under the drums, 1 under the bass, 4 over the chords)
- [x] 4 Dec: the MENU's sections fit the panel (the last one and its line ran over the F-keys)
- [x] 4 Dec: CARRY ACROSS – whatever you change in a generated piece goes into every pattern the composer made (one you
  SAVEd stays as saved, 3 Dec) (an added track vanished at the
  next pattern): field by field after each command (the sound, settings, mix, a track added or deleted, tempo, key);
  EDIT's steps, GENERATE, VARIATION, KEY, SCALE, CHORDS done again in every pattern (each section's notes stay its own);
  UNDO takes it back out (those keep the patterns); NEW, STEP BY STEP, ARC, PATTERNS, STYLE, a load: the arrangement
- [x] 4 Dec: MELODIC EDM – 90 BPM, minor, i bVI bIII bVII, FOUR and SUSTAIN, PAN FLUTE, GRAND PIANO, TRANCE ANTHEM pumping hard, PLUCK, SUB BASS, the club form (intro, build, drop)
- [x] 4 Dec: TRAP – a ROLL per step (X2 X3 X4 X6: the 1/32 and 1/64 hats; in the step's spare bits, the size stays; EDIT: F2,
  drums knob 2), BEAT TRAP (half time, rolls with DENSITY and COMPLEX, a snare roll into the next), BASS LINE 808 (on the
  kick, held, octave jumps), the 808 BASS sound (a sine that glides), the style TRAP (140, minor / Phrygian, 808, warm pad,
  E PIANO, KALIMBA, SOFT LEAD)
- [x] 3 Dec: REC timing – a note is placed where it was HEARD (vibe_event_heard; else the output's latency), the count-in's
  last eighth counts as beat 1, and REC starting the band counts in a full bar (its first bar line ended the count-in)
- [x] 3 Dec: phases in turns, not growing seconds (after minutes to hours a float can't step 1/SR, the movement stops or
  jumps): REELTAPE wow (per track), flutter, choir drift, the tape's seconds capped at 4096 s; WAVE's LFO; PHYS flute vibrato
  (wrap at 2 s), scratch strokes, vibraphone fans, strike time (stops at 1 s); TRACKER's arp clock (wraps at 1.2 s).
  THE DEMO: identical for 2 minutes, then only rounding (level within 0.002 dB) – its hash now 2eaba043
- [x] 3 Dec: the load check – a groove from the card is looked over before it plays (session, patterns, the chain, the
  audio slots, the kits): every field put back in range; too much damage or a file cut short: FILE CORRUPT, not loaded
- [x] 3 Dec: counters past their top, checked (a standard check, every release): every 8- and 16-bit counter counted up,
  the 32-bit ones per sample or step, the rings. Fixed: the grooves' order (16 bits, on every load and save) renumbers
  1..n before its top, the REC pass count stops at 255. Safe: the bar and section counters reset, the step counter
  rebases each cycle, the rings are powers of two, the change counters (feedback, pad flashes, store) are only compared
  equal or not, times are 64-bit frames
- [x] Measured within budget with vibe-check (6 Dec: mean 6 %, 99.9th 26 %; the peaks were the machine – no block slow twice)

## 0.8.5 The test round (10–13 December)

What 0.6 to 0.8 left open, all of it testing by hand (moved here 10 Dec); the test list is docs/TESTPLAN.md › 0.8.5.

### From 0.6

- [ ] Played through by ear and tuned: the 222 made sounds (6 moods x 6 parts), the built-in ones, the 15 styles'
  beats and bass lines, the Overfall Pack's levels and envelopes, the LFOs' ranges

### From 0.7

- [ ] Tested by hand: saving and loading sessions with an audio take (a CATCH take and a sample loop) in them, which
  the test player cannot record; IMPORT and EXPORT (song file, mix, stems, every format); NEW SONG with every style,
  with and without the pack; A NEW EMPTY GROOVE built up from nothing; a long session; the plugin and the browser

### From 0.8

- [ ] What 0.6 and 0.7 found, fixed
- [ ] Every page checked at the bigger text sizes (TRACKER and the sample browser too)
- [ ] Measured within budget in the browser (Try-Overfall: LOAD bar, no crackles)

## 0.9 Release candidate (by 14 December)

- [x] MENU > SESSIONS > LOAD A SONG FILE (.OVERFALL): the sample browser opened at the first VIBE FM/overfall
  that has song files, home after loading, a song of patterns ready to play; the menu's sections in the big size
- [x] LOAD A GROOVE (20 Nov): one screen from the start page and MENU > SESSIONS (once LOAD A SONG FILE) – PLAY THE
  DEMO, the filled saved slots with key and tempo, the song files; a push loads; RETURN: the start page
- [x] The start page begins with an empty band (20 Nov); THE LAST SESSION in LOAD A GROOVE; a DAW's project (the host's
  own save) still comes back
- [x] ADD > YOUR OWN SYNTH opens on SOUND (20 Nov: it fell back to TRACK before the new track was there)
- [x] COMPOSER (the GROOVE track's knob 4, its TEMPO tab, MENU > NOW PLAYING): EVOLVES (as ever), SONG ONLY (the
  sections move on, the parts do not vary), HOLDS (nothing changes by itself), OFF (18 Nov: no sections, no variation
  on repeats, no fills – only what you play and a WRITE you ask for; MANUAL starts with it, a new composed groove or
  song turns it on again); kept in the session
- [x] PEDAL WORKS ON (19 Nov; MENU > PEDAL, F2): the selected track, LIVE 1 or LIVE 2 – pinned to a channel the feet
  stay there whatever the hands pick; BYPASS, WAH and CATCH work on that channel's own board and jack
- [x] LIVE 2 (19 Nov): a second input channel – mono, IN 1 or IN 2, its own track, board, DRY and meters (a guitar on
  one, a mic on the other, each through its own pedals); < > on the LIVE page switch LIVE 1 / LIVE 2; FOLLOW and the
  stereo pair stay LIVE 1's; the tracks say LIVE 1 / LIVE 2 and the jack
- [x] Heavy pedals (19 Nov): two VOCODERs and two HARMONYs in a session at most – ADD refuses a third; a loaded session,
  song file or its patterns with more: the rest on bypass, visible on their boards; the audio plays any excess dry. The
  pedals lighter: pitch detection staggered per board and on every other sample, HARMONY's intervals per pitch,
  VOCODER's carrier and the knob-only numbers once a block
- [x] Navigation (19 Nov): < > the page before / after wherever there are pages – a track's pages (held: the first /
  the last), TAPE / STRETCH, LIVE 1 / LIVE 2, NEW SONG's steps; the track on a track's page (HOME, FEEL, SPACE,
  TRACKER); elsewhere a step through the list, as DATA (the MENU's items, the start page, ADD, the browsers); SOUND's F3 / F4 page keys gone (< > do it). ENTER gives the wheel to the page only where it has a job
  there (CHORDS, PATTERNS, TIMELINE, SEQ, a pedal), framed; elsewhere it says how to move on
- [x] SELECT pads (19 Nov; SHIFT + pad 5): pad n picks track n, lit in its colour; MANUAL keeps the pads in PLAY when the
  band starts (they stay instruments)
- [x] UNDO / REDO (18 Nov; SHIFT + < / SHIFT + >): 24 steps of everything that changes the session – sounds, steps,
  the mixer, pedals, tape, space, ADD and DELETE, the composer's writes, a NEW groove, NEW SONG, TIME SIGNATURE, pattern edits
  (the patterns in use kept with them, a pool of 40); a knob turned is one step; the band plays on; a load starts
  afresh. Not undone: playing, mutes and solos, scenes, drops, the transport, the live input, REC passes (SEQ's UNDO)
- [x] ADD › ANSWER (22 Nov): listens to the picked track if melodic, else the first melodic one; none: NOTHING TO ANSWER
  YET; the toast names it (TRACK 08 ANSWERS BASS), HOME shows the new track; the pads stay PLAY with an ANSWER track (the
  band running switched them to MUTE: nothing reached it), its row shows its answer's notes
- [x] Without pads, ENTER and MENU (the VIBE Box – HARDWARE.md, 23 Nov; the SDK reports 16 pads everywhere, so for every
  device, the pads stay): SHIFT + F5 on HOME the MENU, MENU › MIDI LEARN, the mixer's K1 MUTE / K2 SOLO; LIVE: DATA picks a
  row, K1-K4 play it (held as pads), F3 SCENES (the patterns); SEQ: knob 1 the step (bar.step), DATA pushed sets it (SHIFT +
  knob 1: a bar); GATE: F4 STEP >, F5 SET; PATTERNS: SAVE then PUSH saves on knob 1's, SONG: PUSH adds PATTERNS' pick.
  Not: the PLAY KEYS' octave (SHIFT + - / + is UNDO / REDO)
- [x] SDK 28 (24 Nov): vg_text no longer hangs on a missing glyph; PLAY KEYS – Overfall's own (vibe_play_keys(0)): SHIFT +
  K1-K6 the groove's KEY and SCALE (all thirteen; the VIBE's list has ten), as key notes on the track picked; SHIFT +
  RETURN locks them. Measured: F MIXOLYDIAN, K1 F, K3 A
- [x] FOCUS (a long DATA / ENTER press) off over every list (pedals, PRESETS, SAVE, ADD, the browsers, START, MENU, NAME, the wizard, EXPORT): it walked the knobs and the list stuck; elsewhere a toast says when it goes on or off
- [x] A sample track to REC into (25 Nov, asked): ADD > A SAMPLE adds an empty one (the track at once); REC on it records
  IN 1 / IN 2 from the next bar, REC again stops on the nearest bar line: the take is its sample, a loop in tempo (1, 2,
  4, 8 bars, the rest silent), TRIM opens to cut it, BACK: the track. REC again: recorded anew. Measured: 2 bars at 103
  BPM 4.66 s, 1 bar at 99 BPM 2.42 s. A card's samples: the SAMPLES page
- [x] With the GROOVE picked nothing plays (24 Nov, asked): the pads mute (tap) and solo (hold) the tracks, the keys say
  "PICK A TRACK TO PLAY IT"; a track picked: they play it as before
- [x] Names (24 Nov): every generated groove (GENERATE, COMPOSE, STEP BY STEP) is named once made; the number is one
  past your saved grooves of that name (and the one playing) – no counter, a groove never kept takes no number
- [x] Not every chord extended (24 Nov, asked): in every four bars one chord (the 2nd or the 4th) wears the seventh,
  ninth or more – now and then two; the rest are triads (a dominant keeps its 7th; MOOD's tension too only there; your
  own chords as you set them); the names on screen the same (ext_bar_ok, both sides)
- [x] CHORDS: turning a chord shows the list (24 Nov) – the key's I-VII first, then from outside it (violet), the one
  picked lit; numerals are degrees of the key (PHRYGIAN: II, not bII; outside it: #II, bV), on the bars too
- [x] Everything is a groove (24 Nov, asked): no "song" on any screen or in the cheatsheet – COMPOSE A GROOVE (named
  Groove001 too), the GROOVE FILE, NEW GROOVE (STEP BY STEP); the order of patterns is the CHAIN (HOME F6, the tab, PLAY /
  STOP). Only texts changed
- [x] A new groove starts clean, always (24 Nov, asked): NEW, a NEW SONG (STEP BY STEP), an empty groove and a load –
  nothing of the one before: the patterns and the song, UNDO's steps, the live inputs and their pedals, notes REC, the
  arpeggios, every LIVE effect (fills, drops, riser, sweep, repeat, tape stop, faders), a take and its UNDO; on the pages:
  the tracks' tape and pedals, the track picked, the cursors (groove_clean, ui_groove_clean)
- [x] STEP BY STEP kept the old groove's patterns and song (24 Nov, found: TIMELINE played the demo in a NU-METAL
  groove) – a new song now starts without them (the old groove saved first). Measured: demo, then NU-METAL: SONG 0 bars
- [x] THE DEMO is never saved (24 Nov, asked): change it all you like – no AUTOSAVE, no SAVE (it says so), not saved
  first when another groove comes, no song file in EXPORT (the mix and stems are fine); a song file of yours as before.
  Measured: the demo changed, 60 s on: nothing written (a groove of yours: slot 1). Also: STEP BY STEP made its song in
  the groove you had (AUTOSAVE wrote it over that one) – now the old one is saved first and the new song has its own
- [x] B on the GROOVE (24 Nov): with the GROOVE track picked, B skips through the song a section (a slot of the
  sequence) at a time, from the next bar ("SKIP: 3/8 BUILD"); a loop says so; elsewhere B stays SWING. Two toasts built
  on the stack (garbled text) made static: the skip's, and "50 GROOVES: … MADE ROOM"
- [x] TAP (24 Nov): the GROOVE track's second tab – F1 or a DATA push on the beat, the average of the last eight taps
  (two seconds still: anew), F5 /2, F6 x2, knob 1 TEMPO by hand. Measured: six taps at 0.5 s give 120 BPM
- [x] NU-METAL and NU-METAL BALLAD (24 Nov, asked): two styles (GENERATE A GROOVE STEP BY STEP, the SOUNDS filter,
  names NuMetal001 / NuBallad001), FORM POP: whole songs. A riff a groove (DS_METAL, BS_RIFF): drop-D power chords,
  palm-muted chugs on the tonic, the bass and the kick on it; calm or the ballad: chords held open, half time. New
  sounds (appended): DIST GUITAR, LEAD GUITAR (PHYS AMP GUITAR), CLEAN GUITAR (E-GUITAR), METAL KIT, SCRATCHES (PHYS
  SCRATCH: a record moved by hand, the fader), GRAND PIANO (FM), DIRTY BASS; trims measured
- [x] A PERC track's INSTRUMENT is the instrument in the kit (24 Nov): CONGAS, CLAVES, COWBELL, TAMBOURINE, TOMS, SHAKERS &
  RIMS (turning it writes the track for it; HOME and the stage show it); the kit is on SOUNDS (F6). ADD > PERCUSSION
  picks one at random (it was shakers only: hi-hats, as heard); SHAKERS & RIMS keeps its own
- [x] REC on a track (24 Nov): REC = audio in only. On a track page (SEQ too) REC records IN 1 / IN 2, from the next bar
  (a count-in when stopped); REC again ends on the nearest bar line. The notes replace
  the track's part at once; the review (KEY, OCTAVE, SNAP, NOTE heard in the track) has DONE, RETRY, UNDO (SHIFT: AUDIO,
  SAMPLE). REC on HOME, HOME F2 TAKE, ADD > A TAKE: a new track. An input track: a new track from its jack. Drums, audio: no.
  Length: REC ends on the nearest bar line; the track gets 1, 2, 4, 8 or 16 bars (a 1-bar take: a 1-bar track). A new
  track plays E PIANO, and INSTRUMENT works on it (any played track's sounds). Keys played meanwhile do not count; notes from keys or MIDI are SEQ's F1 REC. SEED is hidden. Measured: 15 notes into
  02 BASS, UNDO gives the part back
- [x] Turning INSTRUMENT on a track page shows the list of what suits the track (24 Nov), the one picked lit, 1.5 s
- [x] AUTOTUNE SCALE / CHROMATIC (24 Nov, F1 on the pedal): CHROMATIC snaps to the nearest of all twelve notes, so you may
  sing outside the band's scale (kept in the pedal's spare byte: files keep their size). Measured in F# MAJOR: C4 sung,
  SCALE B3, CHROMATIC C4
- [x] Groove names after the style (24 Nov): STEP BY STEP asks the name once built (the style chosen first), proposing the style's (Downtempo001,
  TechHouse001 …, each style counting on its own), COMPOSE A SONG Song001, the rest Groove001; a groove saved without a
  name its style's
- [x] Pedal knobs that choose (FILTER MODE, AUTOTUNE and VOCODER OCTAVE, HARMONY LOWER): one stop a detent (they moved 1 %: 33 detents to the next), named on screen
- [x] Percussion (24 Nov): CONGAS (muted, open high, low), COWBELL, TAMBOURINE, CLAVES, MID TOM – new sounds a PERC track
  plays only (62-64, 56, 54, 75, 47); the kits and their fills as before (measured: unchanged). ADD › PERCUSSION: CONGAS (a
  tumbao), CLAVES (the son clave, BOSSA's), COWBELL, TAMBOURINE, TOMS; AUTO percussion: LATIN congas, BOSSA claves,
  FRENCH DISCO and 80S POP a tambourine. Levels measured: congas -16 dB, claves -20, cowbell -21, tambourine -24. SEQ
  names them
- [x] LIVE page (23 Nov; HOME F3, SHIFT + pad 3 – DROP / FILL folded in): F1 DRUMS – ROLL, TOMS, KICKS, OPEN HAT
  fills picked, BUILD 2 / 4 bars (the snare 4ths to 32nds, louder, the kick on the beats, a crash after; BUILD knob: how
  hard – over 50 % the riser with it), FILL RANDOM, CRASH, KICK / SNARE / HATS / PERC out from the next beat, one-shots;
  F2 BAND – the drops, RISER, SWEEP, TAPE, FADE EVERYTHING, the repeats, FADE the track (DATA), BASS, HARMONY, MELODY.
  FADE knob: CUT, 1 or 2 beats, 1 or 2 bars. Measured: KICK out 15-20 dB less kick, back on the beat; the fades; the build
  10 > 14 > 17 > 24 snare hits a bar
- [x] The physical F keys say what the page's key row says (they kept HOME's ADD .. SONG on every page)
- [x] Pedals: MIX on knob 1 (and the pedal's left knob), at 0 when added – for live mixing; stored as before (files stay)
- [x] The METAL hats (BOOM, CLUB, TECHNO, TRAP KIT) 12-15 dB under the other kits' (measured, tools/mklevels.sh): gain
  0.30 -> 1.6, the six square waves started apart (all edges at the hit: a click) – now -29 to -33 dB RMS as the rest,
  peaks -8 dBFS
- [x] LIVE folded into the INPUT tracks (23 Nov): ADD › INPUT makes one (INPUT 1 on IN 1, INPUT 2 on IN 2, two at most);
  its TRACK page: INPUT (the jack), VOLUME, TYPE, HEARS; FOLLOW, GATE, FX, SPACE, DRY. FOLLOW on either input, one at
  a time (INPUT 2 got its own tracker for it); deleting the track ends its FOLLOW. HOME's F3 (LIVE) is free
- [x] The INPUT track's pages (23 Nov): it had none (TRACK, then pages outside the row: < > and DATA picked other tracks).
  Now a track's row: TRACK, a page per pedal (LIVE's board), GATE, LEVELS, SPACE; push on TRACK opens its pedals; the
  TRACK page's keys GATE, FX, SPACE only
- [x] KEY page (23 Nov): HARMONY became KEY, right before CHORDS – KEY, SCALE (every note to the new scale's same step,
  yours too), CHORD COLOUR, CHORDS, the key's seven chords along the top. The GROOVE's pages: a DATA push the next one,
  after the last home, as a track's (FEEL's back-to-the-middle: ENTER)
- [x] VARIATION (23 Nov): CHORDS, PAD, SFX and the plain DRUMS ignored it (their part chosen by the track's seed alone);
  now CHORDS another rhythm, inversion and voicing, PAD another inversion and voicing, SFX another interval and register,
  DRUMS another kick, snare or clap, open hats – 0 the part as made
- [x] COMPOSE A SONG (23 Nov): a start item – intro to outro by the composer, sections that come back evolved, the
  filters moving subtly with the sections; ARC on the GROOVE track: SHAPE, LENGTH, PEAK, KEY CHANGE, the song drawn
- [x] ANSWER (23 Nov): made on a track, it answers that track – what the track plays itself too, not only your hand –
  going on with its line (CONTINUE) every 2 bars (BEHIND); knob 1 set to WHAT YOU PLAY: only your keys, pads, MIDI,
  and it waits until you stop (IN TURN)
- [x] The walking bass (23 Nov): its step to the next chord a note of the key (the scale step beside the next root), not
  a semitone off it – it bit the chords held (the demo's jazz waltz on the organ); the demo made again. BANDCHK counts
  the notes out of key per track (OUTKEY), and with 4 or 5 goes through every style
- [x] The demo again (23 Nov): opens on DOWNTEMPO, the jazz waltz on the GOSPEL ORGAN, TECH HOUSE and COSMIC softer;
  a demo or song file only listened to is not kept as a groove (AUTOSAVE waits for a touch of yours)
- [x] DOWNTEMPO (22 Nov): a style – 88 BPM, a soft broken beat on its own FEATHER KIT (round kick, brushes, dark short
  hats), SUEDE BASS, WARM BLANKET, TINE PIANO, NYLON PLUCK, MORNING MIST, BREATHY FLUTE; wide, a long room, hardly
  pumping. STEP BY STEP: the FORM tab and the form names in the style list gone (every groove is a loop)
- [x] SOUND: F3 PRESETS – 100 hand-made sounds (analog and FM) in 11 groups, SOOTHING to ALIEN, heard as you scroll,
  PUSH keeps, RETURN puts yours back (of_design.h, numbered after the library: nothing moved); F4 RANDOM – every knob
  rolled within what stays playable. Levels measured (tools/mklevels.sh), the existing ones kept as they were
- [x] SOUND pages (22 Nov): in the order the sound goes (analog OSC, CHARACTER, FILTER, FILTER ENV, AMP ENV; FM ALGO,
  RATIOS, LEVELS, DECAYS, SUSTAINS, AMP), a map of them on top; each page a drawing of its knobs – the waves and what
  they make together, the filter curve over the live spectrum (a key held: it sweeps), FM's operators wired, envelopes
  with a live dot; the knob turned lights its part. Waves SINE, TRIANGLE, SAW, SQUARE. MIDI-learned knobs moved along
- [x] Grooves replace the slots (22 Nov): every groove its own place (50), AUTOSAVE keeps it, LOAD A GROOVE lists them
  newest first with F2 DELETE, a new or loaded groove saves the one before first; SAVE TO / LOAD gone from the menu
- [x] AUTOSAVE (18 Nov): every 45 s, if the session changed, it is kept in slot AUTO quietly (not on the start page,
  not while recording, saving, exporting or importing); power-on comes back to it; samples and takes already on the
  card are not written again; a save keeps what a load keeps, so the same session saves the same
- [x] Stress test (tools/fuzz.py: random hands, crashes, NaN, slow frames) and save test (tools/roundtrip.py: save,
  switch on again, save, compared byte for byte)
- [x] WRITE (a track's tab after SEQ): the composer writes on request – the bar on the wheel or the whole part, BUSY (as it is, 0..100 %), HEIGHT (octaves), your notes kept or replaced, F3 UNDO; per track COMPOSER AUTO (writes along) / ON REQUEST (only WRITE and VARIATION change its notes)
- [x] The envelope drawn: every sound page with ATTACK / DECAY / SUSTAIN / RELEASE / LENGTH / RING shows the note's shape, each knob's part in its own colour (the key-up or the tape's end marked), VELOCITY on as the softer copies
- [x] Two more styles: AMBIENT (no beat, 68 BPM, lydian, HALO PAD, CLOUD PAD, a DEEP DRONE under it, STAR BELLS, AIR, REEL CHOIR, everything far away) and COSMIC SYNTH (the 70s/80s synth records: a RHYTHM BOX, a SEQ SQUARE bass rolling, a STRING MACHINE, CS BRASS lead and stabs, a square pluck on the arpeggiator); seven new sounds after the built-in ones
- [x] AMBIENT made truly ambient: every chord held two bars, the pads and the drone held for the whole chord (no pulse), bells now and then off the grid, pads and drone never rest in a section, nothing pushes; it picks only smooth sounds (soft pads, drones, bells, air, a soft kit); the track shows a held chord in its second bar. LOUNGE is now Paris deep house with jazz (122 BPM, a soft swung four, walking upright, Rhodes, muted trumpet); the old bossa LOUNGE became BOSSA NOVA
- [x] HUMANIZE (FEEL's eighth control, per track, kept in patterns): each note up to ±15 ms off the grid (±8 ms on the beat), its velocity ±18 %, its length ±10 %, a chord's notes up to 4 ms apart – all at 100 %
- [x] TRIM (F5 on TAPE and on a sample track's page): the recording's waveform, A = the start, B = the end (SHIFT: 1 ms a click), THRESHOLD in dB, AUTO CUT takes the silence off both ends (5 ms of air before, 30 after), PLAY, RESET; a sample is cut in place (the whole stays until the session is saved), a CATCH take keeps its bars with the cut start on the downbeat
- [x] Power-on is empty while the start page asks; A RANDOM GROOVE (and AT POWER-ON: RANDOM, at the first PLAY) rolls when you press, so the moment is the dice. Chords: 40 progressions instead of 10, and half the time one written fresh (a walk where chords go where they like to go, ending leaning home); never the same twice in a row, the chorus and the bridge never the verse's. RETURN leaves the start page
- [x] Chord colour: chords from outside the scale and extended ones (Ebm11, E7, Abmaj7, Cm9…). A bar's chord is the key's degree or a root outside it, with its kind (major, minor, dominant, diminished, sus4) and extension (7th, 9th, 11th, 13th, add9); while a bar is written the scale under it becomes the chord's own (lydian, dorian, mixolydian, locrian), so every part plays its notes. 29 coloured progressions: borrowed (I IV iv I, I bVII IV, I V bVI bVII, bVI bVII I), secondary dominants (I II7 IV, I III7 vi IV), the Royal Road and Just the Two of Us, jazz (the backdoor, ii V I VI7), deep house (parallel m7, m11 up a minor third, i9 iv9, dorian i IV9), minor (Andalusian, iv9 VII7 v7 i, i bII); CHORD COLOUR per style (since 17 Nov an amount, OFF to 100 %: how often a chord from outside, how many ninths, from 70 % elevenths and thirteenths), on the FORM tab with SEVENTHS; CHORDS: knob 1 the key's chords then the roots outside, 2 KIND, 3 EXTENSION, pads 9-13 the roots outside the key; saved progressions keep their colour
- [x] Each style its own chords (researched): 82 progressions by style and weight – house's parallel minors and Kerri Chandler m7s, techno's one chord and i-isus4, deep house m9/m11, French house I-vi-ii-V in sevenths and the Discovery chords, Eurodance and trance i-VI-III-VII / i-VI-VII / VI-VII-i, synthwave's minor loops, lo-fi's ii-V-I and turnarounds, liquid DnB's i-VI-iv-v in ninths, jazz, big band blues, chamber cadences, latin's Andalusian, fanfare, ambient's I-bVII, cosmic mediants, bossa's IVmaj7-iii7-ii7-V7 and the Ipanema tritone sub. 85 % from the style, 15 % the general pool; CHORD COLOUR OFF keeps only those in the key. Chord length per style (Eurodance, trance, ambient techno, DnB, ambient, cosmic: two bars a chord, an 8-bar progression); extensions per style (lo-fi, deep, disco, jazz, big band, lounge, DnB, bossa: never a plain triad; techno, trance, Eurodance, latin: no more than a seventh; fanfare: triads)
- [x] PLAYS (a track's tab after WRITE): ONCE AT – off (it loops), every section's start, or one kind of section (INTRO, VERSE, CHORUS, DROP…): the track plays its bars once from that section's first bar, then waits; F1 FIRE plays it once from the next bar, any time. A once-track ignores the section's roles (it is placed by hand). HOME's track says ONCE / WAITS. Samples REVERSE (F3 on the sample page).
- [x] Sections explained: the FORM tab says what the section now playing is for (INTRO: quiet start: pads, plucks, percussion…) and which of the band's parts play in it; on HOME, when a section starts, a note says the same for three seconds
- [x] One way of working: the composer's form is a sequence of patterns. A new groove, NEW SONG and the FORM knob write each kind of section (intro, verse, chorus, break, build, drop, bridge, outro) as a pattern of that kind – its chords (colour kept), its parts – and the sequence plays them in the form's order (a playing band skips the intro, the round goes past it; KEY CHANGE: the last of two or more choruses its own pattern a step up). Your own patterns stay (violet in the strip); the composer's earlier ones make room. The FORM tab's strip is the sequence; the top bar says the section; NEXT goes to the next pattern; a pattern's chords keep their colour; PLAYS ONCE fires on each pattern's start. SONG on the page is now SEQUENCE
- [x] The GROOVE track, on top of the tracks (not a track): tempo, key, the form and the chord now at a glance; its knobs
  TEMPO, SWING, MOOD (all), COMPOSER; its tabs TEMPO, CHORDS, FORM, PATTERNS, TIMELINE, NEW (SHIFT + F5 and F6 open
  them); CHORDS: DATA the bar, knob 1 the chord, 2 KIND, 3 EXTENSION, 4 the save / load slot, F4 BARS; FORM: FORM, KEY
  CHANGE, CHORD COLOUR, SEVENTHS, F1 NEXT; PATTERNS: knob 4 the slot
- [x] A track's tabs: everything about a synth or kit track in one row of tabs (TRACK, the sound's pages, LFO 1 / 2, ARP,
  GATE, a tab per FX pedal, SEQ), DATA turns through them, RETURN home, K1-K6 still jump; the LFO's wave as large as
  its DEPTH
- [x] ADD on a pedalboard opens a chooser: all ten pedals with what each does, those on the board marked; it goes in
  after the selected pedal; F3 (a track's board) or SHIFT + F4 (LIVE) REMOVE
- [x] No clipping: a look-ahead limiter at -1 dBFS on the master (before the soft ceiling); a track that goes wild (NaN,
  infinite) is silenced instead of the whole mix; the click cannot push the output past full scale
- [x] The START page at power-on: CONTINUE (the last session), START CLEAN, A RANDOM GROOVE, NEW SONG STEP BY STEP,
  PLAY THE DEMO; MENU > SESSIONS > AT POWER-ON picks the start (ASK, THE LAST SESSION, START CLEAN, A RANDOM GROOVE,
  NEW SONG); the demo built in, packed (715 KB in 30 KB: tools/mkdemo.py), MENU > NEW GROOVES > PLAY THE DEMO
- [x] The main page: the picked track's track two rows tall – the role and the instrument under each other, the bar it
  plays (drums: hats, snare, kick on rows of their own; the rest: the notes at their pitch), the note or chord now, its
  state (PLAYS, RESTS, MUTED, SOLO, HAND), its level
- [x] NEW SONG's TRACKS: knob 3 BEAT, knob 4 BASS LINE – any beat and bass line under any style or template
- [x] Jazz, big band, fanfare and lounge: a RIDE and a CRASH in the drum engine (notes 51/53/59, 49/52/55/57); the
  beats SWING (the ride, swung eighths), MARCH and BOSSA; a CONCERT bass drum and a MARCHING snare; the kits JAZZ
  BRUSHES, BIG BAND KIT, MARCHING KIT, LOUNGE KIT (a style's own: a rolled groove leaves them be); NEW SONG's styles
  BIG BAND, FANFARE and LOUNGE (SURPRISE ME keeps its number); JAZZ now swings, with brushes
- [x] The picked row of every list a step larger (Overfall's own sizes baked a step up: 18, 18, 21, 29 px)
- [x] DATA IN LISTS (18 Nov; MENU > SYSTEM, kept on the device): the wheel turned right goes down a list (as usual) or
  up – values always go up to the right; the SOUNDS browser no longer goes forward both ways
- [x] CHRISTMAS (18 Nov; MENU > SYSTEM > CHRISTMAS, on by default, kept on the device): the first phrase of Jingle Bells at
  power-on (Pierpont, 1857, public domain), lonely and lingering (20 Nov: a celesta and its echo, chords left
  unresolved, a bell and a sleigh far off) on its own voices, beside the band – it bows out when the band starts; the CHRISTMAS
  theme unless another was picked; holly and two golden bells in the top bar (swinging to the beat, dancing to the
  jingle), a sprig and snow on the start page; PLAY JINGLE BELLS; four modelled instruments: SLEIGH BELLS, HANDBELLS,
  CHURCH BELL, CELESTA (ADD has them ready-made)
- [x] HOLIDAY (15 Dec; in CHRISTMAS' place): OFF, CHRISTMAS or NEW YEAR (a fresh device's) – the NEW YEAR theme, Auld
  Lang Syne at power-on, fireworks in the top bar and on the start page, and a countdown over BUILD's last ten beats
  with fireworks on the 1 (the device and the stage). The tune stops for THE DEMO, its count-in included
- [x] MIDI in plays the picked track from the start (19 Dec, OMNI; was BY CHANNEL), and a note, the pedal and the wheels let go of the track they began on
- [x] MENU > METRONOME (19 Dec): BEFORE PLAY, BEFORE REC, WHILE IT RUNS, VOLUME; PLAY or REC held: this once the other way
- [x] Chord lights (19 Dec): in an empty groove a CHORDS or PAD track lights a chord on the pads, knob 4 the next
- [x] Looks for colour-blind eyes (19 Dec): DEUTAN, PROTAN, TRITAN, GREY – their own track, pad, envelope and tempo colours
- [x] THEMES (MENU > SYSTEM > THEME, kept on the device): OVERFALL, DAYLIGHT, AMBER, CONTRAST, NEON, NIGHTFALL,
  DISCOBALL, ROMANTIC, CHRISTMAS, THEONE (every green, 18 Nov) – every page and
  the stage; AMBER, CONTRAST and THEONE with square corners
- [x] Drum kits with a character each: KICK TYPE (ROUND, 909, 808, ACOUSTIC, HARD, LO-FI), SNARE TYPE (CLASSIC,
  909, 808, BRUSH, CRACK, ACOUSTIC), HATS TYPE (NOISE, METAL, DARK, ACOUSTIC); five new kits (TECHNO, LO-FI, DISCO, TRAP,
  SESSION DRUMS – a pop kit); every style its
  own kit (older sessions keep their sound: the new fields were zero)
- [x] A demo song: songs/OVERFALL_DEMO_A_120.overfall – fifteen styles as a song of patterns (A, 120 BPM, 144 bars,
  4:48; remade 17 Nov)
- [x] The demo a tour (22 Nov): songs/OVERFALL_DEMO_TOUR.overfall – 8 styles, 8 keys, 4/4 7/8 3/4 6/8 5/4, 3 XFADE
  glides, a KEY CHANGE, 152 bars, 4:56; made by overfall/of_mkdemo.h
- [x] A pattern keeps its TIME SIGNATURE: a song changes time signature (22 Nov); EXPORT, SONG and TIMELINE count each slot's
  TIME SIGNATURE and tempo
- [x] Tempo in whole BPM (22 Nov); HOME's section line stops short of the chord
- [x] The band listens (22 Nov): bass on the real kick, registers, the lead in the gaps, one busy melodic track
- [x] The band suggests, you keep (22 Nov): F4 GENERATE and F5 EVOLVE on HOME replace the composer modes, the pads are
  yours alone (PATTERNS: F1 SAVE, F2 CLEAR), no FORM / sections / KEY CHANGE, HARMONY page, the start page NEW EMPTY GROOVE
  · LOAD · GENERATE · GENERATE STEP BY STEP
- [x] A groove's name (22 Nov): the NAME page before a new groove (Groove001 …), F1 NAME on the GROOVE's TEMPO page; the
  GROOVE track, the stage, LOAD A GROOVE's slots and EXPORTed song files show it
- [x] Building a groove (17 Nov): F6 KEEP / NEXT on PATTERNS (the band into the next pattern, held / a copy after it);
  changes stick to the pattern you're in (mutes and solos not while the sequence plays); a pad jumps to its pattern
  (while the sequence plays: the sequence jumps there); F6 does nothing while the sequence plays; a new groove clears
  the patterns, NEW SONG keeps your own; a form that doesn't fit the pads is played by the composer
- [x] TIMELINE (the GROOVE track's tab): the whole groove slot after slot, a row per track; knobs slot, bar, track; F1
  START, F2 / F3 a slot back / on, F4 GO HERE, F5 EDIT (that pattern loops, the track's SEQ at that bar), F6 PLAY SEQ
- [x] Transport: STOP pauses, PLAY goes on, STOP when stopped back to the start; SHIFT + PLAY = LOOP (the section or
  pattern goes round, the PLAY light orange; off by default)
- [x] Transitions: into a drop or a chorus a riser over the last two bars, before a drop a gap (beat and bass out for
  the last half bar), on the 1 a crash and a sub hit; not in the soft styles or AMBIENT
- [x] TIME SIGNATURE per groove (TEMPO tab, NEW SONG's TEMPO step F2): 4/4, 3/4, 6/8, 12/8, 5/4, 7/8 – the parts relaid bar by
  bar; a random groove mostly 4/4
- [x] The gig setup saved with the session (and its song file): MENU › MIDI, CLOCK & CV (each track's channel, notes in
  and out, clock, CV), the MIDI LEARN bindings, CLK IN and PEDAL – loading the session (or the last one at power-on) puts
  them on the device; a song without one (the demo) leaves the device's as they are
- [x] Repeats that vary: a composer's pattern going round in a long section of the sequence keeps its drum fill for the
  end of each 8-bar phrase and of the section, and its passes in between leave a few off-beat notes out (never a kick or
  a snare, never a note of yours); your own patterns and LOOP play as saved
- [x] REELTAPE as the M400 behaves: 35 keys, G2 to F5 (a note outside is played an octave or two in, where a tape for it
  is); a released key's tape springs back fast (8 s of tape home in about 0.7 s), so a key pressed again before it is
  home starts where its tape got to – no attack, less tape left; the tapes' RELEASE short, as a real one stops when the
  key lets the tape go
- [x] COMPOSER ANSWERS (WRITE's knob 4, or ADD › ANSWER): a track that listens to what you play by hand (on any other
  track, one track, or itself) and plays back, as call and response – ECHO, REVERSE (retrograde), CONTINUE (your rhythm,
  a walk on your own intervals, in the key, ending on the chord), CANON (behind you, a round); IN TURN (it waits until
  you stop, a bar without you, and answers in the gap) or BEHIND (every 1, 2 or 4 bars what you played before); MOVED
  within the key (a third, a fifth, a sixth, an octave). Its answer is written into its own part (seen on SEQ)
- [x] XFADE (the GROOVE track's tab after TIMELINE): from one composition to the next in the sequence, two patterns made
  in between (2, 4 or 8 bars each) – OUT: the drums and bass play on, the rest fades out, the tempo glides to the next
  one's; IN: the new drums and bass, the rest fades in. A pattern of another composition brings its own tempo
- [x] The start page asks how you play today: GIG (CONTINUE, LOAD A GIG: the sessions with LOAD picked), LIVE SET (A
  RANDOM GROOVE, NEW SONG, START CLEAN, THE DEMO), MANUAL (an empty band, and what you ADD starts empty with its
  COMPOSER ON REQUEST; the GROOVE track says MANUAL); AT POWER-ON can start on LOAD A GIG or MANUAL; the cheat sheet's
  WORKFLOWS card walks each of the three
- [x] NOTES IN: BY CHANNEL, ALL ITS TRACKS (layered, as multitimbral synths; it was the first track only), BY CHANNEL, ONE
  TRACK (a keyboard's channel plays one of its tracks: Program Change or selecting it picks which, switching seamless –
  held notes ring on; HOME lights it; kept with the gig setup), OMNI
- [x] The GROOVE track names the style (small, under GROOVE): NEW SONG's style, A RANDOM GROOVE, or the pattern's own in
  a sequence (patterns keep the style they were made in; the demo's fifteen are named)
- [x] The composer in the meter and in threes (18 Nov): every part written on the bar's own frame of beats (two or three
  pulses each, the groups of 5/4 and 7/8, the kick and backbeat where the meter puts them) – every beat and bass style,
  comping, arpeggios, the lead; the fills, the build's roll, DROP / FILL and the gap before a drop on the last beat or
  group; parts on 1/8T and 1/16T written in threes (in 4/4, 3/4, 5/4)
- [x] CATCH SNAP on any grid that fits (1/8, 1/8T, 1/16, QUINT, 1/16T), found by itself: the take's onsets measured
  against each grid, triplets taken where they fit clearly better than sixteenths; the TRACK is made on that grid
- [x] GRID per track (the PLAYS tab, knob 2): 1/8, 1/8T, 1/16, QUINT, 1/16T, 1/32, each step its own note; the composer
  writes triplet grids in threes, the others in sixteenths moved onto them; jazz, big band, lo-fi and latin percussion and a drum & bass lead now and then
  on triplets by themselves
- [x] Manual and cheat sheet complete (22 Dec: checked against the code – every page's F keys, the MENU, the pedal
  choices)
- [x] The SAMPLES browser back (22 Dec, 1.2.9): since 25 Nov (ADD › A SAMPLE became an empty track to REC into) nothing
  opened it, so LOAD AS, KIT, FAV, GRAB and RESAMPLE were out of reach. Now SHIFT + F1 LOAD on a sample track's SAMPLE
  page (F6 SAMPLES on a kit or sliced track): LOAD and KIT put it on that track, emptied first as DELETE does; opened
  any other way, a new track as before. Tested natively: a WAV, a multisample folder, a new track, GRAB, RESAMPLE
- [x] Drums on SEQ (1.2.10, 26 Dec): SEQ only shows a drums track's steps; they are set in EDIT, a drum at a time (on SEQ a
  tap cleared the whole step, every drum on it). A sliced loop keeps SEQ's pads (EDIT does not take it).
- [x] From the FM-1 firmwares (27 Dec): the song moves INTER, DRAMA, END on the LIVE page's F1-F3 (Makohai, Snapper); the
  GATED ROOM for the drums in 80S POP and SYNTHWAVE (Snapper); FM sounds nudged in a GENERATEd groove (Makohai).
- [x] Only the Mk1's buttons (26 Dec): every trace of ◀ ▶ MENU ENTER out of the firmware, the tests and the docs (their
  handlers, the control check, the fuzz and memory tests); tools/mk1check.py, run by tools/build.sh, fails the build on any.
  MIDI LEARN binds the knobs on the tracks (MENU › MIDI LEARN); a track page's or SOUND's knobs needed SHIFT + ENTER.
- [x] The hub card's video (25 Dec): docs/video/overfall-minute.mp4, from an empty groove to the drop in about a minute
  (the hub asks for about 60 s), the five parts of the long video at 124 BPM, the arp before the chords, no flashes, no tape stop; tools/video/minute.
- [x] Logo and `icon.png` (16:9)
- [x] The new logo (25 Nov): `docs/logo/` – logo.svg, header.png, github-logo.png, bootscreen.svg; `icon.png` made from it; the boot screen at start-up (2 s, a press skips it); overfall.ico and the cheat sheet's emblem new; docs/screenshot.png retaken (Overfall theme, today's pages)
- [x] The top bar's name is the logo's wordmark (over foam, fall teal; of_boot.h WM_IMG)
- [x] A chain showed "LOOP 1/0": the bar counter read the form's section; now the pattern's bar in a chain (groove track, its progress line, the form strip, the stage, MENU > SECTION)
- [x] MENU: SESSIONS gone (EXPORT too complex); **EXPORT** (then **IMPORT**: a WAV from the media as a new audio track, a loop of 1/2/4/8 bars, then TRIM) above ABOUT
- [x] HATS TYPE ACOUSTIC was barely there: its filter sat at 9-12 kHz (−34 dB). Now 5-9 kHz and as loud as NOISE (−29.9 dB, measured)
- [x] The cheat sheet: a short overview (start, the tracks, the keys, pads, MENU, handy) in the new logo's colours – the details stay in the README
- [x] The soft keys one pattern (25 Nov): the page's own from F1 on, the way out / onward on the right. FX board (ADD REMOVE MOVE BYPASS), STEP BY STEP (actions F1, BACK F5, NEXT/BUILD F6; METER 4/4), PRESETS list (BACK F5, KEEP F6), SAVE A SOUND (BACK F6), EXPORT (F1), TAP (/2 F2, x2 F3), IMPORT (SOURCE F2)
- [x] Templates gone (25 Nov): no TEMPLATE on DONE, no YOUR TEMPLATE rows on STYLE, no SHIFT + F4; a saved "tmpl" file is not read
- [x] MENU (25 Nov): NEW GROOVES and NOW PLAYING gone, THE START PAGE on top; no TEMPO / SWING in its knob row. GENERATE (start page) shows its settings first (TEMPO FROM / UP TO, KEY, MOOD, SCALES, AT START; F1 GENERATE); HAND PLAY on the GROOVE track (TEMPO page, F2)
- [x] House rules (SDK AGENTS.md): a fresh device plays THE DEMO at once (AT POWER-ON: THE DEMO, the default; loaded in vibe_on_init, plays without drawing); firmware.json "play_keys": false. HOME on the tracks = the controls (vg_controls, 25 Nov: the main ones), then the scopes, the mixer
- [x] HARMONY's VOX is VOICES: 1, 2 or 3 (a third, a fifth, the octave; a choice, not a knob); a track from a sample or an imported WAV is called SAMPLE (a take stays AUDIO); STEP BY STEP always makes a whole song – the style's form on an ARC, intro to outro (25 Nov)
- [x] Odd groupings (25 Nov): 5/8 2+3 and 3+2, 8/8 3+3+2 and 3+2+3, 7/8 3+2+2 and 2+3+2 – the composer writes on their groups (beats, kick and backbeat, fills on the last group)
- [x] EDIT (25 Nov, F2 with a track picked): the pads are the bar's 16 steps – tap on/off, hold + keys = its notes (a chord), hold + knobs = NOTE, OCTAVE, LENGTH, VELOCITY; drums: a key picks the instrument, a TR grid; < > the bar, F1 COPY onto the next bar, F3 CLEAR, F4 UNDO
- [x] LIVE (25 Nov): one map, no banks – FILLS (roll, toms, kicks, crash), DROPS (drums, bass, both, the band), MOVES (riser, build, sweep, tape stop), STUTTER (1/4-1/32); knob 1 FADE; SCENES are the pads' SCENE mode; the one-shots and the track fades gone
- [x] The demo (25 Nov): opens with a synth part Jarre's way, a Vangelis part before the finale; 6 min 43 s (measured 25 Nov). The maker works again (wz_build cleaned the patterns since 24 Nov: wz_keep_pats, C_TMPL f 1) – one push, the whole groove, one studio WAV (32-bit float, Overfall's rate); no stems, groove file, format or rate choices
- [x] THE DEMO's reference hash (15 Dec, 1.0.1): **af89c22c** – a fresh device (empty store) plays THE DEMO by
  itself; wasmtest, `{"seconds": 410, "store": "<empty dir>", "steps": []}`, the `out_hash` of its output (peak 0.98,
  RMS 0.2502). A fix that should not change the sound must keep it (replaces ba283415: the power-on jingle no longer
  plays under THE DEMO)
- [x] A new reference hash (20 Dec, 1.2.8): **fec09af0**, the same 410 s run. The old one had the delay lines' stray
  samples in it (below); against a reference with every delay position in double precision the new sound is within 5 of
  32768, the old one was off by up to 3905
- [x] A new reference hash (27 Dec, 1.2.17): **343cf61b**, the same 410 s run – THE DEMO's 80s part has the GATED ROOM
  now; with it switched off the run gives fec09af0 again, so nothing else in the sound changed
- [x] Every read and write checked (20 Dec, 1.2.8): `tools/memcheck.sh` builds the firmware for the computer with clang's
  memory and bounds checkers and plays it by random hands – every page, MIDI LEARN, damaged saves, songs and WAVs, 44.1 to
  192 kHz. Found and fixed: the delay lines (Siren Space, WIDTH, the reverb, the delay, the pedals, strings and wind) read
  one place past their end now and then; WIDTH and CHORUS too short above 100 kHz; HUMANIZE on FEEL wrote into the next
  track's ENERGY; BROWSE read past the sound list; a short sample in GRAIN, a trimmed sample in a kit; and what a damaged
  save, settings file or WAV could still get past the load check
- [x] The repository public
- [x] A GitHub release with the `.wasm` and a screenshot (the release job tags a new version on `main` by itself, or
  builds it from a `v*` tag pushed by hand)
- [ ] Once it is on the hub: a "Try it in your browser" link in the README to the Playground (play.thefirmwarehub.com,
  Overfall picked in its top bar – one click); the emulator itself may not be put online (SDK rule 8)
- [ ] Tried in the VIBE FM Playground and in the VIBE FM plugin: no crash in normal use (the rules ask for both)
- [x] README names the VIBE features it uses, in the rules' words (audio inputs, screen, pads, four knobs, CV, DAW song
  position, extra memory)

## 1.0 The entry (by 27 December 2026, 23:59 CET – moved from the 18th)

- [x] Submitted on The Firmware Hub with "Enter it in the VIBE Box Challenge" ticked

## After the contest

- [ ] Tuna's composer (the FM-1 firmware Tuna): bring its composer over as a composer to pick, as a tool when wanted (asked 27 Dec)
- [ ] Update the SDK: see what changed since our pin (af3ca4e, 13 Dec; tools/sdk.rev), then update and follow it
- [ ] What the SDK's UI-GUIDE has and Overfall does not yet (found 28 Dec; go through the guide again after the SDK update):
  a tap on a step of SEQ and EDIT toggles it; `vibe_led_ring` for each knob value shown (the VIBE's iPad page turns its
  knobs along); faders and waveforms that take a drag (`"touch": "drag"`)
- [ ] An INSTRUMENT file (EXPORT): one track's sound – settings and all its samples (a multisample, a kit) – in one file,
  loaded again through ADD › A SAMPLE as a whole instrument, on another device too (asked 23 Nov)
- [ ] Overfall's Editor page (SDK 16): OVERVIEW and the editing tabs, through `window.vibe`
- [ ] EXPORT and IMPORT from the web face: buttons that ask Overfall to write the song or the WAVs (the page itself may
  not touch files: the firmware writes them), and a song dropped onto the browser window is loaded
- [ ] Full-screen live control: the web face as a full-screen view for playing Overfall live from a computer, always in
  sync both ways – whatever is done in the browser shows on the device, whatever is done on the device shows in the
  browser; the browser just shows more at once
- [ ] Spotify Connect (the VIBE only, Premium; the SDK has it since SDK 12: vibe_request(VIBE_REQ_SPOTIFY), vibe_stream
  at 44.1 kHz): a song from the Spotify app plays through Overfall and FOLLOW can listen to it, so the band picks up its
  key – listened to only, never recorded or sampled; the emulator and the plugin cannot play it, so it is tested on a VIBE
- [ ] The web face standalone on a computer, controlling the VIBE hardware over USB-MIDI (Web MIDI, SysEx)

- [ ] Saving single tracks for other sessions (sounds: done, SAVE on SOUND)
- [ ] More inputs and outputs on an audio interface (SDK 26, multichannel)
- [ ] Siren Space on more than two speakers (with more outputs on an audio interface)
- [ ] A real CPU meter, if the SDK adds a way to measure it
