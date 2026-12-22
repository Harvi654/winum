#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build the candidate's gdi32 test function for the offline Windows VM.
# The test lines are taken from the candidate patch itself (they are pure
# additions), so the exact code that goes into Wine runs on Windows.
set -euo pipefail
[[ $# == 1 || $# == 2 ]] || { echo 'Usage: build-l1-win32u-blank-separator-chars.sh NEW_OUTPUT [WINE_TARBALL]' >&2; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
[[ ! -e "$1" && ! -L "$1" ]] || { echo 'Choose a new output directory' >&2; exit 2; }
out="$(realpath -m -- "$1")"
source "$repo/wine/version.env"
WINE_PINNED_VERSION="$WINE_VERSION"
source "$repo/scripts/lib/wine-source.sh"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
tarball="${2:-$work/wine-$WINE_VERSION.tar.xz}"
if [[ $# == 1 ]]; then
    curl -fL --retry 2 -o "$tarball" "https://dl.winehq.org/wine/source/${WINE_VERSION%%.*}.x/wine-$WINE_VERSION.tar.xz"
fi
wine_verify_tarball "$tarball" "$WINE_VERSION"
src="$work/wine-$WINE_VERSION"
tar -xf "$tarball" -C "$work" "wine-$WINE_VERSION"/{COPYING.LIB,include/wine/debug.h,include/wine/test.h}
candidate="$repo/patches/candidates/win32u-blank-separator-chars/win32u-blank-separator-chars.patch"
awk '/^diff --git / { emit = $3 == "a/dlls/gdi32/tests/font.c" }
     emit && /^\+static unsigned int text_out_ink\(/ { body = 1 }
     emit && body && /^(@@| )/ { exit }
     emit && body && /^\+/ { print substr($0, 2) }' "$candidate" > "$work/test-body.c"
grep -q '^static void test_ExtTextOut_blank_chars(void)$' "$work/test-body.c"
{
    printf '%s\n' '#include <windows.h>' '#include <stdio.h>' '#include "wine/test.h"' \
        '#ifndef ARRAY_SIZE' '#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))' '#endif'
    cat "$work/test-body.c"
    printf '%s\n' 'START_TEST(font) { test_ExtTextOut_blank_chars(); }'
} > "$work/font-l1.c"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static -DSTANDALONE -DDECLSPEC_EXPORT= \
        -I "$src/include" "$work/font-l1.c" -o "$work/font-l1-$arch.exe" -lgdi32
done
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp -- "$work"/font-l1-*.exe "$work/font-l1.c" "$src/COPYING.LIB" "$out/"
