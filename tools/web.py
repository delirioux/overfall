#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
#
# Makes the browser page: web/player.html + build/overfall.wasm + the cheat sheet -> build/web/index.html, one file.
#   sh tools/build.sh && python3 tools/web.py     then open build/web/index.html
import base64, json, os

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
read = lambda p: open(p, encoding='utf-8').read()
page = read('web/player.html')
for mark, text in (('@VERSION@', json.loads(read('overfall/firmware.json'))['version']), ('@CHEAT@', read('overfall/cheatsheet.html')),
                   ('@WASM@', base64.b64encode(open('build/overfall.wasm', 'rb').read()).decode())):
    assert page.count(mark) == 1, mark
    page = page.replace(mark, text)
os.makedirs('build/web', exist_ok=True)
open('build/web/index.html', 'w', encoding='utf-8', newline='\n').write(page)
print('build/web/index.html', len(page) // 1024, 'KB')
