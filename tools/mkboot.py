#!/usr/bin/env python3
"""docs/logo/bootscreen.svg -> overfall/of_boot.h: the boot screen as 4-bit grey (white on black), cropped.
Run from the repo root: python3 tools/mkboot.py  (needs rsvg-convert and Pillow)"""
import subprocess, tempfile, os
from PIL import Image

SCALE_W = 448                                   # the 256 x 64 boot screen at 1.75x on the 480-wide screen
tmp = os.path.join(tempfile.mkdtemp(), "boot.png")
subprocess.run(["rsvg-convert", "-w", str(SCALE_W), "docs/logo/bootscreen.svg", "-o", tmp], check=True)
im = Image.open(tmp).convert("L")
im = im.crop(im.getbbox())                      # only the lit part
w, h = im.size
px = [v >> 4 for v in im.tobytes()]             # 0..15
if len(px) % 2: px.append(0)
data = bytes((px[i] << 4) | px[i + 1] for i in range(0, len(px), 2))
with open("overfall/of_boot.h", "w") as f:
    f.write("/* the boot screen (docs/logo/bootscreen.svg), 4-bit grey, two pixels a byte – made by tools/mkboot.py */\n")
    f.write(f"#define BOOT_W {w}\n#define BOOT_H {h}\n")
    f.write("static const uint8_t BOOT_IMG[] = {\n")
    for i in range(0, len(data), 24):
        f.write("  " + ",".join(f"0x{b:02X}" for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
print(w, h, len(data))

# the wordmark ("over" foam, "fall" teal) from docs/logo/logo.svg for the top bar: 4-bit alpha, coloured on the screen
WM_H = 16
subprocess.run(["rsvg-convert", "-w", "2400", "docs/logo/logo.svg", "-o", tmp], check=True)
im = Image.open(tmp).convert("RGB")
X0, X1, Y0, Y1, SPLIT = 982, 1893, 327, 482, 1530      # the wordmark's box and where "fall" starts (in the 2400-wide render)
g = im.crop((X0, Y0, X1, Y1)).split()[1]                # green: bg 13, teal 184, foam 242
gx = g.load(); w, h = g.size
for y in range(h):
    for x in range(w):
        top = 242 if x + X0 < SPLIT else 184
        gx[x, y] = max(0, min(255, (gx[x, y] - 13) * 255 // (top - 13)))
ww = round(w * WM_H / h)
g = g.resize((ww, WM_H), Image.LANCZOS)
split = round((SPLIT - X0) * WM_H / h)
px = [v >> 4 for v in g.tobytes()]
if len(px) % 2: px.append(0)
data = bytes((px[i] << 4) | px[i + 1] for i in range(0, len(px), 2))
with open("overfall/of_boot.h", "a") as f:
    f.write("/* the wordmark for the top bar: 4-bit alpha; columns before WM_SPLIT are \"over\" (foam), the rest \"fall\" (teal) */\n")
    f.write(f"#define WM_W {ww}\n#define WM_H {WM_H}\n#define WM_SPLIT {split}\n")
    f.write("static const uint8_t WM_IMG[] = {\n")
    for i in range(0, len(data), 24):
        f.write("  " + ",".join(f"0x{b:02X}" for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
print(ww, WM_H, split, len(data))
