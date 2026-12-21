#!/usr/bin/env bash
# scenario.sh WINE_DIR [frametest args...]
# Starts frametest.exe in the nested Hyprland and steps it through tiled,
# maximized, tiled, maximized, tiled, floating, tiled. After each step it
# takes a screenshot and prints the window box and analyze.py's result; a
# GL child that is not drawn is checked again 4 s later ("after4s").
source "$(dirname "$0")/env.sh"
W=$1; shift
HC="$WLT_DIR/hc.sh"
GRIM=$(command -v grim || echo "$(nix build --no-link --print-out-paths nixpkgs#grim)/bin/grim")
[ -f "$WLT_DIR/frametest.exe" ] || { echo "build frametest.exe first (README)" >&2; exit 1; }
pkill -x frametest.exe; sleep 0.5
(timeout 120 "$WLT_DIR/wine.sh" "$W" "$WLT_DIR/frametest.exe" "$@" > "$WLT_STATE/frametest.log" 2>&1 &)
for i in $(seq 60); do $HC hyprctl clients -j | jq -e '.[]|select(.class=="frametest.exe")' >/dev/null 2>&1 && break; sleep 0.5; done
analyze() { uv run -q --with pillow python "$WLT_DIR/analyze.py" "$@"; }
check() {
  sleep ${2:-2}
  local c=$($HC hyprctl clients -j | jq -r '.[]|select(.class=="frametest.exe")|"\(.at[0]) \(.at[1]) \(.size[0]) \(.size[1]) fs=\(.fullscreen)"')
  local s=$($HC hyprctl monitors -j | jq -r '.[0].scale')
  $HC "$GRIM" "$WLT_STATE/shot-$1.png"
  local r=$(analyze "$WLT_STATE/shot-$1.png" ${c% fs=*} "$s")
  case "$r" in *gl_blue=0.[0-8]*|*gl_blue=0.9[0-]*) sleep 4; $HC "$GRIM" "$WLT_STATE/shot-$1b.png"
      r="$r | after4s: $(analyze "$WLT_STATE/shot-$1b.png" ${c% fs=*} "$s" | grep -o 'gl_blue=[0-9.]*')";; esac
  printf "%-12s %-28s %s\n" "$1" "$c" "$r"
}
max() { $HC hyprctl -q dispatch 'hl.dsp.window.fullscreen({ mode = "maximized", action = "toggle" })'; }
float() { $HC hyprctl -q dispatch 'hl.dsp.window.float({ action = "toggle" })'; }
check tiled 3
max; check max1
max; check tiled2
max; check max2
max; check tiled3
float; check floating
float; check tiled4
grep -E "^(size|shown)" "$WLT_STATE/frametest.log" | tail -4
pkill -x frametest.exe
