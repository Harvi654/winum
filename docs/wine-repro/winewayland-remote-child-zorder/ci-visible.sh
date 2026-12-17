#!/usr/bin/env bash
# Record the Win32 measurement and the owner-side GL events on headless Weston.
set -euo pipefail
wine_dir="$(realpath "${1:?trial runtime}")"
bundle="$(realpath "${2:?Windows measurement directory}")"
out="$(mkdir -p "${3:?output directory}" && realpath "$3")"
(cd "$bundle" && sha256sum -c SHA256SUMS)
file "$bundle"/visible-child-*.exe
export XDG_RUNTIME_DIR="$out/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
export WAYLAND_DISPLAY=remote-gl-test
export WINEPREFIX="$out/prefix"
export WINEDLLOVERRIDES='mscoree,mshtml='
export PATH="$wine_dir/bin:$PATH"
export WINEDEBUG=-all
unset DISPLAY
weston --backend=headless --renderer=pixman --socket="$WAYLAND_DISPLAY" --width=1280 --height=1024 >"$out/weston.log" 2>&1 &
compositor=$!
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
wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
wine reg add 'HKCU\Software\Wine\AppDefaults\order-helper.exe\X11 Driver' /v EmulateModeset /t REG_SZ /d y /f
wineserver -w
mkdir "$WINEPREFIX/drive_c/order"
cd "$WINEPREFIX/drive_c/order"
for arch in x86_64 i686; do
    cp "$bundle/visible-child-$arch.exe" visible-child.exe
    cp visible-child.exe order-helper.exe
    rc=0
    WINEDEBUG='-all,+pid,trace+wgl,err+wgl,warn+wgl,trace+d3dkmt,trace+loaddll' timeout -k 5 90 wine 'C:\order\visible-child.exe' --separate-helper "${@:4}" >"$out/$arch.out" 2>"$out/$arch.log" || rc=$?
    wineserver -k 2>/dev/null || true
    timeout 15 wineserver -w
    {
        tr -d '\r' <"$out/$arch.out" | grep -E '^(phase=|measurement=|producer_format=)' || true
        printf 'exit=%d\n' "$rc"
        grep -Eo 'color_format_from_pfd format type [0-9]+ bits [0-9/]+|[a-z_]+ glCheckFramebufferStatus returned 0x[0-9a-f]+' "$out/$arch.log" | sort | uniq -c || true
        for term in 'winewayland.drv' 'winex11.drv' 'Using experimental framebuffer OpenGL surface' 'Created external swapchain' 'Discarding hidden remote frame' 'glCheckFramebufferStatus returned'; do
            printf '%s count=%d\n' "$term" "$(grep -icF "$term" "$out/$arch.log" || true)"
        done
    } | tee "$out/$arch.summary"
done
