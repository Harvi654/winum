#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# L3 of winewayland-client-subsurface-zorder, and the existing tests under
# the Wayland driver: runs a built Wine (scripts/test-series.sh leaves one in
# $WORK/wine-$WINE_VERSION/build) against a headless compositor (Weston, or
# KWin's virtual backend) with Mesa's software Vulkan (lavapipe), so that
# winewayland.drv is the driver in use.
#
#   bash scripts/test-wayland-zorder.sh WINE_BUILD_DIR OUTDIR
#
# 1. present-stack-vk.exe auto, auto raise, auto nested (MinGW build of
#    docs/wine-repro/winewayland-cad/present-stack-vk.c) with WAYLAND_DEBUG=1;
#    docs/wine-repro/winewayland-cad/wl-stack.py replays the subsurface
#    requests and says which child's subsurface is the higher one. Windows
#    shows A, B, B (README of that directory, "Deviation confirmed"). Each
#    case needs a compositor that is still running at its end.
# 2. The test units in WAYLAND_UNITS (dll:unit) under the Wayland driver,
#    summarized like scripts/test-series.sh does, for a paired comparison.
#    A unit whose compositor ended gets a "compositor=ended" line in its log;
#    compare-tests.py lists such a unit as incomplete instead of comparing it.
# 3. present-churn-vk.exe (same directory): a Vulkan child presenting from
#    a second thread while windows are hidden, shown, raised, moved and an
#    owner changes its surface role; wl-stack.py --errors-only looks for
#    stacking requests from orphaned or non-sibling subsurfaces and protocol
#    errors (Weston 13 and 15 abort in subsurface_set_position, KWin ends the
#    client's connection with "no parent"), and --order checks the stacking
#    of two owned popups after each of its order rounds.
#
# Needs weston or kwin (kwin_wayland --virtual, run in its own D-Bus session
# from a copy of the binary: the installed one may carry file capabilities
# a container cannot grant), vulkan-swrast (lavapipe), mingw-w64-gcc and
# vulkan-headers.
# Environment (each on its own export line):
#   COMPOSITOR      weston (default) or kwin
#   EXPECT          "A B B" to check the three placements (default: only report)
#   CHURN_CHECK     1 = present-churn-vk must end normally with at least
#                   CHURN_MIN_PRESENTS (default 200) presents, without an
#                   invalid request and with the popups in order (default:
#                   only report)
#   COMP_END_INCOMPLETE  1 = when the compositor ends during a step, what
#                   the end left unobserved is reported as INCOMPLETE instead
#                   of failing; a failure seen before the end still fails
#                   (Weston 15 aborts on its own view-list assertion; default
#                   0: any end fails). See scripts/lib/zorder-verdict.sh.
#   WAYLAND_UNITS   default: user32:win user32:msg win32u:win32u; "-" for none
#   UNIT_TIMEOUT    seconds per unit (default 300)
set -uo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
BUILD="$(cd "${1:?WINE_BUILD_DIR}" && pwd)"
OUTDIR="$(mkdir -p "${2:?OUTDIR}" && cd "$2" && pwd)"
EXPECT="${EXPECT:-}"
WAYLAND_UNITS="${WAYLAND_UNITS:-user32:win user32:msg win32u:win32u}"
UNIT_TIMEOUT="${UNIT_TIMEOUT:-300}"
COMPOSITOR="${COMPOSITOR:-weston}"
[ "$WAYLAND_UNITS" = - ] && WAYLAND_UNITS=""
REPRO="$HERE/docs/wine-repro/winewayland-cad"
export WL_STACK="$REPRO/wl-stack.py" CHURN_ROUNDS=12
. "$HERE/scripts/lib/zorder-verdict.sh"
say() { printf '\n==> %s\n' "$*"; }

export XDG_RUNTIME_DIR="$OUTDIR/xdg"
mkdir -p "$XDG_RUNTIME_DIR" && chmod 700 "$XDG_RUNTIME_DIR"
cd "$BUILD"
export WINEPREFIX="$OUTDIR/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
# Each step gets a fresh compositor, so that a compositor that ended in one
# step does not fail the next ones; an end of the compositor is reported
# with the step (Weston 15.0.1 aborted on an internal assertion,
# view_list_needs_rebuild in surface-state.c, under the user32 tests with
# and without the candidate, 2026-12-09). Each compositor runs in its own
# process group (setsid), so that a stop ends it with its D-Bus session.
case "$COMPOSITOR" in
weston) ;;
kwin)
    KWIN="$OUTDIR/kwin_wayland"
    cp "$(command -v kwin_wayland)" "$KWIN" || { echo "no kwin_wayland" >&2; exit 1; } ;;
*) echo "COMPOSITOR must be weston or kwin" >&2; exit 1 ;;
esac
COMP_PID=
COMP_ENDED=0
# start_compositor STEP: a compositor that does not come up is tried once more
start_compositor() {
    launch_compositor "$1" && return 0
    kill -- -"$COMP_PID" 2>/dev/null; wait "$COMP_PID" 2>/dev/null
    echo "$1: $COMPOSITOR did not start, trying again" >&2
    launch_compositor "$1" && return 0
    echo "$COMPOSITOR did not start" >&2; tail -20 "$COMP_LOG"; exit 1
}
launch_compositor() {
    COMP_LOG="$OUTDIR/$COMPOSITOR-$1.log"
    rm -f "$XDG_RUNTIME_DIR/winum-wl" "$XDG_RUNTIME_DIR/winum-wl.lock"
    if [ "$COMPOSITOR" = kwin ]; then
        setsid dbus-run-session -- "$KWIN" --virtual --socket winum-wl --width 1280 --height 1024 \
            --no-lockscreen --no-global-shortcuts > "$COMP_LOG" 2>&1 &
    else
        setsid weston --backend=headless --renderer=pixman --socket=winum-wl --width=1280 --height=1024 \
            > "$COMP_LOG" 2>&1 &
    fi
    COMP_PID=$!
    for _ in $(seq 100); do [ -S "$XDG_RUNTIME_DIR/winum-wl" ] && { sleep 0.5; return 0; }; sleep 0.2; done
    return 1
}
# stop_compositor STEP: prints "STEP: compositor ended (...)" when it was gone
stop_compositor() {
    if ! kill -0 "$COMP_PID" 2>/dev/null; then
        wait "$COMP_PID" 2>/dev/null
        echo "$1: compositor ended ($(grep -m1 -iE 'Assertion|segmentation|fatal|abort' "$COMP_LOG" | cut -c1-160))"
        COMP_ENDED=1
    else
        kill -- -"$COMP_PID" 2>/dev/null; wait "$COMP_PID" 2>/dev/null
        COMP_ENDED=0
    fi
}
cleanup() { timeout -k 5 10 ./server/wineserver -k 2>/dev/null; [ -n "$COMP_PID" ] && kill -- -"$COMP_PID" 2>/dev/null; }
trap cleanup EXIT
start_compositor setup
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
stop_compositor setup

say "present-stack-vk under winewayland"
x86_64-w64-mingw32-gcc -O2 -Wall -I"${VKINC:-/tmp/vkinc}" -o "$OUTDIR/present-stack-vk.exe" \
    "$REPRO/present-stack-vk.c" -lgdi32 -luser32 || exit 1
rc=0 incomplete=0
# verdict STATUS: counts a failure or an incomplete step
verdict() { case "$1" in 0) ;; 2) incomplete=$((incomplete + 1)) ;; *) rc=1 ;; esac; }
set -- $EXPECT
for place in "" raise nested; do
    name="auto${place:+-$place}"
    start_compositor "$name"
    WAYLAND_DEBUG=1 timeout -k 5 60 ./wine "$OUTDIR/present-stack-vk.exe" auto $place \
        > "$OUTDIR/$name.out" 2> "$OUTDIR/$name.wl" || echo "exit=$?" >> "$OUTDIR/$name.out"
    ./server/wineserver -w
    stop_compositor "$name"
    exp="${1:-}"; [ $# -gt 0 ] && shift
    zorder_verdict stack "$name" "$OUTDIR/$name.out" "$OUTDIR/$name.wl" "$COMP_ENDED" \
        "$([ -n "$EXPECT" ] && echo 1 || echo 0)" "$exp"
    verdict $?
    gzip -f "$OUTDIR/$name.wl"
done

say "Test units under winewayland: $WAYLAND_UNITS"
mkdir -p "$OUTDIR/logs"
# the launcher writes the main process's ID into the log, so that its
# summary is told from the child processes' summaries
x86_64-w64-mingw32-gcc -O2 -Wall -o "$OUTDIR/unit-launch.exe" "$REPRO/unit-launch.c" || exit 1
for du in $WAYLAND_UNITS; do
    d="${du%%:*}" u="${du##*:}"
    for arch in x86_64 i386; do
        exe="dlls/$d/tests/$arch-windows/${d}_test.exe"
        [ -f "$exe" ] || continue
        log="$OUTDIR/logs/$d.$arch.$u.log"
        start_compositor "$d.$arch.$u"
        winexe="Z:$(printf '%s' "$PWD/$exe" | tr / '\\')"
        timeout -k 10 "$UNIT_TIMEOUT" ./wine "$OUTDIR/unit-launch.exe" "$winexe" "$u" > "$log" 2>&1 ||
            echo "exit=$?" >> "$log"
        ./server/wineserver -k 2>/dev/null || true
        stop_compositor "$d.$arch.$u"
        [ "$COMP_ENDED" = 1 ] && echo "compositor=ended" >> "$log"
        # the unit's summary lines (child processes print their own) and the
        # end of its log (CI artifacts may not be reachable for the reader)
        tr -d '\r' < "$log" | grep -aE "winum-main-pid|[0-9a-f]+:$u:[^ ]* [0-9]+ tests executed|unhandled exception|last test seen" |
            tail -4 | cut -c1-200 | sed "s/^/$d.$arch.$u: /"
        echo "$d.$arch.$u: last lines:"
        tr -d '\r' < "$log" | tail -5 | cut -c1-200 | sed "s/^/$d.$arch.$u:   /"
        grep -a '^exit=' "$log" | sed "s/^/$d.$arch.$u: /"
    done
done
[ -n "$WAYLAND_UNITS" ] &&
    python3 "$HERE/scripts/compare-tests.py" summarize "$OUTDIR/logs" > "$OUTDIR/results-wayland.json"

say "present-churn-vk under winewayland"
x86_64-w64-mingw32-gcc -O2 -Wall -I"${VKINC:-/tmp/vkinc}" -o "$OUTDIR/present-churn-vk.exe" \
    "$REPRO/present-churn-vk.c" -lgdi32 -luser32 || exit 1
start_compositor churn
WAYLAND_DEBUG=1 timeout -k 5 120 ./wine "$OUTDIR/present-churn-vk.exe" 6 "$CHURN_ROUNDS" \
    > "$OUTDIR/churn.out" 2> "$OUTDIR/churn.wl" || echo "exit=$?" >> "$OUTDIR/churn.out"
./server/wineserver -k 2>/dev/null || true
stop_compositor churn
grep -m2 -E 'Failed to read events' "$OUTDIR/churn.wl" | sed "s/^/churn: /"
zorder_verdict churn churn "$OUTDIR/churn.out" "$OUTDIR/churn.wl" "$COMP_ENDED" "${CHURN_CHECK:-0}"
verdict $?
gzip -f "$OUTDIR/churn.wl"
[ "$incomplete" = 0 ] || echo "incomplete steps: $incomplete (the compositor ended; not a pass)"
exit "$rc"
