# Test plan: 0.5 to 1.0

The test program, one version at a time. Each version is a few sessions of steps to follow, in the Playground
(play.thefirmwarehub.com) and in the plugin unless a step says otherwise. A version is done when every box is ticked and
what it found is fixed; then it gets its tag.

The plugin (DAW) is not tested by hand: it runs the same overfall.wasm through the same SDK, and vibe-check and the
fuzz test cover it (10 Dec).

## How to report

One thing per message, so it can be fixed one step at a time:

- **Where:** the page (and track, tab, channel), Playground or plugin.
- **What you did:** the keys in order, from a known start (power-on, a fresh GENERATE A GROOVE, a saved slot).
- **What you expected, what happened.** A screenshot when it is on screen.
- **Always or once.** If once: what was going on around it (playing, recording, a big session).

"Sounds off" is a finding too: say which sound, which notes, and what is off (too loud, too short, harsh, out of tune).

## 0.6 Sound (until 29 November)

The ears' turn: everything that makes a sound, played through.

**Session 1: the built-in sounds** (headphones, then speakers)
- [x] GENERATE A GROOVE with each of the 21 styles, one after the other: the beat, the bass, the chords and the pad sound like
  that style, nothing much louder or quieter than the rest
- [x] ADD, every engine (ANALOG, FM, DRUM, PHYS, WAVE, GRAIN, REELTAPE): each ready-made sound, low to high on the keys.
  Note any that clicks, howls, is silent in a range or jumps in level
- [x] PLAY FREELY > ADD > YOUR OWN SYNTH: it opens on SOUND; a key sounds and moves the SCOPE
- [x] GENERATE A GROOVE: PATTERNS is empty (nothing of the composer's on the pads); EVOLVE off, the band stays
- [x] HOME F4 on a track: its part new (UNDO on its GENERATE page takes it back); on the GROOVE track: new chords, every
  track new; F5 EVOLVE lit: the band varies, a track you edited on SEQ does not
- [x] The band by ear after GENERATE: the bass sits with the kick, no two melodic tracks in one octave, the lead on top
  and in the gaps; a track edited by hand stays exactly as you set it
- [x] TEMPO page: knob 3 TIME SIG; knob 4 KEY: each turn the band a semitone up / down, chords and every track with it
  (a track edited by hand too); UNDO takes it back
- [x] THE DEMO by ear: 8 parts, the TIME SIGNATURE on the GROOVE bar follows (4/4, 7/8, 3/4, 6/8, 5/4, 4/4), every bar lands
  on the beat across a change, the three XFADE glides are smooth, the finale goes up a tone; SONG says 152 BARS 4:55
- [x] MENU > EXPORT of THE DEMO: the whole groove, nothing cut at the end
- [x] The tempo: whole BPM on HOME, TEMPO, the stage; knob A steps 1 BPM; a song file with 120.4 plays at 120
- [x] PHYS bars and bells (MARIMBA, VIBES, BELLS, KALIMBA): RING from short to long, the note's length follows it (fixed
  on 19 November; they used to stop after 1.6 s)
- [x] PHYS nature on the SFX track: RAIN, DROPS, WATERFALL, THUNDER, each knob end to end
- [x] The Christmas instruments: SLEIGH BELLS, HANDBELLS, CHURCH BELL, CELESTA

**Session 2: the kits and the moods**

**Session 3: the input** (a mic and a guitar or keyboard on IN 1 / IN 2)

**Then:** I fix what you found and tag **v0.6.0**.

## 0.7 Hands-on (until 3 December)

What the test player cannot do: files, audio takes, long sessions.

**Session 1: saving and loading**

**Session 2: files in and out**

**Session 3: building and playing long**

**Then:** fixes, **v0.7.0**.

## 0.8 Polish (until 6 December)

**First: what 29–30 Nov changed**

**Then the polish**

**Then:** fixes, **v0.8.0**.

## 0.8.5 The test round (10–13 December)

Everything not yet tested from 0.6, 0.7, 0.8 and COMPOSE A SONG, in one place (moved here 10 Dec; the ticked ones stay
where they were). **Then:** fixes, **v0.9.0**.

### From 0.6

- [ ] PATTERNS: F1 SAVE, the pads blink, tap a pad: the band is saved there, nothing switches; F1 again / RETURN: NOT SAVED
- [ ] SONG: tap the saved pads in order, F1 PLAY: they play in order, LOOP
- [ ] NEW EMPTY GROOVE: ADD a track, F4 GENERATE: notes and chords; MENU has no COMPOSER, FORM, SECTION, KEY CHANGE
- [ ] NAME: every new groove from the start page asks first (Groove001, then 002 …); type with DATA / knobs / a push,
  DELETE, SPACE, abc, CLEAR; DONE: the GROOVE track shows it big, key / chord / tempo small; RETURN: back, nothing made
- [ ] Rename on the GROOVE's TEMPO page (F1); CLEAR + DONE: the style shows; wait 45 s: LOAD A GROOVE lists it by
  name; load it back: the name is there
- [ ] The fourteen kits, each drum on the pads: kick and snare carry, nothing harsh
- [ ] The GROOVE's FEEL pages on a playing groove: ENERGY, DENSITY for the whole band – it changes,
  it does not break up; the tracks keep their differences
- [ ] PUMP on a pad and a bass (LEVELS page) at 30, 60, 100 %: the breathing is heard in time, also with a sample kit,
  and goes on while the drum track is muted
- [ ] The LFOs on a pad and a bass, every shape, RATE and DEPTH end to end: no clicks, no runaway
- [ ] Percussion: each new ADD row in LATIN, BOSSA, DISCO and a 6/8 groove; the congas' tumbao and the clave line up with the beat
- [ ] The Mk1's buttons only (Try or the Playground): reach every page and function – MENU (HOME round), MIDI LEARN, MUTE / SOLO, LIVE and SCENES, SEQ steps, GATE steps, PATTERNS SAVE, CHAIN
- [ ] LIVE page (one map since 25 Nov): each pad while the band plays – FILLS, DROPS, MOVES, STUTTER; a build-up into a chorus; knob 1 FADE at every length
- [ ] The F keys' captions on the device follow every page
- [ ] INPUT 1 and INPUT 2 at the same time, each through three or four pedals: no crackle
- [ ] FOLLOW on INPUT 2 (a guitar on IN 2): the band moves to its key and chords; FOLLOW on INPUT 1 switches it off on 2
- [ ] Every pedal alone on INPUT 1, each knob end to end
- [ ] Two VOCODERs and two HARMONYs in a session: the third is refused
- [ ] CATCH a sung phrase and a played one: the notes, key and chords make sense
- [ ] CATCH with a MIDI keyboard (and the VIBE's keys): play a chord progression for 4 bars on the click, then BOTH –
  the key and chords found, a track of what you played, the band in your key and chords; again with BAND OFF (you hear
  your keys, the band is silent)
- [ ] CATCH chords played into IN 1 (a keyboard's or guitar's audio): CALCULATING, then a chord per bar; try strummed,
  held, and a busy pattern

### From 0.7

- [ ] A session with a CATCH take and a sample loop in it: wait 45 s (AUTOSAVE), power off (reload the page / plugin), LOAD:
  everything back, the take and the loop play [19 Dec: a recorded sample came back after a restart, in the emulator; a CATCH take still to do]
- [ ] Grooves: make two new grooves (each changed, 45 s apart): LOAD A GROOVE shows both, the last on top; change one and
  start a new groove at once: "SAVING THIS GROOVE FIRST", then both are there; F2 twice on one: gone
- [x] AUTOSAVE: play for two minutes, change things, reload without saving: the last state is back (AUTOSAVE saves every 45 s when something changed)
- [x] UNDO / REDO (SHIFT + STOP / SHIFT + REC; HOME: SHIFT + F2 / F3) through ten changes and back: each step is what it says [19 Dec, emulator: ten sound and volume changes, back and forth, each step right]
- [ ] A generated groove playing its sections: change a track's sound, level and pedals while it plays; when the next section
  comes in, everything you changed stays (and after SAVE and LOAD); a second one kept beside it keeps its own
- [ ] MENU > IMPORT: a WAV becomes a new audio track, TRIM opens on it; a .overfall (songs/) loads as a groove, the one you had still in LOAD A GROOVE – and the same dropped on the window
- [ ] MENU > EXPORT: one 32-bit float WAV that opens in your DAW; STOP throws it away
- [ ] LOAD A GROOVE: the song from above comes back as it was saved
- [ ] Power-on with the start page: the band is empty (HOME shows NO TRACKS); in a DAW, a saved project comes back as it was
- [ ] LOAD A GROOVE (start page): PLAY THE DEMO, every groove by name (key and tempo right, last used on top), THE LAST GROOVE only from an older firmware, the song
  files; each loads at a push; RETURN from the start page's goes back there
- [ ] Your own samples: a loop, slices, a kit, a multisample from the card
- [ ] GENERATE A GROOVE with every style, with the Overfall Pack and without [19 Dec: all 28 and SURPRISE without the Pack, step by step: they build and play; with the Pack still to do]
- [ ] PLAY FREELY: a groove from nothing, pads as the track selector, GATE and ARP on
- [x] One long session (an hour or more): playing, changing, recording; no slowdown, no crash (19 Dec: 65 minutes in the emulator, keys and knobs all the while; on the device still worth an evening)

### From 0.8

- [ ] Tracks and touch: "track" everywhere; a tap on a track, a page's arrows on the screen, ADD, a list row, the instrument does what a DATA push does
- [ ] A and B: A steps through the tracks (GROOVE only on HOME), B the instrument (on GROOVE: the chain); SHIFT + A tempo, SHIFT + B swing
- [ ] The INSTRUMENT list: turn through it (each plays), a DATA push keeps, RETURN puts the old one back as it was
- [ ] REC on a track: pick it on HOME or open it (DATA push), REC, count-in, play keys / pads / MIDI: the notes land in the part; REC with GROOVE picked says what to do; a sample track with a sample in it keeps it on HOME
- [ ] SLICES: REC a loop, OKAY: cut where it hits, pad n plays slice n, it plays as recorded; move steps on SEQ
- [ ] A sample track: IN open while empty, TUNE and PLAYS TUNE, LOOP / BY HAND / ON STEPS (steps on SEQ), the wave full height
- [ ] The classics in tune: HOOVER, RAVE STAB, TRANCE ANTHEM, EUPHORIA, FESTIVAL PLUCK
- [ ] Deleting grooves: all go but THE DEMO, the one playing too
- [ ] Stopped: the LOAD bar empty, the laptop stays cool
- [ ] NOT SAVED: call a pattern, GENERATE a track – the dot after P01 and NOT SAVED; F2 SAVE on its pad – gone; F6 opens CHAIN, a chain says CHAIN on HOME
- [ ] Patterns keep only what plays: turn a volume, mute a track, change a sound – call another pattern: they stay
- [ ] Patterns: F2 SAVE on GROOVE (a pad, or F2 again: the next free); add or delete a track, SAVE to another pad, call the first back: as it was saved
- [ ] GROOVE's first page TEMPO & STYLE: knob 4 or F6 opens the STYLE list, a push takes it, a new GENERATE follows it; KEY only on the KEY page
- [ ] F1–F4 under the knobs: on ARC, KEY, SPACE, LEVELS, XFADE an empty F-key shows the knob's name and steps it; SHIFT + it steps back
- [ ] SLICES page: a pad picks a slice; SENSITIVITY and CUT cut again; PITCH, LEVEL, REVERSE on one slice; CHOKE; CHOP on the keys; GENERATE chops anew, UNDO back
- [ ] STEP BY STEP: TIME SIG, BARS, CHORDS (TRIADS .. 13THS), LOCK, NEW on F1 – the names as on the pages after
- [ ] GENERATE page: knob 4 BEAT on drums, BASS LINE on a bass, then F1: written so; no HEIGHT on drums
- [x] SHIFT + F4 on HOME (18 Dec): the GENERATE page of the picked track, ALL BARS; a Sci-Fi bass (SUSTAIN): ENERGY or BUSY at 100 % writes six notes a bar, as it comes one or two
- [x] A TAPE pad held over the same chord at any tempo: never falls silent (18 Dec)
- [ ] FEEL has six sliders (no MOOD, COMPLEX; a pad and SFX no DENSITY); a disco or house bass with BUSY high, GENERATE: it moves at the bar ends
- [ ] Every page at the bigger text sizes (TRACKER, the sample browser too): nothing cut off or overlapping
- [ ] A MIDI keyboard, OMNI: hold a note, pick another track, let go – nothing hangs, also with the pedal and the pitch wheel [19 Dec: in the emulator, by its sound: MIDI, keys, pads, pedal, wheel] [and 46 random sessions of keys, pads, MIDI and pedal while switching tracks: all silent after letting go; the same test hangs on 1.2.4]
- [ ] METRONOME on the device: BEFORE PLAY, BEFORE REC, WHILE IT RUNS, VOLUME; PLAY and REC held; a pedal's PLAY [19 Dec: in the emulator by its sound: every setting, held, with drums, STOP during it]
- [ ] Chord lights: empty groove, ADD CHORDS – a lit pad plays the whole chord, knob 4 walks them, REC takes what you play [19 Dec: emulator: all 14 chords, lights, piano and sound right]
- [ ] DEUTAN, PROTAN, TRITAN, GREY, by someone who sees colour that way: tracks and pads told apart, REC and warnings noticed [19 Dec: computed and HOME + SOUND looked at in a simulation only]
- [ ] Every look (DAYLIGHT, AMBER, CONTRAST, NEON, NIGHTFALL, DISCOBALL, ROMANTIC, CHRISTMAS, THEONE, NEW YEAR): every page readable [19 Dec: HOME and SOUND in every look are]
- [ ] Ableton Link (16 Dec; needs a VIBE and Live): PLAY, STOP, SHIFT + A and TAP on Overfall move Live, and the other way round; Start Stop Sync off and clock source LINK: Live's tempo is followed, stopped or not; leave the session: the band stops, PLAY starts it again
- [ ] HOLIDAY (15 Dec; MENU > SYSTEM): NEW YEAR, CHRISTMAS, OFF – each its look, tune and top bar; a theme you picked stays; kept after power-off
- [ ] NEW YEAR's countdown: the band plays, LIVE, BUILD – 10 to 1 on the beats, fireworks on the 1; BUILD again halfway: it goes, no fireworks; on HOME and the stage too
- [ ] The tune and THE DEMO: AT POWER-ON on THE DEMO – no tune; on THE START PAGE – the tune plays, start THE DEMO: it fades during the four clicks; BUILD in THE DEMO: no countdown [19 Dec, emulator: AT POWER-ON on THE DEMO and THE OVERFALL SONG: the same sound with and without HOLIDAY; the fade still to hear]
- [x] Navigation: on every page DATA (turn and push), RETURN, HOME and the F keys do what the screen says; no key does nothing, none jumps away [19 Dec: the control check, 42 pages: no broken key]
- [x] RETURN (19 Dec): SOUND, SEQ, DATA two pages on: RETURN goes back a page at a time to SEQ, then SOUND, then the tracks; CHORDS' and LIVE's BACK (F6) as RETURN; after HOME it has nothing to go back to; lists (INSTRUMENT, PRESETS, SAVE) still close first
- [x] TRUGSCHLUSS (19 Dec): COMPOSE A GROOVE a few times, in any style: before the last chorus three songs in four go V vi IV V in the last four bars, and the chorus opens on home
- [ ] Start page (19 Dec): PLAY THE DEMO, THE OVERFALL SONG, THE HOLIDAY TUNE below the line; MENU > SYSTEM > AT POWER-ON has all three: each plays at power-on, the tune never under the other two
- [ ] The heaviest session you can make, in the browser: no crackle; if it crackles, which tracks and pedals were on
- [ ] What 0.6 and 0.7 found: checked again
- [ ] THE OVERFALL SONG (4 Dec): LOAD A GROOVE, the second row – it plays at once: intro, rise, groove, theme, break, build, theme, outro; 3:25, then it stops; change something, save it
- [ ] CARRY ACROSS (4 Dec): STEP BY STEP with ARC, playing – ADD a track, change an instrument, a volume, a note on EDIT, the key: at every next section it all stays; UNDO takes it back everywhere
- [ ] FM OP 1 (7 Dec): GRAND PIANO, FM PLUCK, MALLET, E PIANO on the keys – a held note dies away (the piano over a few seconds, the pluck at once); FM BASS, FM PAD, FM BRASS sound as before or close; SOUND: OP 1 LEVEL, DECAY, SUSTAIN there and acting
- [ ] COMP (7 Dec): MIXER, hold SHIFT – COMP (ALL) 50 %; knob 1 down to 0: more dynamic, not louder; up to 100: denser, not louder; no crackle at either end; power off and on: 50 % again; save and load a groove: COMP stays as it is [19 Dec, emulator: 0 to 100 % on THE DEMO, no clipping. Found and fixed: above 50 % it got up to 5 dB softer and less dense; now as loud as 50 %]
- [ ] Depending settings (6 Dec): ANALOG BLEND 0 – WAVE 2, TUNE 2, DETUNE empty, BLEND up: there; ENV > CUT 0 – the FILTER ENV row empty; FM OP 3 LEVEL 0 – its RATIO/DECAY/SUSTAIN empty; a PAD: TIE, no GLIDE; a LEAD: GLIDE, no TIE; SPACE MOVE STILL – SHIFT: no SPEED/DEPTH; ORBIT: SPEED only; AMOUNT 0: no HEIGHT
- [ ] YOURS NOW (6 Dec): a GENERATEd groove, SEQ: set a step on the BASS – the message, once; the others still vary; WRITE on the BASS: AUTO again
- [ ] Settings that do something (6 Dec): FEEL on a drum kit – no BRIGHT; on a sample / grain track – no BRIGHT, SOUND's TONE place empty; a TAKE – no DENSITY; an INPUT – NOTHING TO SHAPE; a 16T or 8T track – no SWING
- [ ] PUMP and the kick (6 Dec): STYLE AMBIENT or a groove without drums – MIXER: no PUMP; ADD DRUMS: PUMP is there
- [ ] DENSITY in a pattern (6 Dec): PATTERNS, a held pattern, a composer's track: DENSITY up – at the bar line more notes, NOT SAVED; load the pattern again: back as saved
- [ ] SWING in 6/8 (6 Dec): METER 6/8, the drums' SWING up – the sixteenths lope; 7/8 too; 3/4 with an eighths track
- [ ] HUMAN after GENERATE (6 Dec): the FEEL page shows HUMAN 10–20 on DRUMS/BASS/CHORDS/LEAD, 0 on a PAD; it sounds a little less mechanical, not loose
- [x] STOP at power-on (5 Dec): HOLIDAY on, the band on WAIT FOR PLAY – turn on, the jingle plays: STOP stops it at once; then PLAY, STOP: paused [19 Dec, emulator: the tune stops]
- [ ] SCOPES after a stop (4 Dec): play, STOP on another page, wait a few seconds, HOME to the SCOPES – the bars are down; play again: they move
- [ ] Mk1 controls (10 Dec): Try (drawn as the Mk1) and the hub's Playground – HOME on the tracks: controls, SCOPES, mixer, MENU, then the tracks; SHIFT + STOP UNDO, SHIFT + REC REDO (the toast says what); EDIT: DATA moves half a bar on a fine grid; SPACE and SAMPLE: SHIFT + F2 (only this track / the second pad bank); FEEL: SHIFT + F6 only the last slider back; TRACKER: F4 plays; MENU › MIDI LEARN, RETURN cancels; DATA held 0.6 s: FOCUS; the screens say PUSH
- [ ] LEAD PHRASES (10 Dec): GENERATE, PLAY, listen to the LEAD over 16+ bars – bars 1–4 as written, then phrases whose 2nd bar sits higher or lower and whose 3rd answers upside down a little later; bar 17 the theme again; in a CHAIN it carries on over the patterns; HOLDS, or a LEAD you edited (YOURS NOW): as written
- [ ] ARP modes (10 Dec): a chord track, ARP on, MODE through DOWN + UP, CONVERGE, DIVERGE, THUMB, PINKY, STRUM (the chord low to high, a hair apart); ADD a track with ARP a few times: other modes, rates and ranges, a calm groove slower than a busy one
- [ ] LEAD on top (4 Dec): GENERATE in a few styles (MELODIC EDM first) – the melody stands just over the band, not buried, not shouting
- [ ] MELODIC EDM (4 Dec): STYLE MELODIC EDM, GENERATE – 90 BPM, a stomp on every beat, the pad pumping, a pan flute's melody, the piano; intro, build and drop
- [x] HOME's knobs (15 Dec): on a track knob 1 VOLUME, 2 PLACE (around you, the toast says L / R / CENTRE), 3 REVERB, 4 DELAY – heard at once; on the GROOVE 1 MASTER, 2 TEMPO, 3 SWING, 4 ENERGY (the whole band); the CONTROLS page says so
- [ ] EPIC SCORE and SCI-FI without voices (15 Dec): GENERATE each a few times – never a choir or voice sound, also not on a new track; SILK STRINGS instead of the choir in EPIC SCORE
- [ ] STOP during a click (14 Dec): REC on a track – STOP in the count-in: the click stops, nothing recorded, the band stops; STOP while recording: the take keeps what it has; a CATCH count-in the same; LOAD THE DEMO – STOP during its four clicks: the band does not come in [19 Dec, emulator: REC's count-in, THE DEMO's clicks, the metronome's; a CATCH count-in not yet]
- [ ] SPACE (14 Dec): the pads and keys play the track (no floor plan any more); knobs 1–4 ANGLE, DISTANCE, HEIGHT, WIDTH move it while it plays – and stopped: the room shows each turn at once, WIDTH as the arc around the dot, a MOVE (SWAY, ORBIT, FLY-BY) as its faint path, DEPTH its size; the room shows only this track, SHIFT + F2 all of them
- [ ] SPACE and TRACKER F-keys (14 Dec): SPACE – F1 MOVE, F2 ROOM, F3 CENTER, F4 COPY / PASTE do their own thing (COPY no longer turns WIDTH); TRACKER – F1 PING-PONG, F2 RETRIG, F3 REVERSE, F4 PLAY
- [ ] TIE (14 Dec): on every track but DRUMS / PERC (ENV) – a BASS or LEAD with TIE ON holds a repeated note on; EPIC SCORE and SCI-FI start with TIE ON on CHORDS, PADS and BASS (SCI-FI's drone too): a chord written over a whole pattern holds on through the CHAIN without being struck again
- [x] OCT− below C2 (14 Dec): − from the start four times – the toast goes C2, C1, C0, C-1 and stops there; the keys play that low (a held key keeps its note when the octave moves); + back up; MIDI in unchanged [19 Dec, emulator, by pitch: C2, C1, C0, C-1, no lower; a held key keeps its note]
- [x] TRANSPOSE with the ARP on (14 Dec): a chord track, ARP on, TRANSPOSE -3 … +3 – the arpeggio moves down and up by octaves (it stayed put); held keys too [19 Dec, emulator, by pitch, on a bass and a tape sound (a tape stops at the end of its range). Found and fixed: with the band stopped the ARP made no sound]
- [ ] LOOP for editing (14 Dec): a CHAIN of two patterns (and a free groove on EVOLVES) playing – open EDIT: once a hint, SHIFT + PLAY: LOOP; with LOOP on the pattern goes round as written – no next pattern, no EVOLVE, no thinning, the LEAD as written, no fills or risers; edit a few steps at leisure; SHIFT + PLAY again: the groove goes on
- [ ] EPIC SCORE and SCI-FI (14 Dec): STYLE EPIC SCORE, GENERATE – 72 BPM, dark and low (chords, pads and ostinato TRANSPOSE -1), a dark organ holding wide chords two bars, a dark pad and the choir, the tape strings' ostinato in eighths, a deep boom on one and toms into the fourth bar, no hats; STYLE SCI-FI – 60 BPM, slow and mysterious, no drums: brass swelling on dark minor chords, a soft lead singing on top (gliding, vibrato, echoes; 2 dB under the chords, no fright), a cold pad and drone, rain all around, the arpeggio far off in eighths; no risers or impacts in either
- [ ] TRAP and ROLL (4 Dec): STYLE TRAP, GENERATE – half time at 140, the hats rolling here and there (more with DENSITY), the 808 on the kick and sliding; EDIT: hold a pad, F2 (drums: knob 2) ROLL OFF/X2/X3/X4/X6 – the kick under a roll plays once; BEAT TRAP and BASS LINE 808 under another style
- [x] REC timing (3 Dec): play along with the band – notes on the beat you played, not one late; beat 1 a hair early still lands on beat 1; REC from stopped: a full count-in bar [19 Dec, emulator: eight notes up to 60 ms early or late all on their beat. Changed: from stopped the count-in lies before bar 1, the first note lands in bar 1 (it was bar 2)]
- [x] A damaged groove (3 Dec): a few bytes wrong – it loads with DAMAGE: PUT RIGHT; garbage – FILE CORRUPT, not loaded, never LOADING [19 Dec, emulator: 114 files broken in 1 to 200 places: no crash, nothing loud; cut off: FILE CORRUPT; garbage: not in the list. Found and fixed: THE DEMO said DAMAGE (an unused audio slot), a sound value of millions screamed]

### From COMPOSE A SONG

- [ ] Start page › COMPOSE A SONG: the GROOVE track shows INTRO 1/n, then VERSE …; the intro has no drums (the bass in
  its second half); the second chorus / drop is not the first one again
- [ ] GROOVE track › ARC: the sections drawn, the line moving; SHAPE changes the song (the toast names it), LENGTH LONG
  about twice as long (the bars at the top), PEAK 100 %: the quiet parts quieter, the loud ones fuller; KEY CHANGE OFF:
  the last chorus stays in key
- [ ] Listen for the filters: the intro a little darker, a chorus a little brighter, never a jump
- [ ] Save (45 s), power off and on, LOAD A GROOVE: it comes back as a song (ARC there); GENERATE A GROOVE: a loop, no ARC

## 0.9 Release candidate (by 14 December)

From here only fixes, no new things.

- [ ] A fresh start (no saved state) in the Playground: the start page, PLAY THE DEMO, every start
  choice once; no crash in normal use (the rules ask for both)
- [ ] The demo for a stranger: someone who has never seen Overfall gets it to make music within a minute
- [ ] README, the cheat sheet and the screenshot match what Overfall does now
- [ ] The release on GitHub has overfall.wasm, overfall.zip and the screenshot, and that .wasm runs in the Playground

**Then:** **v0.9.0**, the candidate. Anything found after it: fixed, and tagged v0.9.1, v0.9.2 ... [19 Dec: v1.2.6 has them; its .wasm plays THE DEMO to the reference hash in the emulator; the Playground still to do]

## 1.0 The entry (by 27 December 2026, 23:59 CET)

- [ ] The last candidate played through once more in the Playground: the steps of 0.9
- [x] The repository public
- [x] **v1.0.0** tagged, the release checked (the .wasm downloads and runs)
- [x] Submitted on The Firmware Hub: VIBE FM as the device, "Enter it in the VIBE Box Challenge" ticked; the name, the
  one-line description, the VIBE features used (from the README), the repository and the release
- [ ] The entry's page on the hub opened and played once from there

## The SAMPLES browser (1.2.9, 22 Dec)

- [ ] ADD › A SAMPLE, SHIFT held: F1 says LOAD; SHIFT + F1: the browser, STICK and CARD
- [ ] A WAV, F1 LOAD: "ON THIS TRACK", the same track plays it; LOAD AS LOOP, HIT, SLICED each once
- [ ] A folder of notes (STEINWAY), F2 KIT: one instrument across the keys on that track
- [ ] F5 GRAB with something on IN 1, F6 RESAMPLE while the band plays: two new tracks, two WAVs on the card
- [ ] RETURN out of the browser: back on the track, nothing changed

## Two new styles (27 Dec)

- [ ] STEP BY STEP's STYLE list: grouped by kind, each row its kind and tempo, a line where a kind starts; the style picked is the one built
- [ ] SOFT GLASS (GENERATE, STEP BY STEP): no drums, no percussion; calm piano chords, soft pads, glass overtones
- [ ] SLOW HAND ROCK: a slow rock ballad – soft kit, guitars, organ, a lead guitar

## From the FM-1 firmwares (27 Dec)

- [ ] LIVE, band playing: F1 INTER (one track two bars, the band back over two), F2 DRAMA (the pads alone, in again a tone up: the KEY one tone higher), F3 END (down to the bass, then the band stops at the top); each key lit while its move runs, pressed again: off
- [ ] 80S POP and SYNTHWAVE: the snare's room cut short (gated), the other styles' drums as before
- [ ] Two GENERATEd grooves of one style with the same FM sounds: a little different (SOUND's levels, decays, feedback)

## The full check (27 Dec)

- [ ] CLK IN: F1 CHANGE, F6 BACK (to the MENU); its note on one line above the meters
- [ ] STEP BY STEP on STYLE: F5 BACK leaves (to the start page or the MENU, where it came from)
- [ ] An empty pattern, F2 CLEAR: says so; an empty chain, F6: says so; a track's FX board with no pedal, F3 MOVE / F4 BYPASS: says F1 adds one

## A new groove leaves the playing one alone (27 Dec)

- [ ] A groove playing, the start page › STEP BY STEP: on every step A, B, SHIFT + A / B and the pads change nothing in the groove playing; RETURN out: it is as it was

## HOME: the notes at their height (27 Dec)

- [ ] HOME with the band running: every track's steps show the notes at their height (a melody moves, a chord is a short bar, drums in three rows: hats, snare, kick); the picked track as before
- [ ] HOME 1x, the controls: F4 GENERATE heads the right column (11 rows left, 9 right)

## CHORDS while playing (27 Dec)

- [ ] CHORDS with the band running: the bar playing has a thin teal line under it, no fill; the picked bar keeps its frame and its knobs change it

## F keys on ADD and the settings lists (27 Dec)

- [ ] ADD: F1 PERC, F2 BASS, F3 HARMONY, F4 MELODY, F5 MORE go to their group, again its next (round); F6 BACK; the group's key lit
- [ ] HAND PLAY, MIDI, REC: F1 CHANGE as a push, F6 BACK as RETURN; the MENU: F1 OPEN / DO IT, F6 BACK; the credits: F6 BACK
- [ ] LOAD A GROOVE (from the start page and from the MENU): F6 BACK goes back where it came from

## The controls screen (27 Dec)

- [ ] HOME on the tracks: HOME 4X SETTINGS (MENU) top left, the rows in the order of the work, every text fits its box

## Drums on SEQ (1.2.10, 26 Dec)

- [ ] A drums track, SEQ: a pad tap says "DRUMS: STEP BY STEP IN EDIT (F2 ON HOME)", the steps stay; only knob 1 shown
- [ ] REC, UNDO, CLEAR and the GENERATE and PLAYS tabs still work on that drums track
- [ ] A bass track's SEQ and a sliced loop's SEQ: pads still set and clear steps

## Tagging a version

A new version on `main` is tagged by itself: when `overfall/firmware.json` and `overfall/of_menu.h` (AB_VERSION) hold a
version without a tag, the release workflow builds Overfall, makes the tag on that commit and a release with
overfall.wasm, overfall.zip, the icon and the screenshot. The same version again on `main` makes nothing new, so only
raise it on `main` when it may go out.

By hand still works:

```sh
git fetch origin && git tag v1.0.0 origin/main && git push origin v1.0.0
```

## The control check (automatic, 23 Nov)

`echo '#define OF_CTLCHK 1' > overfall/of_mkdemo_on.h`, build, run the wasm in wasmtest for about 3000 s with an empty
`"steps"` and a fresh store, then delete of_mkdemo_on.h and build again. Clear Zig's cache (`rm -rf ~/.cache/zig`) after
creating and after deleting of_mkdemo_on.h: Zig does not see a header appear or go and builds from its old objects. Every page (42) is opened from HOME the same
way each time and every button, SHIFT + F key and knob is tried once; the log lists `CK <page> | <control> LABELLED BUT
DEAD` – a labelled F key that changed nothing (screen, groove, page). The knob column is rough: lists and pictures there
count as "labelled". 23 Nov: no broken control; the labelled F keys that did nothing only had nothing to do (CANCEL
without a take, CLEAR on an empty pattern, BYPASS without pedals, BACK on the first step). 10 Dec (0.8.5): no broken control
either – the F keys flagged had nothing to do (CLEAR, DELETE on an empty chain or THE DEMO, ALL when all are shown,
DELETE / SPACE / CLEAR on an empty name, F1 on FEEL's first bank, BACK on the first step, FX's MOVE / BYPASS without
pedals); SEQ PLAYS' ITS LENGTH and NOW and CLK IN's light panel are things to read, not to turn.

## COMPOSE A SONG (23 Nov)


