#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
"""
Overfall – bakes the demo song (songs/OVERFALL_DEMO_*.overfall) and THE OVERFALL SONG (songs/OVERFALL_SONG*.overfall) into
overfall/of_demo.h, packed (MENU > NEW GROOVES >
PLAY THE DEMO, and the start page). The packing: a byte t < 0x80 is t + 1 bytes as they are, which follow; t >= 0x80
is (t & 0x7F) + 3 bytes copied from 1..65535 bytes back (a 16-bit offset follows, little-endian).
  python3 tools/mkdemo.py
"""
import glob, os, sys

here = os.path.dirname(os.path.abspath(__file__))
src = sorted(glob.glob(os.path.join(here, '..', 'songs', 'OVERFALL_DEMO_*.overfall')))
if not src:
    sys.exit('no songs/OVERFALL_DEMO_*.overfall')
def pack(raw):

    out, lit, i, n = bytearray(), bytearray(), 0, len(raw)
    table = {}
    def flush():
        nonlocal lit
        while lit:
            k = lit[:128]; out.append(len(k) - 1); out.extend(k); lit = lit[128:]
    while i < n:
        best_l, best_o = 0, 0
        if i + 3 <= n:
            key = raw[i:i + 3]
            for j in reversed(table.get(key, [])[-48:]):
                o = i - j
                if o > 65535: break
                l = 0
                while l < 130 and i + l < n and raw[j + l] == raw[i + l]: l += 1
                if l > best_l: best_l, best_o = l, o
                if l == 130: break
            # a run of one byte (the zeros): offset 1
            if i > 0 and best_l < 130:
                l = 0
                while l < 130 and i + l < n and raw[i + l] == raw[i - 1]: l += 1
                if l > best_l: best_l, best_o = l, 1
        if best_l >= 3:
            flush(); out.append(0x80 | (best_l - 3)); out += bytes((best_o & 255, best_o >> 8))
            for k in range(i, i + best_l):
                if k + 3 <= n: table.setdefault(raw[k:k + 3], []).append(k)
            i += best_l
        else:
            if i + 3 <= n: table.setdefault(raw[i:i + 3], []).append(i)
            lit.append(raw[i]); i += 1
    flush()

    # check: unpack it again
    dec = bytearray(); p = 0
    while p < len(out):
        t = out[p]; p += 1
        if t < 0x80: dec += out[p:p + t + 1]; p += t + 1
        else:
            l = (t & 0x7F) + 3; o = out[p] | out[p + 1] << 8; p += 2
            for _ in range(l): dec.append(dec[-o])
    assert bytes(dec) == raw, 'the packing does not round-trip'
    return out

raw = open(src[-1], 'rb').read()
name = os.path.basename(src[-1])
out = pack(raw)
song_src = sorted(glob.glob(os.path.join(here, '..', 'songs', 'OVERFALL_SONG*.overfall')))
if not song_src:
    sys.exit('no songs/OVERFALL_SONG*.overfall')
song_raw = open(song_src[-1], 'rb').read()
song_name = os.path.basename(song_src[-1])
song_out = pack(song_raw)

lines = ['/* SPDX-License-Identifier: GPL-3.0-only – Copyright (C) 2026 delirioux. Baked by tools/mkdemo.py from songs/' + name + ' and songs/' + song_name + ':',
         f' * the demo song, {len(raw)} bytes packed into {len(out)}; THE OVERFALL SONG, {len(song_raw)} into {len(song_out)} (the packing: tools/mkdemo.py). */',
         '#ifndef OF_DEMO_H', '#define OF_DEMO_H', '#include <stdint.h>',
         f'#define DEMO_RAW {len(raw)}u', f'#define DEMO_PACKED {len(out)}u', 'static const uint8_t DEMO_Z[DEMO_PACKED] = {']
for k in range(0, len(out), 32):
    lines.append('  ' + ','.join(str(b) for b in out[k:k + 32]) + ',')
lines += ['};', f'#define SONG_RAW {len(song_raw)}u', f'#define SONG_PACKED {len(song_out)}u', 'static const uint8_t SONG_Z[SONG_PACKED] = {']
for k in range(0, len(song_out), 32):
    lines.append('  ' + ','.join(str(b) for b in song_out[k:k + 32]) + ',')
lines += ['};', '#endif', '']
open(os.path.join(here, '..', 'overfall', 'of_demo.h'), 'w').write('\n'.join(lines))
print(name, len(raw), '->', len(out), '|', song_name, len(song_raw), '->', len(song_out))
