# Shared settings, sourced by the other scripts.
# WLT_HOST_DISPLAY  Wayland display the nested Hyprland runs in (an absolute
#                   socket path or a name); default: the current WAYLAND_DISPLAY.
# WLT_RUNTIME       runtime dir of the nested Hyprland; short, because its IPC
#                   socket path must fit in sun_path (108 bytes).
# WLT_STATE         scratch Wine prefixes, logs and screenshots.
WLT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
: "${WLT_RUNTIME:=/run/user/$(id -u)/wlt}"
: "${WLT_STATE:=${XDG_CACHE_HOME:-$HOME/.cache}/winum-wayland-harness}"
mkdir -p "$WLT_STATE"
