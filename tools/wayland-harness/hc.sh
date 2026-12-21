#!/usr/bin/env bash
# Run a command (hyprctl, grim, ...) against the nested Hyprland.
source "$(dirname "$0")/env.sh"
export XDG_RUNTIME_DIR=$WLT_RUNTIME
export HYPRLAND_INSTANCE_SIGNATURE=$(basename "$(ls -td "$WLT_RUNTIME"/hypr/*/ | head -1)")
export WAYLAND_DISPLAY=$(ls "$WLT_RUNTIME" | grep -m1 '^wayland-[0-9]*$')
exec "$@"
