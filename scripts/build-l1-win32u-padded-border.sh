#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build the candidate's user32 test function for the offline Windows VM,
# for subsystem 5.2 and 6.0, which Windows treats differently. The test lines
# are taken from the candidate patch itself (they are pure additions), so the
# exact code that goes into Wine runs on Windows.
set -euo pipefail
[[ $# == 1 || $# == 2 ]] || { echo 'Usage: build-l1-win32u-padded-border.sh NEW_OUTPUT [WINE_TARBALL]' >&2; exit 2; }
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
candidate="$repo/patches/candidates/win32u-padded-border-v2/win32u-padded-border-v2.patch"
awk '/^diff --git / { emit = $3 == "a/dlls/user32/tests/sysparams.c" }
     emit && /^\+static void get_real_border\(/ { body = 1 }
     emit && body && /^(@@| )/ { exit }
     emit && body && /^\+/ { print substr($0, 2) }' "$candidate" > "$work/test-body.c"
grep -q '^static void test_padded_border(void)$' "$work/test-body.c"
{
    printf '%s\n' '#include <windows.h>' '#include <stdio.h>' '#include "wine/test.h"' \
        '#ifndef ARRAY_SIZE' '#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))' '#endif' \
        'static BOOL (WINAPI *pSystemParametersInfoForDpi)(UINT,UINT,void*,UINT,UINT);' 'static UINT dpi;'
    cat "$work/test-body.c"
    printf '%s\n' 'START_TEST(sysparams)' '{' '    HDC hdc = GetDC( 0 );' \
        '    pSystemParametersInfoForDpi = (void *)GetProcAddress( GetModuleHandleA( "user32.dll" ), "SystemParametersInfoForDpi" );' \
        '    dpi = GetDeviceCaps( hdc, LOGPIXELSY );' '    ReleaseDC( 0, hdc );' '    test_padded_border();' '}'
} > "$work/padded-border-l1.c"
for arch in x86_64 i686; do
    for version in 5.2 6.0; do
        "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static -DSTANDALONE -DDECLSPEC_EXPORT= \
            -Wl,--major-subsystem-version="${version%.*}",--minor-subsystem-version="${version#*.}" \
            -I "$src/include" "$work/padded-border-l1.c" -o "$work/padded-border$version-$arch.exe" -lgdi32
    done
done
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp -- "$work"/padded-border*.exe "$work/padded-border-l1.c" "$out/"
cp -- "$src/COPYING.LIB" "$out/"
cat > "$out/run-l1.bat" <<'BAT'
@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. A few seconds. It changes the frame of windows for this session and sets it back.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (padded-border5.2-x86_64 padded-border6.0-x86_64 padded-border5.2-i686 padded-border6.0-i686) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
type %OUT%
echo The result is in result.txt
pause
BAT
(cd "$out" && sha256sum -- * > SHA256SUMS)
