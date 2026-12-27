#!/usr/bin/env bash
# list-race.sh WINE_SOURCE: look for data races in the list of foreign windows, see list-race.c. AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
wine=$(realpath "${1:?WINE_SOURCE is missing}")
here=$(dirname "$(realpath "$0")")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
sed -n -e '/^static struct list foreign_windows/p' -e '/^static pthread_mutex_t foreign_windows_lock/p' -e '/^static struct opengl_drawable \*exchange_foreign_drawable/,/^}/p' \
    -e '/^static void release_destroyed_foreign_windows/,/^}/p' "$wine/dlls/win32u/opengl.c" > "$work/function.h"
grep -q '^static void release' "$work/function.h" || { echo "STOP: the functions are not in this source." >&2; exit 1; }
gcc -g -O1 -Wall -fsanitize=thread -fshort-wchar -DWINE_UNIX_LIB -I"$work" -I"$wine/include" -o "$work/test" "$here/list-race.c" -lpthread
rc=0
TSAN_OPTIONS="halt_on_error=0 exitcode=66" "$work/test" > "$work/out" 2>&1 || rc=$?
grep '^drawables' "$work/out" || true
echo "data races=$(grep -c 'WARNING: ThreadSanitizer: data race' "$work/out" || true) exit=$rc"
grep -hoE 'in [a-z_]+ .*function\.h:[0-9]+' "$work/out" | sed 's, .*/, ,' | sort | uniq -c | sort -rn | head -4 || true
exit $rc
