#!/usr/bin/env bash
# Based on winum's remote order runner. AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
case ${1:-} in
    pause|waits|messages|palette|popup|activation) diag="$(realpath -e "$(dirname "$0")/pause.py")"
           command -v python3 >/dev/null ;;
    '') ;;
    *) echo "Usage: acad.sh [pause|waits|messages|palette|popup|activation]" >&2; exit 2 ;;
esac
unset GH_TOKEN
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
if [[ ${1:-} == palette || ${1:-} == popup || ${1:-} == activation ]]; then
    pkg=palette-50321031532
    if [[ ! -f $pkg/$archive || ! -f $pkg/$archive.sha256 ]]; then
        gh run download 50321031532 -R Harvi654/winum -n palette-wine -D "$pkg"
    fi
    (cd "$pkg" && grep -Ex "[0-9a-f]{64}  winum-11[.]23-2-x86_64[.]tar[.]xz" "$archive.sha256" | sha256sum -c -)
    commit=264edca
else
    pkg=package
    if [[ ! -f package/$archive ]]; then
        gh run download 50168231548 -R Harvi654/winum -n remote-clip-wine -D package
    fi
    echo "fed83e980cbf49f2247d4538ffb4e3a58539c982f04345c35fbf67c3536dcb96  package/$archive" | sha256sum -c -
    commit=ac9f5f3
fi
runtime="$(mktemp -d "$work/runtime.XXXXXX")"
tar -xf "$pkg/$archive" -C "$runtime"
info="$runtime/$name/BUILDINFO"
grep -E "^commit: +${commit}[0-9a-f]*$" "$info"
grep -Fx 'trial-base:  144ea4e5aedb584794ced4f9b818ab5baf76158a' "$info"
cat > "$runtime/expected" <<'END'
dc35aa6f5f142777 winewayland-client-subsurface-zorder.patch
f167465fb7688b04 winewayland-remote-child-zorder.patch
cb72ccfb0ca6df17 winewayland-client-subsurface-clipping.patch
32b48819c5867265 winewayland-remote-gl-clip.patch
6f6d0e4bb2d038ff win32u-cursor-foreign-process.patch
END
if [[ ${1:-} == palette || ${1:-} == popup || ${1:-} == activation ]]; then
    echo '0c93a76f7fef85e8 win32u-palette-broadcast.patch' >> "$runtime/expected"
fi
awk '/  winewayland-client-subsurface-zorder.patch$/ {show=1} show && /^[0-9a-f]+  .*\.patch$/ {print $1, $2}' "$info" | diff -u "$runtime/expected" -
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
export WINEDEBUG='-all,+pid,trace+loaddll,err+wgl,trace+clientclip,err+waylanddrv'
test -d "$WINEPREFIX/drive_c"
test -r "$HOME/inventor-on-linux/scripts/launch.sh"
export INV_LOGDIR="$(mktemp -d "$work/acad.XXXXXX")"
key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
reg() { LC_ALL=C WINEDEBUG=-all "$WINELOADER" reg "$@"; }
# The launcher runs its own prefix shutdown on exit. Do not mix live sessions.
timeout 5s "$WINESERVER" -w || { echo 'Close the previous acad-wl session first.' >&2; exit 1; }
echo "logs=$INV_LOGDIR"
restore_setting() {
    if bash "$restore"; then
        mv "$restore" "$INV_LOGDIR/restored.sh"
        echo 'registry=restored'
    else
        echo "Registry restore failed. Close AutoCAD and run bash $restore" >&2
        return 1
    fi
}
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
if [[ ${prior:-} != y ]]; then
    {
        printf '#!/usr/bin/env bash\nset -eu\nunset DISPLAY\n'
        printf 'export WINEPREFIX=%q WINESERVER=%q WINELOADER=%q WINEDEBUG=-all\n' "$WINEPREFIX" "$WINESERVER" "$WINELOADER"
        printf '%q ' "$WINELOADER" reg "${restore_cmd[@]}"
        printf '\n'
    } >"$restore"
    trap restore_setting EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    reg add "$key" /v EmulateModeset /t REG_SZ /d y /f >/dev/null
else
    echo 'registry=unchanged'
fi
rc=0
if [[ -n ${1:-} ]]; then
    echo 'AutoCAD input trace enabled. Only use test clicks and Esc, no private text.'
    export WINEDEBUG="$WINEDEBUG,+timestamp,acad.exe:trace+key,acad.exe:trace+cursor,acad.exe:trace+wgl,acad.exe:trace+d3dkmt,msedgewebview2.exe:trace+d3dkmt"
    if [[ $1 == popup || $1 == activation ]]; then
        export WINEDEBUG='-all,+pid,+timestamp,trace+loaddll,err+wgl,trace+clientclip,err+waylanddrv,acad.exe:trace+key,acad.exe:trace+waylanddrv'
        if [[ $1 == activation ]]; then
            export WINEDEBUG="$WINEDEBUG,acad.exe:trace+win"
        fi
    elif [[ $1 == messages || $1 == palette ]]; then
        export WINEDEBUG='-all,+pid,+timestamp,trace+loaddll,err+wgl,trace+clientclip,err+waylanddrv,acad.exe:trace+key,acad.exe:trace+msg,msedgewebview2.exe:trace+msg'
    elif [[ $1 == waits ]]; then
        export WINEDEBUG='-all,+pid,+timestamp,trace+loaddll,err+wgl,trace+clientclip,acad.exe:trace+key,acad.exe:trace+sync,acad.exe:trace+wgl,acad.exe:trace+waylanddrv,err+waylanddrv'
    fi
    python3 "$diag" launch "$INV_LOGDIR" "$HOME/inventor-on-linux/scripts/launch.sh" 2>"$INV_LOGDIR/launcher.txt" || rc=$?
else
    bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 || rc=$?
fi
if [[ -f $restore ]]; then
    trap - EXIT INT TERM
    restore_setting
fi
echo "launcher_exit=$rc"
shopt -s nullglob
logs=("$INV_LOGDIR"/autocad-*.log)
(( ${#logs[@]} == 1 )) || { echo "Expected one AutoCAD log in $INV_LOGDIR" >&2; exit 1; }
awk '
/loaddll:.*winewayland[.]drv/{wl++}
/loaddll:.*winex11[.]drv/{x++}
/glCheckFramebufferStatus returned/{f++}
/protocol error|no parent|out of buffer|wp_viewport.*error/{err++}
/:clientclip:.*remote bounds visible/{v++}
/:clientclip:.*remote bounds empty/{e++}
/:clientclip:.*remote bounds unavailable/{u++}
/:clientclip:.*remote viewport crop/{c++}
/:clientclip:.*remote viewport reset/{r++}
END {
    printf "wayland=%d x11=%d incomplete_fbo=%d protocol_matches=%d\n",wl,x,f,err
    printf "bounds_visible=%d bounds_empty=%d bounds_unavailable=%d crop=%d reset=%d\n",v,e,u,c,r
}' "${logs[0]}" | tee "$INV_LOGDIR/summary.txt"
if [[ ${1:-} == pause ]]; then
    python3 "$diag" report "$INV_LOGDIR" "${logs[0]}" | tee -a "$INV_LOGDIR/summary.txt"
fi
if [[ ${1:-} == waits ]]; then
    python3 -B "$(dirname "$diag")/waits.py" "${logs[0]}" | tee -a "$INV_LOGDIR/summary.txt"
fi
if [[ ${1:-} == messages || ${1:-} == palette ]]; then
    python3 -B "$(dirname "$diag")/messages.py" "${logs[0]}" | tee -a "$INV_LOGDIR/summary.txt"
fi
if [[ ${1:-} == activation ]]; then
    python3 -B "$(dirname "$diag")/popup.py" --activation "${logs[0]}" | tee -a "$INV_LOGDIR/summary.txt"
elif [[ ${1:-} == popup ]]; then
    python3 -B "$(dirname "$diag")/popup.py" "${logs[0]}" | tee -a "$INV_LOGDIR/summary.txt"
fi
if [[ ${1:-} == palette ]]; then
    python3 -B "$(dirname "$diag")/palette.py" "$INV_LOGDIR" | tee -a "$INV_LOGDIR/summary.txt"
fi
exit "$rc"
