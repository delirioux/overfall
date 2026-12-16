# From an empty groove

The performance behind "From an empty groove to this", as a script: every key, pad and knob, on the bar it is pressed.
It can be played again in any version – slower, shorter, with other moves – and the band writes the same notes each time.

    python3 seeds.py     # a copy of the firmware that gets this video's parts from GENERATE
    python3 take.py      # plays the performance, keeps the sound, the screens and the lights
    python3 film.py      # films it: build/video/overfall-from-empty.mp4

- `take.py` is the one to change: the bars, the waits, the moves and the captions.
- `film.py` has the camera and the bars of the tracks, the drop and the end: keep them in step with `take.py`.
- Needs the SDK (`sh tools/build.sh` once), Node, ffmpeg, the Inter fonts, and Python with numpy, Pillow and OpenCV. A take needs
  about 3 GB of room.

`../hard/` is the same for "How hard can it go?": 180 BPM, F# Phrygian, black and red (`take.py`, then `film.py`; no seeds).
`../scifi/` is "A long way from home": 60 BPM, D minor, out in space (`take.py`, then `film.py`; no seeds; also needs gcc).
