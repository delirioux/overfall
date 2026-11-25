# Songs

`OVERFALL_DEMO_TOUR.overfall` – the demo (25 Nov): a tour that shows what Overfall does, as a song of patterns, about 6
minutes, then round again. It plays at once on a fresh device (AT POWER-ON: THE DEMO).

| # | Part | Key | Tempo | Meter | Dressed with |
|---|------|-----|-------|-------|--------------|
| 1 | THE OPENING, Jarre's way (COSMIC SYNTH) | A minor | 116 | 4/4 | the sequencer running (SEQ SQUARE, ARP up 1/16, 2 octaves, flying by), the STRING MACHINE slowly phasing (FLANGER), the bass sequence's filter sweeping, a SYNC LEAD swaying, the RHYTHM BOX |
| 2 | DOWNTEMPO | D dorian | 88 | 4/4 | its own smooth band: FEATHER KIT, SUEDE BASS, WARM BLANKET, TINE PIANO, NYLON PLUCK, MORNING MIST; the pad slowly ORBITs, an LFO gently opens it |
| 3 | HOUSE | A dorian | 124 | 4/4 | PUMP (sidechain) on chords, pad and bass, the filter breathing, a FILTER pedal |
| 4 | TRANCE | E minor | 138 | 4/4 | ARP (up, 1/16, 2 octaves), CHORUS on the pad, PUMP |
| 5 | TECH HOUSE | F phrygian | 126 | 7/8 | a little DRIVE on the bass, a little CRUSH on the percussion |
| – | XFADE | | 126 → 110 | 7/8 → 3/4 | |
| 6 | JAZZ waltz | Bb dorian | 110 | 3/4 | swing, CHORDS at 13THS on the GOSPEL ORGAN (its Leslie turning), the lead SWAYs |
| 7 | BOSSA NOVA | G major | 120 | 6/8 | TAPE on the chords, the percussion SWAYs |
| 8 | COSMIC SYNTH | C# lydian | 100 | 5/4 | CHORDS at 9THS, a light FLANGER on the lead, the pad FLIES BY, an LFO pans the chords |
| – | XFADE | | 100 → 72 | 5/4 → 4/4 | |
| 9 | Vangelis' way (AMBIENT) | Eb major | 72 | 4/4 | CS BRASS chords that swell (an LFO on the filter), CHORUS, orbiting far and wide; a choir, a drone, a harp |
| 10 | 80S POP | C major → D major | 118 | 4/4 | the finale: once in C, then a KEY CHANGE a tone up |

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
