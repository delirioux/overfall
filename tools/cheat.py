# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# Shows Overfall's cheat sheet in the emulator Try-Overfall serves (tools/emu.py) on this computer: the emulator lists your own builds without one,
# so this copies overfall/cheatsheet.html next to the firmware and names it in the emulator's firmware list.
# Run after the emulator has started (it writes that list as it starts). Try-Overfall does this for you.
import json, os, shutil, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
fw = os.path.join(root, 'build', 'emu', 'emulator', 'firmware')   # (10 Dec: Try serves its Mk1 copy, tools/emu.py)
src = os.path.join(root, 'overfall', 'cheatsheet.html')
idx = os.path.join(fw, 'index.json')
if not (os.path.exists(src) and os.path.exists(idx)): sys.exit(0)
shutil.copyfile(src, os.path.join(fw, 'overfall.cheat.html'))
lib = json.load(open(idx, encoding='utf-8'))
for f in lib:
    if f.get('id') == 'overfall': f['cheat'] = 'firmware/overfall.cheat.html'
json.dump(lib, open(idx, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
