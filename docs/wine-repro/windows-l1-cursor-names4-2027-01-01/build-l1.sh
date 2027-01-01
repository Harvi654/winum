#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build the user32 test of win32u-foreign-cursor-names-v5 for the offline Windows VM. The lines are taken from the patch itself, they
# are pure additions, so the code that goes into Wine is the one that runs on Windows.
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
candidate="$repo/patches/candidates/win32u-foreign-cursor-names-v5/win32u-foreign-cursor-names-v5.patch"
awk '/^--- / { emit = $2 == "a/dlls/user32/tests/cursoricon.c" }
     emit && /^\+static BOOL get_cursor_names\(/ { body = 1 }
     emit && body && /^(@@| )/ { exit }
     emit && body && /^\+/ { print substr($0, 2) }' "$candidate" > "$work/test-body.c"
grep -q '^static void test_foreign_cursor_names(void)$' "$work/test-body.c"
{
    printf '%s\n' '#include <windows.h>' '#include <stdio.h>' '#include "wine/test.h"' \
        '#ifndef ARRAY_SIZE' '#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))' '#endif'
    cat <<'DEBUG'
/* wine_dbgstr_w() needs it, and Windows doesn't have it */
const char * __cdecl __wine_dbg_strdup( const char *str )
{
    static char buffer[8][400];
    static unsigned int pos;
    char *ret = buffer[pos++ % 8];

    lstrcpynA( ret, str, sizeof(buffer[0]) );
    return ret;
}
DEBUG
    cat "$work/test-body.c"
    cat <<'MAIN'
START_TEST(cursoricon)
{
    HANDLE mapping = NULL;
    char **argv;

    if (winetest_get_mainargs( &argv ) == 4 && !strcmp( argv[2], "foreign-names" ) &&
        sscanf( argv[3], "%Ix", (UINT_PTR *)&mapping ) == 1) test_foreign_cursor_names_child( mapping );
    else if (winetest_get_mainargs( &argv ) == 4 && !strcmp( argv[2], "foreign-many" ) &&
             sscanf( argv[3], "%Ix", (UINT_PTR *)&mapping ) == 1) test_many_foreign_cursors_child( mapping );
    else test_foreign_cursor_names();
}
MAIN
} > "$work/cursor-names-l1.c"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -Wno-format -static -DSTANDALONE -DDECLSPEC_EXPORT= -D__USE_MINGW_ANSI_STDIO=0 \
        -I "$src/include" "$work/cursor-names-l1.c" -o "$work/cursor-names-l1-$arch.exe" -lgdi32
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static "$repo/docs/wine-repro/windows-l1-cursor-names4-2027-01-01/name-length.c" \
        -o "$work/name-length-$arch.exe" -lgdi32
done
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp -- "$work"/cursor-names-l1*.exe "$work/cursor-names-l1.c" "$work"/name-length*.exe "$(dirname -- "${BASH_SOURCE[0]}")/name-length.c" "$src/COPYING.LIB" "$out/"
cat > "$out/run-l1.bat" <<'BAT'
@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. A few seconds, shows no window and changes nothing.
cd /d "%~dp0"
set OUT=result-l1.txt
ver > %OUT%
for %%p in (cursor-names-l1-x86_64 cursor-names-l1-i686) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe cursoricon >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
for %%p in (name-length-x86_64 name-length-i686) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo END >> %OUT%
type %OUT%
echo The result is in result-l1.txt
pause
BAT
(cd "$out" && sha256sum -- * > SHA256SUMS)
