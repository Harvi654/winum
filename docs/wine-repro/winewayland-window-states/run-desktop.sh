#!/usr/bin/env bash
# run-desktop.sh WORK_DIRECTORY BUILD [taskbar|quick]
# Runs window-states in the Wayland session that you are in, with a build that l4.sh has already fetched. 30 seconds, quick 60. Windows come
# and go by themselves; don't touch the mouse. taskbar: three times a window goes away, and you bring it back with the task bar. Uses a new empty prefix and removes it. The resolution of the screen stays. The program
# is taken from the run of "Build Windows measurement package" below, or from $WINDOW_STATES_EXE. AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -euo pipefail
run=53199529783 revision=d6464e9e199641b8460550e95c85b5bb02495523
die() { echo "STOP: $*" >&2; exit 1; }
mode=${3:-}
[[ $# == 2 || ($# == 3 && $mode =~ ^(taskbar|quick)$) ]] || die "run-desktop.sh WORK_DIRECTORY BUILD [taskbar|quick]"
here=$(dirname "$(realpath "$0")")
root=$(realpath "$1")
bin="$root/l4-builds/$2/winum-11.23-2-x86_64/bin"
[[ -x $bin/wine ]] || die "no build $2 here. Run l4.sh with it once."
[[ -n ${WAYLAND_DISPLAY:-} ]] || die "this is not a Wayland session."
work=$(mktemp -d "$root/window-states.XXXXXX")
export WINEPREFIX="$work/prefix" WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe=' WINEDEBUG=-all
trap '"$bin/wineserver" -k 2>/dev/null || true; "$bin/wineserver" -w 2>/dev/null || true; rm -rf -- "$work"' EXIT
if [[ -n ${WINDOW_STATES_EXE:-} ]]; then cp -- "$WINDOW_STATES_EXE" "$work/window-states.exe"
else
    state=$(gh api "repos/Harvi654/winum/actions/runs/$run" --jq '[.head_sha,.conclusion] | join(" ")')
    [[ $state == "$revision success" ]] || die "the package $run is not ready."
    gh run download "$run" -R Harvi654/winum -n measure-windows -D "$work/package"
    (cd "$work/package" && sha256sum -c --quiet SHA256SUMS)
    cp "$work/package/window-states-x86_64.exe" "$work/window-states.exe"
fi
if [[ $mode == taskbar ]]; then echo "Making an empty prefix. Then click on window-states in the task bar each time you are asked to, three times."
else echo "Making an empty prefix, then up to a minute of windows. Please don't touch the mouse."; fi
"$bin/wine" wineboot -u >/dev/null 2>&1
"$bin/wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d wayland /f >/dev/null 2>&1
"$bin/wineserver" -w
echo "== $2, ${XDG_CURRENT_DESKTOP:-unknown desktop}"
if [[ $mode == quick ]]; then env -u DISPLAY "$bin/wine" "$work/window-states.exe" quick 2>&1 | grep -a 'NOTE\|WRONG\|QUICK' || true
else env -u DISPLAY python3 "$here/window-states.py" "$bin/wine" "$work/window-states.exe" $mode; fi
