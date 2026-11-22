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
    diff = []
    for k in sorted(set(A) | set(B)):
        if k not in A or k not in B: diff.append(f'{k}: only in {"first" if k in A else "second"}'); continue
        a, b = A[k], B[k]
        if len(a) != len(b): diff.append(f'{k}: {len(a)} vs {len(b)} bytes'); continue
        d = [i for i in range(len(a)) if a[i] != b[i]]
        if k.endswith('song'): d = [i for i in d if not (32 <= i < 36)]   # (the head's save counter)
        if d: diff.append(f'{k}: {len(d)} bytes differ, first at {d[0]}' + (f' .. last {d[-1]}' if len(d) > 1 else ''))
    return ('ok' if not diff else 'DIFF'), diff

if __name__ == '__main__':
    first = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    runs = int(sys.argv[2]) if len(sys.argv) > 2 else 5
    secs = int(sys.argv[3]) if len(sys.argv) > 3 else 40
    bad = 0
    for s in range(first, first + runs):
        st, info = one(s, secs)
        print(f'seed {s}: {st}  ' + ' | '.join(info[:8]), flush=True)
        bad += st != 'ok'
    sys.exit(1 if bad else 0)
