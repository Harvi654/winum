#!/usr/bin/env bash
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
# Cross-build three programs for the offline Windows VM: the user32 test of win32u-foreign-cursor-names-v6, Wine's own test of the
# toolbar, unchanged, and toolbar-wrap.c. About the first: The lines are taken from the patch itself, they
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
tar -xf "$tarball" -C "$work" "wine-$WINE_VERSION"/{COPYING.LIB,include/wine/debug.h,include/wine/test.h,dlls/comctl32/tests}
candidate="$repo/patches/candidates/win32u-foreign-cursor-names-v6/win32u-foreign-cursor-names-v6.patch"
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
here="$repo/docs/wine-repro/windows-l1-names5-toolbar-2027-01-01"
tests="$src/dlls/comctl32/tests"
{ echo '#include <windows.h>'; sed -n '/^const char \* __cdecl __wine_dbg_strdup/,/^}/p' "$work/cursor-names-l1.c"; } > "$work/dbg.c"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -Wno-format -static -DSTANDALONE -DDECLSPEC_EXPORT= -D__USE_MINGW_ANSI_STDIO=0 \
        -I "$src/include" "$work/cursor-names-l1.c" -o "$work/cursor-names-l1-$arch.exe" -lgdi32
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static "$here/toolbar-wrap.c" -o "$work/toolbar-wrap-$arch.exe" -lcomctl32 -lgdi32
    "$arch-w64-mingw32-windres" -I "$tests" "$tests/rsrc.rc" -O coff -o "$work/rsrc-$arch.o"
    "$arch-w64-mingw32-gcc" -O2 -static -Wno-format -include windows.h -DSTANDALONE -DDECLSPEC_EXPORT= \
        -D__USE_MINGW_ANSI_STDIO=0 -I "$src/include" -I "$tests" \
        "$tests/toolbar.c" "$work/dbg.c" "$work/rsrc-$arch.o" -o "$work/toolbar-test-$arch.exe" -lcomctl32 -lgdi32 -luuid
done
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp -- "$work"/cursor-names-l1*.exe "$work/cursor-names-l1.c" "$work"/toolbar-*.exe "$here/toolbar-wrap.c" "$src/COPYING.LIB" "$out/"
cat > "$out/run-l1.bat" <<'BAT'
@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. About half a minute. The test of the toolbar shows a window for a moment.
cd /d "%~dp0"
set OUT=result-l1.txt
ver > %OUT%
for %%a in (x86_64 i686) do (
  call :run cursor-names-l1-%%a cursoricon
  call :run toolbar-wrap-%%a
  call :run toolbar-test-%%a toolbar
)
echo ### the files, and what Defender has reported in the last hour >> %OUT%
powershell -NoProfile -ExecutionPolicy Bypass -File defender.ps1 >> %OUT% 2>&1
echo END >> %OUT%
type %OUT%
echo The result is in result-l1.txt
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
cat > "$out/defender.ps1" <<'PS'
# Reads only. The name of the user and of the computer are replaced.
function Hide( $text ) { ($text -replace [regex]::Escape( $env:USERNAME ), 'USER') -replace [regex]::Escape( $env:COMPUTERNAME ), 'COMPUTER' }
Get-ChildItem *.exe | ForEach-Object { '{0} {1}' -f (Get-FileHash $_ -Algorithm SHA256).Hash.ToLower(), $_.Name }
$since = (Get-Date).AddHours( -1 )
try {
    $found = @(Get-WinEvent -FilterHashtable @{ LogName = 'Microsoft-Windows-Windows Defender/Operational'; Id = 1116, 1117; StartTime = $since } -ErrorAction Stop)
    foreach ($e in $found) {
        $x = [xml]$e.ToXml()
        'event {0}' -f $e.Id
        foreach ($n in 'Threat Name', 'Severity Name', 'Path', 'Process Name', 'Action Name', 'Engine Version') {
            $v = ($x.Event.EventData.Data | Where-Object { $_.Name -eq $n }).'#text'
            '  {0}: {1}' -f $n, (Hide $v)
        }
    }
} catch { 'Defender: ' + (Hide $_.Exception.Message) }
PS
sed -i 's/$/\r/' "$out/run-l1.bat" "$out/defender.ps1"
(cd "$out" && sha256sum -- * > SHA256SUMS)
