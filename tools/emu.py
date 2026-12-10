# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# Runs the SDK's emulator for Try-Overfall as the VIBE FM Mk1 is: without the < MENU > keys and ENTER (the Mk1 and the
# hub's Playground have none), so Overfall is tried with the controls people really have. The SDK's checkout (.sdk) stays
# as it is: its emulator, firmwares and builds are copied to build/emu, the copy is changed and served from there.
#   python3 tools/emu.py [port]        (Try-Overfall starts it; tools/cheat.py then adds the cheat sheet)
import os, runpy, shutil, sys

root = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sdk, dst = os.path.join(root, '.sdk'), os.path.join(root, 'build', 'emu')
shutil.rmtree(dst, ignore_errors=True)
os.makedirs(os.path.join(dst, 'tools'))
shutil.copytree(os.path.join(sdk, 'emulator'), os.path.join(dst, 'emulator'), ignore=shutil.ignore_patterns('firmware'))
shutil.copyfile(os.path.join(sdk, 'tools', 'emulator.py'), os.path.join(dst, 'tools', 'emulator.py'))
for d in ('firmwares', 'controllers', 'build'):
    if os.path.isdir(os.path.join(sdk, d)): shutil.copytree(os.path.join(sdk, d), os.path.join(dst, d))


def patch(rel, old, new, what):
    p = os.path.join(dst, 'emulator', rel)
    s = open(p, encoding='utf-8').read()
    if old not in s:
        print('Note: the emulator changed, ' + what + ' could not be hidden – it still shows')
        return
    open(p, 'w', encoding='utf-8').write(s.replace(old, new, 1))


# the keys: not drawn (the place they had stays empty)
patch('index.html', '</head>',
      '<style>[aria-label="LEFT"], [aria-label="MENU"], [aria-label="RIGHT"], [aria-label="ENTER"] { visibility: hidden !important; }</style>\n</head>',
      '< MENU > and ENTER')
# the computer keyboard's way to them: Enter (ENTER) and F7 (MENU) send nothing
patch(os.path.join('js', 'host.js'), 'Enter: BTN.ENTER, ', '', 'the Enter key')
patch(os.path.join('js', 'host.js'), 'F7: BTN.MENU, ', '', 'the F7 key')

sys.argv = [os.path.join(dst, 'tools', 'emulator.py')] + sys.argv[1:]
runpy.run_path(sys.argv[0], run_name='__main__')
