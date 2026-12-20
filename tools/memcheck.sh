#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
#
# Overfall's memory check: built for this computer with clang's checkers (tools/memcheck.c), played by random hands.
#   sh tools/memcheck.sh [first seed] [runs] [seconds]      (after sh tools/build.sh, which fetches the SDK; needs clang)
# Every seed: a fresh store; its saves, damaged, loaded again. The rates go round 44.1 .. 192 kHz.
set -e
cd "$(dirname "$0")/.."
F=${1:-1}; N=${2:-4}; S=${3:-60}; O=build/memcheck; mkdir -p $O
SAN="-fsanitize=address,bounds,shift,integer-divide-by-zero,float-cast-overflow,signed-integer-overflow,null,alignment,bool,enum,vla-bound -fsanitize-recover=all"
if [ ! -x $O/memcheck ] || [ -n "$(find overfall tools/memcheck.c -newer $O/memcheck)" ]; then
  { cat .sdk/sdk/src/vibe_sdk.c; echo 'void mc_frames(uint32_t v) { frames_lo = v; }'; } > $O/sdk.c
  clang -O1 -g $SAN -fno-omit-frame-pointer -I.sdk/sdk/include -I.sdk/sdk/src -w tools/memcheck.c $O/sdk.c .sdk/sdk/src/vibe_font.c -o $O/memcheck -lm
fi
rm -rf $O/media; mkdir -p $O/media; cp songs/*.overfall $O/media/; cp -r "pack/Overfall Pack" $O/media/
export ASAN_OPTIONS=halt_on_error=0:detect_leaks=0:max_errors=0 UBSAN_OPTIONS=print_stacktrace=1
rm -f $O/*.log
one() {
  i=$1; set -- 48000 44100 96000 192000 88200 176400; shift $((i % 6)); R=$1
  rm -rf $O/s$i; mkdir -p $O/s$i
  $O/memcheck $i $S $R 0 $O/media "" $O/s$i > $O/$i.a.log 2>&1 || echo "seed $i: ended with $?" >> $O/$i.a.log
  $O/memcheck $i $S $R 6 $O/media $O/s$i > $O/$i.b.log 2>&1 || echo "seed $i, damaged saves: ended with $?" >> $O/$i.b.log
  rm -rf $O/s$i; tail -qn1 $O/$i.a.log $O/$i.b.log
}
C=$(nproc 2>/dev/null || echo 2); i=$F
while [ $i -lt $((F + N)) ]; do
  k=0; while [ $k -lt $C ] && [ $i -lt $((F + N)) ]; do one $i & i=$((i + 1)); k=$((k + 1)); done
  wait
done
echo "--- what was found (count, place):"
cat $O/*.log | grep -E "runtime error|SUMMARY" | sed -E 's/-?[0-9]+(\.[0-9]+)?(e[+-]?[0-9]+)? is outside/N is outside/; s/^[^ ]*overfall\///' | sort | uniq -c | sort -rn | head -60
