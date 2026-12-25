#!/usr/bin/env bash
# Run alloc.c with a wineserver that can run out of memory. Usage: alloc.sh WINE_TREE x86_64|i686
# AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
tree=$(realpath "${1:?usage: alloc.sh WINE_TREE x86_64|i686}")
arch=${2:?usage: alloc.sh WINE_TREE x86_64|i686}
work=$(mktemp -d)
export WINEPREFIX="$work/prefix" WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=;winemenubuilder.exe=d'
trap '"$tree/bin/wineserver" -k || true; rm -rf -- "$work"' EXIT
gcc -shared -fPIC -O2 -Wall -Werror -o "$work/fail.so" "$here/alloc-fail.c" -ldl
"$arch-w64-mingw32-gcc" -O2 -Wall -Wextra -Werror -static -o "$work/alloc.exe" "$here/alloc.c"
if [[ -n ${ALLOC_PREFIX:-} ]]; then cp -a "$ALLOC_PREFIX" "$WINEPREFIX"; else "$tree/bin/wine" wineboot -i >/dev/null 2>&1; fi
"$tree/bin/wineserver" -k || true
"$tree/bin/wineserver" -w
WINUM_FAIL="$WINEPREFIX/drive_c/fail" LD_PRELOAD="$work/fail.so" "$tree/bin/wineserver" -p60
timeout 60 "$tree/bin/wine" "$work/alloc.exe" 2>/dev/null </dev/null | tr -d '\r'
