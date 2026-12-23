#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
repo=Harvi654/winum
name=winum-11.23-2-x86_64
root=$(realpath "${1:?usage: run.sh WORK_DIRECTORY [--download-only]}")
[[ -d $root && $# -le 2 && ( $# == 1 || $2 == --download-only ) ]] || exit 2
here=$(dirname "$(realpath "$0")")
umask 077
trial=$(mktemp -d "$root/k1.XXXXXX")
cd "$trial"
echo "trial=$trial"
gh api "repos/$repo/actions/artifacts/17667070861/zip" > measure.zip
echo 'd3320954f3df74748c2f57910e2580215b59a2dc78eace1226a5b80923341c43  measure.zip' | sha256sum -c -
python3 -m zipfile -e measure.zip bundle
(cd bundle && sha256sum -c SHA256SUMS)
echo "windows=$trial/measure.zip"
if [[ ${2:-} == --download-only ]]; then exit 0; fi
: "${WAYLAND_DISPLAY:?Start this test in a Wayland session}"
archive="$name.tar.xz"
if [[ -f $root/$archive ]]; then
    archive="$root/$archive"
else
    gh release download winum-11.23-2 -R "$repo" -p "$archive"
fi
printf '%s  %s\n' 21a7a57e5cce86ad3bf727d64e23e2be292952c7a39c4bd641eb5eb60d0a6262 "$archive" | sha256sum -c -
tar -xf "$archive"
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
for arch in x86_64 i686; do
    cp "$trial/bundle/k1-$arch.exe" k1.exe
    cp k1.exe order-helper.exe
    echo "$arch: watch K1 local then K1 remote. Keep both windows unobscured."
    log="$trial/$arch.log"
    rc=0
    MESA_DEBUG=1 WAYLAND_DEBUG=client WINEDEBUG='-all,+pid,trace+loaddll,trace+wgl,warn+wgl,err+wgl,err+waylanddrv,trace+d3dkmt,warn+d3dkmt,err+d3dkmt,trace+waylanddrv,trace+win' \
        timeout -k 5 90 "$WINELOADER" 'C:\k1.exe' --separate-helper > "$trial/$arch.out" 2>"$log" || rc=$?
    cleanup
    timeout 15 "$WINESERVER" -w
    {
        echo "arch=$arch exit=$rc"
        tr -d '\r' < "$trial/$arch.out" | grep -E '^(case=|measurement=|diagnostic=)' || true
        for pattern in winewayland.drv winex11.drv 'Created external swapchain' 'place_above('; do
            printf '%s count=%s\n' "$pattern" "$(grep -icF "$pattern" "$log" || true)"
        done
    } | tee -a "$trial/summary.txt"
    if ((rc)) || ! grep -qiF winewayland.drv "$log" || grep -qiF winex11.drv "$log" ||
       ! grep -qF 'Created external swapchain' "$log"; then
        echo 'Remote Wayland measurement incomplete.' >&2
        failed=1
    fi
done
python3 -B "$here/trace.py" "$trial" | tee -a "$trial/summary.txt"
echo "summary=$trial/summary.txt"
exit "$failed"
