#!/usr/bin/env bash
# Run in Bash on the maintainer's KDE Wayland desktop.
set -euo pipefail
diag="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
: "${GL_WORK:?Set GL_WORK to the trial download directory}"
: "${GL_TRIAL:=$HOME/winum-remote-gl-debug}"
run=48585142143
name=winum-11.23-1-x86_64
repo=Harvi654/winum
if [[ ${1:-} == prepare ]]; then
    echo "Waiting for diagnostic build $run and its three artifacts."
    gh run watch "$run" -R "$repo" --interval 45 --exit-status >"$GL_WORK/build-status.txt"
    for artifact in remote-gl-wine remote-gl-upstream-tests remote-gl-windows; do
        gh run download "$run" -R "$repo" -n "$artifact" -D "$GL_WORK/$artifact"
    done
    (cd "$GL_WORK/remote-gl-wine" && sha256sum -c "$name.tar.xz.sha256")
    for artifact in remote-gl-upstream-tests remote-gl-windows; do
        (cd "$GL_WORK/$artifact" && sha256sum -c SHA256SUMS)
    done
    mkdir -p "$GL_TRIAL"
    tar -xf "$GL_WORK/remote-gl-wine/$name.tar.xz" -C "$GL_TRIAL"
    info="$GL_TRIAL/$name/BUILDINFO"
    grep -F '4d41218' "$info"
    grep -F 'winewayland-client-subsurface-zorder.patch' "$info"
    grep -F 'win32u-remote-gl-trace.patch' "$info"
    exit
fi
: "${WAYLAND_DISPLAY:?Start this from the KDE Wayland session}"
unset DISPLAY
export PATH="$GL_TRIAL/$name/bin:$PATH"
export WINELOADER="$GL_TRIAL/$name/bin/wine"
export WINESERVER="$GL_TRIAL/$name/bin/wineserver"
export WINEDEBUG='-all,+pid,trace+wgl,err+wgl,trace+d3dkmt,trace+loaddll'
reg() { WINEDEBUG=-all "$WINELOADER" reg "$@"; }

case ${1:-} in
tests)
    out="$(mktemp -d "$GL_WORK/tests.XXXXXX")"
    export WINEPREFIX="$out/prefix"
    reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
    reg add 'HKCU\Software\Wine\X11 Driver' /v EmulateModeset /t REG_SZ /d y /f
    "$WINESERVER" -w
    cd "$WINEPREFIX/drive_c"
    cp "$GL_WORK/remote-gl-upstream-tests/opengl32_test-x86_64.exe" opengl32_test.exe
    cp "$GL_WORK/remote-gl-windows/visible-child-x86_64.exe" visible-child.exe
    # The upstream opengl unit creates its helpers itself with a Windows path.
    rc=0
    WINETEST_INTERACTIVE=1 WINETEST_DEBUG=1 "$WINELOADER" 'C:\opengl32_test.exe' opengl >"$out/upstream.log" 2>&1 || rc=$?
    echo "upstream_exit=$rc"
    python3 "$diag/summary.py" "$out/upstream.log"
    rc=0
    "$WINELOADER" 'C:\visible-child.exe' >"$out/visible.log" 2>&1 || rc=$?
    echo "visible_exit=$rc"
    python3 "$diag/summary.py" "$out/visible.log"
    ;;
acad)
    export INV_WINE=system
    export INV_PRODUCT=autocad
    export INV_APP=autocad
    export INV_PREFIX=/mnt/nvme/acad-wl
    export WINEPREFIX="$INV_PREFIX"
    export INV_LOGDIR="$(mktemp -d "$GL_WORK/acad.XXXXXX")"
    export INV_EXPERIMENTAL_PRODUCTS=1
    export WINEDLLOVERRIDES='concrt140=native,builtin'
    export WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl
    key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
    test -d "$WINEPREFIX/drive_c"
    "$WINESERVER" -w
    # This prefix can already have an app-specific setting from the reference run.
    if value="$(reg query "$key" /v EmulateModeset 2>/dev/null)"; then
        prior="$(sed -nE 's/^[[:space:]]*EmulateModeset[[:space:]]+REG_SZ[[:space:]]+(.*)$/\1/p' <<<"${value//$'\r'/}")"
        if ! grep -Eq 'EmulateModeset[[:space:]]+REG_SZ([[:space:]]|$)' <<<"$value"; then
            echo "Existing EmulateModeset uses a different registry type. Keeping it intact." >&2
            exit 1
        fi
        if [[ $prior != y ]]; then
            reg add "$key" /v EmulateModeset /t REG_SZ /d y /f
            trap 'reg add "$key" /v EmulateModeset /t REG_SZ /d "$prior" /f >/dev/null' EXIT
        fi
    else
        reg add "$key" /v EmulateModeset /t REG_SZ /d y /f
        trap 'reg delete "$key" /v EmulateModeset /f >/dev/null' EXIT
    fi
    cd "$WINEPREFIX/drive_c"
    rc=0
    bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 || rc=$?
    echo "launcher_exit=$rc"
    shopt -s nullglob
    logs=("$INV_LOGDIR"/autocad-*.log)
    if (( ! ${#logs[@]} )); then
        echo "No AutoCAD log. Check $INV_LOGDIR/launcher.txt locally." >&2
        exit 1
    fi
    python3 "$diag/summary.py" "${logs[@]}"
    ;;
*) echo "Usage: bash trial.sh prepare|tests|acad" >&2; exit 2 ;;
esac
