#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Overfall's stress test: random hands on every control for a while, many times over, in wasmtest.
#   python3 tools/fuzz.py [first_seed] [runs] [seconds]      (from the repo's root, after sh tools/build.sh)
# Each run: buttons (SHIFT held now and then), the encoders, pads, keys, notes, MIDI, the pedal, with a tone and noise on
# both inputs and its own store (so saves, loads and deletes really happen). It fails a run on a crash (a trap), NaN in
# the output, or a block that takes too long; the failing script is kept in build/fuzz/ to replay it.
import json, os, random, subprocess, sys, struct, math

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'build', 'fuzz')
MK1 = [b for b in range(25) if b not in (9, 18, 19, 20)]   # the VIBE FM Mk1's buttons: no ENTER (9), LEFT, MENU, RIGHT (18-20)
WASM = os.path.join(ROOT, 'build', 'overfall.wasm')
TEST = os.path.join(ROOT, '.sdk', 'tools', 'wasmtest.mjs')

def input_wav(path, seconds, seed):
    """a voice-ish tone that changes now and then, with noise under it: CATCH, LIVE and the takes get something"""
    sr, rnd = 48000, random.Random(seed)
    n = int(sr * seconds); out = bytearray()
    f, ph = 220.0, 0.0
    for i in range(n):
        if i % (sr // 3) == 0: f = 110.0 * 2 ** (rnd.randint(0, 24) / 12.0)
        ph += f / sr
        env = 0.5 + 0.5 * math.sin(i / sr * 1.7)
        x = 0.3 * env * math.sin(2 * math.pi * ph) + 0.02 * (rnd.random() * 2 - 1)
        out += struct.pack('<h', int(max(-1, min(1, x)) * 32767))
    with open(path, 'wb') as w:
        w.write(b'RIFF' + struct.pack('<I', 36 + len(out)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, sr, sr * 2, 2, 16))
        w.write(b'data' + struct.pack('<I', len(out)) + out)

def script(seed, seconds):
    rnd = random.Random(seed)
    steps, t = [], 0.4
    def ev(at, *e): steps.append({'t': round(at, 4), 'ev': list(e)})
    while t < seconds - 0.5:
        k = rnd.random()
        if k < 0.40:                                   # a button: pressed, released a moment later
            b = rnd.choice(MK1)
            if b == 6 or rnd.random() < 0.08:         # SHIFT held around another button
                ev(t, 3, 6, 1, 0); b2 = rnd.choice(MK1); ev(t + 0.02, 3, b2, 1, 0); ev(t + 0.08, 3, b2, 0, 0); ev(t + 0.12, 3, 6, 0, 0)
            else:
                hold = rnd.choice([0.03, 0.05, 0.1, 0.3, 0.8])   # (long holds: the hold gestures)
                ev(t, 3, b, 1, 0); ev(t + hold, 3, b, 0, 0)
        elif k < 0.72:                                 # an encoder, a few detents either way, now and then a fast spin
            e = rnd.randint(0, 6); d = rnd.choice([-1, 1])
            for r in range(rnd.choice([1, 1, 2, 4, 12])): ev(t + r * 0.012, 4, e, 0, d * rnd.choice([1, 1, 2]))
        elif k < 0.85:                                 # a pad
            p = rnd.randint(0, 15); ev(t, 1, p, 1, rnd.random()); ev(t + rnd.choice([0.05, 0.2, 0.6]), 1, p, 0, 0)
        elif k < 0.92:                                 # a key (the keyboard) or a note from outside
            n = rnd.randint(0, 24); ev(t, 2, n, 1, rnd.random()); ev(t + rnd.choice([0.1, 0.4]), 2, n, 0, 0)
        elif k < 0.97:                                 # MIDI: notes on any channel, CCs, program changes, bends
            ch = rnd.randint(0, 15); kind = rnd.choice([0x90, 0x80, 0xB0, 0xC0, 0xE0])
            ev(t, 5, 0, 0, 0, (kind | ch) | rnd.randint(0, 127) << 8 | rnd.randint(0, 127) << 16)
        else:                                          # the pedal
            if rnd.random() < 0.5: ev(t, 6, 0, 1, 0); ev(t + 0.2, 6, 0, 0, 0)
            else: ev(t, 6, 1, 0, rnd.random())
        t += rnd.choice([0.02, 0.05, 0.1, 0.2, 0.4, 1.0])
    for s in range(1, int(seconds), 5): steps.append({'t': s + 0.5, 'shot': 'last'})
    return {'seconds': seconds, 'store': f'store_{seed}', 'input': f'in_{seed}.wav', 'input2': f'in_{seed}.wav', 'steps': steps}

def run(seed, seconds):
    os.makedirs(OUT, exist_ok=True)
    wavp = os.path.join(OUT, f'in_{seed}.wav')
    if not os.path.exists(wavp): input_wav(wavp, seconds, seed)
    sp = os.path.join(OUT, f'fuzz_{seed}.json')
    with open(sp, 'w') as f: json.dump(script(seed, seconds), f)
    od = os.path.join(OUT, f'out_{seed}'); os.makedirs(od, exist_ok=True)
    p = subprocess.run(['node', TEST, WASM, sp, od], capture_output=True, text=True, timeout=seconds * 20 + 120)
    if p.returncode != 0:
        return 'CRASH', (p.stderr or p.stdout).strip().splitlines()[-6:]
    r = json.loads(p.stdout.strip().splitlines()[-1])
    bad = []
    if r['nan']: bad.append(f"NaN x{r['nan']}")
    if r['draw_max_ms'] > 40: bad.append(f"a frame took {r['draw_max_ms']} ms")
    if r['cpu_audio_percent'] > 25: bad.append(f"audio {r['cpu_audio_percent']} %")
    return ('FAIL' if bad else 'ok'), bad + [f"cpu {r['cpu_audio_percent']} % draw max {r['draw_max_ms']} ms peak {r['peak']}"]

if __name__ == '__main__':
    first = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    runs = int(sys.argv[2]) if len(sys.argv) > 2 else 5
    secs = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    fails = 0
    # (4 Dec) the seeds side by side, one per core; a seed that failed only on a slow frame (the machine's clock, not the
    # firmware's: the same seed is clean on its own) is run once more before it counts
    from concurrent.futures import ThreadPoolExecutor
    def run_retry(s):
        st, info = run(s, secs)
        if st == 'FAIL' and all(x.startswith('a frame took') or x.startswith('cpu ') for x in info): st, info = run(s, secs)
        return st, info
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as ex:
        results = list(ex.map(run_retry, range(first, first + runs)))
    for s, (st, info) in zip(range(first, first + runs), results):
        print(f'seed {s}: {st}  ' + ' | '.join(info), flush=True)
        if st != 'ok': fails += 1
        else:
            for f in (f'fuzz_{s}.json', f'in_{s}.wav'):
                try: os.remove(os.path.join(OUT, f))
                except OSError: pass
    print(f'{runs - fails} of {runs} runs clean')
    sys.exit(1 if fails else 0)
