#!/usr/bin/env python3
# Overfall's Mk1 check: Overfall is played on the VIBE FM Mk1's controls and nothing else – RETURN, HOME, SHIFT, F1-F6,
# SOUND ENV LFO ARP FX SEQ (K1-K6), − +, REC STOP PLAY, the knobs 1-4, A, B, DATA (turned, pushed), the pads and the keys.
# The SDK names four buttons the Mk1 does not have; none of them may be in Overfall at all:
#   python3 tools/mk1check.py        (run by tools/build.sh; exit 1 on a find)
# - the firmware (overfall/) and the test tools (tools/*.c, tools/*.py): not one of VB_LEFT, VB_RIGHT, VB_MENU, VB_ENTER
#   (the fuzz test's button numbers 9 and 18-20 are left out by number, tools/fuzz.py MK1);
# - the firmware's comments and screen texts, the manual, MIDI.md, the cheat sheet, the README, the test plan and the
#   design notes: no ENTER, ◀ or ▶ as a key, no "< >" keys, no "MENU key" (the MENU page is a page: HOME goes round to it).
#   The cheat sheet's "a page's &lt; &gt;" are the arrows drawn on the screen, tapped in the plugin and the browser.
# - (27 Dec) what a user sees names the keys as they read: SOUND, ENV, LFO, ARP, FX, SEQ – never the code's K1-K6. The
#   firmware's screen texts (its strings; of_ctlchk.h, never in a release, left out) and those docs: no K1 ... K6.
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.dirname(HERE)
IDS = re.compile(r'\bVB_(LEFT|RIGHT|MENU|ENTER)\b')
WORDS = re.compile(r'(?<![A-Z])ENTER(?![A-Z])|◀|▶(?! Try)|(?<![&\w])< >|\bMENU key')   # (▶ Try: the README's play sign)
KNICK = re.compile(r'\bK[1-6]\b')
STR = re.compile(r'"(?:[^"\\\n]|\\.)*"')
found = []

def scan(path, rx):
    for i, ln in enumerate(open(path, encoding='utf-8').read().split('\n')):
        if rx.search(ln): found.append('%s:%d: %s' % (os.path.relpath(path, REPO), i + 1, ln.strip()[:120]))

src = os.path.join(REPO, 'overfall')
for name in sorted(os.listdir(src)):
    if name.endswith(('.h', '.c')):
        scan(os.path.join(src, name), IDS); scan(os.path.join(src, name), WORDS)
        if name != 'of_ctlchk.h':                        # (the keys' code names in a screen text)
            for i, ln in enumerate(open(os.path.join(src, name), encoding='utf-8').read().split('\n')):
                if any(KNICK.search(t) for t in STR.findall(ln)): found.append('overfall/%s:%d: %s' % (name, i + 1, ln.strip()[:120]))
for name in sorted(os.listdir(HERE)):
    if name.endswith(('.c', '.py')) and name != 'mk1check.py': scan(os.path.join(HERE, name), IDS)
for doc in ('docs/MANUAL.md', 'docs/MIDI.md', 'overfall/cheatsheet.html', 'README.md', 'docs/TESTPLAN.md', 'docs/DESIGN.md'):
    scan(os.path.join(REPO, doc), WORDS); scan(os.path.join(REPO, doc), KNICK)

if found:
    print('Mk1 check: a button the VIBE FM Mk1 does not have (◀ ▶ MENU ENTER), or a key by its code name (K1-K6):')
    for f in found: print('  ' + f)
    sys.exit(1)
print('Mk1 check: only the VIBE FM Mk1\'s own buttons, by the names on them')
