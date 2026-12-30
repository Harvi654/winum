#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# Runs ntdll:exception in turns with two finished builds on one computer and counts the failures of each. For a unit
# that fails on one side of an L2 run only: the sides of that run are on different computers.
#
#   bash scripts/pairs-ntdll-exception.sh WITHOUT WITH TESTS PAIRS OUTDIR
#
# WITHOUT, WITH  unpacked builds; TESTS has i386.exe and x86_64.exe, both ntdll_test.exe; needs a display.
set -uo pipefail
without="$(cd "$1" && pwd)" with="$(cd "$2" && pwd)" tests="$(cd "$3" && pwd)" pairs="$4"
mkdir -p "$5"; out="$(cd "$5" && pwd)"
export WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=d"
for side in without with; do
    export WINEPREFIX="$out/prefix-$side"
    timeout 180 "${!side}/bin/wine" wineboot -i >/dev/null 2>&1
    "${!side}/bin/wineserver" -w
    [ -f "$WINEPREFIX/system.reg" ] || { echo "no prefix for $side" >&2; exit 1; }
done
cd "$out"
for n in $(seq "$pairs"); do for arch in i386 x86_64; do for side in without with; do
    WINEPREFIX="$out/prefix-$side" timeout 100 "${!side}/bin/wine" "$tests/$arch.exe" exception > "$arch-$side-$n.txt" 2>&1
    echo "exit $?" >> "$arch-$side-$n.txt"
done; done; done
flags="$(grep -m1 ^flags /proc/cpuinfo | tr ' ' '\n' | grep -E '^(xsave|avx512f$|amx_tile|pku|user_shstk)' | sort -u | xargs)"
echo "PAIRS cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs), $flags, kernel $(uname -r)"
for arch in i386 x86_64; do for side in without with; do
    ended="$(grep -lE ':exception: [0-9]{4,} tests executed' "$arch-$side"-*.txt | wc -l)"
    lines="$(cat "$arch-$side"-*.txt | grep -oE '^exception.c:[0-9]+: Test failed' | cut -d: -f2 | sort | uniq -c | awk '{print $2 "x" $1}' | xargs)"
    ymm="$(grep -lE '^exception.c:(11701|11755|11758): Test failed' "$arch-$side"-*.txt | wc -l)"
    echo "PAIRS $arch $side: $ended of $pairs ended, in $ymm of them the YMM failures; all failures: ${lines:-none}"
done; done
