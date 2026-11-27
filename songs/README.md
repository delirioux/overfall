# Songs

`OVERFALL_DEMO_TOUR.overfall` – the demo (25 Nov): a tour that shows what Overfall does, as a song of patterns, about 7
minutes, then round again. It plays at once on a fresh device (AT POWER-ON: THE DEMO).

| # | Part | Key | Tempo | Meter | Dressed with |
|---|------|-----|-------|-------|--------------|
| 1 | THE OPENING: COSMIC SYNTH | C# lydian | 100 | 5/4 | CHORDS at 9THS, a light FLANGER on the lead, the pad FLIES BY, an LFO pans the chords |
| – | XFADE | | 100 → 116 | 5/4 → 4/4 | |
| 2 | Jarre's way (COSMIC SYNTH) | A minor | 116 | 4/4 | the sequencer running (SEQ SQUARE, ARP up 1/16, 2 octaves, flying by), the STRING MACHINE slowly phasing, the bass sequence's filter sweeping, a SYNC LEAD, the RHYTHM BOX |
| 3 | DOWNTEMPO | D dorian | 88 | 4/4 | its own smooth band; the pad slowly ORBITs, an LFO gently opens it |
| 4 | HOUSE | A dorian | 124 | 4/4 | PUMP on chords, pad and bass, the filter breathing, a FILTER pedal, a SOFT LEAD melody on top |
| 5 | TRANCE | E minor | 138 | 4/4 | the PLUCK on ARP (up, 1/16, 2 octaves), a BRIGHT LEAD over it, CHORUS on the pad, PUMP |
| 6 | TECH HOUSE | F phrygian | 126 | 7/8 | a little DRIVE on the bass, a little CRUSH on the percussion |
| – | XFADE | | 126 → 110 | 7/8 → 3/4 | |
| 7 | FRENCH DISCO | Bb dorian | 118 | 4/4 | the filtered loop: the chords' filter breathing over 4 bars, PUMP |
| 8 | LO-FI | G dorian | 86 | 4/4 | the keys on worn TAPE, the drone slowly round you – half the DRUM & BASS tempo after it |
| 9 | DRUM & BASS | F# minor | 172 | 4/4 | high energy before the finale: the pad pumping, a SYNC LEAD flying by, the chords on E PIANO, a little DRIVE on the bass |
| 10 | 80S POP | C major → D major | 118 | 4/4 | once in C, then a KEY CHANGE a tone up |
| 11 | The way out: NU-METAL | D minor | 100 | 4/4 | its own band, the scratches fewer and further back |

No pack needed. It is built into the firmware as well (packed: 716 KB in about 34 KB): PLAY THE DEMO, first in LOAD A
GROOVE. After changing the song here, run `python3 tools/mkdemo.py` (it writes `overfall/of_demo.h`) and build.

**Made by the firmware itself** (`overfall/of_mkdemo.h`, never in a release): each part composed by NEW SONG's template,
dressed, caught on a pad, chained with XFADEs and EXPORTed as a song file. To make it again:

    : > overfall/of_mkdemo_on.h && sh tools/build.sh
    node .sdk/tools/wasmtest.mjs build/overfall.wasm gen.json out   # gen.json: {"seconds": 95, "store": "<an empty folder with a file power = 0x00>", "media": {"sd": {"dir": "@out", "write": true}}}
    cp "out/media-sd/VIBE FM/overfall/"*.overfall songs/OVERFALL_DEMO_TOUR.overfall
    echo '#define OF_MKMON 1' > overfall/of_mkdemo_on.h   # (optional: a build that logs pattern, TIME SIGNATURE, tempo and key as it plays)
    rm overfall/of_mkdemo_on.h && python3 tools/mkdemo.py && sh tools/build.sh

To load it from the file: copy it to the media into `VIBE FM/overfall/` (in the Playground: the folder picked with
**Media**, in the plugin: its media folder), then LOAD A GROOVE, pick it, PLAY. The song of patterns is ready to play
from slot 1; SONG shows the slots.
