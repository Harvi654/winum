#!/usr/bin/env bash
# One smoke test of Inventor 2027 with a trial build, on a copy of the prefix. AI-assisted (Claude), LGPL-2.1-or-later.
#
#   l4.sh WORK_DIRECTORY BUILD DRIVER WEBVIEW
#
# BUILD    control    the release winum-11.23-2
#          core       the remote GL core (test-k1-host-exit-v8)
#          pr14       pull request 14 on winum-11.23-2
#          pr14-core  pull request 14 with the core in the place of its presenter thread
#          pr14-core-2  the same with four more fixes, see patches/candidates/pr14-with-core
#          pr14-core-3  the same with two of the patches in a newer version
#          pr14-core-4  the same with fixes for the scrambled Home page and for rare failures, after the eighth review
#          pr14-core-5  the same with two more fixes for the Home page: windows of another process, and separate images
#          pr14-core-6  the same with leaks and a hang after failures corrected, after the tenth review
#          pr14-core-7  the same, and the mouse goes through invisible parts of a window
# DRIVER   x11 | wayland
# WEBVIEW  normal     as installed: the Home page is drawn without the GPU and never uses the core
#          gl         the Home page is drawn with OpenGL by another process: this uses the core
#
# The first run of a build copies the prefix to ~/winum-l4/BUILD. The original
# is only read. D: is the empty folder ~/winum-l4/data, not your own files.
#
# From the environment: L4_SOURCE_PREFIX (~/.wine-inventor2027), L4_PROJECT
# (~/inventor-on-linux), L4_DIRECTORY (~/winum-l4, for another disk).
# L4_TRACE=home also records what home-report.py needs, L4_TRACE=windows what
# window-report.py needs. Not for timing. L4_TRACE=time records what
# timeline-report.py needs, with little effect on the speed; it needs gcc. L4_EGL=N keeps the setting that the
# project makes for X11, to see the empty Home page again.
set -euo pipefail
umask 077
usage() { sed -n '4,27p' "$0" | sed 's/^# \{0,1\}//'; exit 2; }
[[ $# == 4 ]] || usage
root=$(realpath "$1") build=$2 driver=$3 webview=$4
[[ $driver == x11 || $driver == wayland ]] || usage
[[ $webview == normal || $webview == gl ]] || usage
repo=Harvi654/winum
name=winum-11.23-2-x86_64
year=2027
source_prefix=${L4_SOURCE_PREFIX:-$HOME/.wine-inventor$year}
project=${L4_PROJECT:-$HOME/inventor-on-linux}
base=${L4_DIRECTORY:-$HOME/winum-l4}
trace=${L4_TRACE:-}
here=$(dirname "$(realpath "$0")")
die() { echo "STOP: $*" >&2; exit 1; }
if [[ $trace == time ]] && ! command -v gcc >/dev/null; then die "L4_TRACE=time needs gcc: sudo pacman -S gcc"; fi

case $build in
    control) ;;
    core) run=51887040191 revision=b338b3afb7083f4213f382069500c17a7e4350b1 workflow=test-k1-host-exit-v8.yml artifact=k1-host-exit-v8
        expect='fdbf9ce9cc5593bd  win32u-swapchain-orphans.patch' ;;
    pr14|pr14-core) run=51937895820 revision=5594deb7bb0117a9a8f74a9495eb411e76f004c4 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-2) run=51959113330 revision=2730151032a96227bb4ba26fc25feb64154f6b25 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-3) run=51964718363 revision=0222241fe6245a75806bc2a2583d9b968f1d8b6c workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-4) run=51974663908 revision=0a03e1ebc0f319decb934c93fd290615aa32c7c4 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-5) run=51986439350 revision=220548657eaa5b986d8988942d11391cfa40a9ce workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-6) run=51998162992 revision=e3d754fba5610950f2ff7c6c2355f577c0b77fb9 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-7) run=52124942200 revision=a6729d725ed797dadfe7e2bdc24ba6fbbb1faf37 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    *) usage ;;
esac
[[ -f $project/scripts/launch-inventor.sh ]] || die "no Inventor project in $project. Set L4_PROJECT."
[[ -f "$source_prefix/drive_c/Program Files/Autodesk/Inventor $year/Bin/Inventor.exe" ]] || die "no Inventor $year in $source_prefix. Set L4_SOURCE_PREFIX."
source_prefix=$(realpath "$source_prefix")  # a link must be followed, or the copy would be the original
mkdir -p "$base"
base=$(realpath "$base")
[[ $base/ != "$source_prefix"/* ]] || die "the copies cannot be inside of the original."
if pgrep -x wineserver >/dev/null; then die "a Wine program is running. Close Inventor and other Wine programs first."; fi
if [[ $driver == wayland && -z ${WAYLAND_DISPLAY:-} ]]; then die "this is not a Wayland session."; fi

# The build, checked once and kept
wine_dir="$root/l4-builds/$build"
if [[ ! -f $wine_dir/ready ]]; then
    mkdir -p "$root/l4-builds"
    new=$(mktemp -d "$root/l4-builds/new.XXXXXX")
    if [[ $build == control ]]; then
        gh release download winum-11.23-2 -R "$repo" -p "$name.tar.xz" -D "$new"
        echo "21a7a57e5cce86ad3bf727d64e23e2be292952c7a39c4bd641eb5eb60d0a6262  $new/$name.tar.xz" | sha256sum -c -
    else
        state=$(gh api "repos/$repo/actions/runs/$run" --jq '[.path,.head_sha,.conclusion] | join(" ")')
        [[ $state == ".github/workflows/$workflow $revision success" ]] || die "build $run is not ready."
        line=$(gh api "repos/$repo/actions/runs/$run/artifacts" --jq ".artifacts[] | select(.name == \"$artifact\" and .expired == false) | [.id,.digest] | @tsv")
        [[ $line =~ ^([0-9]+)[[:space:]]sha256:([a-f0-9]{64})$ ]] || die "no artifact $artifact."
        id=${BASH_REMATCH[1]} digest=${BASH_REMATCH[2]}
        gh api "repos/$repo/actions/artifacts/$id/zip" > "$new/build.zip"
        echo "$digest  $new/build.zip" | sha256sum -c -
        python3 -I -m zipfile -e "$new/build.zip" "$new"
        (cd "$new" && sha256sum -c "$name.tar.xz.sha256")
        rm "$new/build.zip"
    fi
    tar -xf "$new/$name.tar.xz" -C "$new"
    rm "$new/$name.tar.xz"
    if [[ $build != control ]]; then grep -qFx "$expect" "$new/$name/BUILDINFO" || die "unexpected build."; fi
    touch "$new/ready"
    [[ ! -e $wine_dir ]] || die "$wine_dir is incomplete. Move it away."
    mv "$new" "$wine_dir"
fi
wine_bin="$wine_dir/$name/bin"

# The copy of the prefix
prefix="$base/$build/prefix"
if [[ ! -f $base/$build/ready ]]; then
    [[ ! -e $base/$build ]] || die "$base/$build is incomplete. Move it away."
    mkdir -p "$base/$build"
    if ! cp --reflink=always "$source_prefix/system.reg" "$base/$build/reflink-test" 2>/dev/null; then
        need=$(du -sk "$source_prefix" | cut -f1)
        free=$(df -Pk "$base" | awk 'NR == 2 {print $4}')
        if ((free < need + 10485760)); then
            rm -f "$base/$build/reflink-test"
            rmdir "$base/$build"
            die "the copy needs $((need / 1048576)) GB and 10 GB of reserve, only $((free / 1048576)) GB are free."
        fi
    fi
    rm -f "$base/$build/reflink-test"
    echo "Copying the prefix ..."
    cp -a --reflink=auto "$source_prefix" "$prefix"
    ln -sfn ../drive_c "$prefix/dosdevices/c:"
    # Links with a full path may still lead into the original.
    while IFS= read -r -d '' link; do
        target=$(realpath -m "$link")
        if [[ $target == "$source_prefix" || $target == "$source_prefix"/* ]]; then
            ln -sfn "$prefix${target#"$source_prefix"}" "$link"
        fi
    done < <(find "$prefix" -type l -lname '/*' -print0)
    touch "$base/$build/ready"
fi
mkdir -p "$base/data"

# No Wine setting of the calling shell may lead to the original prefix.
while read -r variable; do unset "$variable"; done < <(compgen -e | grep -E '^(INV_|WINE|DXVK_|VKD3D_|_INV_)' || true)
export WINEPREFIX="$prefix" PATH="$wine_bin:$PATH"
[[ $(realpath "$WINEPREFIX") != $(realpath "$source_prefix") ]] || die "the copy is the original."
trap 'wineserver -k 2>/dev/null || true' EXIT
arguments='--no-sandbox --enable-unsafe-swiftshader --use-angle=swiftshader --disable-gpu'
if [[ $webview == gl ]]; then arguments='--no-sandbox --ignore-gpu-blocklist --use-angle=gl'; fi
egl=N
# Since pr14-core-2 the builds have win32u-egl-required-driver. They are tested with the setting as the project makes it.
if [[ $driver == wayland && $build != pr14-core-[234567] ]]; then egl=${L4_EGL:-Y}; fi
page_log="$prefix/drive_c/l4-webview.log"
rm -f "$page_log"
if [[ $trace == home ]]; then arguments+=' --enable-logging --log-file=C:\l4-webview.log'; fi
(
    export WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder.exe=d'
    wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d "$driver" /f
    wine reg add 'HKLM\Software\Policies\Microsoft\Edge\WebView2\AdditionalBrowserArguments' /v Inventor.exe /t REG_SZ /d "$arguments" /f
    # The project turns EGL off for Inventor.exe, for X11. Wayland has nothing else, see README.md.
    wine reg add 'HKCU\Software\Wine\AppDefaults\Inventor.exe\X11 Driver' /v UseEGL /t REG_SZ /d "$egl" /f
    wineserver -k || true
    wineserver -w
) >/dev/null

logs="$base/logs/$build-$driver-$webview-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$logs"
export INV_PREFIX="$prefix" INV_YEAR=$year INV_WINE=system INV_DATA_DIR="$base/data" INV_LOGDIR="$logs"
export WINEDLLOVERRIDES='winemenubuilder.exe=d'  # no menu entries for the copy
export WINEDEBUG='err+all,fixme-all,+pid,trace+loaddll,trace+d3dkmt,warn+d3dkmt'
if [[ $trace == home ]]; then WINEDEBUG+=',+timestamp,trace+wgl,warn+wgl,trace+process,warn+waylanddrv,warn+d3d'; fi
if [[ $trace == windows ]]; then WINEDEBUG+=',+timestamp,trace+waylanddrv,trace+cursor'; fi
timeline=()
if [[ $trace == time ]]; then
    gcc -shared -fPIC -O2 -o "$logs/timeline.so" "$here/timeline.c"
    timeline=(env "LD_PRELOAD=$logs/timeline.so" TIMELINE_PROGRAM=Inventor.exe "TIMELINE_DIRECTORY=$logs"
        "TIMELINE_GET_MESSAGE=$(awk '$2 == "get_message" {print $1}' "$here/requests-11.23.txt")")
fi
echo "Starting Inventor: build=$build driver=$driver webview=$webview. Close Inventor to finish the test."
start=$(date +%s) rc=0
"${timeline[@]}" bash "$project/scripts/launch-inventor.sh" > "$logs/launcher.txt" 2>&1 || rc=$?

if [[ -f $page_log ]]; then mv "$page_log" "$logs/webview.log"; fi
sed -i '/:trace:/d' "$logs/launcher.txt"  # they are in the Inventor log too

# Only counts leave the log.
log=$(find "$logs" -name 'inventor-*.log' | sort | tail -1)
[[ -n $log ]] || { tail -5 "$logs/launcher.txt"; die "Inventor did not start."; }
# host_release_calls: the presenter began to give an image back after its swap. That does not prove that it was seen.
# producer_release_calls: a producer began to take an image back itself, because it could not post it (win32u-swapchain-post-failure). That one was not shown.
# Both count calls, also those that fail. A process that is host and producer at once counts as host.
released() {
    grep -aE 'd3dkmt_swapchain_create Created|d3dkmt_swapchain_release_image local' "$log" |
        sed -E 's/^ *[0-9]+\.[0-9]+://' | awk -F: '/create Created/ {host[$1] = 1; next} {if ($1 in host) a++; else b++} END {print "host_release_calls=" a+0 " producer_release_calls=" b+0}'
}
count() { grep -acE "$1" "$log" || true; }
{
    echo "l4 build=$build driver=$driver webview=$webview launcher_exit=$rc seconds=$(($(date +%s) - start))"
    echo "inventor_exit=$(sed -nE 's/.*Inventor exited \(code ([0-9]+)\).*/\1/p' "$logs/launcher.txt" | tail -1)"
    echo "home arguments kept=$(grep -acF -- "$(printf '%s' "$arguments" | sed 's/\\/\\\\/g')" "$prefix/system.reg" || true)"
    echo "egl=$(sed -n '/^\[Software\\\\Wine\\\\AppDefaults\\\\Inventor.exe\\\\X11 Driver\]/,/^$/s/^"UseEGL"="\(.*\)"/\1/p' "$prefix/user.reg")"
    echo "loaded winewayland=$(count 'winewayland\.drv') winex11=$(count 'winex11\.drv')"
    echo "remote created=$(count 'd3dkmt_swapchain_create Created') opened=$(count 'd3dkmt_swapchain_open Opened') queued=$(count 'd3dkmt_swapchain_queue_present local') $(released)"
    echo "remote warnings=$(count 'warn:d3dkmt:d3dkmt_swapchain') host_exited=$(count 'Remote swapchain host exited') producer_gone=$(count 'Remote swapchain producer is gone')"
    echo "errors=$(count ':err:') unhandled=$(count 'Unhandled exception')"
    grep -aoE ':err:[a-z0-9_]+:[A-Za-z0-9_]+' "$log" | sort | uniq -c | sort -rn | sed -n 1,8p || true
} | tee "$logs/summary.txt"
echo "logs=$logs"
