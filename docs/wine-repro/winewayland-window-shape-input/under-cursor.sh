#!/usr/bin/env bash
# Run under-cursor64.exe next to an Inventor that runs in Wine: same prefix, same Wine.
#   under-cursor.sh PACKAGE_DIRECTORY [PROGRAM [SECONDS [DELAY]]]
set -euo pipefail
package=${1:?PACKAGE_DIRECTORY is missing} program=${2:-Inventor.exe}
exe=$(realpath "$package/under-cursor64.exe")
[[ -f $exe ]] || { echo "STOP: no under-cursor64.exe in $package." >&2; exit 1; }
for process in /proc/[0-9]*; do
    [[ $(cat "$process/comm" 2>/dev/null || true) == "${program:0:15}" ]] || continue
    declare -A found=()
    while IFS='=' read -r -d '' name value; do found[$name]=$value; done < "$process/environ" || true
    [[ -n ${found[WINEPREFIX]:-} ]] || continue
    exec env -u LD_PRELOAD WINEPREFIX="${found[WINEPREFIX]}" WINELOADER="${found[WINELOADER]:-wine}" WINESERVER="${found[WINESERVER]:-}" PATH="${found[PATH]:-$PATH}" \
        WINEDEBUG=-all "${found[WINELOADER]:-wine}" "$exe" "${3:-15}" "${4:-10}"
done
echo "STOP: $program does not run." >&2
exit 1
