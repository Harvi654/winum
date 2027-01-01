#!/usr/bin/env bash
# run-desktop.sh WORK_DIRECTORY BUILD [window-states.exe]
# Runs window-states in the Wayland session that you are in, with a build that l4.sh has already fetched. 30 seconds. Windows come and go by
# themselves; don't touch the mouse. Uses a new empty prefix and removes it. The resolution of the screen stays. Without the third argument the
# program is taken from the run of "Build Windows measurement package" below. AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -euo pipefail
run=53192233604 revision=9589290fc2f6a3401bc43cd5cf5658fcc7208f1f
die() { echo "STOP: $*" >&2; exit 1; }
[[ $# == 2 || $# == 3 ]] || die "run-desktop.sh WORK_DIRECTORY BUILD [window-states.exe]"
here=$(dirname "$(realpath "$0")")
root=$(realpath "$1")
bin="$root/l4-builds/$2/winum-11.23-2-x86_64/bin"
[[ -x $bin/wine ]] || die "no build $2 here. Run l4.sh with it once."
[[ -n ${WAYLAND_DISPLAY:-} ]] || die "this is not a Wayland session."
work=$(mktemp -d "$root/window-states.XXXXXX")
export WINEPREFIX="$work/prefix" WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe=' WINEDEBUG=-all
trap '"$bin/wineserver" -k 2>/dev/null || true; "$bin/wineserver" -w 2>/dev/null || true; rm -rf -- "$work"' EXIT
if [[ $# == 3 ]]; then cp -- "$3" "$work/window-states.exe"
else
    state=$(gh api "repos/Harvi654/winum/actions/runs/$run" --jq '[.head_sha,.conclusion] | join(" ")')
    [[ $state == "$revision success" ]] || die "the package $run is not ready."
    gh run download "$run" -R Harvi654/winum -n measure-windows -D "$work/package"
    (cd "$work/package" && sha256sum -c --quiet SHA256SUMS)
    cp "$work/package/window-states-x86_64.exe" "$work/window-states.exe"
fi
echo "Making an empty prefix, then 30 seconds of windows. Please don't touch the mouse."
"$bin/wine" wineboot -u >/dev/null 2>&1
"$bin/wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d wayland /f >/dev/null 2>&1
"$bin/wineserver" -w
echo "== $2, ${XDG_CURRENT_DESKTOP:-unknown desktop}"
env -u DISPLAY python3 "$here/window-states.py" "$bin/wine" "$work/window-states.exe" | cut -c1-230
