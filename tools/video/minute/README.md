# The minute

The video on the hub card (docs/video/overfall-minute.mp4): the five parts of ../empty (the same seeds, sounds and chords) at 124 BPM, the arp before the chords, from an empty groove to the drop in about a minute. No flashes: the build-up and the drop swell. It ends with four bars of the drop and STOP on the bar.

    export WORK=build/video-minute
    ORDER=0,1,3,2,4 python3 tools/video/empty/seeds.py    # fixed seeds for the five GENERATEs, the arp's before the chords'
    python3 tools/video/minute/take.py    # plays it in the emulator (take.py dry: the length only)
    python3 tools/video/minute/film.py    # films it: $WORK/overfall-minute.mp4

Turns that choose something (a track kind, a sound, a style) step at 0.12 s or more: the take runs in frames, and under 0.07 s one step of DATA counts 3 or 8.
