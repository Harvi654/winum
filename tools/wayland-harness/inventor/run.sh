#!/usr/bin/env bash
# run.sh RESULT LOG [WINEDEBUG] - start an Inventor build (RESULT/bin/inventor-2027)
# in the nested Hyprland on the test copy of the state.
source "$(dirname "$0")/env.sh"
WD=$(ls "$WLT_RUNTIME" | grep -m1 '^wayland-[0-9]*$')
exec env -u DISPLAY WAYLAND_DISPLAY="$WLT_RUNTIME/$WD" \
  XDG_DATA_HOME="$INV_TEST/data" XDG_STATE_HOME="$INV_TEST/state" XDG_CACHE_HOME="$INV_TEST/cache" \
  ${WLDBG:+WAYLAND_DEBUG=$WLDBG} WINEDEBUG="${3:--all}" setsid "$1/bin/inventor-2027" > "$2" 2>&1 < /dev/null
