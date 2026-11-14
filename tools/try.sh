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
# Then choose OVERFALL in the emulator's top bar and press the power button. Ctrl+C here stops the emulator.
# Needs git and Python 3; Zig comes from pip (ziglang 0.13.0) when it is not installed.
set -e
cd "$(dirname "$0")/.."
if [ "$1" != "--no-pull" ]; then git pull --ff-only || echo "(could not update – trying what is here)"; fi
if ! command -v zig >/dev/null 2>&1 && ! python3 -c "import ziglang" >/dev/null 2>&1; then
  python3 -m pip install --user --quiet ziglang==0.13.0 || python3 -m pip install --user --quiet --break-system-packages ziglang==0.13.0
fi
sh tools/build.sh --no-check
exec python3 .sdk/tools/emulator.py
