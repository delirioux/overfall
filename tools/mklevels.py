# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# Reads the level test's log (tools/mklevels.sh) and writes overfall/of_levels.h: a trim per sound, by name.
#   tonal sounds: their RMS (the loudest 100 ms of a note) of their three loudest notes of C2-C6 brought to TARGET, no note's peak past
#   PEAK_MAX; kits: kick and snare averaged, brought to KIT_TARGET, no peak past KIT_PEAK. A trim stays within LO..HI dB.
# The engine's middle trim is kept too: for your own sounds (a copy of one, maybe changed) and anything not listed.
import json, sys, os, statistics as st
TARGET, KIT_TARGET, PEAK_MAX, KIT_PEAK, LO, HI = -15.0, -9.0, -3.0, -1.0, -15.0, 10.0
ENG = {1: 'E_ANALOG', 2: 'E_FM', 3: 'E_DRUM', 5: 'E_PHYS', 6: 'E_WAVE', 7: 'E_GRAIN', 8: 'E_REEL'}
src = sys.argv[1]; show = '--show' in sys.argv[2:]
t = open(src, encoding='utf-8').read(); j = json.loads(t[t.index('{'):])
rows = []
for l in j['logs']:
    if not l.startswith('LV|'): continue
    f = l.split('|'); name, eng = f[2], int(f[3])
    v = [tuple(map(float, x.split('/'))) for x in f[5:]]
    drum = eng == 3
    loud = st.mean(b for a, b in v[:2]) if drum else st.mean(sorted((b for a, b in v), reverse=True)[:3])   # (its three loudest notes: a tape or a choir has its range)
    trim = (KIT_TARGET if drum else TARGET) - loud
    pk = max(a for a, b in v)
    pm = KIT_PEAK if drum else PEAK_MAX
    if pk + trim > pm: trim = min(0.0, pm - pk) if drum else pm - pk   # (a kit's kick may already touch it: not pushed down for that)
    trim = round(max(LO, min(HI, trim)) * 2) / 2
    rows.append((name, eng, loud, pk, trim, v))
out = os.path.join(os.path.dirname(src), '..', 'levels.txt')
with open(out, 'w', encoding='utf-8') as o:
    o.write('%-26s %-8s %7s %7s %7s   per note (peak/RMS)\n' % ('SOUND', 'ENGINE', 'LOUD', 'PEAK', 'TRIM'))
    for r in sorted(rows, key=lambda r: -r[2]):
        o.write('%-26s %-8s %7.1f %7.1f %+7.1f   %s\n' % (r[0], ENG[r[1]][2:], r[2], r[3], r[4], ' '.join('%.1f/%.1f' % x for x in r[5])))
print('measured %d sounds -> %s' % (len(rows), os.path.normpath(out)))
if show: sys.exit(0)
eng_mid = {e: st.median(r[4] for r in rows if r[1] == e) for e in ENG}
h = ['/* SPDX-License-Identifier: GPL-3.0-only',
     ' * Copyright (C) 2026 delirioux',
     ' *',
     ' * Overfall – every made sound about as loud as the next: a trim per sound in dB, by name (made by tools/mklevels.sh',
     ' * from what each sound measures straight from its voices – do not edit by hand, run it again after a sound changes).',
     ' * Tonal sounds: their RMS (their three loudest of C2-C6) to %.0f dB (no note\'s peak past %.0f dBFS); kits: kick and snare to %.0f dB.' % (TARGET, PEAK_MAX, KIT_TARGET),
     ' * LVL_ENG: the engine\'s middle trim, for your own sounds and anything not listed.',
     ' */', '#ifndef OF_LEVELS_H', '#define OF_LEVELS_H', '',
     'typedef struct { const char *name; int8_t half_db; } of_lvl;   /* the trim in half dB */',
     'static const of_lvl LVL[] = {']
line = ' '
for r in sorted(rows, key=lambda r: r[0]):
    e = ' { "%s", %d },' % (r[0], int(round(r[4] * 2)))
    if len(line) + len(e) > 118: h.append(line); line = ' '
    line += e
h.append(line); h.append('};')
h.append('#define LVL_N (int)(sizeof LVL / sizeof LVL[0])')
h.append('static const int8_t LVL_ENG[E_COUNT] = { ' + ', '.join(str(int(round(eng_mid.get(e, 0) * 2))) for e in range(9)) + ' };   /* by engine, half dB */')
h += ['', '#endif', '']
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'overfall', 'of_levels.h')
open(p, 'w', encoding='utf-8').write('\n'.join(h))
print('wrote overfall/of_levels.h: %d sounds; engines (dB): %s' % (len(rows), ', '.join('%s %+.1f' % (ENG[e][2:], eng_mid[e]) for e in ENG)))
