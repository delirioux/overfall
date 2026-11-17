# Songs

`OVERFALL_DEMO_A_120.overfall` – the demo: a tour of fifteen styles as a song of patterns, all in A at 120 BPM, each
pattern played twice (4 bars, or 8 where the style's chords take 8: 144 bars, 4:48, then round again): HOUSE, DEEP HOUSE, TECH HOUSE, TRANCE, EURODANCE, FRENCH
DISCO, 80S POP, SYNTHWAVE, OLDSKOOL, AMBIENT TECHNO, LATIN, LOUNGE, JAZZ, BIG BAND and FANFARE – each with its own beat
(four-on-the-floor to SWING, BOSSA and MARCH), drum kit (CLUB, SOFT, TECHNO, TIGHT, DISCO, SESSION DRUMS, BOOM, LO-FI,
LOUNGE, JAZZ BRUSHES, BIG BAND, MARCHING), bass line and sounds. Every pattern was made with NEW SONG, STEP BY STEP
(the style, 120 BPM, key A, form LOOP) and caught on a pad of the SONG page. No pack needed.

It is built into the firmware as well (packed: 715 KB in about 30 KB; remade after the chord colour and transport changes): the start page and MENU > NEW GROOVES > PLAY
THE DEMO. After changing the song here, run `python3 tools/mkdemo.py` (it writes `overfall/of_demo.h`) and build.

To load it from the file: copy it to the media into `VIBE FM/overfall/` (in the Playground: the folder picked with **Media**, in the
plugin: its media folder), then MENU > SESSIONS > LOAD A SONG FILE (.OVERFALL), pick it, ENTER, PLAY. Or drop it on
the window. The song of patterns is ready to play from slot 1; SONG (F6) shows the slots.
