#!/usr/bin/env bash
# Start the nested Hyprland (scale and mode in hyprland.lua) inside the
# Wayland display WLT_HOST_DISPLAY. Prints its instance signature.
source "$(dirname "$0")/env.sh"
host=${WLT_HOST_DISPLAY:-$WAYLAND_DISPLAY}
[ -n "$host" ] || { echo "no host Wayland display (WLT_HOST_DISPLAY)" >&2; exit 1; }
case $host in /*) ;; *) host=$XDG_RUNTIME_DIR/$host ;; esac
mkdir -p -m 700 "$WLT_RUNTIME"
# the pid file gets Hyprland's own pid: setsid may fork, so $! is not it
env -u HYPRLAND_INSTANCE_SIGNATURE -u DISPLAY XDG_RUNTIME_DIR="$WLT_RUNTIME" WAYLAND_DISPLAY="$host" \
    setsid bash -c 'echo $$ > "$1"; exec Hyprland --config "$2"' bash "$WLT_STATE/hyprland.pid" "$WLT_DIR/hyprland.lua" \
    > "$WLT_STATE/hyprland.log" 2>&1 < /dev/null &
for i in $(seq 50); do ls "$WLT_RUNTIME"/hypr/*/.socket.sock >/dev/null 2>&1 && break; sleep 0.2; done
basename "$(ls -td "$WLT_RUNTIME"/hypr/*/ | head -1)"
