#!/usr/bin/env bash
# Original, AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail

session() {
    local variant=$1 log pid x y png frame
    export WINEPREFIX="$HUD_WORK/prefix-$variant" WINEARCH=win64
    export WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml='
    export WINEDEBUG=-all,+x11drv WINE_X11_SHAPE_ALPHA=1
    wine="$HUD_WORK/$variant/bin/wine"
    server="$HUD_WORK/$variant/bin/wineserver"
    trap '"$server" -k 2>/dev/null || true' EXIT
    xdpyinfo -queryExtensions >"$HUD_RESULTS/$variant-display.txt"
    grep -q XWAYLAND "$HUD_RESULTS/$variant-display.txt"
    "$HUD_WORK/$variant/bin/wineboot" -u >"$HUD_RESULTS/$variant-wineboot.log" 2>&1
    log="$HUD_RESULTS/$variant-shape.log"
    "$wine" "$HUD_WORK/repro.exe" --before-flush >"$log" 2>&1 &
    pid=$!
    for ((i=0; i<300; ++i)); do
        grep -q '^BEFORE_FLUSH ' "$log" && break
        kill -0 "$pid" || break
        sleep .1
    done
    read -r x y < <(sed -nE 's/^BEFORE_FLUSH x=([0-9]+) y=([0-9]+) paints=0.*/\1 \2/p' "$log")
    sleep 1
    png="$HUD_RESULTS/$variant-before.png"
    XAUTHORITY="$HUD_OUTER_XAUTHORITY" magick import -display "$HUD_OUTER_DISPLAY" -window root "$png"
    ! grep -q '^AFTER_FLUSH ' "$log" || exit 1
    grep -q 'shaped window under Xwayland, using an ARGB visual' "$log"
    for ((i=0; i<120; ++i)); do
        grep -q '^AFTER_FLUSH paints=[1-9]' "$log" && break
        kill -0 "$pid" || break
        sleep .1
    done
    grep -q '^AFTER_FLUSH paints=[1-9]' "$log"
    sleep 1
    XAUTHORITY="$HUD_OUTER_XAUTHORITY" magick import -display "$HUD_OUTER_DISPLAY" -window root "$HUD_RESULTS/$variant-after.png"
    wait "$pid"

    if [[ $variant == b ]]; then
        log="$HUD_RESULTS/b-upstream.log"
        WINEDEBUG=-all "$wine" "$HUD_WORK/test-blackscreen.exe" 4000 1500 >"$log" 2>&1 &
        pid=$!
        xdotool search --sync --onlyvisible --name '^Test Window$' >"$HUD_WORK/ordinary-window"
        XAUTHORITY="$HUD_OUTER_XAUTHORITY" ffmpeg -hide_banner -loglevel error -f x11grab -framerate 60 -video_size 16x16 \
            -i "${HUD_OUTER_DISPLAY}+500,380" -t 7 -pix_fmt rgb24 -f rawvideo \
            "$HUD_RESULTS/b-ordinary.rgb"
        XAUTHORITY="$HUD_OUTER_XAUTHORITY" magick import -display "$HUD_OUTER_DISPLAY" -window root "$HUD_RESULTS/b-ordinary.png"
        xdotool key --window "$(head -n1 "$HUD_WORK/ordinary-window")" Escape
        wait "$pid"
        grep -q 'Start creating OpenGL surface' "$log"
        grep -q 'UpdateWindow(' "$log"
        ! grep -qi 'OpenGL initialization failed' "$log" || exit 1
    fi

    {
        for frame in before after; do
            magick "$HUD_RESULTS/$variant-$frame.png" -format \
                "$frame control=%[pixel:p{$((x-16)),$((y+100))}] covered=%[pixel:p{$((x+40)),$((y+40))}] corner=%[pixel:p{$((x+120)),$((y+120))}]\n" info:
        done
    } >"$HUD_RESULTS/$variant-pixels.txt"
    touch "$HUD_RESULTS/$variant-complete"
}

if [[ ${1:-} == --session ]]; then
    session "$2"
    exit
fi

repro_dir=$(dirname "$(realpath "$0")")
export HUD_RESULTS="$PWD/hud-results"
mkdir -p "$HUD_RESULTS"
export HUD_WORK
HUD_WORK=$(mktemp -d)
trap 'rm -rf -- "$HUD_WORK"' EXIT

for variant in baseline b; do
    (
        cd "runtimes/$variant"
        sha256sum -c winum-11.23-1-x86_64.tar.xz.sha256
        mkdir "$HUD_WORK/$variant"
        tar -xJf winum-11.23-1-x86_64.tar.xz --strip-components=1 -C "$HUD_WORK/$variant"
        cp "$HUD_WORK/$variant/BUILDINFO" "$HUD_RESULTS/$variant-buildinfo.txt"
    )
done
x86_64-w64-mingw32-gcc -Wall -Wextra -Werror -municode \
    "$repro_dir/repro.c" -o "$HUD_WORK/repro.exe" -lgdi32
curl -fsSL --retry 3 'https://gitlab.winehq.org/-/project/5/uploads/72daa3e5f9862e4aeb532776d6d3e811/test_blackscreen.tar.bz2' \
    -o "$HUD_WORK/test_blackscreen.tar.bz2"
(
    cd "$HUD_WORK"
    echo '0fbf65849a6a10b99d2c0920525b68bc56cb0943d6c19cb9cfc896a6ca1ee703  test_blackscreen.tar.bz2' | sha256sum -c
    tar -xjOf test_blackscreen.tar.bz2 test_blackscreen/main.c >test-blackscreen.c
    x86_64-w64-mingw32-gcc test-blackscreen.c -o test-blackscreen.exe -lgdi32 -lopengl32
)

export LIBGL_ALWAYS_SOFTWARE=1
export HUD_OUTER_DISPLAY=:99
export XDG_RUNTIME_DIR="$HUD_WORK/xdg"
mkdir -m 700 "$XDG_RUNTIME_DIR"
# Arch's KWin executable requests CAP_SYS_NICE, outside Docker's bounding set.
# Nested software rendering does not need that capability.
install -m 755 "$(command -v kwin_wayland)" "$HUD_WORK/kwin_wayland"
"$HUD_WORK/kwin_wayland" --version >"$HUD_RESULTS/kwin-version.txt"
export HUD_SCRIPT="$repro_dir/run-hud-ci.sh"
for variant in baseline b; do
    export HUD_VARIANT="$variant"
    cat >"$HUD_WORK/session" <<'SESSION'
#!/bin/bash
exec bash "$HUD_SCRIPT" --session "$HUD_VARIANT"
SESSION
    chmod +x "$HUD_WORK/session"
    timeout 150 xvfb-run -n 99 -s '-screen 0 1024x768x24' dbus-run-session -- bash -c '
        export HUD_OUTER_XAUTHORITY="$XAUTHORITY"
        export QT_FORCE_STDERR_LOGGING=1
        openbox --sm-disable >"$HUD_RESULTS/$HUD_VARIANT-openbox.log" 2>&1 &
        openbox_pid=$!
        for ((i=0; i<100; ++i)); do
            xprop -root _NET_SUPPORTED | grep -q _NET_WM_STATE_FULLSCREEN && break
            kill -0 "$openbox_pid" || exit 1
            sleep .1
        done
        xprop -root _NET_SUPPORTED | grep -q _NET_WM_STATE_FULLSCREEN || exit 1
        # KWin 6.8 requires DRI3 on its nested X11 backend. Feed its Wayland
        # backend a shm-capable compositor instead; Xvfb captures the output.
        weston --backend=x11 --renderer=pixman --shell=kiosk --no-config \
            --width=1024 --height=768 --fullscreen --socket=hud-outer \
            >"$HUD_RESULTS/$HUD_VARIANT-weston.log" 2>&1 &
        weston_pid=$!
        trap "kill $weston_pid $openbox_pid 2>/dev/null || true; wait $weston_pid $openbox_pid 2>/dev/null || true" EXIT
        for ((i=0; i<100; ++i)); do
            [[ -S "$XDG_RUNTIME_DIR/hud-outer" ]] && break
            sleep .1
        done
        [[ -S "$XDG_RUNTIME_DIR/hud-outer" ]] || exit 1
        echo "Weston socket is listening; launching nested KWin."
        "$HUD_WORK/kwin_wayland" --xwayland --wayland-display hud-outer --fullscreen \
            --width 1024 --height 768 --exit-with-session "$HUD_WORK/session"
        ' >"$HUD_RESULTS/$variant-kwin.log" 2>&1 || true
    if [[ ! -f "$HUD_RESULTS/$variant-complete" ]]; then
        for suffix in openbox weston kwin wineboot shape upstream; do
            log="$HUD_RESULTS/$variant-$suffix.log"
            [[ ! -f "$log" ]] || tail -20 "$log"
        done
        exit 1
    fi
    cat "$HUD_RESULTS/$variant-pixels.txt"
done
python3 "$repro_dir/check-hud-ci.py" "$HUD_RESULTS" | tee "$HUD_RESULTS/summary.txt"
