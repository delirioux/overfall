#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
"""
Overfall – bakes its own text sizes (a little larger than the SDK's) into overfall/of_font.h: Roboto Condensed
(Apache-2.0, as the SDK's), 4-bit alpha, the same glyph layout as the SDK's tables.
  python3 tools/mkfont_of.py <RobotoCondensed-Medium.ttf> <RobotoCondensed-SemiBold.ttf>
(the SDK's emulator/fonts/*.woff2 turned into .ttf with fontTools)
"""
import sys
from PIL import Image, ImageDraw, ImageFont

med, semi = sys.argv[1], sys.argv[2]
FACES = [('small', med, 16), ('bold', semi, 16), ('med', semi, 18), ('big', semi, 25),
         ('xsmall', med, 26), ('xbold', semi, 28), ('xmed', semi, 34), ('xbig', semi, 50),   # (the stage: | VG_X2)
         ('usmall', med, 18), ('ubold', semi, 18), ('umed', semi, 21), ('ubig', semi, 29)]  # (the picked row: | OF_UP)
CPS = list(range(32, 127)) + [228, 246, 252, 196, 214, 220, 223, 183, 8211, 215, 176, 8230, 8594, 8592]

bits = bytearray()
out = ['/* SPDX-License-Identifier: GPL-3.0-only – Copyright (C) 2026 delirioux. Baked by tools/mkfont_of.py from Roboto',
       ' * Condensed (Apache-2.0, Google): Overfall\'s text, a size up from the SDK\'s (VG_SMALL 16, VG_BOLD 16, VG_MED 18, VG_BIG 25 px;',
       ' * on the stage, | VG_X2: 26, 28, 34, 50 px; the picked row of a list, | OF_UP: 18, 18, 21, 29 px). */',
       '#ifndef OF_FONT_H', '#define OF_FONT_H', '#include <stdint.h>',
       'typedef struct { uint16_t cp; uint8_t adv; int8_t x, y; uint8_t w, h; uint32_t off; } of_glyph;',
       'typedef struct { uint8_t height, ascent; uint16_t count; const of_glyph *g; } of_font;']
fonts = []
for name, path, size in FACES:
    f = ImageFont.truetype(path, size)
    asc, desc = f.getmetrics()
    rows = []
    for cp in CPS:
        ch = chr(cp)
        if cp != 32 and f.getmask(ch).getbbox() is None:
            continue
        adv = int(round(f.getlength(ch)))
        bb = f.getbbox(ch)
        if cp == 32 or bb[2] <= bb[0]:
            rows.append((cp, adv, 0, 0, 0, 0, len(bits)))
            continue
        w, h = bb[2] - bb[0], bb[3] - bb[1]
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).text((-bb[0], -bb[1]), ch, font=f, fill=255)
        px = list(im.getdata())
        off = len(bits)
        q = [min(15, (p + 8) // 17) for p in px]
        if len(q) & 1:
            q.append(0)
        for i in range(0, len(q), 2):
            bits.append(q[i] | (q[i + 1] << 4))
        rows.append((cp, adv, bb[0], bb[1], w, h, off))
    out.append(f'static const of_glyph OFG_{name}[] = {{')
    out += [f'  {{{r[0]}, {r[1]}, {r[2]}, {r[3]}, {r[4]}, {r[5]}, {r[6]}}},' for r in rows]
    out.append('};')
    fonts.append((asc + desc, asc, len(rows), name))
out.append('static const uint8_t OF_BITS[] = {')
for i in range(0, len(bits), 24):
    out.append('  ' + ', '.join(str(b) for b in bits[i:i + 24]) + ',')
out.append('};')
out.append('static const of_font OF_FONTS[12] = {')
out += [f'  {{{h}, {a}, {n}, OFG_{nm}}},' for h, a, n, nm in fonts]
out += ['};', '#endif', '']
open('overfall/of_font.h', 'w').write('\n'.join(out))
print(fonts, len(bits))
