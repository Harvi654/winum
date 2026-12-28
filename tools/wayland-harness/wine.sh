#!/usr/bin/env bash
# wine.sh WINE_DIR args... : run a Wine build (WINE_DIR/bin/wine) on the Wayland
# driver in the nested Hyprland, in a scratch prefix per build.
# WDBG sets WINEDEBUG (default -all).
source "$(dirname "$0")/env.sh"
W=$1; shift
export XDG_RUNTIME_DIR=$WLT_RUNTIME
export WAYLAND_DISPLAY=$(ls "$WLT_RUNTIME" | grep -m1 '^wayland-[0-9]*$')
unset DISPLAY HYPRLAND_INSTANCE_SIGNATURE
export WINEPREFIX=$WLT_STATE/pfx-$(echo "$W" | md5sum | cut -c1-6) WINEDEBUG=${WDBG:--all} WINEDLLOVERRIDES="mscoree,mshtml=d"
if [ ! -f "$WINEPREFIX/.init" ]; then
  "$W/bin/wineboot" -i >/dev/null 2>&1 &&
  "$W/bin/wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d wayland /f >/dev/null 2>&1 &&
  touch "$WINEPREFIX/.init"
fi
exec "$W/bin/wine" "$@"
