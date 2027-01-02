#!/usr/bin/env bash
# One smoke test of Inventor 2027 or AutoCAD 2027 with a trial build, on a copy of the prefix or in it. AI-assisted (Claude), LGPL-2.1-or-later.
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
#          pr14-core-8  the same with that and the windows of another process corrected, after the eleventh review
#          step1      pr14-core-8 with the first patches made for AutoCAD: palette, Delete, fonts and EDIT
#          step1-a16  the same without winewayland-delete-translation
#          pr14-core-9  pr14-core-8 with graphics areas in the order of their windows, and two hangs corrected
#          step3      step1 with the same: the first build that is meant for both programs
#          step3-bar  step3 without the claim that the taskbar hides itself, for the strip at the bottom
#          step3-frame  the same, and one answer about the composition of the desktop, for the edges
#          step3-fit  the same, and the graphics stay in their place when the window is maximized
#          step3-edge  the same, and the frame of a window has the padding that Windows gives it, for the edges
#          step4      the same, and the graphics are cut at the edges of the window, and its left and upper edge get the mouse
#          step5      the same, and dialogs stay above their window, and the button is released after a window was dragged
#          step6      the same after the review: no hang with windows in several threads, no graphics beside the window after an error
#          step7      the same, and the frame of windows is set as on Windows
#          step8      the same, and the mouse isn't locked up in a menu
#          step9      the same, and no white flash and lines with a menu. Can hang there, use step10
#          step10     the same without the hang
#          step11     step10 with one correction: layered windows up to 8 points wide, for the edge of the tree in Inventor
#          step11-trace  the same, tells more with L4_TRACE=windows and L4_TRACE=layers. Not for normal use
#          step12     step11 with seven corrections after the review of step10: three hangs or crashes, cursor, buttons, owners, failed images
#          step13     step12, the menus of AutoCAD's status bar are at their place, and the last move of the mouse isn't lost
#          step14     step13, and the edge of Inventor's model tree stays with the mouse
#          step15     step14, and the same pixel format whichever way a program asks, for GPU ray tracing in Inventor
#          step16     step15 after its review: the queue of mouse messages can't grow anymore, and nine other corrections
#          step17     step16, and no hang when a layered window has nothing to draw. step16 stays the reference
#          step18     step17, and the mouse stays visible when its cursor is destroyed
#          step19     step18, and the mouse looks the same over the Home page as over the program
#          step20     step19, and a button is released when a double click has closed its window
#          step21     step20, and a menu over a window that was never drawn is shown
#          step24     step21, and a drag isn't ended in KWin, and each press has one release.
#          step25     the consolidated series: step24 with the corrections of its review
#          step26     step25, and a program isn't stopped by Wine's own messages
#          step28     step26 with the corrections of its review, and a program doesn't end without a mouse
#          step29     step28, and a program doesn't end when the mode of the screen changes while it draws
#          step30     step29, and a toolbar begins a new row where Windows does
#          step31     step30 with the corrections of its review (R158, R162, R163)
#          step33     step31 with the corrections of its review (R169 to R171), and the second monitor has its place
#          step34     step33, and a window keeps the state that its program gave it. The main reference for tests
#          step35     step34 with the corrections of its review (R175 to R181), and a minimized window does what Windows does.
#                     Has a fault: a window that shows a dialog when it is restored gets no new size meanwhile. Use step40
#          step36     step35 with the corrections of its review (R182, R183, R185)
#          step37     step36, and a minimized window remembers what SetWindowPlacement() says (R184). Use step40
#          step38     step37, and the faults that its review found (R188 to R190).
#                     Has a fault: a window that is hidden in the wrong moment gets no new size any more. Use step40
#          step39     step38, and the faults that its review found (R194 to R197).
#                     Has a fault: a program can stop at its second OpenGL frame for ever. Use step40
#          step40     step39, and the faults that its review found (R200 to R202). The newest one
#          acad       the reference of AutoCAD, 9b6b87c
#          acad-edit  the same with the two patches for EDIT, 8190ece
# DRIVER   x11 | wayland
# WEBVIEW  normal     as installed: the Home page is drawn without the GPU and never uses the core
#          gl         the Home page is drawn with OpenGL by another process: this uses the core
#
# The first run of a build copies the prefix to ~/winum-l4/BUILD (AutoCAD:
# ~/winum-l4/autocad-BUILD). The original is only read. D: is the empty folder ~/winum-l4/data, not your own files.
#
# L4_IN_PLACE=1 makes no copy: it starts the program in L4_SOURCE_PREFIX itself, with its own D:. The registry files are
# copied to ~/winum-l4/registry-backups first, and the settings that this script makes are put back when the program is closed.
# What the program and the project's launcher write stays. L4_SOURCE_PREFIX has to be given.
#
# L4_PRODUCT=autocad starts AutoCAD. L4_SOURCE_PREFIX has to be its prefix then.
# FRAME_WORK_RECT=left,top,right,bottom: the screen without the panel. acad and
# acad-edit need it, because they do not ask the compositor for it. The others
# ignore it.
#
# From the environment: L4_SOURCE_PREFIX (~/.wine-inventor2027), L4_PROJECT
# (~/inventor-on-linux), L4_DIRECTORY (~/winum-l4, for another disk).
# L4_TRACE=home also records what home-report.py needs, L4_TRACE=windows what
# window-report.py and place-report.py need, L4_TRACE=layers what layer-report.py needs, L4_TRACE=frame what the program asks for its frame,
# and prints it. L4_TRACE=cursor records when the pointer isn't seen, and prints it. Not for timing. L4_TRACE=time records what
# timeline-report.py needs, with little effect on the speed; it needs gcc. L4_TRACE=exit records how the program ended, with the
# whole exit code, and prints it. L4_EGL=N keeps the setting that the
# project makes for X11, to see the empty Home page again.
set -euo pipefail
umask 077
usage() { sed -n '4,/^set -euo/{/^#/p}' "$0" | sed 's/^# \{0,1\}//'; exit 2; }
[[ $# == 4 ]] || usage
root=$(realpath "$1") build=$2 driver=$3 webview=$4
[[ $driver == x11 || $driver == wayland ]] || usage
[[ $webview == normal || $webview == gl ]] || usage
repo=Harvi654/winum
name=winum-11.23-2-x86_64
year=2027
product=${L4_PRODUCT:-inventor}
case $product in
    inventor) title=Inventor program=Inventor.exe folder="Inventor $year/Bin" copy='' ;;
    autocad) title=AutoCAD program=acad.exe folder="AutoCAD $year" copy=autocad- ;;
    *) usage ;;
esac
source_prefix=${L4_SOURCE_PREFIX:-$HOME/.wine-$product$year}
project=${L4_PROJECT:-$HOME/inventor-on-linux}
base=${L4_DIRECTORY:-$HOME/winum-l4}
trace=${L4_TRACE:-}
in_place=${L4_IN_PLACE:-}
here=$(dirname "$(realpath "$0")")
die() { echo "STOP: $*" >&2; exit 1; }
[[ -z $in_place || $in_place == 1 ]] || die "L4_IN_PLACE has to be 1 or not set."
if [[ -n $in_place && -z ${L4_SOURCE_PREFIX:-} ]]; then die "L4_IN_PLACE needs L4_SOURCE_PREFIX."; fi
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
    pr14-core-8|step1|step1-a16) run=52143726632 revision=a6f80c705a5bf7dd6029dae9c6d864eb769ae3c7 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    pr14-core-9|step3) run=52148019161 revision=620d9094805c1f9b57f711ef69c368a0861a707c workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step3-bar|step3-frame) run=52162003056 revision=018b825d07577c16263d99e6bb5741e7d945b987 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step3-fit) run=52172222930 revision=0edb3035dd9a506c72771143085804aeddedf2dd workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step3-edge) run=52180808759 revision=9bda31eead2320f2c6142625c62f8242aa12997e workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step4) run=52213985445 revision=2ada94836775931d1cd34d764af8f07d6ac6e770 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step5) run=52306244522 revision=7b359dc2a15a94a2688f83153bf9e2c657bb9440 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step14) run=52644386657 revision=a7605abbf5b203bb21230b8ae05f3bf1245f6b36 workflow=test-pr14-comparison.yml artifact=step14
        expect='trial-variant: step14' ;;
    step15) run=52809237505 revision=63c7575cb5b2b9436002a8497453e7afbf9bc0df workflow=test-pr14-comparison.yml artifact=step15
        expect='trial-variant: step15' ;;
    step16) run=52842760377 revision=69db2fa003668a1301adf8277d9b54c5842f08a8 workflow=test-pr14-comparison.yml artifact=step16
        expect='trial-variant: step16' ;;
    step20) run=52987111531 revision=2bb58bb07103d729bee4bb11577071f65278da93 workflow=test-pr14-comparison.yml artifact=step20
        expect='trial-variant: step20' ;;
    step21) run=53003404831 revision=1d9932bccd5ae6dff9d6779588bfc3187e6c4172 workflow=test-pr14-comparison.yml artifact=step21
        expect='trial-variant: step21' ;;
    step24) run=53026631160 revision=f796d78bf56ddbacdfa6d7fed91cad55f98c98cb workflow=test-pr14-comparison.yml artifact=step24
        expect='trial-variant: step24' ;;
    step25) run=53054784266 revision=61c0b5f864db4d5bb1e385368bd0f9462b977274 workflow=test-consolidated.yml artifact=step25
        expect='trial-variant: step25' ;;
    step30) run=53160074321 revision=188ecbace3b47ecfc47c5feda223a315b5bd9255 workflow=test-consolidated.yml artifact=step30
        expect='trial-variant: step30' ;;
    step31) run=53175614511 revision=cf2e0fe7cd179eb9f616e39a723e79bac0d58e82 workflow=test-consolidated.yml artifact=step31
        expect='trial-variant: step31' ;;
    step33) run=53192233612 revision=9589290fc2f6a3401bc43cd5cf5658fcc7208f1f workflow=test-consolidated.yml artifact=step33
        expect='trial-variant: step33' ;;
    step34) run=53199529700 revision=d6464e9e199641b8460550e95c85b5bb02495523 workflow=test-consolidated.yml artifact=step34
        expect='trial-variant: step34' ;;
    step35) run=53213336994 revision=948058be7bb5d10328201f815e2511ebed72455e workflow=test-consolidated.yml artifact=step35
        expect='trial-variant: step35' ;;
    step36) run=53222165899 revision=aaf03ad23d75b7d107dc40f54a85685c7c3d78ea workflow=test-consolidated.yml artifact=step36
        expect='trial-variant: step36' ;;
    step37) run=53227533400 revision=f17fe12156c0f9ced5ac1dc49bb80fc5f5de23b3 workflow=test-consolidated.yml artifact=step37
        expect='trial-variant: step37' ;;
    step38) run=53231780100 revision=5e135064e508e548b49d347fae644f3316e6db86 workflow=test-consolidated.yml artifact=step38
        expect='trial-variant: step38' ;;
    step39) run=53314567258 revision=a669696d9b49baca793b1c2a571811d5ab870168 workflow=test-consolidated.yml artifact=step39
        expect='trial-variant: step39' ;;
    step40) run=53328056338 revision=cc18e109d1359370561ef3164ed899f8d99b2372 workflow=test-consolidated.yml artifact=step40
        expect='trial-variant: step40' ;;
    step29) run=53154279194 revision=4133e1be8950eb26a91b474084f90150344ad22d workflow=test-consolidated.yml artifact=step29
        expect='trial-variant: step29' ;;
    step28) run=53080480427 revision=9e0d4bc2a77f08a233dc15499139c557782ca41e workflow=test-consolidated.yml artifact=step28
        expect='trial-variant: step28' ;;
    step26) run=53058590090 revision=6effe8157fe6e9ffe46b0a30f41374ba9c1f031a workflow=test-consolidated.yml artifact=step26
        expect='trial-variant: step26' ;;
    step19) run=52882521397 revision=b00b6604a14892985350c822cb5b6097fc4d69d8 workflow=test-pr14-comparison.yml artifact=step19
        expect='trial-variant: step19' ;;
    step18) run=52874295747 revision=5544dbc98928df3565ad791a6f021e2b294971bd workflow=test-pr14-comparison.yml artifact=step18
        expect='trial-variant: step18' ;;
    step17) run=52871316396 revision=836db554efffe20a23a0944f07f356aa72f2f351 workflow=test-pr14-comparison.yml artifact=step17
        expect='trial-variant: step17' ;;
    step13) run=52641056112 revision=92fb9e9cf2c7d53fe9c02e48d95cdf919ab9638e workflow=test-pr14-comparison.yml artifact=step13
        expect='trial-variant: step13' ;;
    step12) run=52565937770 revision=7949d8b50ace0e02d8474fa11ce21ae3e34a52aa workflow=test-pr14-comparison.yml artifact=step12
        expect='trial-variant: step12' ;;
    step11|step11-trace) run=52554165814 revision=fb3bde5517a4c123bfaacafb130ee24a4c088c70 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step10) run=52420818542 revision=0c0e89e3dc8d3866fc5557af4174b798473a240b workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step9) run=52405143571 revision=fecfa9ff19041053713602b94b2322dc45f33356 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step8) run=52387831590 revision=6472df97197fe07a76bf3be0d6f85f5e3f4ef38d workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step7) run=52369323928 revision=a534270c03dfe3685d4c08b214dcf77e00ecd980 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    step6) run=52361427956 revision=57afe52ec5977e78c548ecfed1d6e377aefac4f6 workflow=test-pr14-comparison.yml artifact=$build
        expect="trial-variant: $build" ;;
    acad) run=51082554554 revision=9b6b87c29c1a283162895fe6fc2f6cd854b1b633 workflow=test-empty-fallback.yml artifact=empty-fallback
        expect='bd985c6a6e100228  gdi32-empty-fallback.patch' ;;
    acad-edit) run=51106205670 revision=8190ece9aa67a2203880033ad024c7da2cf2466b workflow=test-edit-rect.yml artifact=edit-rect
        expect='e59c3ff8ebda1961  comctl32-edit-rect.patch' ;;
    *) usage ;;
esac
# What L4_TRACE=frame writes. None of these calls has a name or a path in it.
frame_calls='dwmapi;uxtheme.IsCompositionActive;uxtheme.IsThemeActive;uxtheme.IsAppThemed;shell32.SHAppBarMessage;user32.GetSystemMetrics;user32.GetSystemMetricsForDpi'
frame_calls+=';user32.SystemParametersInfoA;user32.SystemParametersInfoW;user32.SystemParametersInfoForDpi;user32.AdjustWindowRect;user32.AdjustWindowRectEx;user32.AdjustWindowRectExForDpi'
frame_calls+=';user32.IsZoomed;user32.GetWindowPlacement;user32.MonitorFromWindow;user32.MonitorFromRect;user32.GetMonitorInfoW;user32.SetWindowRgn;user32.DefWindowProcW;user32.DefFrameProcW;kernel32.GetVersionExW;kernelbase.GetVersionExW;kernel32.VerifyVersionInfoW'
# What L4_TRACE=exit writes
exit_calls='kernel32.ExitProcess;kernel32.TerminateProcess;kernelbase.TerminateProcess;ntdll.RtlExitUserProcess;ntdll.NtTerminateProcess'
work_rect=${FRAME_WORK_RECT:-}
if [[ -n $work_rect && ! $work_rect =~ ^[0-9]{1,5}(,[0-9]{1,5}){3}$ ]]; then die "FRAME_WORK_RECT has to be left,top,right,bottom."; fi
if [[ $build == acad* && -z $work_rect ]]; then die "this build needs FRAME_WORK_RECT, for example 0,0,1920,1040."; fi
[[ -f $project/scripts/launch.sh ]] || die "no Inventor project with launch.sh in $project. Set L4_PROJECT."
[[ -f "$source_prefix/drive_c/Program Files/Autodesk/$folder/$program" ]] || die "no $title $year in $source_prefix. Set L4_SOURCE_PREFIX."
source_prefix=$(realpath "$source_prefix")  # a link must be followed, or the copy would be the original
mkdir -p "$base"
base=$(realpath "$base")
[[ $base/ != "$source_prefix"/* ]] || die "the copies cannot be inside of the original."
if pgrep -x wineserver >/dev/null; then die "a Wine program is running. Close Inventor, AutoCAD and other Wine programs first."; fi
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

if [[ -n $in_place ]]; then
    prefix=$source_prefix copy=in-place-$copy
    # The launcher sets the drives up. It gets the D: that the prefix has. Without one, or with a Z:, it leaves drives and folders alone.
    data=$(realpath -e "$prefix/dosdevices/d:" 2>/dev/null || true) sandbox=1
    if [[ -z $data || ! -d $data || -L $prefix/dosdevices/z: ]]; then data='' sandbox=0; fi
    backup="$base/registry-backups/$(basename "$prefix")-$(date +%Y%m%d-%H%M%S)"
    mkdir -p "$backup"
    cp -a "$prefix"/{system,user,userdef}.reg "$backup/"
    echo "No copy, this is the prefix itself: $prefix"
    echo "Registry files saved in $backup"
else
# The copy of the prefix
prefix="$base/$copy$build/prefix"
if [[ ! -f $base/$copy$build/ready ]]; then
    [[ ! -e $base/$copy$build ]] || die "$base/$copy$build is incomplete. Move it away."
    mkdir -p "$base/$copy$build"
    if ! cp --reflink=always "$source_prefix/system.reg" "$base/$copy$build/reflink-test" 2>/dev/null; then
        need=$(du -sk "$source_prefix" | cut -f1)
        free=$(df -Pk "$base" | awk 'NR == 2 {print $4}')
        if ((free < need + 10485760)); then
            rm -f "$base/$copy$build/reflink-test"
            rmdir "$base/$copy$build"
            die "the copy needs $((need / 1048576)) GB and 10 GB of reserve, only $((free / 1048576)) GB are free."
        fi
    fi
    rm -f "$base/$copy$build/reflink-test"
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
    touch "$base/$copy$build/ready"
fi
    data="$base/data" sandbox=
fi
mkdir -p "$base/data"

# No Wine setting of the calling shell may lead to the original prefix.
while read -r variable; do unset "$variable"; done < <(compgen -e | grep -E '^(INV_|WINE|DXVK_|VKD3D_|_INV_)' || true)
export WINEPREFIX="$prefix" PATH="$wine_bin:$PATH"
[[ -n $in_place || $(realpath "$WINEPREFIX") != "$source_prefix" ]] || die "the copy is the original."

# For L4_IN_PLACE: each setting as it was, to put it back at the end
settings=('HKCU\Software\Wine\Drivers|Graphics' 'HKCU\Control Panel\Desktop\WindowMetrics|BorderWidth' 'HKCU\Control Panel\Desktop\WindowMetrics|PaddedBorderWidth'
    'HKCU\Software\Wine\Debug|RelayInclude')
if [[ $product == inventor ]]; then
    settings+=('HKLM\Software\Policies\Microsoft\Edge\WebView2\AdditionalBrowserArguments|Inventor.exe' 'HKCU\Software\Wine\AppDefaults\Inventor.exe\X11 Driver|UseEGL')
else
    settings+=('HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver|EmulateModeset')
fi
saved=()
quiet() { WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder.exe=d' wine "$@" 2>/dev/null; }
remember() {
    local setting line
    for setting in "${settings[@]}"; do
        line=$(quiet reg query "${setting%|*}" /v "${setting#*|}" | tr -d '\r' | grep -aE '^ +.* REG_[A-Z_]+ ' | head -1 || true)
        if [[ -z $line ]]; then saved+=('')
        elif [[ $line =~ [[:space:]](REG_[A-Z_]+)[[:space:]]+(.*)$ ]]; then saved+=("${BASH_REMATCH[1]}|${BASH_REMATCH[2]}"); fi
    done
    [[ ${#saved[@]} == "${#settings[@]}" ]] || die "the settings of the prefix can't be read."
}
finish() {
    local i setting failed=0
    trap - EXIT
    wineserver -k 2>/dev/null || true
    if [[ ${#saved[@]} -gt 0 ]]; then
        wineserver -w || true
        for i in "${!settings[@]}"; do
            setting=${settings[i]}
            if [[ -n ${saved[i]} ]]; then quiet reg add "${setting%|*}" /v "${setting#*|}" /t "${saved[i]%%|*}" /d "${saved[i]#*|}" /f >/dev/null || failed=1
            elif quiet reg query "${setting%|*}" /v "${setting#*|}" >/dev/null; then quiet reg delete "${setting%|*}" /v "${setting#*|}" /f >/dev/null || failed=1; fi
        done
        wineserver -k 2>/dev/null || true
        wineserver -w || true
        if [[ $failed == 0 ]]; then echo "The settings of the prefix are as before: driver=$(sed -n '/^\[Software\\\\Wine\\\\Drivers\]/,/^$/s/^"Graphics"="\(.*\)"/\1/p' "$WINEPREFIX/user.reg")"
        else echo "WARNING: not all settings of the prefix could be put back. They are in $backup" >&2; fi
    fi
}
trap finish EXIT
if [[ -n $in_place ]]; then remember; fi
arguments='--no-sandbox --enable-unsafe-swiftshader --use-angle=swiftshader --disable-gpu'
if [[ $webview == gl ]]; then arguments='--no-sandbox --ignore-gpu-blocklist --use-angle=gl'; fi
egl=N
# Since pr14-core-2 the builds have win32u-egl-required-driver. They are tested with the setting as the project makes it.
case $build in
    pr14-core-[2-9]|step[1-9]*) ;;
    *) if [[ $driver == wayland ]]; then egl=${L4_EGL:-Y}; fi ;;
esac
page_log="$prefix/drive_c/l4-webview.log"
rm -f "$page_log"
if [[ $trace == home ]]; then arguments+=' --enable-logging --log-file=C:\l4-webview.log'; fi
(
    export WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder.exe=d'
    wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d "$driver" /f
    if [[ $product == inventor ]]; then
        wine reg add 'HKLM\Software\Policies\Microsoft\Edge\WebView2\AdditionalBrowserArguments' /v Inventor.exe /t REG_SZ /d "$arguments" /f
        # The project turns EGL off for Inventor.exe, for X11. Wayland has nothing else, see README.md.
        wine reg add 'HKCU\Software\Wine\AppDefaults\Inventor.exe\X11 Driver' /v UseEGL /t REG_SZ /d "$egl" /f
    else
        # What acad.sh set for its normal sessions, for every build, so that only the build differs.
        wine reg add 'HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver' /v EmulateModeset /t REG_SZ /d n /f
    fi
    # Part of the trial that acad and acad-edit were made in.
    if [[ $build == step3-edge || $build == step[4-9] || $build == step[1-9][0-9]* ]]; then
        # This build has the width of the frame of Windows itself.
        wine reg delete 'HKCU\Control Panel\Desktop\WindowMetrics' /v BorderWidth /f 2>/dev/null || true
        wine reg delete 'HKCU\Control Panel\Desktop\WindowMetrics' /v PaddedBorderWidth /f 2>/dev/null || true
    elif [[ $product == autocad || $build == acad* ]]; then
        wine reg add 'HKCU\Control Panel\Desktop\WindowMetrics' /v BorderWidth /t REG_SZ /d 5 /f
    fi
    if [[ $trace == frame ]]; then
        wine reg add 'HKCU\Software\Wine\Debug' /v RelayInclude /t REG_SZ /f /d "$frame_calls"
    fi
    if [[ $trace == exit ]]; then
        wine reg add 'HKCU\Software\Wine\Debug' /v RelayInclude /t REG_SZ /f /d "$exit_calls"
    fi
    wineserver -k || true
    wineserver -w
) >/dev/null

logs="$base/logs/$copy$build-$driver-$webview-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$logs"
export INV_PREFIX="$prefix" INV_YEAR=$year INV_WINE=system INV_DATA_DIR="$data" INV_LOGDIR="$logs"
if [[ -n $sandbox ]]; then export INV_SANDBOX=$sandbox; fi
export WINEDLLOVERRIDES='winemenubuilder.exe=d'  # no menu entries for the test
unset WINUM_WORK_RECT WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS
if [[ -n $work_rect ]]; then export WINUM_WORK_RECT=$work_rect; fi
if [[ $product == autocad ]]; then
    arguments=
    if [[ $webview == gl ]]; then arguments=--use-angle=gl; export WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=$arguments; fi
    if [[ $trace == home ]]; then die "L4_TRACE=home is for Inventor."; fi
    export INV_EXPERIMENTAL_PRODUCTS=1 WINEDLLOVERRIDES='winemenubuilder.exe=d;concrt140=native,builtin'
fi
export WINEDEBUG='err+all,fixme-all,+pid,trace+loaddll,trace+d3dkmt,warn+d3dkmt'
if [[ $trace == home ]]; then WINEDEBUG+=',+timestamp,trace+wgl,warn+wgl,trace+process,warn+waylanddrv,warn+d3d'; fi
if [[ $trace == frame ]]; then WINEDEBUG+=",fixme+appbar,$program:+relay"; fi
if [[ $trace == exit ]]; then WINEDEBUG+=",+timestamp,$program:+relay"; fi
if [[ $trace == windows ]]; then WINEDEBUG+=',+timestamp,trace+waylanddrv,trace+cursor'; fi
if [[ $trace == cursor ]]; then WINEDEBUG+=',+timestamp,trace+cursor,warn+cursor,trace+hook'; export WAYLAND_DEBUG=1; fi
if [[ $trace == layers ]]; then WINEDEBUG+=",+timestamp,$program:trace+win"; fi
timeline=()
if [[ $trace == time ]]; then
    gcc -shared -fPIC -O2 -o "$logs/timeline.so" "$here/timeline.c"
    timeline=(env "LD_PRELOAD=$logs/timeline.so" "TIMELINE_PROGRAM=$program" "TIMELINE_DIRECTORY=$logs"
        "TIMELINE_GET_MESSAGE=$(awk '$2 == "get_message" {print $1}' "$here/requests-11.23.txt")")
fi
# What the result belongs to. The runtime is a number of all files of the build, so it also says if a kept one was changed.
runtime=$(cd "$wine_dir/$name" && find . -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | cut -c1-16)
# The version of the compositor that runs, another one may be installed too
case ${XDG_CURRENT_DESKTOP:-} in
    *KDE*) compositor=(kwin_wayland --version) ;;
    *GNOME*) compositor=(gnome-shell --version) ;;
    *Hyprland*) compositor=(hyprctl version) ;;
    *sway*) compositor=(sway --version) ;;
    *) compositor=(true) ;;
esac
{
    echo "runtime=$runtime run=${run:-release} desktop=${XDG_CURRENT_DESKTOP:-?} $("${compositor[@]}" 2>/dev/null | sed -n 1p || true)"
    vulkaninfo --summary 2>/dev/null | sed -nE 's/^[[:space:]]*(deviceName|driverName|driverInfo)[[:space:]]*= /\1=/p' | paste -sd' ' || true
} > "$logs/machine.txt"
echo "Starting $title: build=$build driver=$driver webview=$webview. Close $title to finish the test."
start=$(date +%s) rc=0
"${timeline[@]}" bash "$project/scripts/launch.sh" --product "$product" --year "$year" > "$logs/launcher.txt" 2>&1 || rc=$?

if [[ -f $page_log ]]; then mv "$page_log" "$logs/webview.log"; fi
sed -i '/:trace:/d' "$logs/launcher.txt"  # they are in the log of the program too

# Only counts leave the log.
log=$(find "$logs" -name "$product-*.log" | sort | tail -1)
[[ -n $log ]] || { tail -5 "$logs/launcher.txt"; die "$title did not start."; }
# host_release_calls: the presenter began to give an image back after its swap. That does not prove that it was seen.
# producer_release_calls: a producer began to take an image back itself, because it could not post it (win32u-swapchain-post-failure). That one was not shown.
# Both count calls, also those that fail. A process that is host and producer at once counts as host.
released() {
    grep -aE 'd3dkmt_swapchain_create Created|d3dkmt_swapchain_release_image local' "$log" |
        sed -E 's/^ *[0-9]+\.[0-9]+://' | awk -F: '/create Created/ {host[$1] = 1; next} {if ($1 in host) a++; else b++} END {print "host_release_calls=" a+0 " producer_release_calls=" b+0}'
}
count() { grep -acE "$1" "$log" || true; }
{
    echo "l4 product=$product${in_place:+ in_place=1} build=$build driver=$driver webview=$webview launcher_exit=$rc seconds=$(($(date +%s) - start))"
    cat "$logs/machine.txt"
    echo "${product}_exit=$(sed -nE 's/.*(Inventor|acad) exited \(code ([0-9]+)\).*/\2/p' "$logs/launcher.txt" | tail -1)"
    if [[ $product == inventor ]]; then echo "home arguments kept=$(grep -acF -- "$(printf '%s' "$arguments" | sed 's/\\/\\\\/g')" "$prefix/system.reg" || true)"
    echo "egl=$(sed -n '/^\[Software\\\\Wine\\\\AppDefaults\\\\Inventor.exe\\\\X11 Driver\]/,/^$/s/^"UseEGL"="\(.*\)"/\1/p' "$prefix/user.reg")"; fi
    echo "work_rect=${work_rect:--} border=$(sed -n '/^\[Control Panel\\\\Desktop\\\\WindowMetrics\]/,/^$/s/^"BorderWidth"="\(.*\)"/\1/p' "$prefix/user.reg") dxvk=$(count 'dxvk|DXVK') vkd3d=$(count 'loaddll.*d3d12core\.dll') wined3d=$(count 'wined3d\.dll')"
    python3 "$here/graphics-report.py" "$log" "$program" || true
    echo "loaded winewayland=$(count 'trace:loaddll:.*winewayland\.drv') winex11=$(count 'trace:loaddll:.*winex11\.drv')"
    echo "remote created=$(count 'd3dkmt_swapchain_create Created') opened=$(count 'd3dkmt_swapchain_open Opened') queued=$(count 'd3dkmt_swapchain_queue_present local') $(released)"
    echo "remote warnings=$(count 'warn:d3dkmt:d3dkmt_swapchain') host_exited=$(count 'Remote swapchain host exited') producer_gone=$(count 'Remote swapchain producer is gone')"
    python3 "$here/images-report.py" "$log" | sed -n 1,6p || true
    echo "errors=$(count ':err:') unhandled=$(count 'Unhandled exception')"
    grep -aoE ':err:[^: ]+:[^ ]+' "$log" | sort | uniq -c | sort -rn | sed -n 1,8p || true
} | tee "$logs/summary.txt"
if [[ $trace == frame ]]; then python3 "$here/../winewayland-window-edges/frame-report.py" "$log" | tee "$logs/frame-report.txt" | cut -c1-1500; fi
if [[ $trace == exit ]]; then python3 "$here/exit-report.py" "$log" "$program" | tee "$logs/exit-report.txt" | sed -n 1,30p || true; fi
if [[ $trace == cursor ]]; then python3 "$here/../winewayland-cursor-lost/cursor-report.py" "$log" | tee "$logs/cursor-report.txt" || true; python3 "$here/../winewayland-cursor-lost/hold-report.py" "$log" | tee "$logs/hold-report.txt" || true; fi
echo "logs=$logs"
