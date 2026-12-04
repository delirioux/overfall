#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Overfall's save test: a session made by random hands (tools/fuzz.py's), kept by the host (SAVE, slot 0), the device
# switched on again with it (it resumes slot 0), kept again – the two saves must be the same, byte for byte, but for the
# head's save counter. Anything lost or changed between saving and loading shows up as a difference.
#   python3 tools/roundtrip.py [first_seed] [runs] [seconds]
import json, os, shutil, subprocess, sys, filecmp
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fuzz

OUT = os.path.join(fuzz.OUT, 'rt')

def node(script, path, od):
    with open(path, 'w') as f: json.dump(script, f)
    os.makedirs(od, exist_ok=True)
    p = subprocess.run(['node', fuzz.TEST, fuzz.WASM, path, od], capture_output=True, text=True, timeout=600)
    if p.returncode != 0: raise RuntimeError((p.stderr or p.stdout).strip().splitlines()[-4:])

def files(d):
    out = {}
    for root, _, fs in os.walk(d):
        for f in fs:
            p = os.path.join(root, f); out[os.path.relpath(p, d)] = open(p, 'rb').read()
    return out

# the files' layout (of_sessfile.h, of_core.h; the static asserts in overfall.c keep it)
HEAD, LANES, HARM, SES = 36, 16 * 2708, 28, 43676   # the song file's head; the session's lanes, its chords, the session
PAT_L, SG_N, PT_N = 32, 64, 16                       # a pattern's lanes; the sequence's slots; the patterns

def one(seed, secs):
    base = os.path.join(OUT, str(seed)); shutil.rmtree(base, ignore_errors=True); os.makedirs(base)
    fuzz.input_wav(os.path.join(base, 'in.wav'), secs, seed)
    s = fuzz.script(seed, secs)
    s['store'] = 'a'; s['input'] = s['input2'] = 'in.wav'
    s['steps'] = [x for x in s['steps'] if 'shot' not in x and x['t'] < secs - 3]
    s['steps'].append({'t': secs - 2.5, 'ev': [3, 22, 1, 0, 0]}); s['steps'].append({'t': secs - 2.45, 'ev': [3, 22, 0, 0, 0]})   # STOP
    s['steps'].append({'t': secs - 1.0, 'ev': [18, 0, 0, 0, 0]})                                                           # the host keeps it
    node(s, os.path.join(base, 'a.json'), os.path.join(base, 'oa'))
    shutil.copytree(os.path.join(base, 'a'), os.path.join(base, 'b'))
    for f in os.listdir(os.path.join(base, 'b', 'sessions', '0')) if os.path.isdir(os.path.join(base, 'b', 'sessions', '0')) else []:
        pass
    node({'seconds': 2, 'store': 'b', 'steps': [{'t': 1.0, 'ev': [18, 0, 0, 0, 0]}]}, os.path.join(base, 'b.json'), os.path.join(base, 'ob'))
    A = {k: v for k, v in files(os.path.join(base, 'a')).items() if k.startswith('sessions/0/')}
    B = {k: v for k, v in files(os.path.join(base, 'b')).items() if k.startswith('sessions/0/')}
    if not A: return 'EMPTY', ['nothing saved']
    # A groove with a sequence comes back at its sequence's start (overfall.c ss_audio_op: "a groove with a sequence
    # comes back as its sequence"): then the lanes after loading are that pattern's, byte for byte (SOLO and MUTE too:
    # in a sequence they are playing, not kept), and the chords its chords – what the session was doing when it was
    # saved is not what comes back. Everything else must be the same. A pattern's tempo is not its own (the tempo is
    # the session's, of_pattern.h): a save writes the one playing into it, so those four bytes may change.
    start = None
    sg = A.get('sessions/0/sg')
    if sg and len(sg) >= 20 + 2 * SG_N:
        n = sg[16]
        for q in range(n):
            p = A.get(f'sessions/0/p{sg[20 + 2 * q] % PT_N}')
            if p and p[0]: start = p; break
    diff = []
    for k in sorted(set(A) | set(B)):
        if k not in A or k not in B: diff.append(f'{k}: only in {"first" if k in A else "second"}'); continue
        a, b = A[k], B[k]
        if len(a) != len(b): diff.append(f'{k}: {len(a)} vs {len(b)} bytes'); continue
        if k.endswith('song') and start is not None:
            # (3 Dec, patterns keep only what plays): a track's sound, mix, FEEL, ARP / GATE stay the track's, what plays
            # comes from the start pattern – so each byte of the tracks and chords is either as saved or the pattern's
            p = bytearray(a)
            p[HEAD + 0:HEAD + LANES] = start[PAT_L:PAT_L + LANES]                     # the tracks: the start pattern's
            p[HEAD + LANES:HEAD + LANES + HARM - 4] = start[4:4 + HARM - 4]           # its chords (not its tempo)
            orig = a; a = bytes(p)
            skip = lambda i: 20 <= i < 36 or HEAD + LANES + HARM - 4 <= i < HEAD + SES or (HEAD <= i < HEAD + LANES + HARM - 4 and b[i] == orig[i])
                                                                                        # the head's summary; the tempo (a pattern of another
                                                                                        # composition brings its own), the form and colour; as saved
        elif k.endswith('song'): skip = lambda i: 32 <= i < 36                         # (the head's save counter)
        elif '/p' in k: skip = lambda i: 28 <= i < 32                                  # (a pattern's tempo)
        else: skip = lambda i: False
        d = [i for i in range(len(a)) if a[i] != b[i] and not skip(i)]
        if d: diff.append(f'{k}: {len(d)} bytes differ, first at {d[0]}' + (f' .. last {d[-1]}' if len(d) > 1 else ''))
    return ('ok' if not diff else 'DIFF'), diff

if __name__ == '__main__':
    first = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    runs = int(sys.argv[2]) if len(sys.argv) > 2 else 5
    secs = int(sys.argv[3]) if len(sys.argv) > 3 else 40
    bad = 0
    from concurrent.futures import ThreadPoolExecutor   # (4 Dec: the seeds side by side, one per core)
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as ex:
        results = list(ex.map(lambda s: one(s, secs), range(first, first + runs)))
    for s, (st, info) in zip(range(first, first + runs), results):
        print(f'seed {s}: {st}  ' + ' | '.join(info[:8]), flush=True)
        bad += st != 'ok'
    sys.exit(1 if bad else 0)
