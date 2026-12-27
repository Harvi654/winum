#!/usr/bin/env bash
# Run under-cursor64.exe next to an Inventor that runs in Wine: same prefix, same Wine.
#   under-cursor.sh PACKAGE_DIRECTORY [PROGRAM|PID [SECONDS [DELAY]]]
# PID is that of Linux. If more than one PROGRAM runs, it stops and lists them: which one is measured is not to be left to chance.
set -euo pipefail
package=${1:?PACKAGE_DIRECTORY is missing} program=${2:-Inventor.exe}
exe=$(realpath "$package/under-cursor64.exe")
[[ -f $exe ]] || { echo "STOP: no under-cursor64.exe in $package." >&2; exit 1; }
pids=()
if [[ $program =~ ^[0-9]+$ ]]; then
    pids=("$program")
else
    for process in /proc/[0-9]*; do
        if [[ $(cat "$process/comm" 2>/dev/null || true) == "${program:0:15}" ]]; then pids+=("${process#/proc/}"); fi
    done
    if (( ${#pids[@]} > 1 )); then
        echo "STOP: more than one $program runs, give the number of one of them: ${pids[*]}" >&2
        exit 1
    fi
fi
for pid in "${pids[@]}"; do
    process=/proc/$pid
    [[ -r $process/environ ]] || continue
    declare -A found=()
    while IFS='=' read -r -d '' name value; do found[$name]=$value; done < "$process/environ" || true
    [[ -n ${found[WINEPREFIX]:-} ]] || continue
    exec env -u LD_PRELOAD WINEPREFIX="${found[WINEPREFIX]}" WINELOADER="${found[WINELOADER]:-wine}" WINESERVER="${found[WINESERVER]:-}" PATH="${found[PATH]:-$PATH}" \
        WINEDEBUG=-all "${found[WINELOADER]:-wine}" "$exe" "${3:-15}" "${4:-10}"
done
echo "STOP: $program does not run." >&2
exit 1
