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
