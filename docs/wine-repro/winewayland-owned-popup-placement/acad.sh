#!/usr/bin/env bash
# Adapted from the clipping trial at 6153cbb. AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
unset GH_TOKEN
mode=${2:-menu}
readonly runtime_package=${1:-baseline}
requested_package=$runtime_package
modeset=y
if [[ $runtime_package == editcost && $mode != dim ]]; then exit 2; fi
if [[ $mode == normal || $mode == dim ]]; then
    [[ $runtime_package == clean || $runtime_package == fallback || $runtime_package == wrap || $runtime_package == rect || $runtime_package == presenter || $runtime_package == editcost ]] || exit 2
    if [[ $mode == dim ]]; then
        [[ ( $runtime_package == clean || $runtime_package == editcost ) && $# == 2 ]] || exit 2
    fi
    runs=${3:-1}
    [[ $runs =~ ^([1-9]|1[0-9]|20)$ ]] || { echo "Use normal [1-20]" >&2; exit 2; }
    modeset=n
    requested_package=metrics
elif [[ $runtime_package == clean || $runtime_package == fallback || $runtime_package == wrap || $runtime_package == rect ]]; then
    echo "Use clean normal [1-20] or clean dim or fallback, wrap or rect normal [1-20]" >&2
    exit 2
elif [[ $runtime_package == remote || $runtime_package == finish || $runtime_package == slots || $runtime_package == presenter ]]; then
    [[ $mode == receiver ]] || exit 2
    requested_package=peer
    modeset=n
    echo "webview_trial=$runtime_package EmulateModeset=$modeset"
fi
readonly requested_package modeset
package_variant=$requested_package
webview_control=0
if [[ $mode == receiver-cpu ]]; then
    [[ $requested_package == peer ]] || exit 2
    webview_control=1
    mode=receiver
fi
if [[ $requested_package == phase || $requested_package == ime || $requested_package == port || $requested_package == packet || $requested_package == peer ]]; then
    [[ $mode == receiver ]] || exit 2
    package_variant=delkey
fi
# Both use the same frame settings. Pass the original package name to popup_runtime.
if [[ $package_variant == delkey ]]; then package_variant=metrics; fi
frame8=0
keys=0
owners=0
receiver=0
if [[ ( $requested_package == delkey || $requested_package == phase || $requested_package == ime || $requested_package == port || $requested_package == packet || $requested_package == peer ) && $mode == receiver ]]; then
    receiver=1
    mode=owners
fi
if [[ ( $requested_package == delkey || $requested_package == phase || $requested_package == ime || $requested_package == port || $requested_package == packet || $requested_package == peer ) && $mode == owners ]]; then
    owners=1
    mode=check
fi
if [[ $package_variant == metrics ]]; then
    [[ $mode == app-frame || $mode == check || $mode == normal || $mode == dim ]] || exit 2
    if [[ $mode == check ]]; then keys=1; mode=app-frame; fi
    : "${FRAME_WORK_RECT:?Set FRAME_WORK_RECT to left,top,right,bottom}"
    python3 - "$FRAME_WORK_RECT" <<'PYRECT'
import re, sys
if not re.fullmatch(r'[0-9]{1,5}(,[0-9]{1,5}){3}', sys.argv[1]):
    sys.exit('Expected four nonnegative coordinates')
x,y,r,b = map(int,sys.argv[1].split(','))
if r <= x or b <= y:
    sys.exit('Empty work rectangle')
PYRECT
fi
if [[ $mode == frame8 ]]; then
    [[ $package_variant == keepframe ]] || exit 2
    mode=frame
    frame8=1
fi
diagnose=0
flash=0
if [[ $mode == flash ]]; then
    [[ ${1:-} == flash || ${1:-} == handoff ]] || exit 2
    mode=dialogs
    flash=1
fi
if [[ $mode == diagnose ]]; then
    mode=dialogs
    diagnose=1
fi
case $mode in
    menu|dialogs|repeat) ;;
    normal|dim) frame8=1; command -v flock >/dev/null ;;
    app-frame) [[ $package_variant == keepframe || $package_variant == clientframe || $package_variant == metrics ]] || exit 2; frame8=1 ;;
    frame|resize) [[ ${1:-} == vkclip3 || ${1:-} == workarea || ${1:-} == keepframe ]] || exit 2 ;;
    bounds) [[ ${1:-} == bounds || ${1:-} == vkclip2 || ${1:-} == vkclip3 ]] || exit 2 ;;
    panel|backend|delete) [[ ${1:-} == handoff || ${1:-} == vkclip || ${1:-} == flash ]] || exit 2 ;;
    *) exit 2 ;;
esac
if [[ $mode == repeat ]]; then
    runs=${3:-5}
    [[ ${1:-} == handoff && $runs =~ ^([1-9]|1[0-9]|20)$ ]] || { echo "Use handoff repeat [1-20]"; exit 2; }
    command -v flock >/dev/null
    test -r "$here/repeat-exit.py"
fi
: "${WAYLAND_DISPLAY:?Use a Plasma Wayland terminal}"
: "${CLIP_WORK:?Set CLIP_WORK to the trial directory}"
work="$(realpath -e "$CLIP_WORK")"
[[ $work == /mnt/nvme/* ]] || exit 2
cd "$work"
name=winum-11.23-2-x86_64
archive="$name.tar.xz"
restore="$work/restore-registry.sh"
if [[ -f $restore ]]; then
    echo "Close AutoCAD and run bash $restore before another trial." >&2
    exit 1
fi
mkdir -p tmp
export TMPDIR="$work/tmp"
source "$here/runtime.sh"
if [[ $mode == normal || $mode == dim ]]; then source "$here/restore-normal.sh"; fi
if [[ $mode == dialogs || $mode == menu || $mode == app-frame ]]; then
    probe=owned-popup
    measure_run=50487893530
    measure_commit=50a0787
    if [[ $mode == app-frame ]]; then
        probe=app-frame
        measure_run=50769734057
        measure_commit=24c7fe7
    fi
    if (( owners )); then
        probe=focus-owner
        measure_run=50808669873
        measure_commit=084b660
    fi
    bundle="$work/popup-$measure_run"
    if [[ ! -f $bundle/SHA256SUMS ]]; then
        gh run download "$measure_run" -R Harvi654/winum -n measure-bundle -D "$bundle"
    fi
    (cd "$bundle" && sha256sum -c SHA256SUMS && grep -F "commit $measure_commit" README.txt)
fi
runtime="$(mktemp -d "$work/runtime.XXXXXX")"
popup_runtime "$runtime_package" "$runtime"
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH
export PATH="$runtime/$name/bin:$PATH"
export WINELOADER="$runtime/$name/bin/wine"
export WINESERVER="$runtime/$name/bin/wineserver"
export WINEPREFIX=/mnt/nvme/acad-wl
export INV_PREFIX="$WINEPREFIX"
export INV_WINE=system
export INV_PRODUCT=autocad
export INV_APP=autocad
export INV_EXPERIMENTAL_PRODUCTS=1
export WINEDLLOVERRIDES='concrt140=native,builtin'
export WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl
if (( webview_control )); then
    WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS+=" --disable-gpu"
fi
if [[ $requested_package == peer ]]; then
    echo "webview_disable_gpu_requested=$webview_control"
fi
if [[ $mode == normal || $mode == dim ]]; then
    export WINEDEBUG=-all DXVK_LOG_LEVEL=none VKD3D_DEBUG=none
    unset WAYLAND_DEBUG
    export WINUM_WORK_RECT="$FRAME_WORK_RECT"
else
    export WINEDEBUG='-all,+pid,trace+loaddll,err+wgl,trace+clientclip,err+waylanddrv'
fi
test -d "$WINEPREFIX/drive_c"
test -r "$HOME/inventor-on-linux/scripts/launch.sh"
# Each run has its own restoration trap, including after an early failure.
run_acad() (
[[ ! -f $restore ]] || { echo "Pending registry restore in $restore" >&2; exit 1; }
INV_LOGDIR="$(mktemp -d "${batch:-$work}/acad.XXXXXX")"
export INV_LOGDIR
key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
reg() { LC_ALL=C WINEDEBUG=-all "$WINELOADER" reg "$@"; }
# The launcher runs its own prefix shutdown on exit. Do not mix live sessions.
timeout 5s "$WINESERVER" -w || { echo 'Close the previous acad-wl session first.' >&2; exit 1; }
echo "logs=$INV_LOGDIR"
restore_setting() {
    if [[ ( $mode == normal || $mode == dim ) && ${restore_cmd[0]} == delete ]]; then
        restore_normal "$restore" "$WINESERVER" || { echo "Recovery pending in $restore" >&2; return 1; }
        mv "$restore" "$INV_LOGDIR/restored.sh" || return 1
        echo 'registry=restored'
    elif bash "$restore"; then
        if (( frame8 )); then
            local check
            check="$(reg query "$metrics" /v BorderWidth)" || return 1
            if ! grep -Eq "^[[:space:]]*BorderWidth[[:space:]]+REG_SZ[[:space:]]+$border[[:space:]]*$" <<<"$check"; then
                echo "BorderWidth verification failed. Recovery script: $restore" >&2
                return 1
            fi
            echo "BorderWidth_restored=$border"
        fi
        mv "$restore" "$INV_LOGDIR/restored.sh"
        echo 'registry=restored'
    else
        echo "Registry restore failed. Close AutoCAD and run bash $restore" >&2
        return 1
    fi
}
if [[ $mode != normal && $mode != dim ]]; then
    test -t 0 || { echo "Use an interactive terminal."; exit 1; }
    command -v python3 >/dev/null
    test -r "$here/roles.py"
fi
if [[ $mode == dialogs || $mode == menu || $mode == app-frame ]]; then
    folder=$(mktemp -d "$WINEPREFIX/drive_c/popup.XXXXXX")
    cp "$bundle/$probe-x86_64.exe" "$folder/"
    exe="C:\\${folder##*/}\\$probe-x86_64.exe"
fi
if value="$(reg query "$key" /v EmulateModeset 2>&1)"; then
    value="${value//$'\r'/}"
    if ! grep -Eq '^[[:space:]]*EmulateModeset[[:space:]]+REG_SZ([[:space:]]|$)' <<<"$value"; then
        echo 'Cannot preserve the existing registry type.' >&2; exit 1
    fi
    prior="$(sed -nE 's/^[[:space:]]*EmulateModeset[[:space:]]+REG_SZ([[:space:]]+(.*))?$/\2/p' <<<"$value")"
    restore_cmd=(add "$key" /v EmulateModeset /t REG_SZ /d "$prior" /f)
elif [[ "$value" == *'Unable to find the specified registry value'* || "$value" == *'Unable to find the specified registry key'* ]]; then
    restore_cmd=(delete "$key" /v EmulateModeset /f)
else
    echo 'Could not establish the previous registry state.' >&2; exit 1
fi
if (( frame8 )); then
    metrics='HKCU\Control Panel\Desktop\WindowMetrics'
    # Accept only an existing numeric string so recovery needs no key deletion.
    value="$(reg query "$metrics" /v BorderWidth)"
    value="${value//$'\r'/}"
    border="$(sed -nE 's/^[[:space:]]*BorderWidth[[:space:]]+REG_SZ[[:space:]]+(-?[0-9]+)$/\1/p' <<<"$value")"
    [[ $border =~ ^-?[0-9]+$ ]] || { echo 'Cannot preserve BorderWidth.' >&2; exit 1; }
    echo "BorderWidth=$border trial=5"
fi
if [[ ${prior:-} != "$modeset" || $frame8 == 1 ]]; then
    {
        printf '#!/usr/bin/env bash\nset -eu\nunset DISPLAY\n'
        printf 'export WINEPREFIX=%q WINESERVER=%q WINELOADER=%q WINEDEBUG=-all\n' "$WINEPREFIX" "$WINESERVER" "$WINELOADER"
        if (( frame8 )); then
            printf '%q ' "$WINELOADER" reg add "$metrics" /v BorderWidth /t REG_SZ /d "$border" /f
            printf '\n'
        fi
        if [[ ${prior:-} != "$modeset" ]]; then
            printf '%q ' "$WINELOADER" reg "${restore_cmd[@]}"
            printf '\n'
        fi
    } >"$restore"
    trap restore_setting EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    if [[ ${prior:-} != "$modeset" ]]; then
        reg add "$key" /v EmulateModeset /t REG_SZ /d "$modeset" /f >/dev/null
    fi
    if (( frame8 )); then
        reg add "$metrics" /v BorderWidth /t REG_SZ /d 5 /f >/dev/null
        timeout 30s "$WINESERVER" -w
    fi
else
    echo 'registry=unchanged'
fi
if [[ $mode == normal || $mode == dim ]]; then
    if [[ $runtime_package == editcost ]]; then
        export WINEDEBUG='-all,+pid,+timestamp,acad.exe:trace+editcost,acad.exe:trace+editv6,acad.exe:trace+shapeprobe,acad.exe:trace+loaddll'
        echo "Blank drawing only. DYNMODE 3, DYNPROMPT 1. DIM hover for 10s, Esc, close. No markers."
    elif [[ $mode == dim ]]; then
        export WINEDEBUG='-all,+pid,+timestamp,acad.exe:trace+key,acad.exe:trace+waylanddrv,acad.exe:trace+cursor'
        if [[ ${DIM_MESSAGES:-0} == 1 ]]; then
            export WINEDEBUG="$WINEDEBUG,acad.exe:trace+message"
            echo "Large local message trace. Share only the summary."
        fi
        echo "Local key and window trace. Blank drawing only. No private input."
        echo "DYNMODE 3. DYNPROMPT 0 then 1. Each time start DIM, hover a line, tap left Shift, move for 6s, tap left Shift, Esc."
    else
        echo "Normal session. Close AutoCAD to finish. No terminal input required."
    fi
    rc=0
    bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 || rc=$?
    echo "launcher_exit=$rc"
    if [[ -f $restore ]]; then
        trap - EXIT INT TERM
        restore_setting || exit 1
    fi
    if [[ $runtime_package == editcost && $rc == 0 ]]; then
        python3 -B "$here/edit-cost.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/edit-summary.txt"
    elif [[ $mode == dim && $rc == 0 ]]; then
        python3 -B "$here/dim.py" --activity "$INV_LOGDIR" | tee "$INV_LOGDIR/dim-summary.txt"
    fi
    exit "$rc"
fi
if [[ $mode == frame || $mode == resize || $mode == bounds || $mode == panel || $mode == backend || $mode == delete ]]; then
    export WINEDEBUG='-all,+pid,+timestamp,acad.exe:trace+key'
    if [[ $mode == frame ]]; then
        export WINEDEBUG="$WINEDEBUG,acad.exe:trace+waylanddrv,acad.exe:trace+win"
        if [[ $package_variant != workarea ]]; then export WINEDEBUG="$WINEDEBUG,acad.exe:trace+message,acad.exe:trace+cursor"; fi
        echo 'Large local window trace. Use one blank drawing only. Share only the frame summary.'
    elif [[ $mode != delete ]]; then
        export WINEDEBUG="$WINEDEBUG,acad.exe:trace+waylanddrv,acad.exe:trace+clientclip,acad.exe:trace+openflash"
        if [[ $mode == backend ]]; then
            export WINEDEBUG="$WINEDEBUG,acad.exe:trace+vulkan"
            echo 'Large local trace. Mark Start, blank A, blank B, back to A. Close without saving.'
        fi
    else
        export WINEDEBUG="$WINEDEBUG,acad.exe:trace+msg"
    fi
    echo 'Local key trace. Use blank drawings only, no private text. Tap left Shift once at each checkpoint.'
    rc=0
    bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 || rc=$?
    if [[ -f $restore ]]; then
        trap - EXIT INT TERM
        restore_setting
    fi
    echo "launcher_exit=$rc"
    if [[ $mode == frame ]]; then
        python3 -B "$here/resize.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/frame-summary.txt"
        if (( frame8 )); then
            python3 -B "$here/frame-events.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/routing-summary.txt"
        fi
    elif [[ $mode == resize ]]; then
        python3 -B "$here/panel-detail.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/resize-summary.txt"
        python3 -B "$here/../winewayland-vulkan-child-clipping/bounds.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/bounds-summary.txt"
    elif [[ $mode == bounds ]]; then
        python3 -B "$here/../winewayland-vulkan-child-clipping/bounds.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/bounds-summary.txt"
    elif [[ $mode == backend ]]; then
        python3 -B "$here/panel-detail.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/backend-summary.txt"
    else
        python3 -B "$here/panel.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/panel-summary.txt"
    fi
    exit "$rc"
fi
if [[ $mode == repeat ]]; then
    export WINEDEBUG='-all,err+waylanddrv,err+wgl'
    bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 &
    launcher=$!
    python3 -B "$here/repeat-exit.py" "$launcher" "$INV_LOGDIR" || echo 'timing=unavailable'
    rc=0
    wait "$launcher" || rc=$?
    echo "launcher_exit=$rc"
    if [[ -f $restore ]]; then
        trap - EXIT INT TERM
        restore_setting
    fi
    exit "$rc"
fi
export WINEDEBUG='-all,+pid,+timestamp,trace+loaddll,err+waylanddrv,acad.exe:trace+waylanddrv'
if (( flash )); then
    export WINEDEBUG="$WINEDEBUG,acad.exe:trace+clientclip,acad.exe:trace+openflash"
elif (( diagnose )); then
    export WINEDEBUG="$WINEDEBUG,acad.exe:trace+clientclip,acad.exe:trace+sync"
    echo "Local sync trace can be large. Use only a blank drawing. Share summaries only."
fi
if [[ $package_variant == metrics ]]; then
    export WINUM_WORK_RECT="$FRAME_WORK_RECT"
    echo "work_rect=$WINUM_WORK_RECT"
    if (( receiver )); then
        echo 'Large local AutoCAD and WebView2 message trace. Blank drawing only. Share summaries only.'
        export WINEDEBUG="$WINEDEBUG,acad.exe:trace+msg,msedgewebview2.exe:trace+msg,msedgewebview2.exe:trace+waylanddrv"
        if [[ $requested_package == ime || $requested_package == port || $requested_package == packet || $requested_package == peer || $requested_package == phase ]]; then
            if [[ $runtime_package == slots || $runtime_package == presenter ]]; then
                export WINEDEBUG="$WINEDEBUG,trace+presentprobe"
            fi
            echo "Extra local IME and WebView2 sync traces enabled. Log size can be large."
            export WINEDEBUG="$WINEDEBUG,acad.exe:trace+imm,msedgewebview2.exe:trace+sync"
        fi
    elif (( keys )); then
        echo 'Large local message trace. Use one blank drawing and test keys only. Share summaries only.'
        export WINEDEBUG="$WINEDEBUG,acad.exe:trace+key,acad.exe:trace+msg,acad.exe:trace+message,acad.exe:trace+accel"
        if [[ $requested_package == delkey ]]; then export WINEDEBUG="$WINEDEBUG,acad.exe:trace+keyboard"; fi
    fi
elif [[ $mode == app-frame && $package_variant == clientframe ]]; then
    export WINUM_CLIENT_FRAME=8,8,8,10
fi
bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 &
launcher=$!
unset WINUM_CLIENT_FRAME
if [[ $mode == dialogs ]]; then
    echo "When Start is ready with no drawing open, return here and press Enter."
else
    echo "When the drawing is ready, return here and press Enter. Do not enter private data."
fi
read -r || true
watch_rc=0
if kill -0 "$launcher" 2>/dev/null; then
    if [[ $mode == dialogs ]]; then
        python3 -B "$here/exit-sample.py" "$launcher" "$INV_LOGDIR" > "$INV_LOGDIR/exit-summary.txt" &
        sampler=$!
        if (( flash )); then
            echo "45 seconds. Start only. Open, wait 2 seconds, Cancel, wait 2 seconds. Repeat up to 8 times."
            echo "Count grey flashes by Open number. Stop if the watch ends. Close AutoCAD only after Watch finished."
        elif (( diagnose )); then
            echo "45 seconds. Start Open and Cancel six times, new blank drawing, Open, Cancel, Save As, Cancel. Do not save."
        else
            echo "45 seconds. Start Open, Cancel, new blank drawing, Open, Cancel, Save As, Cancel. Do not save."
        fi
    elif (( receiver )); then
        echo '25 seconds. Select a test line, tap Delete once, then leave the drawing untouched until Watch finished. No Esc.'
    elif (( owners )); then
        echo '25 seconds. Focus a blank drawing, select a test line, tap Delete once, wait 3 seconds, press Esc. Keep the drawing open.'
    elif [[ $mode == app-frame ]]; then
        echo "30 seconds. Focus a maximized drawing for 4 seconds, then restore for 4 seconds."
    else
        echo "45 seconds. Switch to AutoCAD, open A, then Options, then Cancel."
    fi
    (cd "$folder" && WINEDEBUG=-all "$WINELOADER" "$exe" watch) >"$INV_LOGDIR/windows.txt" 2>"$INV_LOGDIR/watch.err" || watch_rc=$?
    if [[ $mode == dialogs || $keys == 1 ]]; then
        python3 -c 'import time; print(time.clock_gettime_ns(time.CLOCK_BOOTTIME)//1000000)' > "$INV_LOGDIR/watch-finished"
    fi
    if (( keys )); then
        python3 -B "$here/exit-sample.py" "$launcher" "$INV_LOGDIR" --record >"$INV_LOGDIR/exit-summary.txt" &
        sampler=$!
    fi
    if [[ $mode == app-frame ]]; then cat "$INV_LOGDIR/windows.txt"; fi
    if (( owners )); then
        if [[ -s $folder/owners.local ]]; then
            mv "$folder/owners.local" "$INV_LOGDIR/owners.local"
        else
            echo "owner_map=empty_or_missing"
        fi
        echo 'Watch finished. Close AutoCAD without saving.'
    elif [[ $package_variant == metrics ]]; then
        echo 'Watch finished. Try edge resize, drag to maximize, restore, then maximize by button.'
        if (( keys )); then echo 'Select a test line, press Delete once, pause, press Esc. Close without saving.'; fi
        echo 'Close AutoCAD to finish.'
    elif [[ $mode == app-frame && $package_variant == clientframe ]]; then
        echo "Watch finished. Restore, try dragging the left, right and bottom edges, maximize and check the bottom strip. Close AutoCAD."
    else
        echo "Watch finished. Close AutoCAD."
    fi
else
    watch_rc=2
fi
rc=0
wait "$launcher" || rc=$?
if [[ -f $restore ]]; then
    trap - EXIT INT TERM
    restore_setting
fi
echo "launcher_exit=$rc"
if [[ -n ${sampler:-} ]]; then
    wait "$sampler" || echo 'exit sampling unavailable'
    cat "$INV_LOGDIR/exit-summary.txt"
fi
if [[ $mode == app-frame ]]; then
    echo "watch_exit=$watch_rc"
    if [[ $package_variant == metrics ]]; then
        python3 -B "$here/frame-history.py" --one "$INV_LOGDIR"
        if (( receiver )); then
            if [[ $requested_package == peer ]]; then
                python3 -B "$here/pipe-history.py" --full "$INV_LOGDIR"
            elif [[ $requested_package == packet ]]; then
                python3 -B "$here/port-history.py" --full "$INV_LOGDIR"
            elif [[ $requested_package == port ]]; then
                python3 -B "$here/signal-history.py" --full "$INV_LOGDIR"
            else
                python3 -B "$here/receiver.py" "$INV_LOGDIR"
            fi
        elif (( keys )); then
            python3 -B "$here/delete-route.py" "$INV_LOGDIR"
            python3 -B "$here/delete-summary.py" "$INV_LOGDIR"
            if [[ $requested_package == delkey ]]; then
                python3 -B "$here/delete-api.py" "$INV_LOGDIR"
                python3 -B "$here/route-detail.py" "$INV_LOGDIR"
                if (( owners )); then python3 -B "$here/dispatch.py" "$INV_LOGDIR"; fi
            fi
            python3 -B "$here/frame-events.py" --detail "$INV_LOGDIR"
        fi
    fi
    exit "$((rc || watch_rc))"
fi
shopt -s nullglob
logs=("$INV_LOGDIR"/autocad-*.log)
(( ${#logs[@]} == 1 )) || { echo "Expected one AutoCAD log in $INV_LOGDIR" >&2; exit 1; }
echo "watch_exit=$watch_rc"
if (( diagnose || flash )) && [[ -s $INV_LOGDIR/watch-finished ]]; then
    python3 -B "$here/close-summary.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/close-summary.txt"
    if (( flash )); then
        gap_status=0
        python3 -B "$here/handoff-check.py" "$INV_LOGDIR" || gap_status=$?
        echo "gap_check_exit=$gap_status"
    fi
elif [[ $mode == dialogs && -f $INV_LOGDIR/windows.txt ]]; then
    python3 -B "$here/dialogs.py" "$INV_LOGDIR" | tee "$INV_LOGDIR/dialogs.txt"
elif [[ -f $INV_LOGDIR/windows.txt ]]; then
    python3 -B "$here/roles.py" "$INV_LOGDIR/windows.txt" "${logs[0]}" | tee "$INV_LOGDIR/summary.txt"
fi
exit "$((rc || watch_rc))"

)

batch=
if [[ $mode != repeat && $mode != normal && $mode != dim ]]; then
    run_acad
    exit
fi
exec 9>"$work/auto-repeat.lock"
flock -w 10 9 || {
    echo "Trial lock busy. Close any running trial before retrying." >&2
    if command -v fuser >/dev/null; then fuser -v "$work/auto-repeat.lock" >&2 || true; fi
    exit 1
}
batch="$(mktemp -d "$work/repeat.XXXXXX")"
echo "batch=$batch"
for ((i=1; i<=runs; i++)); do
    if [[ $mode == repeat ]] && (( i > 1 )); then
        read -r -p "Enter to start the next session, q to finish: " answer || break
        [[ -z $answer ]] || break
    fi
    echo "run=$i/$runs" | tee -a "$batch/summary.txt"
    run_acad 9>&- | tee -a "$batch/summary.txt"
done
echo "summary=$batch/summary.txt"
