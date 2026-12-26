# Overfall · MIDI implementation

Plug in any MIDI keyboard or controller and it does what it does on the other delirioux firmwares (Tuna, Flyfish,
Daurade, Sill, Sardine, Manta, Snapper on the FM-1): the same messages, the same meanings. The common part is
marked ●, what only Overfall does ◆.

Settings: **MENU › MIDI, CLOCK & CV** (clock, notes out per track, CC out, thru, notes in), **MENU › CLK IN** and **MENU › PEDAL**.
They are the device's, and they are saved with every session (and its `.overfall` song file) as its gig setup – with the
MIDI LEARN bindings: loading the session puts them back, so a rig of keyboards and controllers is ready with the song. A
song without one (the demo) leaves the device's as they are.

## Coming in

| Message | What it does | |
|---|---|---|
| Note on / off | NOTES IN (MENU › MIDI, CLOCK & CV) – OMNI (default): any channel plays the track picked on HOME; BY CHANNEL, ALL ITS TRACKS: every track set to that channel plays it, layered, as a multitimbral synth's parts do (a track's channel is set on the MIDI page, 1–16 by default); BY CHANNEL, ONE TRACK: of the tracks on that channel only the one picked plays (below); OMNI: the selected track, whatever the channel. Velocity counts. A track's own part rests for the rest of the bar while you play it | ● ◆ |
| Pitch bend | ±2 semitones until the controller sets another range (RPN 0); smoothed (about 6 ms), landing exactly; drums don't bend | ● |
| RPN 0 (CC 101 = 0, CC 100 = 0, then CC 6 / CC 38) | the bend range per channel: 0–24 semitones (CC 6) and 0–99 cents (CC 38). An NRPN (CC 99 / 98) ends RPN data entry | ● |
| CC 1 mod wheel | vibrato on the track | ● (FM-1: through its mod matrix) |
| Channel / poly aftertouch | brightness (and a little vibrato) | ● (FM-1: through its mod matrix) |
| CC 11 expression | the track's volume swell, apart from its fader | ● |
| CC 64 sustain | held notes ring until the pedal comes up; drums ignore it | ● |
| CC 7 · 10 | level · pan | ● |
| CC 74 | brightness | ● |
| CC 91 · 94 | reverb send · delay send | ● |
| CC 93 | width (on the FM-1: the chorus) | ● |
| CC 5 · 71 · 72 · 73 · 75 | glide · resonance · release · attack · decay: not yet (the track pages have them as knobs, MIDI learn reaches them) | ● (FM-1: now) |
| CC 120 All Sound Off | the channel's tracks silent at once | ● |
| CC 121 Reset All Controllers | bend, mod wheel, aftertouch, expression and sustain back; the bend range is kept | ● |
| CC 123 All Notes Off (and 124–127) | every held note let go, the sustain pedal too | ● |
| Program Change | BY CHANNEL, ONE TRACK: program n picks the channel's n-th track (1 the first; a number with no track is ignored). Otherwise: the track takes the n-th sound that suits its role (wrapping round); samples, takes and the input keep theirs | ● (FM-1: the n-th preset of the track's engine) |
| MIDI clock, start / stop / continue, song position | Overfall follows (CLOCK SOURCE AUTO or MIDI / DAW) | ● |
| A learned CC (MIDI learn) | the control you bound it to; on any channel, and it no longer does what the map above says | ● |
| Anything else on a channel | passed on to MIDI out when MIDI THRU is on (notes as notes; clock is never passed, one master only) | ◆ |

## One keyboard, the track you pick (OMNI, the default)

Nothing to set up: pick a track and the keyboard plays it. Pick another while you hold notes and they ring on in the old
sound until you let go; the pedal and the wheels let go of it too. Driving several tracks from a DAW: set NOTES IN to BY
CHANNEL, ALL ITS TRACKS.

## One keyboard, a few sounds (BY CHANNEL, ONE TRACK)

For a player with a keyboard on one channel and a few tracks set up as its sounds: give those tracks the keyboard's
channel on the MIDI page and set NOTES IN to BY CHANNEL, ONE TRACK. The keyboard then plays one of them at a time:
its patch buttons (Program Change) pick the 1st, 2nd, 3rd track on that channel, or selecting the track on HOME does.
Switching is seamless, as on stage keyboards: notes still held ring on in the sound they started in, only the next
notes take the new one; the sustain pedal and All Notes / Sound Off reach every track of the channel, the other
controllers (bend, mod wheel, volume, expression, …) the one playing. HOME lights the number of the track each such
channel plays now. Several keyboards on several channels each pick their own. Which track each channel plays is kept
with the rest of the MIDI setup, in the device and in every saved session. The composer still plays a track's own
part: for a keyboard sound, ADD › YOUR OWN SYNTH (no part) or set the track's COMPOSER to ON REQUEST.

## MIDI learn

Any controller, whatever CCs it sends: **MENU › MIDI LEARN** (or, with an ENTER key, **SHIFT + ENTER** on the main page, a track's page, SOUND or ARP / GATE), turn
a knob (main: instrument, level, pump, energy; the track's page: instrument, volume, transpose, variation; SOUND and
ARP / GATE: the knob, TONE included) or press a pad (that track's mute), then move a knob or press a button on your
controller. Up to 16 CCs, each bound to one control of one track, on any channel — as on the FM-1 firmwares. A button
flips the mute each time it is pressed (its value crossing 64 upwards). RETURN (SHIFT + ENTER too) again cancels, as does leaving
the main page.

Never learned, as on the FM-1, because they mean something already: CC 0 / 32 (bank select), 1, 6 / 38, 11, 64,
96–101 (data increment, (N)RPN), 120–127. The bindings are kept on the device and listed at the bottom of
**MENU › MIDI, CLOCK & CV**: a DATA push on one clears it, CLEAR ALL (pushed twice) clears them all.

## Going out (MENU › MIDI, CLOCK & CV)

| | |
|---|---|
| Notes per track | NOTES OUT on, each track on its channel (on / off per track) — the band's parts and what you play |
| The pedal and your controller | sustain (CC 64), expression (CC 11), mod wheel (CC 1), pitch bend (±2 semitones), aftertouch: with the track's notes |
| The knobs | KNOBS AS CC: level CC 7, pan CC 10, energy CC 16, pump CC 17 |
| Clock | CLOCK OUT: 24 PPQ with start / stop, at Overfall's tempo (silent while a host leads) |
| Thru | MIDI THRU: channel messages from the input passed on |
| CV / GATE | one track as 1 V/oct (C2 = 0 V) and gate, or the gate as a clock (1/16, 1/8, 1/4) |

## CLK IN (MENU › CLK IN)

A pulse clock on the rear jack: each rising edge (about +5 V) is a pulse. Set it to the sender's standard:

| PPQ | For |
|---|---|
| 1 | a pulse a beat: metronomes, simple clocks |
| 2 | Korg volca, SQ-1, monologue / minilogue; Teenage Engineering Pocket Operators |
| 4 | a pulse a 16th step: Eurorack clocks, Arturia "1 step" |
| 8 | a pulse a 32nd |
| 12 | Roland CR-78, CSQ-600 |
| 24 | DIN Sync24: Roland TR-606 / 808 / 909, TB-303; Elektron |
| 48 | Sync48: older Korg DIN sync (KPR-77, DDM), Linn LM-2 |
| 96 | fine clocks: sync boxes, DAW sync plug-ins |

Also: TEMPO (half, as the pulses say, double), STARTS THE BAND (the pulses, or PLAY on the next pulse – for Korg pulses
that never stop), STOPPED AFTER (AUTO: four pulses missed; or 0.5, 1, 2, 4 s), A NEW RUN OF PULSES (starts at bar 1, or
keeps the place), TEMPO FOLLOWS (tight, normal, smooth). Falling-edge senders (a Korg set to "fall") must be set to
"rise"; DIN sync's start / stop line is not read – the pulses themselves start and stop the band.

## Not (yet)

MIDI learn on the FEEL and SPACE pages · the engine CCs 5, 71, 72, 73, 75 as a fixed map (MIDI learn binds them) · SysEx.
