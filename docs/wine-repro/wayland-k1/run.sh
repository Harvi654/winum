#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
repo=Harvi654/winum
name=winum-11.23-2-x86_64
root=$(realpath "${1:?usage: run.sh WORK_DIRECTORY [--download-only|--rgb10]}")
[[ -d $root && $# -le 2 && ( $# == 1 || $2 == --download-only || $2 == --rgb10 ) ]] || exit 2
here=$(dirname "$(realpath "$0")")
umask 077
trial=$(mktemp -d "$root/k1.XXXXXX")
cd "$trial"
echo "trial=$trial"
gh api "repos/$repo/actions/artifacts/17665918978/zip" > measure.zip
echo '3165b51740058d1e47531198311086d65c23544c3086441c32222574d8b410b6  measure.zip' | sha256sum -c -
python3 -m zipfile -e measure.zip bundle
(cd bundle && sha256sum -c SHA256SUMS)
echo "windows=$trial/measure.zip"
if [[ ${2:-} == --download-only ]]; then exit 0; fi
: "${WAYLAND_DISPLAY:?Start this test in a Wayland session}"
archive="$name.tar.xz"
if [[ ${2:-} == --rgb10 ]]; then
    gh api "repos/$repo/actions/artifacts/17669859079/zip" > runtime.zip
    echo 'c962fe975249ff0ef26372391fccbbae1d2a139a6d944ab3b5a40c9d2bcb7f5f  runtime.zip' | sha256sum -c -
    python3 -m zipfile -e runtime.zip .
    sha256sum -c "$archive.sha256"
    tar -xf "$archive"
    grep -Fx 'trial-base:  b70da6799a6f115b0f900c2ad6c8a446880e4e9a' "$name/BUILDINFO"
    grep -Fx 'bce5c1d726400bd0  win32u-rgb10-framebuffer.patch' "$name/BUILDINFO"
    grep -Ex 'commit: +2f0c58e[0-9a-f]*' "$name/BUILDINFO"
    echo 'runtime=rgb10 run=51345097442' | tee "$trial/summary.txt"
else
    if [[ -f $root/$archive ]]; then
        archive="$root/$archive"
    else
        gh release download winum-11.23-2 -R "$repo" -p "$archive"
    fi
    printf '%s  %s\n' 21a7a57e5cce86ad3bf727d64e23e2be292952c7a39c4bd641eb5eb60d0a6262 "$archive" | sha256sum -c -
    tar -xf "$archive"
    echo 'runtime=release version=11.23-2' | tee "$trial/summary.txt"
fi
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH WAYLAND_DEBUG
export PATH="$trial/$name/bin:$PATH"
export WINELOADER="$trial/$name/bin/wine" WINESERVER="$trial/$name/bin/wineserver"
export WINEPREFIX="$trial/prefix" WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml=' WINEDEBUG=-all
test -x "$WINELOADER" && test -x "$WINESERVER" || exit 1
cleanup() {
    "$WINESERVER" -k 2>/dev/null || true
    timeout 15 "$WINESERVER" -w || true
}
trap cleanup EXIT
"$WINELOADER" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
"$WINELOADER" reg add 'HKCU\Software\Wine\AppDefaults\order-helper.exe\X11 Driver' /v EmulateModeset /t REG_SZ /d y /f
timeout 30 "$WINESERVER" -w
cd "$WINEPREFIX/drive_c"
failed=0
run_case() {
    local arch=$1 mode=$2 option=$3 rc=0 log="$trial/$2/$1.log"
    cp "$trial/bundle/k1-$arch.exe" k1.exe
    cp k1.exe order-helper.exe
    echo "arch=$arch mode=$mode. Keep the scene unobscured."
    MESA_DEBUG=1 WAYLAND_DEBUG=client WINEDEBUG='-all,+pid,trace+loaddll,trace+wgl,fixme+wgl,warn+wgl,err+wgl,err+waylanddrv,trace+d3dkmt,warn+d3dkmt,err+d3dkmt,trace+waylanddrv,trace+win' \
        timeout -k 5 90 "$WINELOADER" 'C:\k1.exe' "$option" > "$trial/$mode/$arch.out" 2>"$log" || rc=$?
    cleanup
    timeout 15 "$WINESERVER" -w
    {
        echo "arch=$arch mode=$mode exit=$rc"
        tr -d '\r' < "$trial/$mode/$arch.out" | grep -E '^(case=|measurement=|diagnostic=)' || true
        for pattern in winewayland.drv winex11.drv 'Created external swapchain' 'place_above('; do
            printf '%s count=%s\n' "$pattern" "$(grep -icF "$pattern" "$log" || true)"
        done
    } | tee -a "$trial/summary.txt"
    if ((rc)) || ! grep -qiF winewayland.drv "$log" || grep -qiF winex11.drv "$log" ||
       ! grep -qF 'Created external swapchain' "$log"; then
        echo 'Remote Wayland measurement incomplete.' >&2
        failed=1
    fi
}
for mode in original alpha8; do
    mkdir "$trial/$mode"
    option=--separate-helper
    if [[ $mode == alpha8 ]]; then option=--alpha-helper; fi
    for arch in x86_64 i686; do
        run_case "$arch" "$mode" "$option"
    done
    echo "trace=$mode" | tee -a "$trial/summary.txt"
    python3 -B "$here/trace.py" "$trial/$mode" | tee -a "$trial/summary.txt"
done
echo "summary=$trial/summary.txt"
exit "$failed"
