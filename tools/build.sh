#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
#
# Builds Overfall with the VIBE FM SDK and checks it:
#   sh tools/build.sh            -> build/overfall.wasm, build/overfall.zip, then vibe-check
#   sh tools/build.sh --no-check -> build only
#
# The SDK is fetched into .sdk/ at the commit in tools/sdk.rev (never edited, never committed here).
# Needs git, node and Zig 0.13.0: `zig` on the PATH, or ZIG=/path/to/zig
# (or pip install ziglang==0.13.0: tools/zig runs that one when no zig is on the PATH).
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
REV=$(cat tools/sdk.rev)
SDK="$ROOT/.sdk"

# the pinned SDK
if [ ! -d "$SDK/.git" ]; then
  git clone -q https://github.com/Vibe-FM-SDK/vibe-fm-sdk "$SDK"
fi
if [ "$(git -C "$SDK" rev-parse HEAD)" != "$REV" ]; then
  git -C "$SDK" fetch -q origin "$REV" 2>/dev/null || git -C "$SDK" fetch -q origin
  git -C "$SDK" checkout -q "$REV"
fi

# zig: on the PATH, $ZIG, or the pip wheel through tools/zig
if [ -z "$ZIG" ] && ! command -v zig >/dev/null 2>&1; then ZIG="$ROOT/tools/zig"; fi
export ZIG="${ZIG:-zig}"

# Windows: "python3" may be the Microsoft Store's stand-in, which only prints a notice and fails. When the caller named
# a real Python (OF_PYTHON, set by Try-Overfall.ps1), a python3 in front of the PATH runs that one instead.
if [ -n "$OF_PYTHON" ]; then
  SHIM="$ROOT/.sdk-shim"; mkdir -p "$SHIM"
  printf '#!/bin/sh\nexec "%s" "$@"\n' "$OF_PYTHON" > "$SHIM/python3"; chmod +x "$SHIM/python3"
  PATH="$SHIM:$PATH"; export PATH
fi

# build in the SDK's tree (its build.sh works from there), then collect the results here
rm -rf "$SDK/overfall"; cp -r "$ROOT/overfall" "$SDK/overfall"
sh "$SDK/tools/build.sh" overfall
mkdir -p build
cp "$SDK/build/overfall.wasm" build/
[ -f "$SDK/build/overfall.zip" ] && cp "$SDK/build/overfall.zip" build/
rm -rf "$SDK/overfall"

python3 tools/mk1check.py || exit 1            # nothing may need a key the Mk1 does not have (◀ ▶ MENU ENTER)
[ "$1" = "--no-check" ] && exit 0
node "$SDK/tools/vibe-check.mjs" build/overfall.wasm --manifest overfall/firmware.json
