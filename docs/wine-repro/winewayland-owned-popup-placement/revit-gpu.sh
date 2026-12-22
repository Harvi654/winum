#!/usr/bin/env bash
# Temporary 64-bit Revit probe. AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
cd "${CLIP_WORK:?Set CLIP_WORK}"
WINEPREFIX=$(realpath -e "${1:?Pass the Revit 2027 prefix}")
export WINEPREFIX
app="$WINEPREFIX/drive_c/Program Files/Autodesk/Revit 2027"
launcher="$HOME/inventor-on-linux/scripts/launch.sh"
[[ -f $app/Revit.exe && -f $WINEPREFIX/system.reg && -f $launcher ]] ||
    { echo "Check the prefix, Revit.exe and launcher path." >&2; exit 1; }
: "${WAYLAND_DISPLAY:?Use a Wayland terminal}"
exec 9>"$WINEPREFIX/.winum-revit-test.lock"
flock -n 9 || { echo "Revit test already running"; exit 1; }
source "$here/runtime.sh"
run_dir=$(mktemp -d "$PWD/revit.XXXXXX")
echo "logs=$run_dir"
popup_runtime rect "$run_dir"
bin="$run_dir/winum-11.23-2-x86_64/bin"
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH
export PATH="$bin:$PATH" WINELOADER="$bin/wine" WINESERVER="$bin/wineserver"
export INV_PREFIX="$WINEPREFIX" INV_LOGDIR="$run_dir" INV_WINE=system
export INV_PRODUCT=revit INV_APP=revit INV_YEAR=2027 INV_EXPERIMENTAL_PRODUCTS=1
export WINUM_WORK_RECT=0,0,1920,1040 WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl
export WINEDEBUG='-all,err+all,revit.exe:trace+loaddll'
export DXVK_LOG_PATH="$run_dir" DXVK_LOG_LEVEL=info DXVK_HUD=devinfo,fps
export VKD3D_DEBUG=info VKD3D_LOG_FILE="$run_dir/vkd3d.log"
export WINEDLLOVERRIDES='dxgi,d3d11,d3d10core,d3d12,d3d12core=n,b;d3dcompiler_47,concrt140=n,b'
idle() { timeout 10s "$WINESERVER" -w; }
idle || { echo "Close all programs in the Revit prefix first."; exit 1; }

dx=dxvk-2.7.1
vk=vkd3d-proton-3.0.1-winum-1
unpack() {
    local file=${1##*/} src
    src="$HOME/inventor-on-linux/downloads/$file"
    if [[ ! -f $src ]] || ! echo "$2  $src" | sha256sum -c --quiet -; then
        src="$run_dir/$file"
        curl -fsSL --retry 2 -o "$src" "$1"
    fi
    echo "$2  $src" | sha256sum -c -
    tar -xf "$src" -C "$run_dir" --wildcards '*/x64/*.dll'
}
dlls=(dxgi.dll d3d11.dll d3d10core.dll d3d12.dll d3d12core.dll)
stage="$app/.winum-gpu-trial"
key='HKCU\Software\Wine\Drivers'
reg_graphics() { LC_ALL=C WINEDEBUG=-all "$WINELOADER" reg "$@" ; }
graphics_value() {
    local out
    out=$(reg_graphics query "$key" /v Graphics 2>/dev/null) || return 1
    awk '$1=="Graphics" && $2=="REG_SZ" && NF==3 {sub(/\r$/, "", $3); print $3}' <<<"$out"
}
cleanup() {
    idle || { echo "Prefix busy. Close Revit and rerun with --restore."; return 1; }
    for dll in "${dlls[@]}"; do
        if [[ -f $stage/$dll && $stage/$dll -ef $app/$dll ]]; then
            unlink "$app/$dll" || return 1
        fi
        if [[ -f $stage/$dll ]]; then unlink "$stage/$dll" || return 1; fi
    done
    unlink "$stage/.owned" || return 1
    rmdir "$stage" || return 1
    echo "temporary_dlls=removed"
}
if [[ ${2:-} == --restore ]]; then
    [[ -d $stage && ! -L $stage && -f $stage/.owned ]] || { echo "No pending trial."; exit 1; }
    cleanup
    exit
fi
if [[ ${2:-} == --builtin ]]; then
    [[ ! -e $stage ]] || { echo "Run --restore first"; exit 1; }
    export WINEDLLOVERRIDES='dxgi,d3d11,d3d10core,d3d12,d3d12core=b;d3dcompiler_47,concrt140=n,b'
    echo "graphics=wine_builtin"
elif [[ $# == 1 ]]; then
    unpack "https://github.com/doitsujin/dxvk/releases/download/v2.7.1/$dx.tar.gz" d85ce7c79f57ecd765aaa1b9e7007cb875e6fde9f6d331df799bce73d513ce87
    unpack "https://github.com/Harvi654/winum/releases/download/$vk/$vk.tar.zst" 7d20a226388830a268943c6d0845e0e51f0569fd540df0e2f0153e31a838c8b7

else
    echo "Use a prefix and optionally --builtin or --restore"
    exit 2
fi
idle || exit 1
[[ ! -e $stage ]] || { echo "Check for an interrupted trial. Use --restore."; exit 1; }
if original=$(graphics_value); then
    echo "Graphics_before=$original"
else
    echo "Graphics_before=missing_or_unreadable"
fi
if [[ ${original:-} != wayland ]]; then
    reg_graphics add "$key" /v Graphics /t REG_SZ /d wayland /f
fi
[[ $(graphics_value) == wayland ]] || { echo "Wayland setting failed"; exit 1; }
echo "Graphics_persistent=wayland"
idle || exit 1
if [[ $# == 1 ]]; then
    mkdir "$stage"
    touch "$stage/.owned"
    trap cleanup EXIT
    for dll in "${dlls[@]}"; do
        pkg=$dx
        if [[ $dll == d3d12* ]]; then pkg=$vk; fi
        ref="$run_dir/$pkg/x64/$dll"
        test -s "$ref"
        existing=$(find "$app" -maxdepth 1 -iname "$dll" -print -quit)
        if [[ -n $existing ]]; then
            cmp -s "$ref" "$existing" || { echo "Different app-local $dll. Stopping."; exit 1; }
            echo "$dll=matched_app"
        elif cmp -s "$ref" "$WINEPREFIX/drive_c/windows/system32/$dll"; then
            echo "$dll=matched_system32"
        else
            cp "$ref" "$stage/$dll"
            ln -T "$stage/$dll" "$app/$dll"
            echo "$dll=temporary_app"
        fi
    done
fi
rc=0
bash "$launcher" >"$run_dir/launcher.txt" 2>&1 || rc=$?
echo "launcher_exit=$rc"
python3 -B "$here/revit-summary.py" "$run_dir"
exit "$rc"
