#!/usr/bin/env bash
# steps.sh PREFIX - maximize, tile and float the Inventor window and print,
# for each step, its size, whether the compositor still has it maximized
# (fs=1), and how much of the WebView area is white, black or the Home page.
source "$(dirname "$0")/env.sh"
max() { "$HC" hyprctl -q dispatch 'hl.dsp.window.fullscreen({ mode = "maximized", action = "toggle" })'; }
flt() { "$HC" hyprctl -q dispatch 'hl.dsp.window.float({ action = "toggle" })'; }
shot() { sleep "${WAIT:-3}"; uv run -q --with pillow python3 "$INV_DIR/probe.py" step "$WLT_STATE/$1-$2.png" "$2"; }
p=$1
shot $p start; max; shot $p max1; max; shot $p tiled; max; shot $p max2; max; shot $p tiled2
flt; shot $p float; flt; shot $p tiled3; flt; shot $p float2; flt; shot $p tiled4; max; shot $p max3; max; shot $p tiled5
