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
# Needs git and Python 3. Zig 0.13.0: the one installed, else pip's ziglang, else the official download (once, into
# ~/.local/share/overfall – no root needed).
set -e
cd "$(dirname "$0")/.."
if [ "$1" != "--no-pull" ]; then git pull --ff-only || echo "(could not update – trying what is here)"; fi
# Zig 0.13.0: one on the PATH, else pip's, else the official download into ~/.local/share/overfall (no root needed)
ZDIR="$HOME/.local/share/overfall/zig-0.13.0"
if [ -z "$ZIG" ] && ! command -v zig >/dev/null 2>&1 && ! python3 -c "import ziglang" >/dev/null 2>&1; then
  if [ -x "$ZDIR/zig" ]; then export ZIG="$ZDIR/zig"
  elif python3 -m pip --version >/dev/null 2>&1; then
    python3 -m pip install --user --quiet ziglang==0.13.0 || python3 -m pip install --user --quiet --break-system-packages ziglang==0.13.0
  else
    case "$(uname -s)-$(uname -m)" in
      Linux-x86_64) Z=zig-linux-x86_64-0.13.0 ;;
      Linux-aarch64|Linux-arm64) Z=zig-linux-aarch64-0.13.0 ;;
      Darwin-arm64) Z=zig-macos-aarch64-0.13.0 ;;
      Darwin-x86_64) Z=zig-macos-x86_64-0.13.0 ;;
      *) echo "No Zig for $(uname -s) $(uname -m) – install Zig 0.13.0 and run this again."; exit 1 ;;
    esac
    echo "Fetching Zig 0.13.0 (once) into $ZDIR"
    python3 - "$Z" "$ZDIR" <<'PY'
import sys, os, tarfile, urllib.request, shutil, tempfile
name, dest = sys.argv[1], sys.argv[2]
url = "https://ziglang.org/download/0.13.0/%s.tar.xz" % name
tmp = tempfile.mkdtemp()
path = os.path.join(tmp, name + ".tar.xz")
urllib.request.urlretrieve(url, path)
with tarfile.open(path) as t: t.extractall(tmp)
os.makedirs(os.path.dirname(dest), exist_ok=True)
shutil.rmtree(dest, ignore_errors=True)
shutil.move(os.path.join(tmp, name), dest)
shutil.rmtree(tmp, ignore_errors=True)
PY
    export ZIG="$ZDIR/zig"
  fi
fi
sh tools/build.sh --no-check
PORT=8766
URL="http://127.0.0.1:$PORT/?fw=overfall"
# the emulator opens its own menu page; a do-nothing BROWSER keeps it from doing so, we open Overfall's link instead
BROWSER=true python3 tools/emu.py "$PORT" &   # (the SDK emulator as the Mk1: no < MENU > or ENTER)
EMU=$!
trap 'kill $EMU 2>/dev/null' INT TERM EXIT
i=0; while [ $i -lt 50 ] && ! python3 -c "import urllib.request; urllib.request.urlopen('http://127.0.0.1:$PORT/', timeout=1)" 2>/dev/null; do sleep 0.2; i=$((i + 1)); done
python3 tools/cheat.py
python3 -m webbrowser "$URL" >/dev/null 2>&1 || echo "open $URL"
echo "Overfall: $URL – press the power button. Ctrl+C stops the emulator."
echo "The Overfall Pack (pianos, brass, strings, kits): press Media in the emulator and pick $(pwd)/pack"
wait $EMU
