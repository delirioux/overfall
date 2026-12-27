# Overfall – the manual

Everything Overfall does, a few lines each: what it is and where to find it. It is played with the controls the
VIBE FM Mk1 has, as the hub's Playground shows them. The quick how-to is the cheat sheet
(`overfall/cheatsheet.html`); why things are built the way they are is in `DESIGN.md`.

**How to move around.** HOME brings you back to the tracks from anywhere; on the tracks HOME goes round the
controls, the SCOPES, the mixer and the MENU. DATA picks a track; a DATA push opens its
pages. On a track's pages, turning DATA and a DATA push go page by page (a push after the last page: HOME);
what a page switches itself – an LFO or ARP on (F1 / F2), a SEQ step, a sample played – is a DATA push or the F key
named on the screen. Holding DATA pushed 0.6 s: FOCUS, DATA walks every control on the screen. On every page the four knobs under the screen turn the four values above them, and
F1 to F6 do what is written above them. RETURN goes back to the page you came from, and from the first one to the tracks
(pages turned with DATA too, one at a time); HOME, or RETURN held, goes to the tracks at once. There every track shows its bar: the notes at their height (a
melody moves, a chord is a short bar, drums in three rows: hats, snare, kick), the picked track bigger. On the settings lists (the
MENU, MIDI, CLK IN, HAND PLAY, REC) and LOAD A GROOVE F6 BACK is RETURN and F1 is the push (CHANGE, OPEN, DO IT).

## Ways to use it

There are no modes to switch between: these mix freely, even within one groove.

1. **You build it yourself.** NEW EMPTY GROOVE: the composer is off, tracks you ADD start empty; fill them with EDIT on
   the pads, SEQ, or REC from the keys and MIDI.
2. **You perform.** The LIVE map (fills, drops, moves, stutter), the pads on GROOVE (mute, solo) and PATTERNS to mix the band live, CHAIN
   and NEXT to shape the song as it plays, XFADE into the next groove.
3. **The band writes.** GENERATE, STEP BY STEP or COMPOSE, and the composer writes the parts (a GENERATEd groove nudges
   its FM sounds a little – the modulators' levels and decays, the feedback – so no two sound quite the same). EVOLVE (F5) keeps them
   varying; HOLDS keeps the band as you hear it until you GENERATE again. A composed LEAD moves on in 4-bar phrases
   from PLAY, over a CHAIN's patterns too: every fourth phrase as written, in the others its second bar a step or two
   away and its third an answer upside down, a little later (only what plays: the part stays as saved; not on HOLDS).
4. **You play along.** A track on the keys (HAND PLAY takes its part over), your voice or guitar as an input track with
   its own pedals, CATCH to turn a phrase into notes, chords or audio, FOLLOW to have the band follow you.
5. **Where it runs.** On its own, Overfall keeps its own time. In a DAW, or on MIDI or CLK IN clock, it follows the
   tempo and song position it is given, and the DAW can automate the mix.

---

## Touch

Wherever the screen can be clicked or touched (the plugin, the browser, a touch screen) a tap is the short way –
everything stays on the knobs and keys too:

- **HOME:** tap a track to pick it, tap it again to open it (the GROOVE track the same).
- **A track's pages:** tap < or > beside the page count; on SOUND tap a part of the sound (OSC, FILTER…), on LFO
  the LFO, on FEEL a track.
- **Lists** (ADD, LOAD A GROOVE, MENU, INSTRUMENT): tap a row to pick it, tap it again to open or do it. In the
  INSTRUMENT list a tap plays that instrument at once (a push keeps it, RETURN puts back the one you had).
- The F keys at the bottom and dragging up and down over a knob's value: the host does those for every Vibe.

## Starting

- **The start page** (at power-on, or MENU › THE START PAGE): NEW EMPTY GROOVE, LOAD a saved groove, GENERATE a
  groove in one go (its settings are on the page), COMPOSE one part by part, STEP BY STEP (a style, a key, a tempo and
  a time signature, then a whole song from intro to outro; each setting has the name it keeps after – TIME SIG, BARS,
  CHORDS, LOCK, NEW as on TEMPO & STYLE, KEY and CHORDS). The groove playing stays as it is
  until DONE builds the new one: A, B and the pads do nothing there (nor on the start page or NAME). Its STYLE list is grouped by kind (DANCE, SYNTH & POP, ROCK,
  JAZZ & LATIN, CINEMATIC & CALM; SURPRISE ME last). In it F6 or a push goes on, F5 back (on STYLE, the first: out); on the song's sections
  F1 INSERT puts a copy after the picked one and F2 DELETE takes it out, on its tracks F1 ADD and F2 REMOVE. A new
  groove is named last, on a keyboard on the screen.
  Below them, to listen to: THE DEMO, THE OVERFALL SONG and the holiday's tune.
- **THE DEMO:** a tour of nearly seven minutes through the styles, in a different key and time signature for each part. It plays
  at power-on (four clicks first, then the band); MENU › SYSTEM › AT POWER-ON switches that to the start page or the
  last groove – the screen says so as the demo starts.
- **THE OVERFALL SONG:** the firmware's own song – THE DEMO's opening (COSMIC SYNTH, C# lydian, 5/4, 100) grown into a
  whole song of 3:25: an intro out of nothing, the pluck and the bass rising, the groove, the theme, a break with the
  melody alone, a build, the theme again, the way out. Second in LOAD A GROOVE; it plays at once and ends by itself.
  It comes in as a groove of yours: change it (what you change goes into all its sections) and save it.
- **Grooves keep themselves:** every groove is saved by its name and comes back as you left it. AUTOSAVE keeps the
  latest state every 45 seconds.
- **A damaged groove:** every groove is looked over as it loads. Anything out of range is put right and the groove
  plays, with THIS GROOVE HAD DAMAGE: PUT RIGHT. A groove too damaged to repair, or a file cut short, is not loaded:
  FILE CORRUPT: CAN'T LOAD (at power-on: FILE CORRUPT: THE LAST GROOVE CAN'T LOAD). A badly damaged pattern is left out
  and the rest loads: PATTERN Pnn IS CORRUPT: LEFT OUT.
- **Undo / redo:** SHIFT + STOP takes back, SHIFT + REC does again, on every page; on HOME SHIFT + F2 and F3 too,
  24 steps back, while the band plays on.

## The band

- **Tracks:** up to 16, each one instrument: drums, percussion, bass, chords, pad, lead, pluck, SFX, a sample, an audio
  take or an input. F1 ADD a track picks a kind (BASS, STRING BED, ARPEGGIO, RAIN …) and it starts playing along: DATA or
  F1 PERC, F2 BASS, F3 HARMONY, F4 MELODY, F5 MORE (atmosphere, your own) to a group – again: its next –, a push takes it,
  F6 BACK.
- **GENERATE (F4):** the picked track's part written new, on the chords there are. A drum track gets its own kick
  figure, backbeat, hats, a percussion voice and fill each time, all within the groove's style. While a chain plays, the chain goes
  on and the new part stays in the part it was made in. On the GROOVE track: new chords and every part new (a new
  groove from here: the chain stops). SHIFT + F4 (HOW) opens the track's GENERATE page: how busy, how high, which beat or bass line.
- **EVOLVE (F5):** the band keeps varying as it plays, a little every few bars. In a chain it stops the chain and
  varies the part you are in; PATTERNS (F6), F1 plays the chain again.
- **Styles:** over twenty, from house, trance and drum & bass to jazz, bossa nova, big band, nu-metal, trap, melodic EDM, EPIC SCORE, SCI-FI, SOFT GLASS (very calm: no drums or percussion, slow soft chords on a piano, pads
  and strings, glass overtones from a celesta, a glass pad and glass dust, the pads and chords soft; the bass walks
  down onto the tonic in the progression's last bar) and SLOW HAND ROCK (a warm 70s rock ballad: guitars
  picking and strumming, an organ under them, a soft kit, a singing lead guitar). A style
  decides the instruments, how the drums and the bass play, the tempo, the swing and how colourful the chords are.
  The classics where they belong: OLDSKOOL a HOOVER lead, RAVE STAB chords and an ACID LINE bass; TRANCE a SUPERSAW
  LEAD over a TRANCE ANTHEM pad; DRUM & BASS a REESE; SYNTHWAVE a JUNO PAD and a MIAMI LEAD; 80S POP DX ELECTRIC
  keys (80S POP and SYNTHWAVE give the drums a GATED ROOM: their reverb a dense room the hits open and a gate cuts off
  after a quarter second, the 80s drum sound); COSMIC SYNTH a MOOG ROUND bass; TRAP an 808 BASS that plays on the kick and slides, under hats that roll; MELODIC EDM a PAN FLUTE melody over a GRAND PIANO and a hard-pumping TRANCE ANTHEM, slow and heavy at 90; EPIC SCORE dark and low (an octave down to start with) – a DARK KEYS ORGAN holding wide chords over a DARK PAD SOFT and SILK STRINGS, REEL STRINGS running in eighths and only a deep boom for drums (BEAT SCORE), slow at 72; SCI-FI slow and mysterious, a neon city in the rain, no drums – CS BRASS swelling on dark minor chords, a SOFT LEAD singing slowly on top with glides and vibrato, a DARK PAD GLASS, a COLD DRONE GLASS, RAIN all around, a SYNTHWAVE ARP far off in eighths with long echoes, at 60. Neither ever takes a choir or voices – soft, wide instruments only (GENERATE and the INSTRUMENT list's STYLE filter too). WOBBLE, CHIPTUNE and the G-funk SINE WHISTLE are yours to pick (INSTRUMENT).
- **Trugschluss:** in a song with an ARC, before the last chorus (three times in four; COMPLEX on the CHORDS track: from half to
  always) and at its end (half the time, from eight bars on), the section's last four bars let the dominant land on vi instead of home (minor: bVI)
  – V vi IV V – and only then comes home: the deceptive cadence. In a minor key its V is a major chord, which pulls home harder. Chords you set yourself (BARS too) stay as they are.
- **The band listens:** each track is fitted to the others – the bass to the kick, the chords out of the melody's way.
- **Held notes:** a pad often holds the notes two chords share and only moves the ones that change, as a string
  section or an organist would (TIE: the composer's choice per pad, more often in calm styles; yours on ENV).
- **ANSWER:** a track that listens to another track, or to what you play, and plays back: an echo, a reply, a canon.
- **Sound engines:** analog, FM, drums, PHYS (strings, bars, bells, flutes, nature: rain, a waterfall, droplets,
  thunder), WAVE (wavetables), GRAIN (clouds of a sample), REELTAPE (the 1960s tape keyboard) and samples.
- **Sounds:** the built-in ones, 222 made ones, a hundred PRESETS to start your own from, your own saved sounds, and
  the Overfall Pack (pianos, brass, strings, winds, a harp, drum kits) when it is on your media.

## The GROOVE track

The top track is the groove itself. Its pages:

- **TEMPO & STYLE:** tempo, swing, time signature, and knob 4 the **STYLE** GENERATE follows from now on – drums,
  bass, chords – for an empty groove too. Turning knob 4 or F6 STYLE opens the list: DATA through it, a push takes it,
  RETURN not (a tap on a row picks it, a second tap takes it). Nothing already written changes; a part of another style
  (as in THE DEMO) keeps its own. F1 NAME, F2 HAND PLAY (what the band does while you play a track yourself).
- **TAP:** tap the tempo; F2 /2 halves it, F3 x2 doubles it (40–240).
- **F1–F4 under the knobs:** on any page, an F-key with nothing of its own steps the knob above it one notch (SHIFT +
  that key: back) – its button shows the knob's name, faintly. TIME SIG, SCALE, the ARC's SHAPE: tap instead of turn.
- **A and B** (as on every Vibe): A picks the track (the GROOVE on top), B its sound (on its
  TRACK page the INSTRUMENT list opens: a push keeps, RETURN puts it back); SHIFT + A the tempo, SHIFT + B the swing.
  On the GROOVE B skips through the chain. On SEQ: A the step, B the note, the DATA push sets or clears it (not on drums: those in EDIT).
- **KEY:** the key and the scale. **FREE** (F1, on in a new empty groove): no chord progression – every bar the key's
  own chord, CHORDS can't be edited – the pads play all twelve notes and EDIT › NOTE moves in semitones. F1 again:
  chords back (GENERATE on GROOVE writes new ones). Knob 1 KEY moves the whole band a semitone up or down.
- **CHORDS:** the progression by hand, a chord a bar – the key's own or from outside it (bVI, bVII, a dominant …),
  with sevenths up to 13ths. CHORD COLOUR sets how often the composer reaches outside the key. F1 LOCK: your chords –
  nothing rewrites them (again: the composer's); F2 SAVE and F3 LOAD a progression in the SLOT on knob 4 (the tracks
  follow from the next bar); F4 BARS 4, 8 or 16 (SHIFT + F4: bars 1–4 copied over the rest); F5 NEW: another idea.
- **NEW:** new chords or a new groove from here.
- **ARC:** the song's sections (intro, verse, chorus, build, drop, bridge, outro), their length (SHORT to start with) and where it peaks.
- **SAVE (F2 with GROOVE picked):** the band as it is now into a pattern – tap a pad (the taken ones light in their
  colours), or F2 again for the next free one; RETURN: not. A pattern is **what plays**: which tracks, their notes,
  how long – a pattern you SAVE stays exactly as you saved it. **In a generated piece what you change is carried
  across:** whatever you change while it plays – a note (EDIT, REC), a track added or deleted, an instrument, a
  setting, FEEL, the mix, GENERATE on a track, the key, the scale, the chords, the tempo – goes into every pattern the
  composer made (STEP BY STEP, COMPOSE A SONG, the ARC) at once, so the next section never takes it away.
  Each section keeps the rest of its own: a note you add goes into every section's part beside its own notes, a key
  change moves every section's notes, a volume goes on every section's track. A track you add goes into all of them,
  one you delete leaves all of them. UNDO takes it back out of them too. (A pattern of another style – THE DEMO's
  fifteen – is another band: it comes as it was saved.) A song: build it up and SAVE after each step, then tap the pads
  in order on CHAIN (F6 on HOME). On PATTERNS, F1 SAVE works the same: a pad, or F1 again for the next free one. Changed and not saved: a dot after P01 in the top bar, and NOT SAVED on the
  GROOVE row (the tracks there are, their notes) – F2 SAVE on its pad keeps it. A playing chain says CHAIN on the GROOVE
  row, with its pattern and bar; one pattern on its own says PATTERN 1 LOOPS.
- **PATTERNS and CHAIN:** a pattern is a snapshot of the whole band; 16 of them, one per pad. CHAIN plays them in
  order, each as often as you set – that is the song. TEMPO (knob 3 on PATTERNS) gives a pattern its own tempo: the
  chain switches to it when that pattern comes in (SHIFT: in tens). SAME, the default, leaves the tempo as it is – so
  you can still push it live.
- **NEXT (F3 on PATTERNS):** keep the part you are in and go on to the next one (COPY, VARY, BUILD, BREAK or
  NEW CHORDS), stored in the next free pad – a long groove part by part.
- **TIMELINE:** the whole groove in one line, a row per track (dark where it rests), the playhead running along. Knobs 1
  and 2 move the cursor by pattern and by bar, knob 3 picks the track. F1 START, F2 << and F3 >> the pattern before and
  after, F4 GO HERE (from the cursor at the next bar line; stopped: PLAY starts there), F5 EDIT (that pattern loops from
  the cursor and the track's SEQ opens there: a note you change sticks), F6 PLAY SEQ (the chain on from the cursor).
- **XFADE:** into another saved groove, as a band changes songs. Knob 1 picks the groove, knob 2 the length (2, 4 or 8
  bars), F1 starts it: from the next bar this groove keeps its drums and bass, the rest fades out and the tempo glides
  to the new one's. On the bar after, the new groove takes over without a stop – its drums and bass at once, the rest
  fading in – and from then on you are in it; this one is saved and gone. Its samples and takes join as soon as they
  are loaded, its patterns and chain after the switch. Stopped, F1 simply loads it.
- **Time signatures:** 4/4, 3/4, 6/8, 12/8, 5/4, 7/8 and odd groupings (5/8 as 2+3 or 3+2, 8/8 as 3+3+2 or 3+2+3,
  7/8 three ways); triplet and quintuplet grids per track.
- **Key change:** the last chorus a step up.

## A track's pages

- **TRACK:** the track alone as a scope and a spectrum; INSTRUMENT, VOLUME, TRANSPOSE, VARIATION. Turning INSTRUMENT
  opens the list of what suits the track and plays each one as you turn – take your time, play the keys and pads:
  A push keeps it, RETURN puts back the sound you had, as it was (your own edits too). Anything else keeps it.
- **SOUND:** the synth itself, a page of four settings at a time, with a drawing of what they do. F5 saves your
  own sound. **GLIDE** (analog, FM, WAVE, PHYS) lets the notes slide into each other. On an audio track (a recorded
  sample) SOUND is its SAMPLE page, on a sample-kit track TRACKER.
  A setting that only acts through another shows when that one lets it (its place stays empty until then): WAVE 2,
  TUNE 2 and DETUNE with BLEND up; the FILTER ENV with ENV > CUT; on FM an operator's RATIO, DECAY, SUSTAIN with its
  LEVEL, FEEDBACK with OP 4's, VEL > BRIGHT with any modulator; OP 1, the one you hear, fades by its own DECAY and SUSTAIN (a piano, a pluck die
  away while held);
  on WAVE ITS TIME with ENV > POS or ENV > CUT, LFO RATE with LFO > POS; GLIDE where one note plays at a time (VOICES
  ONE NOTE, or a bass or a lead AS THE PART – not on bars, bells or nature), TIE on every track but the drums; on PHYS VIBRATO only
  BLOWN, no BODY on the E-GUITAR. SPACE: SPEED with a MOVE, DEPTH with SWAY or FLY-BY, HEIGHT with the room's AMOUNT.
- **ENV:** the envelopes, and **TIE** (ON / OFF): the notes two chords share sound on instead of being struck
  again – on every track but the drums: a bass or lead holds a repeated note on; over a pattern change and the CHAIN too
  (same sound). On NOTES after the envelopes, or beside GLIDE on FM. The composer picks it once for a pad, EPIC SCORE
  and SCI-FI start with it on their chords, pads and bass; yours stays.
- **LFO:** two LFOs per track, on the level, the place, the pitch or any SOUND setting. F1, F2 switch LFO 1 and 2
  on and off; F3 SYNC / FREE: in time or in Hz; F4 INVERT: the other way round.
- **ARP and GATE:** the arpeggiator on the chords and held keys (MODE: UP, DOWN, UP + DOWN, DOWN + UP, RANDOM,
  AS PLAYED, CHORD, CONVERGE from the outside in, DIVERGE from the inside out, THUMB with the lowest note between each,
  PINKY with the highest, STRUM the chord low to high; ADD's ARP picks a mode, rate and range by its ENERGY); the trance gate – its 16 steps: F4 STEP > (SHIFT:
  back), F5 SET (the pads play the track, as everywhere).
- **FX:** the track's own pedalboard (see Pedals).
- **SEQ:** the part as a piano roll; REC records the keys or MIDI into it (overdub or replace). On a drums track SEQ shows
  the steps but does not change them: drums are set step by step in EDIT (F2 on HOME), a drum at a time. Its next tab is its GENERATE
  page: knob 1 this bar or ALL BARS, knob 2 BUSY (0–100 %, AS IT IS: the track's DENSITY), knob 3 HEIGHT (up to two
  octaves down or up; not on drums); knob 4 on a drums track BEAT (AUTO as the style has it, FOUR, DISCO, BREAK, 80S,
  LATIN, SPARSE, DNB, SWING, MARCH, BOSSA, METAL, TRAP), on a bass BASS LINE (AUTO, OFFBEAT, OCTAVE, ROLL, TUMBAO, SUSTAIN,
  WALK, OOMPAH, BOSSA, RIFF, 808) – how GENERATE writes them from now on, as STEP BY STEP's (STYLE sets both to its own). SUSTAIN is one long note a bar; ENERGY or
  BUSY well up makes it two, four or six, each held to the next. F1
  GENERATE writes it, F2 KEEP MINE / REPLACE MINE (the notes you set), F3 UNDO. A pad and SFX have no BUSY.
  The tab after it, PLAYS: knob 2 GRID (1/8, 1/8T, 1/16, QUINT – five to a beat –, 1/16T, 1/32; the part moved onto
  it), and when the track plays – every pass, or ONCE: its bars once when a section starts (any, or one kind: the
  chorus, the drop …) and then silent, or from the next bar at F1 FIRE. A riser before the drop, a crash on the 1.
- **EDIT (F2 with a track picked):** the steps on the pads – tap to add or remove, the knobs set the note, velocity
  and length; copy, shift and clear bars. **ROLL:** hold a pad and press F2 (or turn knob 2 on drums): the step plays
  2, 3, 4 or 6 quick hits instead of one (OFF, X2, X3, X4, X6) – the 1/32 and 1/64 hi-hats of trap; on a drums track
  the kick plays once, the rest rolls.
- **SPACE:** where the track is in Siren Space (see The mix). The knobs place it – ANGLE, DISTANCE, HEIGHT, WIDTH – and the pads and keys play it, so you hear it there; the room shows only this track, SHIFT + F2 all of them.
- **FEEL:** six sliders per track – ENERGY, DENSITY, SWING, GROOVE, BRIGHT, HUMAN (F1 1-4, F2 5-6); F3 TO ALL puts this
  track's feel on every track, F4 COPY and then PASTE on another, F5 RANDOM a new feel for the band (every track
  nudged the same way, each a little its own); F6 RESET puts them all back, SHIFT + F6
  only the one turned last; a pad and SFX
  have no DENSITY. DENSITY is how busy GENERATE writes: more notes, and on a bass the pickups at the end of the bar
  (the third, the fifth, a step to the next chord) and now and then a fifth or an octave inside it. A slider is only
  there where it does something: no DENSITY on a TAKE or an ANSWERS track, no BRIGHT on a drum kit, a sample or grains,
  no SWING on triplets, fives or 32nds; an INPUT or AUDIO track has none. DENSITY (and ENERGY's part) on a composer's
  track rewrites it in a pattern too – the pattern shows NOT SAVED. SWING swings the sixteenths in every TIME SIG (6/8,
  12/8, 5/8, 7/8 too), the eighths in a simple one. GENERATE gives each track a little HUMAN (LEAD 20; CHORDS, PLUCK,
  PERC 15; DRUMS, BASS 10; PAD and SFX none).
- **Yours or the composer's:** each track is AUTO (the composer writes and varies it) or ON REQUEST (its notes stay
  until WRITE). Set a step by hand or record into a track and that one track turns ON REQUEST – the others stay AUTO;
  the message YOURS NOW says so. WRITE on SEQ, or a GENERATE of the groove, gives it back to the composer.
- **SOUNDS (F6 on TRACK):** every sound in one list, found by mood, kind, style and part; each plays as you pass it.
- **Delete a track:** SHIFT + F6, twice.

## Playing

- **Keys:** play the picked track, in its scale.
- **Chord lights:** in an empty groove a CHORDS or PAD track (still empty or not) lights the pads that make a chord of the
  groove's key: press one and the whole chord sounds; the other pads play their own note. Knob 4 on HOME goes to the next chord – the key's seven triads, then its sevenths –
  and the track shows its name and its keys on a small piano, for who plays the keys. REC on HOME records it: a count-in, play, turn knob 4 between
  the chords, REC again stops.
- **A MIDI keyboard:** plays the picked track, on any channel, also with the band stopped. Pick another track and that one
  plays: a note still held rings on until you let it go, the sustain pedal works across both. With GROOVE picked it plays the
  track you had last. So: ADD the sounds you like, each with its effects, and switch with DATA as you play. A channel for every
  track instead: MENU › MIDI, CLOCK & CV › BY CHANNEL.
- **Pads:** they play the selected track. With GROOVE selected they mute (tap) and solo (hold) the tracks; on the LIVE page
  they are the LIVE map; on PATTERNS the patterns (a tap plays one from the next bar; an empty pad, or one held, saves
  the band there); on CHAIN a tap adds one.
  **SHIFT + a pad** saves the band as that pattern, from any page – the quick way live: it saves over a pattern
  without asking (SHIFT + STOP takes it back). Holding SHIFT lights the pads in the patterns'
  colours: one colour per TEMPO, so every pattern at the same tempo has the same colour (grey: SAME; the tempos used,
  slowest first: indigo, lime, magenta, ice, coral, gold) – the same colours as on PATTERNS and CHAIN.
- **HAND PLAY:** playing a track yourself takes its part over for a while; the band goes on around you.
- **LIVE (F3):** one map of pads – FILLS (roll, toms, kicks, a crash), DROPS (drums, bass, both, the band: a tap is a
  bar, a double tap holds it, a tap again ends it at once), MOVES (riser, build-up, filter sweep, tape stop) and
  STUTTER (1/4 to 1/32 repeats while held). Knob 1 sets how long a fade takes. The song moves on F1-F3, from the next
  bar (pressed again: off): **INTER** – the band out in a beat but one track (the drums, else the bass) for two bars, back
  in over two more; **DRAMA** – the band out but the pads and textures (a drone) for two bars, then in again a whole tone
  up; **END** – the band out over two bars but the bass (else the drums), two bars of it alone, out over one, and the band
  stops (back to the top).
- **Transport:** PLAY starts, STOP pauses, STOP again goes back to the top; SHIFT + PLAY: **LOOP** – the pattern (or section) holds as it is, for editing: the CHAIN and the sections wait, EVOLVE, the thinning on repeats, the LEAD's phrases and the ARC's fills stop, everything plays as written; LOOP shows at the top, SHIFT + PLAY again goes on. STOP also stops the Christmas jingle at power-on, a count-in (the click, nothing recorded) or a recording (what it has stays), and THE DEMO's four clicks.
- **The keys' octave:** − and + (OCT− / OCT+) move the keys and the melody pads an octave, from C-1 (MIDI's lowest note) up – below C2 Overfall moves them itself, as far as MIDI goes; the screen says where they start. MIDI in plays the notes it sends.
- **MIDI learn:** MENU › MIDI LEARN, then a knob or pad on the tracks, then your controller;
  RETURN cancels.

## Inputs: you in the band

- **INPUT tracks:** ADD › INPUT puts IN 1 or IN 2 in the mixer as a track (two at most, or IN 1 + 2 in stereo), with
  TYPE for LINE, MIC or HI-Z (a guitar). The FEEDBACK guard watches it too: when the speakers start to howl into the
  mic, the track goes down 20 dB for a moment (FEEDBACK on the screen).
- **Pedals:** sixteen, up to ten on a board, each kind once, in the order you set (DATA picks one, MOVE > on F3 moves it
  later in the chain, SHIFT + F3 earlier) – FILTER, DRIVE, FUZZ, CHORUS,
  FLANGER, TAPE, CRUSH; for a voice AUTOTUNE (to the key or chromatic), HARMONY (one to three voices on the chords) and
  VOCODER (your voice shaping the band's chords); for a guitar AMP (CLEAN, CRUNCH, LEAD: a valve amp and its speaker),
  SPRING (the amp's spring tank), TREMOLO and DELAY (both in time), COMP and WAH (AUTO, or on an expression pedal).
  MIX is always knob 1. Every track has its own board too (FX).
- **TUNER:** F6 on an input's board. The input is silent while it is open.
- **REC on a track:** on HOME with the track picked, or on any of its pages, REC records notes – a count-in (1, 2, 3, 4, or as the
  TIME SIG counts), then play the keys, the pads or MIDI; REC again stops. REC SET (F5 on SEQ): overdub or replace, the
  count-in, the length, the quantise. On a sample track's SAMPLE page REC records the sample. On HOME a
  sample track records while it is still empty; with GROOVE picked REC does nothing (it says so); a recording running, REC stops it anywhere.
  Notes land where you heard the music as you played them: the device's (or DAW's) delay to your ears is taken off before
  quantising, so playing along doesn't push notes a step late. Beat 1 hit a hair early (in the count-in's last eighth)
  counts as beat 1. REC from a stopped band counts in a full bar first.
- **CATCH / A TAKE** (ADD › A TAKE): sing or play into IN 1 / IN 2 and it becomes a new track. The
  click always plays while you record (RETRY too). A take is one pattern long: it stops by itself at the pattern's
  end, or on the nearest bar when you press REC again, and the notes land where you played them in the pattern. What
  you sang or played becomes notes, chords or audio – then fix the key, the octave and the grid. A line shows where
  the track is playing. STRETCH (F2) draws a take shorter than the pattern out over the whole pattern (SNAP still
  works on it). OVERDUB (F3) plays the track and records over it: new notes are added, what was there stays (dim on the
  screen); UNDO takes the overdub back. FIT BAND (F4) makes the band follow the take: its key (KEY, knob 1, can be
  corrected first) and the chord of every bar where you played it; the composer's tracks are made again on them, your
  own tracks stay. UNDO takes that back too. Keep it (OKAY), RETRY or UNDO. SHIFT + F2: the take as a new AUDIO track
  instead, SHIFT + F3: as a SAMPLE.
- **FOLLOW:** the band listens to an input and follows it: what you play over four bars becomes the key and the
  chords of the next four.
- **The pedal input:** a footswitch and an expression pedal, set per track in MENU › CONNECTIONS › PEDAL. The
  footswitch: SUSTAIN, CATCH, MUTE, SOLO, BYPASS, FOLLOW, TAP TEMPO, PLAY / STOP or OFF; the expression pedal:
  EXPRESSION, ENERGY, DENSITY, BRIGHT, MOOD, PUMP, WAH or OFF. AUTO, as they come, picks by the track: drums, percussion
  and audio MUTE and ENERGY, an input CATCH and WAH, the rest SUSTAIN and EXPRESSION. F1 ALL AUTO sets every track back
  to AUTO; F2 WORKS ON: the selected track, or always INPUT 1 or INPUT 2 – whatever is selected, as a guitarist's feet
  want. CATCH on an input track records a take, then F1 TRACK (its notes as a new track), F2 SEED (the band follows it)
  or F3 BOTH; SHIFT: AUDIO, SAMPLE.

## Samples and audio

- **IMPORT** (MENU): a WAV from your media as a new track, then TRIM – or an `.overfall` groove file: it loads.
- **Sample tracks:** ADD › A SAMPLE gives an empty one; REC records into it, up to 8 bars (it stops by itself; REC
  sooner stops it sooner) – a limitation, to keep memory free. While an empty sample track is picked, and while
  it records, its input is open: you hear what you play before and during REC, through the track (its level, mute and
  place). Once it holds its sample the input is shut: it is a recorded sample. With a mic on
  speakers, use headphones or keep it down: when it starts to howl (feedback), Overfall turns the line down by itself
  for a moment (FEEDBACK on the screen) – what you record is never touched. A howl holds its pitch dead still; a
  whistle or a voice moves a little, so they are left alone. A loop follows the tempo; a hit plays as
  it is; one sample across the keys plays as a bass, chords, a pad, a lead.
- **SLICES** (ADD › SLICES): an empty track to REC a loop into, as a sample track (the same SAMPLE page: cut,
  reverse, UNDO). OKAY cuts it where it hits – the hits found wherever they are, each put on its nearest step, 32 at
  most – and the track becomes SLICES: pad n and key n play slice n, and its steps stand where the hits were, so it
  plays as you recorded it until you move them on SEQ (a break rearranged). GENERATE chops it anew: the rhythm of the hits stays, bar 1's downbeat its own slice,
  the rest shuffled – and with BUSY a stutter at a bar's end and hits in between; UNDO takes it back.
- **SLICES page** (a SLICES track's, after its TRACK page): the wave with its cuts; a pad or a tap on the wave picks a
  slice and plays it. Knob 1 SENSITIVITY (how fine it cuts at hits) and knob 2 CUT (HITS, or 8, 16, 32 equal parts)
  cut it again while you turn – its steps go back where the hits are, so a rearrangement goes. Knob 3 PITCH and knob 4
  LEVEL are the picked slice's own (−12: half speed); F1 REVERSE plays it backwards (an R on it). F2 CHOKE (on for a
  new one): each slice stops the one before – tight; off, they ring out. F3 CHOP: the keys play the picked slice at
  pitch, middle C as recorded – a melody of your own voice; again: the keys play the slices.
- **SAMPLE page:** a sample track's own page (in place of TRACK), the sample always in view. Empty, it says so:
  REC (F1) both starts and stops the recording; SHIFT + F1 LOAD opens the SAMPLES browser instead, for a WAV from the
  card or the stick on this very track (on a kit or sliced track F6 SAMPLES does the same). After REC you are back here with the silence already cut off both
  ends. Knobs 3 and 4 (or A and B) set where the sample starts and ends, CUT (F4) makes that the sample and zooms in
  on it, so you can cut finer. PLAY (F2) listens, REVERSE (F3) turns it around (PLAY and the track play it backwards, from the downbeat; A stays the left marker), UNDO (F5) takes back the last CUT or
  REVERSE, OKAY (F6) keeps it and goes HOME; SOUND opens TRACKER. While PLAY sounds, a line shows where it is.
  **By hand:** the keys play the sample in semitones (middle C as it was recorded); the pads an effect each, held as
  long as the pad – SPEED ×0.5 ×0.75 ×1.5 ×2; STRETCH (the pitch stays) half as long, twice as long, FREEZE, TO THE
  BAR; REVERSE, REVERSE + CRUSH, REVERSE + STRETCH, PING-PONG; STUTTER 1/16, TAPE STOP, SCRATCH, GRAIN CLOUD. SHIFT + F2
  on SAMPLE: the second pad bank (PADS 2) – ROBOT, RADIO, OCTAVE, CHOP, FORMANT bigger, FORMANT smaller. **Hold a pad and turn
  DATA** to set that effect (heard at once, SHIFT: in bigger steps): the speed (×0.5 to ×0.53, say), how long, where
  FREEZE holds, the bars, the bits, the stutter's length, the tape stop's time, the scratch's rate, the grains' size,
  the robot's Hz, the radio's drive, the octave's interval, the pieces, how much formant. One set for every sample
  track, kept on the device (as THEME). The same settings in a list: **MENU › SAMPLE PADS** – push into a value, turn
  DATA, or knob 1. GENERATE leaves a sample
  track alone (no notes to write for it). Knob 2, **PLAYS:** LOOP (with the pattern), BY HAND – only the keys and
  pads play it, once, when you want it – or ON STEPS: the track gets a SEQ page (as long as the pattern), and each step
  set there plays the sample once from its start, to its end (C4 as it is, other notes higher or lower; its TUNE
  too). A "wow" at the end of every 8 bars: an 8-bar pattern, one step on its last beat. SEQ shows each step as long
  as its sample sounds (its pitch and TUNE counted); past the track's end it goes on from its start, dimmer – as it
  plays. REC on that SEQ records the keys you play as steps, as on any track (on its SAMPLE page REC still records
  the sample). On HOME the track shows its sample's wave, as it is cut (and turned round), scaled to its loudest so a
  soft one fills the height too (as on the SAMPLE page). Knob 1 is the volume; SHIFT + knob 2 the THRESHOLD the silence
  is cut at after REC.
  **TUNE** (SHIFT + knob 1, ±24 semitones): the sample's own pitch – the LOOP, the pads and the keys all play from
  there. **PLAYS TUNE** (SHIFT + knob 3): WITH SPEED – higher is faster and shorter, as a sampler or a tape (in the
  LOOP it ends sooner, or is cut off at the loop's end); PITCH ONLY – as long as recorded. With SHIFT, encoders A and B
  still move the cut finely.
- **TRIM:** cut a take to where it should start and end. F1 AUTO CUT takes the silence off both ends (SHIFT + knob 2
  THRESHOLD: what counts as silence), F2 PLAY listens, F5 RESET brings it all back.
- **Audio tracks:** a recording follows the tempo and keeps its pitch. Reverse it on its SAMPLE page; chop, stretch,
  filter and crush with the pad effects and its PEDALS.
- **TRACKER (sample tracks):** fewer bits, a lower rate, the arpeggio, the slide; F1 PING-PONG (while held), F2 RETRIG
  (1/16, 1/32, off), F3 REVERSE, F4 plays it, F5 TRIM, F6 RESET: clean again.
- **The SAMPLES browser** (SHIFT + F1 LOAD on a sample track): a push opens a folder or plays a file; knob 1 PREVIEW
  (OFF, AS IT IS, IN TEMPO), 2 its LEVEL, 3 SORT by name or size, 4 LOAD AS – a LOOP in tempo, a HIT, SLICED (cut where it
  hits, as SLICES does), an instrument to play (BASS, CHORDS, PAD, LEAD, PLUCK, SFX) or a GRAIN cloud. F1 LOAD puts it on the track you came from, F2 KIT the folder's WAVs
  as one kit – or as one instrument across the keys when their names carry notes (PIANO_C3, Eb4) –, F3 FAV a file in or
  out of the favourites, F4 SOURCE: back to the card and the stick, F5 GRAB, F6 RESAMPLE (SHIFT: the picked track only).
- **RESAMPLE and GRAB:** the mix or one track recorded as a new sample from the next bar; GRAB the input's last
  seconds. Each is named by what Overfall hears (VOX_Am_122), becomes a new track and is written to your media.
- **IMPORT's browser:** DATA walks the card and the stick, a push (or F1 IMPORT) opens a folder or takes the WAV or
  groove file picked; F2 SOURCE goes back to the list of media. In LOAD A GROOVE, F2 twice deletes the groove picked.

## The mix

- **Siren Space:** every track has a place and a movement around you – on speakers and on headphones alike. The SPACE
  page shows it from above (this track; SHIFT + F2: all) – where it is set, its WIDTH as an arc, its movement's path faint, its HEIGHT at the side; the knobs place it, the pads and keys play it there. HEIGHT: from above brighter and with more room, from below
  darker with the floor's warmth (best heard on headphones). SHIFT + knobs 1, 2 set a movement's SPEED (a turn in 16 bars to 1/8 bar) and DEPTH.
  ROOM sets the room: SIZE (studio to cathedral), TONE, AMOUNT.
- **The reverb:** a stereo hall – each track goes in where Siren Space puts it, with a short pre-delay in a big room.
- **The delay:** in time with the tempo, a send per track.
- **COMP (MIXER, SHIFT + knob 1):** how hard the master bus's glue compressor works, for the whole band – 50 % is
  the bus as always (3:1 above -16 dBFS); down: gentler, up to 5:1 from -22 dBFS. More never makes it louder than 50 %,
  and the limiter at -1 dBFS after it stays whatever you set. Back to 50 % at every power-on; not kept in a groove.
- **PUMP:** a real sidechain – the kick makes the track breathe. Without a DRUMS track or a drum kit there is no kick: the PUMP knob is not shown until one is added.
- **The master:** a glue compressor and a limiter keep the mix together and never let it clip. Knob 1 on the
  GROOVE track is the master volume.
- **HOME's knobs:** on a track (as on a mixer channel) 1 VOLUME, 2 PLACE (around you: Siren Space's angle), 3 REVERB,
  4 DELAY (in an empty groove, on a CHORDS or PAD track: the next chord, see Playing; SHIFT + knob 4 DELAY); on the GROOVE 1 MASTER, 2 TEMPO, 3 SWING, 4 ENERGY (the whole band calmer or busier). A toast says the value.
- **Meters:** HOME again shows the controls, then the SCOPES – every track's wave over its sound in eight bands, in its
  colour, the peaks hanging a moment (worked out only while they are on the screen) – then the mixer, then the MENU; the TEMPO page has a vinyl-style
  stereo meter (phase scope, correlation, VU).
- **Headphones:** MENU › CONNECTIONS › HEADPHONES set to PRIVATE CUE: previews, the click and cued tracks (SHIFT +
  DATA push) in your ears only. MENU › CONNECTIONS › CUE switches SHIFT + DATA push's cue on or off.
- **FIRMWARE LIBRARY** (MENU › CONNECTIONS): the device's own list of firmwares.

## Keeping and sharing

- **EXPORT** (MENU): the whole groove as one studio WAV, in one push.
- **Groove files** (`.overfall`): a whole groove in one file. MENU › IMPORT loads it, or drop it on the window; the groove
  you had is saved first. `songs/` has a few, the groove of the video among them (`OVERFALL_FROM_EMPTY.overfall`).

## Connections (MENU › CONNECTIONS)

- **Ableton Link** (on the VIBE FM, when its own settings have it on): Overfall plays with the session, and PLAY, STOP
  and the tempo you turn or tap here go to everyone in it. Clock source AUTO does this. If the others share only their
  tempo (Ableton Live does, until you switch on Start Stop Sync), set the clock source to LINK: Overfall then takes
  that tempo over too.
- **MIDI, CLOCK & CV:** clock in and out, notes and CC out per track, thru, notes in (OMNI: the picked track, from the
  start; or by channel: all its tracks, or one of them, picked by Program Change), CV and gate.
- **CLK IN:** the clock input set to your gear's sync standard, with a light on every pulse and the tempo they make.
- **In a DAW (VIBE FM VST):** the DAW leads the tempo and the song position. 249 parameters it can automate: per track
  level, pan, mute, solo, its place in Siren Space (angle, distance, height, width, move, speed, depth), the reverb and
  delay sends, PUMP and ENERGY; for the groove the master, the room (size, tone, amount), swing, the LIVE fade, EVOLVE,
  and PATTERN – which pattern plays from the next bar, so the song's order can be written in the DAW.
- **The stage:** in the plugin and the browser, a second big picture (1280 × 720) for playing live from a computer –
  a mixing desk, the song's form, the chords, the tempo. Click any key or knob.

## System (MENU › SYSTEM)

- **MENU › METRONOME:** the click, for each moment on its own. **BEFORE PLAY** (OFF, 1 or 2 bars; OFF as it comes): a count-in
  when the band starts, from a pause too; never while a DAW, Link or a clock leads. **BEFORE REC** (1 bar as it comes): the same
  as COUNT-IN in REC SET. **WHILE IT RUNS:** OFF, REC IF NO DRUMS PLAY (as it comes: a click while you record notes, until a
  drum track gives the beat) or ALWAYS. **VOLUME:** 10–200 %. This once the other way: **hold PLAY** (or **REC**) half a
  second – with a count-in if it is off, at once if it is on. With HEADPHONES on PRIVATE CUE only you hear it.
- **THEME:** fifteen looks. Four are for colour-blind eyes – **DEUTAN** (green-weak, the most common), **PROTAN**
  (red-weak), **TRITAN** (blue-weak) and **GREY** (no colours, brightness only): tracks, pads, warnings and REC in
  colours that stay apart for those eyes.
- **HOLIDAY:** NEW YEAR (on by default), CHRISTMAS or OFF – a look of its own (unless you
  picked another), a tune at power-on and something in the top bar. NEW YEAR: Auld Lang Syne and fireworks, and LIVE's
  BUILD counts its last ten beats down, fireworks on the 1 – on HOME, LIVE and the stage, not in THE DEMO. CHRISTMAS:
  Jingle Bells, holly and bells. The tune never plays with the band. **PLAY THE HOLIDAY TUNE** plays it again.
- **AT POWER-ON:** the start page (ASK), each of its choices – NEW EMPTY GROOVE, LOAD A GROOVE, GENERATE A GROOVE,
  COMPOSE A GROOVE (rolled when you press PLAY), GENERATE STEP BY STEP – THE LAST GROOVE, THE DEMO, THE OVERFALL SONG (both play at once) or THE HOLIDAY
  TUNE (the start page, with the tune, also when HOLIDAY is OFF).
- **DATA IN LISTS** (which way turns down), **MESSAGES** (how long they stay).
- **ABOUT:** the version, the device, the load, the memory, and the credits. Top right on every page, two small bars:
  the upper one the LOAD (worked out from the voices sounding – the SDK has no clock to measure the processor; empty
  while stopped and silent, as the firmware then rests), the lower one the samples' memory.
