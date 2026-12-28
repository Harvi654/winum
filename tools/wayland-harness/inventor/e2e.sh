#!/usr/bin/env bash
# e2e.sh RESULT NAME [WINEDEBUG] - Inventor end to end in the nested Hyprland:
# start, wait for the Home page, hover a recent file, maximize/tile/float
# steps, hover again, close. Screenshots and the log go to $WLT_STATE/NAME*.
# MAXSTART=1   maximize right after the window appears
# COMPANION=1  a second window on the workspace, so that tiled is half the
#              screen and maximize really changes the size
source "$(dirname "$0")/env.sh"
R=$1; N=$2; WDBG=${3:--all}
py() { uv run -q --with pillow python3 "$@"; }
hover() { py "$INV_DIR/hover.py" "$WLT_STATE/$N-$1" | sed "s/^/hover-$1: /"; }
if [ -n "$COMPANION" ]; then
  # foot, not weston-flower: with a weston toytoolkit window on the screen
  # each grim screenshot took 1.2 s, and hover times were rounded up to that
  FOOT=$(nix build --no-link --print-out-paths nixpkgs#foot)/bin/foot
  WD=$(ls "$WLT_RUNTIME" | grep -m1 '^wayland-[0-9]*$')
  env -u DISPLAY WAYLAND_DISPLAY="$WLT_RUNTIME/$WD" setsid "$FOOT" sleep infinity > /dev/null 2>&1 < /dev/null &
  echo $! > "$WLT_STATE/companion.pid"
  sleep 2
fi
"$INV_DIR/run.sh" "$R" "$WLT_STATE/$N.log" "$WDBG" &
echo $! > "$WLT_STATE/inventor.pid"
t0=$(date +%s)
for i in $(seq 150); do "$HC" hyprctl clients 2>/dev/null | grep -q 'title: Autodesk Inventor' && break; sleep 2; done
[ -n "$MAXSTART" ] && "$HC" hyprctl -q dispatch 'hl.dsp.window.fullscreen({ mode = "maximized", action = "toggle" })'
until py "$INV_DIR/probe.py" home "$WLT_STATE/poll.png"; do
  [ $(( $(date +%s) - t0 )) -gt 400 ] && { echo "home page not shown after 400 s"; break; }; sleep 2; done
echo "home shown after $(( $(date +%s) - t0 )) s"
th=$(date +%s)
for i in $(seq 20); do
  r=$(WAIT=3 hover first)
  case "$r" in *hover_on=none*) ;; *) break;; esac
done
echo "$r (first hover that worked: $(( $(date +%s) - th )) s after the home page, try $i)"
"$INV_DIR/steps.sh" "$N"
WAIT=10 hover after-steps
"$HC" hyprctl -q dispatch 'hl.dsp.window.close()'
for i in $(seq 90); do kill -0 "$(cat "$WLT_STATE/inventor.pid")" 2>/dev/null || break; sleep 1; done
kill -0 "$(cat "$WLT_STATE/inventor.pid")" 2>/dev/null && echo "inventor still running" || echo "inventor closed"
[ -n "$COMPANION" ] && kill "$(cat "$WLT_STATE/companion.pid")" 2>/dev/null
exit 0
