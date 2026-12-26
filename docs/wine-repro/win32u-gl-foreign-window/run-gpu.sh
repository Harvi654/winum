#!/usr/bin/env bash
# What the size check costs on a real graphics card. AI-assisted (Claude), LGPL-2.1-or-later.
#
#   run-gpu.sh WORK_DIRECTORY PACKAGE_DIRECTORY BUILD...
#
# BUILD is a build that l4.sh has downloaded, such as pr14-core-6. PACKAGE_DIRECTORY has batch64.exe of the Windows package.
# Each build gets a new, empty prefix, which is removed afterwards. About half a minute for each build.
set -euo pipefail
[[ $# -ge 3 ]] || { sed -n '2,8p' "$0" | sed 's/^# \{0,1\}//'; exit 2; }
root=$(realpath "$1") program=$(realpath "$2")/batch64.exe
shift 2
die() { echo "STOP: $*" >&2; exit 1; }
[[ -f $program ]] || die "no $program."
[[ -n ${WAYLAND_DISPLAY:-} ]] || die "this is not a Wayland session."
if pgrep -x wineserver >/dev/null; then die "a Wine program is running. Close Inventor and other Wine programs first."; fi
work=$(mktemp -d "$root/gpu.XXXXXX")
stop() { [[ -z ${WINEPREFIX:-} ]] || "$wine/wineserver" -k 2>/dev/null || true; rm -rf "$work"; }
trap stop EXIT
while read -r variable; do unset "$variable"; done < <(compgen -e | grep -E '^(WINE|DXVK_|VKD3D_)' || true)
for build in "$@"; do
    wine="$root/l4-builds/$build/winum-11.23-2-x86_64/bin"
    [[ -x $wine/wine ]] || die "no build $build. Run l4.sh with it first."
    export WINEPREFIX="$work/$build" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml='
    "$wine/wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f >/dev/null 2>&1 || die "no prefix."
    echo "== $build"
    rc=0
    timeout 90 "$wine/wine" "$program" 32 2>/dev/null || rc=$?
    echo "exit=$rc"
    "$wine/wineserver" -k || true
    "$wine/wineserver" -w || true
done
