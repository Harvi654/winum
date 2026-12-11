#!/usr/bin/env bash
# Xvfb hosts Weston's nested display so the probes can read actual composited pixels.
set -euo pipefail
diag="$(dirname "$(realpath "$0")")"
trial="$(realpath "$1")"
probes="$(realpath "$2")"
out="$(mkdir -p "$3" && realpath "$3")"
export XDG_RUNTIME_DIR="$out/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
export WAYLAND_DISPLAY=remote-order-desktop
weston --backend=x11 --renderer=pixman --shell=kiosk-shell.so --width=1024 --height=768 --socket="$WAYLAND_DISPLAY" >"$out/weston.log" 2>&1 &
compositor=$!
export PATH="$trial/bin:$PATH"
export WINEPREFIX="$out/prefix"
export WINEDLLOVERRIDES='mscoree,mshtml='
export WINEDEBUG=-all
cleanup() {
    wineserver -k 2>/dev/null || true
    kill "$compositor" 2>/dev/null || true
    wait "$compositor" || true
}
trap cleanup EXIT
for n in {1..100}; do
    [[ -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY" ]] && break
    sleep 0.1
done
test -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY"
# Weston sets WM_CLASS and _NET_WM_NAME. There is no EWMH window manager on Xvfb.
window="$(timeout 10 xdotool search --sync --onlyvisible --classname '^weston-1$' | head -1)" || {
    xwininfo -root -tree
    tail -25 "$out/weston.log"
    exit 1
}
xdotool windowfocus "$window"
env -u DISPLAY wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
wineserver -w
mkdir "$WINEPREFIX/drive_c/order"
(cd "$probes" && sha256sum -c SHA256SUMS)
cp "$probes"/present-{drag,stack}-vk-x86_64.exe "$WINEPREFIX/drive_c/order/"
python3 -u "$diag/desktop-controls.py" "$out" | tee "$out/controls.txt"
