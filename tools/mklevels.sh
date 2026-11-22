#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
#
# Measures every made sound and writes overfall/of_levels.h: a trim per sound so they all play about as loud.
#   sh tools/mklevels.sh          -> the table written, the measurements in build/levels.txt
#   sh tools/mklevels.sh --show   -> only the measurements (nothing written)
# Run it after a sound or an engine changes (then build). It builds a copy of the firmware with tools/levels/lvtest.h
# (never in Overfall itself), runs it in the SDK's test player and reads what it logs.
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
sh tools/build.sh --no-check >/dev/null
SDK="$ROOT/.sdk"
if [ -z "$ZIG" ] && ! command -v zig >/dev/null 2>&1; then ZIG="$ROOT/tools/zig"; fi
export ZIG="${ZIG:-zig}"
rm -rf "$SDK/oflevels"; cp -r "$ROOT/overfall" "$SDK/oflevels"; cp tools/levels/lvtest.h "$SDK/oflevels/"
python3 - "$SDK/oflevels/overfall.c" <<'PY'
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
a = 'void vibe_on_init(float sample_rate)\n{'; b = '  ui_init();\n}\n'
assert a in t and b in t, 'overfall.c: vibe_on_init not found as expected'
t = t.replace(a, '#include "lvtest.h"\n' + a, 1).replace(b, '  ui_init();\n  XM_REQ = 0;\n  lv_run();\n}\n', 1)
open(p, 'w', encoding='utf-8').write(t)
PY
(cd "$SDK" && sh tools/build.sh oflevels >/dev/null)
mkdir -p build/levels
echo '{"seconds": 0.05, "steps": []}' > build/levels/run.json
node "$SDK/tools/wasmtest.mjs" "$SDK/build/oflevels.wasm" build/levels/run.json build/levels > build/levels/log.json
rm -rf "$SDK/oflevels"
python3 tools/mklevels.py build/levels/log.json "$@"
