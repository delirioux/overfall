#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Overfall's memory map: every static buffer of the build (llvm-nm on the objects of sh tools/build.sh), grouped, drawn
# as docs/memory.svg and written into docs/MEMORY.md between its MEMMAP markers. Run after a build:
#   sh tools/build.sh && python3 tools/memmap.py
# Needs llvm-nm (LLVM's binutils). Overfall allocates nothing at run time: what is here is all it ever uses.
import os, re, subprocess, sys, datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ = os.path.join(ROOT, '.sdk', 'build', 'obj', 'overfall')
MAX = 67108864                       # the SDK's --max-memory: 64 MB for a firmware
STACK = 262144                       # -z stack-size
DEVICE = 1024 * 1048576              # the VIBE FM's RAM (DEVICES.md)

# the groups, biggest first in the picture; a symbol not named here goes to "everything else"
GROUPS = [
    ('Audio takes', '#1FB8C9', 'three takes of up to 64 s each (CATCH kept as audio, the input recorded)', ['au_pool']),
    ('Samples', '#5B8CFF', 'the pool for the pack, your own samples and RESAMPLE\'s results (16 MB)', ['sm_pool', 'sm_wave']),
    ('Recording', '#9B7BF0', 'CATCH and REC\'s working buffer, RESAMPLE, GRAB, the pitch analysis', ['rec_buf', 'rs_buf', 'gr_ring', 'gr_src', 'an_segment.med', 'A']),
    ('Export', '#F0C84A', 'song files, WAV and stems: the rings and the import buffer', ['xp_mem', 'xp_snap', 'xu_buf', 'xu_tmp', 'xu_list_slot.buf', 'xk', 'wsc']),
    ('UNDO', '#F08A3C', '24 steps of the session, 40 patterns\' room', ['UD_S', 'UD_PP', 'ud_restore.keep']),
    ('Screens', '#E5484D', 'the device\'s 480 x 320, the stage\'s 1280 x 720, the fonts', ['framebuffer', 'st_fb', 'OF_BITS', 'vf_bits', 'sb_e', 'stream']),
    ('Effects', '#5FD38D', 'delay, reverb, ENERGY, DROP / FILL\'s ring', ['dl_l', 'dl_r', 'rv_buf', 'en_buf', 'df_ring']),
    ('Pedalboards', '#3DDC84', 'LIVE 1, LIVE 2 and eleven lanes\' boards (pitch shifters, delays, vocoders)', ['pbs']),
    ('Session and patterns', '#B07CFF', 'the session, 16 patterns, saving and loading, the demo', ['S', 'PT', 'SSF', 'ss_pt', 'ss_tmp', 'LD', 'DEMO_Z']),
    ('Sound engines', '#F2A33A', 'voices, the physical models, wavetables, the presets and kits', ['pm_buf', 'wt_tab', 'V', 'GEN', 'PRESET', 'KIT']),
]
OTHER = ('Everything else', '#8A9BA3', 'tables, state, small buffers, the Christmas jingle')
STACK_G = ('Stack', '#5A6B73', 'the C stack (fixed by the build)')


def symbols():
    out = []
    for f in sorted(os.listdir(OBJ)):
        if not f.endswith('.o'):
            continue
        r = subprocess.run(['llvm-nm', '-S', '--size-sort', os.path.join(OBJ, f)], capture_output=True, text=True)
        for line in r.stdout.splitlines():
            p = line.split()
            if len(p) == 4 and p[2].lower() in ('d', 'b', 'r'):
                out.append((p[3], int(p[1], 16)))
    return out


def measure():
    syms = symbols()
    if not syms:
        sys.exit('no objects: run sh tools/build.sh first')
    rows, named = [], set()
    for name, col, what, names in GROUPS:
        rows.append((name, col, what, sum(s for n, s in syms if n in names)))
        named |= set(names)
    rows.append((OTHER[0], OTHER[1], OTHER[2], sum(s for n, s in syms if n not in named)))
    rows.append((STACK_G[0], STACK_G[1], STACK_G[2], STACK))
    return rows


def mb(b):
    return f'{b / 1048576:.2f} MB'


def svg(rows, used):
    free = MAX - used
    W, H = 960, 600
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Roboto, Helvetica, Arial, sans-serif">',
         f'<rect width="{W}" height="{H}" fill="#0B1418"/>',
         f'<text x="40" y="44" fill="#E8F0F2" font-size="26" font-weight="700">Overfall in memory</text>',
         f'<text x="920" y="44" fill="#8A9BA3" font-size="14" text-anchor="end">{datetime.date.today().isoformat()} · from the build</text>']
    # the whole machine: 1 GB, Overfall's 64 MB a slice of it
    x0, w = 40, 880
    o.append('<text x="40" y="86" fill="#8A9BA3" font-size="14">THE VIBE FM: 4× CORTEX-A53, 1 GB OF RAM – Linux, the VIBE\'s host and the firmware share it</text>')
    o.append(f'<rect x="{x0}" y="96" width="{w}" height="22" rx="4" fill="#1B2A30"/>')
    sw = w * MAX / DEVICE
    o.append(f'<rect x="{x0}" y="96" width="{sw:.1f}" height="22" rx="4" fill="#1FB8C9"/>')
    o.append(f'<text x="{x0 + sw + 8:.1f}" y="112" fill="#E8F0F2" font-size="13">a firmware gets 64 MB at most (the SDK\'s limit) – Overfall uses all of it but {mb(free)}</text>')
    # the zoom
    by, bh = 170, 64
    o.append(f'<path d="M{x0},118 L{x0},{by} M{x0 + sw:.1f},118 L{x0 + w},{by}" stroke="#1FB8C9" stroke-width="1" stroke-dasharray="3,3" fill="none"/>')
    o.append(f'<text x="40" y="{by - 10}" fill="#8A9BA3" font-size="14">OVERFALL\'S 64 MB</text>')
    x = x0
    for name, col, _, b in rows:
        bw = w * b / MAX
        o.append(f'<rect x="{x:.1f}" y="{by}" width="{max(bw, 0.5):.1f}" height="{bh}" fill="{col}"/>')
        if bw > 46:
            o.append(f'<text x="{x + bw / 2:.1f}" y="{by + bh / 2 + 5}" fill="#0B1418" font-size="13" font-weight="700" text-anchor="middle">{b / 1048576:.1f}</text>')
        x += bw
    fw = w * free / MAX
    o.append(f'<rect x="{x:.1f}" y="{by}" width="{fw:.1f}" height="{bh}" fill="none" stroke="#E8F0F2" stroke-width="2" stroke-dasharray="5,3"/>')
    o.append(f'<text x="{x + fw / 2:.1f}" y="{by + bh / 2 + 5}" fill="#E8F0F2" font-size="13" font-weight="700" text-anchor="middle">FREE</text>')
    o.append(f'<rect x="{x0}" y="{by}" width="{w}" height="{bh}" fill="none" stroke="#2A3B42"/>')
    o.append(f'<text x="{x0}" y="{by + bh + 22}" fill="#8A9BA3" font-size="13">0</text>')
    o.append(f'<text x="{x0 + w}" y="{by + bh + 22}" fill="#8A9BA3" font-size="13" text-anchor="end">64 MB</text>')
    o.append(f'<text x="{x0 + w / 2}" y="{by + bh + 22}" fill="#E8F0F2" font-size="14" font-weight="700" text-anchor="middle">used {mb(used)} · free {mb(free)} ({free * 100 / MAX:.1f} %)</text>')
    # the legend: two columns
    ly = by + bh + 56
    items = rows + [('Free', None, 'room for what comes', free)]
    for i, (name, col, what, b) in enumerate(items):
        cx = 40 + (i % 2) * 450
        cy = ly + (i // 2) * 44
        if col:
            o.append(f'<rect x="{cx}" y="{cy}" width="16" height="16" rx="3" fill="{col}"/>')
        else:
            o.append(f'<rect x="{cx}" y="{cy}" width="16" height="16" rx="3" fill="none" stroke="#E8F0F2" stroke-dasharray="3,2"/>')
        o.append(f'<text x="{cx + 26}" y="{cy + 13}" fill="#E8F0F2" font-size="15" font-weight="700">{name}</text>')
        o.append(f'<text x="{cx + 420}" y="{cy + 13}" fill="#E8F0F2" font-size="15" text-anchor="end">{mb(b)}</text>')
        o.append(f'<text x="{cx + 26}" y="{cy + 31}" fill="#8A9BA3" font-size="12">{what.replace("&", "&amp;")}</text>')
    o.append('</svg>')
    return '\n'.join(o)


def table(rows, used):
    free = MAX - used
    t = ['| Part | Size | Share | What it holds |', '|---|---:|---:|---|']
    for name, _, what, b in rows:
        t.append(f'| {name} | {mb(b)} | {b * 100 / MAX:.1f} % | {what} |')
    t.append(f'| **Used** | **{mb(used)}** | **{used * 100 / MAX:.1f} %** | |')
    t.append(f'| **Free** | **{mb(free)}** | **{free * 100 / MAX:.1f} %** | room for what comes |')
    return '\n'.join(t)


if __name__ == '__main__':
    rows = measure()
    used = sum(r[3] for r in rows)
    open(os.path.join(ROOT, 'docs', 'memory.svg'), 'w').write(svg(rows, used))
    md = os.path.join(ROOT, 'docs', 'MEMORY.md')
    if os.path.exists(md):
        s = open(md).read()
        s = re.sub(r'(<!-- MEMMAP -->\n).*?(\n<!-- /MEMMAP -->)', lambda m: m.group(1) + table(rows, used) + m.group(2), s, flags=re.S)
        open(md, 'w').write(s)
    print(table(rows, used))
