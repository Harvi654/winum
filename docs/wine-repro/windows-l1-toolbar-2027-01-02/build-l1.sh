#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build the test of the toolbar with the patches that change it, for the offline Windows VM.
set -euo pipefail
[[ $# == 1 || $# == 2 ]] || { echo 'Usage: build-l1.sh NEW_OUTPUT [WINE_TARBALL]' >&2; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../../.." && pwd)"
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
tar -xf "$tarball" -C "$work" "wine-$WINE_VERSION"/{COPYING.LIB,include/wine/debug.h,include/wine/test.h,dlls/comctl32}
for p in patches/comctl32-toolbar-padding-height patches/comctl32-toolbar-setrows-wrapable \
         patches/candidates/comctl32-toolbar-wrap-width-v2/comctl32-toolbar-wrap-width-v2; do
    patch -d "$src" -p1 --fuzz=0 < "$repo/$p.patch"
done
tests="$src/dlls/comctl32/tests"
grep -q '^static void test_wrap_width(void)$' "$tests/toolbar.c"
cat > "$work/dbg.c" <<'C'
#include <windows.h>
/* wine_dbgstr_w() needs it, and Windows doesn't have it */
const char * __cdecl __wine_dbg_strdup( const char *str )
{
    static char buffer[8][400];
    static unsigned int pos;
    char *ret = buffer[pos++ % 8];

    lstrcpynA( ret, str, sizeof(buffer[0]) );
    return ret;
}
C
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-windres" -I "$tests" "$tests/rsrc.rc" -O coff -o "$work/rsrc-$arch.o"
    "$arch-w64-mingw32-gcc" -O2 -static -Wno-format -include windows.h -DSTANDALONE -DDECLSPEC_EXPORT= \
        -D__USE_MINGW_ANSI_STDIO=0 -I "$src/include" -I "$tests" \
        "$tests/toolbar.c" "$work/dbg.c" "$work/rsrc-$arch.o" -o "$out/toolbar-test-$arch.exe" -lcomctl32 -lgdi32 -luuid
done
cp -- "$tests/toolbar.c" "$src/COPYING.LIB" "$repo/docs/wine-repro/windows-l1-toolbar-2027-01-02/README.md" "$out/"
cat > "$out/run-l1.bat" <<'BAT'
@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Less than a minute.
cd /d "%~dp0"
set OUT=result-l1-toolbar2.txt
ver > %OUT%
for %%a in (x86_64 i686) do call :run toolbar-test-%%a toolbar
echo END >> %OUT%
type %OUT%
echo The result is in result-l1-toolbar2.txt
pause
exit /b
:run
echo Running %1.exe
echo ### %1.exe >> %OUT%
if not exist %1.exe echo MISSING >> %OUT%
%1.exe %2 >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
exit /b
BAT
sed -i 's/$/\r/' "$out/run-l1.bat"
(cd "$out" && sha256sum -- * > SHA256SUMS)
