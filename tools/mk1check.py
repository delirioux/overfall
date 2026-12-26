#!/usr/bin/env python3
# Overfall's Mk1 check: the VIBE FM Mk1 (and the hub's Playground) has no ◀ (VB_LEFT), ▶ (VB_RIGHT), MENU (VB_MENU) or
# ENTER (VB_ENTER) key. A controller that has them may use them, but nothing may need them.
#   python3 tools/mk1check.py        (run by tools/build.sh; exit 1 on a find)
#
# The code: every place that acts on one of those keys must do the same on a key the Mk1 has, on the same line
# (`case VB_ENTER: case VB_DATA_PUSH:`, `e->id == VB_ENTER || e->id == VB_F4`), or name the Mk1's way on that line or
# the line above it in a comment starting "Mk1:" (`/* Mk1: SHIFT + F2 */`). Tests against them (`!= VB_LEFT`), which way
# a press goes once it is acting (`e->id == VB_RIGHT ? 1 : -1`), a key
# handed on as one of them (`f.id = VB_ENTER`) and the control check's list (of_ctlchk.h) are not acting.
# The docs: a line of the manual, MIDI.md, the cheat sheet or the README that names one of those keys must say it is an
# extra ("too", "Mk1", "has them", "with an ENTER key", "needed") or give the Mk1's way in the same line.
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.dirname(HERE)
MISSING = ('VB_LEFT', 'VB_RIGHT', 'VB_MENU', 'VB_ENTER')
MK1 = re.compile(r'\bVB_(DATA_PUSH|F[1-6]|K[1-6]|SHIFT|OCT_DOWN|OCT_UP|RETURN|HOME|REC|STOP|PLAY)\b|VIBE_EV_PAD')
ACT = re.compile(r'(==\s*(%s)\b(?!\s*[?)]))|(\bcase\s+(%s)\s*:)' % ('|'.join(MISSING), '|'.join(MISSING)))
found = []

src = os.path.join(REPO, 'overfall')
for name in sorted(os.listdir(src)):
    if not name.endswith(('.h', '.c')) or name == 'of_ctlchk.h': continue
    lines = open(os.path.join(src, name), encoding='utf-8').read().split('\n')
    for i, ln in enumerate(lines):
        if not ACT.search(ln): continue
        if MK1.search(ln) or 'Mk1:' in ln or (i and 'Mk1:' in lines[i - 1]): continue
        found.append('overfall/%s:%d: %s' % (name, i + 1, ln.strip()[:120]))

KEYS = re.compile(r'(?<![A-Z])(ENTER|◀|▶(?! Try))(?![A-Z])|\bMENU key')   # (▶ Try: a play sign, not a key)
EXTRA = ('too', 'Mk1', 'has them', 'with an ENTER key', 'needed', 'no ◀')
for doc in ('docs/MANUAL.md', 'docs/MIDI.md', 'overfall/cheatsheet.html', 'README.md'):
    for i, ln in enumerate(open(os.path.join(REPO, doc), encoding='utf-8').read().split('\n')):
        if KEYS.search(ln) and not any(w in ln for w in EXTRA):
            found.append('%s:%d: %s' % (doc, i + 1, ln.strip()[:120]))

if found:
    print('Mk1 check: a key the Mk1 does not have (◀ ▶ MENU ENTER), with no way on the Mk1:')
    for f in found: print('  ' + f)
    sys.exit(1)
print('Mk1 check: everything has a way on the Mk1 (no ◀ ▶ MENU ENTER needed)')
