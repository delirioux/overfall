#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
#
# Try Overfall on your own computer (Linux, macOS): updates this clone, builds Overfall and opens the VIBE FM emulator
# in your browser with it. The emulator is the VIBE FM SDK's, fetched into .sdk/ by the build – free to use on your
# own computer, not to be hosted for others (see .sdk/emulator/LICENSE).
#
#   sh tools/try.sh            the branch you are on, updated first
#   sh tools/try.sh --no-pull  as it is
#
# The browser opens on Overfall; press the power button. Ctrl+C here stops the emulator.
# Needs git and Python 3; Zig comes from pip (ziglang 0.13.0) when it is not installed.
set -e
cd "$(dirname "$0")/.."
if [ "$1" != "--no-pull" ]; then git pull --ff-only || echo "(could not update – trying what is here)"; fi
if ! command -v zig >/dev/null 2>&1 && ! python3 -c "import ziglang" >/dev/null 2>&1; then
  python3 -m pip install --user --quiet ziglang==0.13.0 || python3 -m pip install --user --quiet --break-system-packages ziglang==0.13.0
fi
sh tools/build.sh --no-check
PORT=8766
URL="http://127.0.0.1:$PORT/?fw=overfall"
# the emulator opens its own menu page; a do-nothing BROWSER keeps it from doing so, we open Overfall's link instead
BROWSER=true python3 .sdk/tools/emulator.py "$PORT" &
EMU=$!
trap 'kill $EMU 2>/dev/null' INT TERM EXIT
i=0; while [ $i -lt 50 ] && ! python3 -c "import urllib.request; urllib.request.urlopen('http://127.0.0.1:$PORT/', timeout=1)" 2>/dev/null; do sleep 0.2; i=$((i + 1)); done
python3 -m webbrowser "$URL" >/dev/null 2>&1 || echo "open $URL"
echo "Overfall: $URL – press the power button. Ctrl+C stops the emulator."
wait $EMU
