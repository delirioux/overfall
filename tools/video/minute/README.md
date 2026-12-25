# The minute

The video on the hub card (docs/video/overfall-minute.mp4): the five parts of ../empty (the same seeds, sounds and chords) at 124 BPM, from an empty groove to the drop in about a minute. No flashes: the build-up and the drop swell.

    export WORK=build/video-minute
    python3 tools/video/empty/seeds.py    # the firmware with fixed seeds for the five GENERATEs
    python3 tools/video/minute/take.py    # plays it in the emulator (take.py dry: the length only)
    python3 tools/video/minute/film.py    # films it: $WORK/overfall-minute.mp4

Turns that choose something (a track kind, a sound, a style) step at 0.12 s or more: the take runs in frames, and under 0.07 s one step of DATA counts 3 or 8.
