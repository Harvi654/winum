#!/usr/bin/env bash
# run-ci.sh COMPOSITOR WINE_DIRECTORY
# release-lost and drag-release in a compositor that runs in an X server without a screen. For test-lost-release.yml, in a container.
# In KWin 6 there is no result yet, see the README. The result of a case is printed and doesn't fail the run, a measurement that isn't complete does. AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -uo pipefail
compositor=$1 wine=$2
here="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
work="$(mktemp -d)"; mkdir -p "$work"/{run,config,home}; chmod 700 "$work/run"
x86_64-w64-mingw32-gcc -O2 -Wall -o "$work/release-lost.exe" "$here/release-lost.c" -lgdi32 || exit 2
x86_64-w64-mingw32-gcc -O2 -Wall -o "$work/splitter.exe" "$here/../winewayland-splitter/splitter.c" -lgdi32 || exit 2
x86_64-w64-mingw32-gcc -O2 -Wall -o "$work/drag-release.exe" "$here/../winewayland-drag-release/drag-release.c" -lgdi32 || exit 2
export HOME="$work/home" XDG_CONFIG_HOME="$work/config" XDG_RUNTIME_DIR="$work/run" LIBGL_ALWAYS_SOFTWARE=1 KWIN_COMPOSE=Q DISPLAY=:77
Xvfb :77 -screen 0 1280x800x24 > /dev/null 2>&1 &
sleep 2
# KWin 6 ends by itself in some of these ways here: in the X server with OpenGL, there without it, in a sway that fills the X server
kwin()
{
    local way=$1 options=(--x11-display :77)
    export KWIN_COMPOSE=O2 QT_FORCE_STDERR_LOGGING=1 QT_LOGGING_RULES='kwin*.debug=true;kwin_effect*=false'
    [[ $way == x11-gl ]] || KWIN_COMPOSE=Q
    if [[ $way == in-sway ]]; then
        printf 'output * mode 1280x800 position 0 0\ndefault_border none\n' > "$work/outer"
        mkdir -p "$work/outer-run"; chmod 700 "$work/outer-run"
        XDG_RUNTIME_DIR="$work/outer-run" WLR_BACKENDS=x11 WLR_RENDERER=pixman sway -c "$work/outer" > "$work/outer-log" 2>&1 &
        sleep 4
        options=(--wayland-display "$(find "$work/outer-run" -type s -name 'wayland-*' | head -1)")
    fi
    dbus-run-session -- kwin_wayland "${options[@]}" --width 1280 --height 800 --no-lockscreen --no-global-shortcuts --socket wayland-test
    echo "ended with $?"
}
if [[ $compositor == kwin ]]; then
    kwin_wayland --version
    for way in x11-gl x11-painter in-sway; do
        kwin $way > "$work/compositor" 2>&1 &
        sleep 12
        if ! grep -q '^ended with' "$work/compositor"; then echo "KWin runs: $way"; break; fi
        echo "KWin doesn't run: $way"; tail -15 "$work/compositor" | cut -c1-200
        find "$work/run" -maxdepth 1 -name 'wayland-test*' -delete
    done
fi
case $compositor in
kwin) ;;
weston) weston --version; weston --backend=x11 --width=1280 --height=800 --socket=wayland-test --idle-time=0 ;;
labwc) labwc --version; WLR_BACKENDS=x11 WLR_RENDERER=pixman labwc ;;
sway) sway --version; printf 'output * mode 1280x800 position 0 0\ndefault_border none\nfor_window [app_id=".*"] floating enable\n' > "$work/sway"
    WLR_BACKENDS=x11 WLR_RENDERER=pixman sway -c "$work/sway" ;;
esac >> "$work/compositor" 2>&1 &
socket=
for _ in $(seq 60); do
    socket="$(find "$work/run" -maxdepth 1 -type s -name 'wayland-*' -printf '%f\n' | head -1)"
    [[ -n $socket ]] && break
    sleep .5
done
head -1 "$work/compositor"
[[ -n $socket ]] || { echo 'INVALID the compositor has no socket'; tail -30 "$work/compositor"; exit 2; }
sleep 2
export WINEPREFIX="$work/prefix" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml=' WAYLAND_DISPLAY="$socket" PATH="$wine/bin:$PATH"
env -u DISPLAY wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f > /dev/null 2>&1
wineserver -w
bad=0
for cases in '0 6' '7 12'; do
    timeout 100 python3 "$here/release-lost.py" "$work/log" wine "$work/release-lost.exe" $cases | tr -d '\r'
    (( PIPESTATUS[0] < 2 )) || bad=1
done
if (( bad )); then
    echo '--- why not'
    # A Wine that runs already may have started without the driver
    wineserver -k; wineserver -w
    ps -eo stat,args | grep -E 'kwin|labwc|sway|weston' | grep -v grep | cut -c1-120
    ls -l "$work/run"
    timeout 10 wayland-info 2>&1 | grep -E '^interface|rror|ailed' | cut -c1-90 | head -70
    env -u DISPLAY WAYLAND_DEBUG=1 WINEDEBUG=err+all,+waylanddrv timeout 20 wine "$work/release-lost.exe" 0 0 < /dev/null 2>&1 | grep -avi 'wl_shm\|wl_registry@[0-9]*.global\|output' | cut -c1-160 | head -60
    tail -25 "$work/compositor"
fi
timeout 60 python3 "$here/../winewayland-splitter/splitter.py" env WAYLAND_DEBUG=1 wine "$work/splitter.exe" 2> "$work/splitter-log" | tr -d '\r'
echo '--- what the compositor sent for the borders'
grep -aoE 'wl_pointer[@#][0-9]+\.(enter|leave|button)\([^)]*\)' "$work/splitter-log" | sed 's/wl_pointer[@#][0-9]*.//' | tail -20
timeout 60 python3 "$here/../winewayland-window-edges/edge-drag.py" env WAYLAND_DEBUG=1 wine "$work/drag-release.exe" other 2> "$work/drag-log" | tr -d '\r'
echo '--- what the compositor sent for the drags'
grep -aoE 'wl_pointer[@#][0-9]+\.(enter|leave|button)\([^)]*\)|xdg_toplevel[@#][0-9]+\.(resize|move)\([^)]*\)' "$work/drag-log" | cut -d, -f1,4 | head -60
wineserver -k
exit $bad
