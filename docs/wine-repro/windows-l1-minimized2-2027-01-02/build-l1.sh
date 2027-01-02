#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build the test of win32u-minimized-commands-v2, for the offline Windows VM,
# and a measurement: placement-commands, about the other commands of SetWindowPlacement().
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
tar -xf "$tarball" -C "$work" "wine-$WINE_VERSION"/{COPYING.LIB,include/wine/debug.h,include/wine/test.h}
# Only the new functions, as they are in the patch. The rest of win.c clicks and takes minutes.
patch="$repo/patches/candidates/win32u-minimized-commands-v2/win32u-minimized-commands-v2.patch"
{
    echo '/* AI-assisted (Claude), original code; LGPL-2.1-or-later. The functions are those that the patch adds to dlls/user32/tests/win.c. */'
    echo '#include <windows.h>'
    echo '#include "wine/test.h"'
    sed -n '/^+static BOOL refuse_query_open;$/,/^ static void test_arrange/s/^+//p' "$patch"
    cat <<'C'

START_TEST(minimized)
{
    WNDCLASSA cls = {.lpfnWndProc = DefWindowProcA, .hInstance = GetModuleHandleA(NULL), .lpszClassName = "MainWindowClass"};
    RegisterClassA(&cls);
    test_restore_maximized();
}
C
} > "$work/minimized.c"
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
grep -q '^static void test_restore_maximized(void)$' "$work/minimized.c"
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -static -Wno-format -DSTANDALONE -DDECLSPEC_EXPORT= -D__USE_MINGW_ANSI_STDIO=0 \
        -I "$src/include" "$work/minimized.c" "$work/dbg.c" -o "$out/minimized-test-$arch.exe" -lgdi32
done
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static -o "$out/placement-commands-$arch.exe" "$repo/docs/wine-repro/win32u-minimized-commands/placement-commands.c" -lgdi32
done
cp -- "$repo/docs/wine-repro/win32u-minimized-commands/placement-commands.c" "$work/minimized.c" "$src/COPYING.LIB" "$repo/docs/wine-repro/windows-l1-minimized2-2027-01-02/README.md" "$out/"
cat > "$out/run-l1.bat" <<'BAT'
@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. One minute. Windows come and go, don't touch the mouse and the keyboard.
cd /d "%~dp0"
set OUT=result-l1-minimized2.txt
ver > %OUT%
for %%a in (x86_64 i686) do call :run minimized-test-%%a minimized
for %%a in (x86_64 i686) do call :run placement-commands-%%a
echo END >> %OUT%
echo The result is in result-l1-minimized2.txt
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
