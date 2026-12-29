#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# Checks a trial build of scripts/make-trial.sh: a new prefix, then the programs that also run on Windows for L1, 64
# and 32 bits. They are built here from docs/wine-repro, so this is not the test suite of Wine (L2).
#
#   bash scripts/check-trial.sh msi|msi-ntdll RUNTIME OUTDIR
#
# RUNTIME is the unpacked build. Needs mingw-w64-gcc; uses a prefix of its own in a temporary directory. With the
# variant msi the short name program has to fail: it shows that the patch for ntdll is really not in that build.
set -euo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
variant="${1:?msi or msi-ntdll}" runtime="$(cd "${2:?runtime}" && pwd)"
out="$(mkdir -p "${3:?OUTDIR}" && cd "$3" && pwd)"
case "$variant" in msi|msi-ntdll) ;; *) echo "variant: msi or msi-ntdll" >&2; exit 2 ;; esac
repro="$HERE/docs/wine-repro" failed=0
work="$(mktemp -d)"
export WINEPREFIX="$work/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=d"
trap '"$runtime/bin/wineserver" -k 2>/dev/null || true; rm -rf "$work"' EXIT

timeout 180 "$runtime/bin/wine" wineboot -i >/dev/null 2>&1
"$runtime/bin/wineserver" -w
[ -f "$WINEPREFIX/system.reg" ] || { echo "no prefix was made" >&2; exit 1; }

run() # name, how many failures are allowed (none, or some for a program that has to fail), source, libraries
{
    local name="$1" expect="$2" source="$3" arch rc; shift 3
    for arch in x86_64 i686; do
        "$arch-w64-mingw32-gcc" -O2 -s -static -w -o "$work/$name-$arch.exe" "$source" "$@"
        mkdir "$work/$name-$arch"
        rc=0
        (cd "$work/$name-$arch" && timeout 240 "$runtime/bin/wine" "../$name-$arch.exe" 2>/dev/null) \
            | tr -d '\r' > "$out/$name-$arch.txt" || rc=$?
        # a program that did not come to its last line has not passed, whatever it returned
        grep -qE '^(all: [0-9]+ checks, .*|[0-9]+ failures|SUMMARY checks=.*)$' "$out/$name-$arch.txt" || rc=99
        if { [ "$expect" = none ] && [ $rc = 0 ]; } || { [ "$expect" = some ] && [ $rc != 0 ] && [ $rc != 99 ]; }; then echo "ok    $name $arch: $(tail -1 "$out/$name-$arch.txt")"
        else echo "FAIL  $name $arch ($rc): $(grep -m 5 -E 'FAIL|expected' "$out/$name-$arch.txt" || tail -1 "$out/$name-$arch.txt")"; failed=1; fi
    done
}

run msi-stubs none "$repro/msi-stubs/l1.c" -lmsi
run msi-related-products none "$repro/msi-related-products/l1.c" -lmsi
run short-names "$([ "$variant" = msi ] && echo some || echo none)" "$repro/ntdll-short-names/aliases.c"
exit $failed
