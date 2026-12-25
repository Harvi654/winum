#!/usr/bin/env bash
# Kill the waiting processes between the request that wakes them and its handling. Wine only.
# usage: nested.sh WINE_DIRECTORY nested.exe release|close WAITERS [WINESERVER]
# Needs WINEPREFIX of a prefix nobody else uses. AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
wine=$1 exe=$2 mode=$3 count=$4
export WINESERVER=${5:-$wine/bin/wineserver} WINEDEBUG=${WINEDEBUG:--all}
: "${WINEPREFIX:?}"
out=$(mktemp)
trap 'rm -f "$out"' EXIT
timeout 60 "$wine/bin/wine" "$exe" "$mode" "$count" > "$out" & run=$!
for ((i = 0; i < 300; ++i)); do grep -q ready "$out" && break; sleep .1; done
# the server works in a directory named after the prefix
server=
for pid in $(pgrep -x wineserver); do
    dir=$(basename "$(readlink "/proc/$pid/cwd")")
    [[ $dir == "server-$(printf '%x-%x' "$(stat -c %d "$WINEPREFIX")" "$(stat -c %i "$WINEPREFIX")")" ]] && server=$pid
done
[[ $server ]] || { echo "no server"; exit 1; }
waiters=$(pgrep -f nested-waiter || true)
echo "killed=$(wc -w <<< "$waiters")"
kill -STOP "$server"
sleep 3        # the request is sent and waits for the stopped server
kill -KILL $waiters
sleep .3
kill -CONT "$server"
rc=0; wait "$run" || rc=$?
tr -d '\r' < "$out"
if kill -0 "$server" 2>/dev/null; then echo "rc=$rc server=alive"; else echo "rc=$rc server=died"; fi
"$WINESERVER" -k || true
