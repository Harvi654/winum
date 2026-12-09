#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# L3 of winewayland-client-subsurface-zorder, and the existing tests under
# the Wayland driver: runs a built Wine (scripts/test-series.sh leaves one in
# $WORK/wine-$WINE_VERSION/build) against a headless Weston with Mesa's
# software Vulkan (lavapipe), so that winewayland.drv is the driver in use.
#
#   bash scripts/test-wayland-zorder.sh WINE_BUILD_DIR OUTDIR
#
# 1. present-stack-vk.exe auto, auto raise, auto nested (MinGW build of
#    docs/wine-repro/winewayland-cad/present-stack-vk.c) with WAYLAND_DEBUG=1;
#    docs/wine-repro/winewayland-cad/wl-stack.py replays the subsurface
#    requests and says which child's subsurface is the higher one. Windows
#    shows A, B, B (README of that directory, "Deviation confirmed").
# 2. The test units in WAYLAND_UNITS (dll:unit) under the Wayland driver,
#    summarized like scripts/test-series.sh does, for a paired comparison.
# 3. present-churn-vk.exe (same directory): a Vulkan child presenting from
#    a second thread while windows are hidden, shown, raised, moved and an
#    owner changes its surface role; wl-stack.py --errors-only looks for
#    stacking requests from orphaned or non-sibling subsurfaces and protocol
#    errors. Last, as such a request can end the compositor (Weston 13
#    asserts in subsurface_set_position).
#
# Needs weston, vulkan-swrast (lavapipe), mingw-w64-gcc and vulkan-headers.
# Environment (each on its own export line):
#   EXPECT          "A B B" to check the three placements (default: only report)
#   CHURN_CHECK     1 = present-churn-vk must end normally without an invalid
#                   request (default: only report)
#   WAYLAND_UNITS   default: user32:win user32:msg win32u:win32u
#   UNIT_TIMEOUT    seconds per unit (default 300)
set -uo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
BUILD="$(cd "${1:?WINE_BUILD_DIR}" && pwd)"
OUTDIR="$(mkdir -p "${2:?OUTDIR}" && cd "$2" && pwd)"
EXPECT="${EXPECT:-}"
WAYLAND_UNITS="${WAYLAND_UNITS:-user32:win user32:msg win32u:win32u}"
UNIT_TIMEOUT="${UNIT_TIMEOUT:-300}"
REPRO="$HERE/docs/wine-repro/winewayland-cad"
say() { printf '\n==> %s\n' "$*"; }

export XDG_RUNTIME_DIR="$OUTDIR/xdg"
mkdir -p "$XDG_RUNTIME_DIR" && chmod 700 "$XDG_RUNTIME_DIR"
cd "$BUILD"
export WINEPREFIX="$OUTDIR/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
# Each step gets a fresh compositor, so that a compositor that ended in one
# step does not fail the next ones; an end of the compositor is reported
# with the step (Weston 15.0.1 aborted on an internal assertion,
# view_list_needs_rebuild in surface-state.c, under the user32 tests with
# and without the candidate, 2026-12-09).
WESTON_PID=
start_weston() {
    WESTON_LOG="$OUTDIR/weston-$1.log"
    weston --backend=headless --renderer=pixman --socket=winum-wl --width=1280 --height=1024 \
        > "$WESTON_LOG" 2>&1 &
    WESTON_PID=$!
    for _ in $(seq 50); do [ -S "$XDG_RUNTIME_DIR/winum-wl" ] && return 0; sleep 0.2; done
    echo "weston did not start" >&2; tail -20 "$WESTON_LOG"; exit 1
}
# stop_weston STEP: prints "STEP: compositor ended (...)" when it was gone
stop_weston() {
    if ! kill -0 "$WESTON_PID" 2>/dev/null; then
        wait "$WESTON_PID" 2>/dev/null
        echo "$1: compositor ended ($(grep -m1 -E 'Assertion|error' "$WESTON_LOG" | cut -c1-160))"
        WESTON_ENDED=1
    else
        kill "$WESTON_PID" 2>/dev/null; wait "$WESTON_PID" 2>/dev/null
        WESTON_ENDED=0
    fi
    rm -f "$XDG_RUNTIME_DIR/winum-wl" "$XDG_RUNTIME_DIR/winum-wl.lock"
}
cleanup() { timeout -k 5 10 ./server/wineserver -k 2>/dev/null; [ -n "$WESTON_PID" ] && kill "$WESTON_PID" 2>/dev/null; }
trap cleanup EXIT
start_weston setup
unset DISPLAY
export WAYLAND_DISPLAY=winum-wl
export VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json
[ -f "$VK_ICD_FILENAMES" ] || VK_ICD_FILENAMES="$(ls /usr/share/vulkan/icd.d/lvp_icd*.json | head -1)"

./wine wineboot -i > "$OUTDIR/wineboot.log" 2>&1 || true
./wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d wayland /f > /dev/null 2>&1
./server/wineserver -w

say "Driver check"
WINEDEBUG=+loaddll timeout -k 5 60 ./wine winver \
    > "$OUTDIR/driver-check.log" 2>&1 &
CHECK_PID=$!
sleep 8
./server/wineserver -k 2>/dev/null; wait "$CHECK_PID"
if grep -q 'winewayland' "$OUTDIR/driver-check.log"; then echo "winewayland.drv loaded"
else echo "winewayland.drv NOT loaded"; grep -iE 'err|driver' "$OUTDIR/driver-check.log" | head; exit 1; fi
stop_weston setup

say "present-stack-vk under winewayland"
x86_64-w64-mingw32-gcc -O2 -Wall -I"${VKINC:-/tmp/vkinc}" -o "$OUTDIR/present-stack-vk.exe" \
    "$REPRO/present-stack-vk.c" -lgdi32 -luser32 || exit 1
rc=0
set -- $EXPECT
for place in "" raise nested; do
    name="auto${place:+-$place}"
    start_weston "$name"
    WAYLAND_DEBUG=1 timeout -k 5 60 ./wine "$OUTDIR/present-stack-vk.exe" auto $place \
        > "$OUTDIR/$name.out" 2> "$OUTDIR/$name.wl" || echo "exit=$?" >> "$OUTDIR/$name.out"
    ./server/wineserver -w
    stop_weston "$name"
    tr -d '\r' < "$OUTDIR/$name.out" | grep -E '^(device|child B|FAIL|exit=)' | sed "s/^/$name: /"
    if grep -qE '^(FAIL|exit=)' "$OUTDIR/$name.out"; then echo "$name: present-stack-vk failed"; rc=1; fi
    exp="${1:-}"; [ $# -gt 0 ] && shift
    python3 "$REPRO/wl-stack.py" "$OUTDIR/$name.wl" ${exp:+--expect "$exp"} | sed "s/^/$name: /"
    r=${PIPESTATUS[0]}
    [ "$r" = 0 ] || rc=1
    echo "$name: wl-stack exit $r"
    gzip -f "$OUTDIR/$name.wl"
done

say "Test units under winewayland: $WAYLAND_UNITS"
mkdir -p "$OUTDIR/logs"
for du in $WAYLAND_UNITS; do
    d="${du%%:*}" u="${du##*:}"
    for arch in x86_64 i386; do
        exe="dlls/$d/tests/$arch-windows/${d}_test.exe"
        [ -f "$exe" ] || continue
        log="$OUTDIR/logs/$d.$arch.$u.log"
        start_weston "$d.$arch.$u"
        timeout -k 10 "$UNIT_TIMEOUT" ./wine "$exe" "$u" > "$log" 2>&1 || echo "exit=$?" >> "$log"
        ./server/wineserver -k 2>/dev/null || true
        stop_weston "$d.$arch.$u"
        tail -1 "$log" | tr -d '\r' | sed "s/^/$d.$arch.$u: /"
    done
done
python3 "$HERE/scripts/compare-tests.py" summarize "$OUTDIR/logs" > "$OUTDIR/results-wayland.json"

say "present-churn-vk under winewayland"
x86_64-w64-mingw32-gcc -O2 -Wall -I"${VKINC:-/tmp/vkinc}" -o "$OUTDIR/present-churn-vk.exe" \
    "$REPRO/present-churn-vk.c" -lgdi32 -luser32 || exit 1
start_weston churn
WAYLAND_DEBUG=1 timeout -k 5 90 ./wine "$OUTDIR/present-churn-vk.exe" 6 \
    > "$OUTDIR/churn.out" 2> "$OUTDIR/churn.wl" || echo "exit=$?" >> "$OUTDIR/churn.out"
./server/wineserver -k 2>/dev/null || true
stop_weston churn
tr -d '\r' < "$OUTDIR/churn.out" | grep -E '^(churn|FAIL|exit=)' | sed "s/^/churn: /"
grep -m2 -E 'Failed to read events' "$OUTDIR/churn.wl" | sed "s/^/churn: /"
python3 "$REPRO/wl-stack.py" "$OUTDIR/churn.wl" --errors-only | tail -3 | sed "s/^/churn: /"
r=${PIPESTATUS[0]}
echo "churn: wl-stack exit $r"
if [ "${CHURN_CHECK:-0}" = 1 ] && { [ "$r" != 0 ] || [ "$WESTON_ENDED" = 1 ] || grep -qE '^(FAIL|exit=)' "$OUTDIR/churn.out"; }; then
    echo "churn: FAILED"
    rc=1
fi
gzip -f "$OUTDIR/churn.wl"
exit "$rc"
