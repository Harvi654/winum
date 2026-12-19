#!/usr/bin/env bash
# Adapted from the clipping trial at 6153cbb. AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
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
pkg=palette-50321031532
if [[ ! -f $pkg/$archive ]]; then
    gh run download 50321031532 -R Harvi654/winum -n palette-wine -D "$pkg"
fi
echo "8e8e04a05fe191933c30a5f02768e572d729ac9d7560e96825d60bae3bd037fd  $pkg/$archive" | sha256sum -c -
commit=264edca
bundle="$work/popup-50487893530"
if [[ ! -f $bundle/SHA256SUMS ]]; then
    gh run download 50487893530 -R Harvi654/winum -n measure-bundle -D "$bundle"
fi
(cd "$bundle" && sha256sum -c SHA256SUMS && grep -F 'commit 50a0787' README.txt)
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
0c93a76f7fef85e8 win32u-palette-broadcast.patch
END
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
test -t 0 || { echo "Use an interactive terminal."; exit 1; }
command -v python3 >/dev/null
test -r "$here/roles.py"
folder=$(mktemp -d "$WINEPREFIX/drive_c/popup.XXXXXX")
cp "$bundle/owned-popup-x86_64.exe" "$folder/"
exe="C:\\${folder##*/}\\owned-popup-x86_64.exe"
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
export WINEDEBUG='-all,+pid,+timestamp,trace+loaddll,err+waylanddrv,acad.exe:trace+waylanddrv'
bash "$HOME/inventor-on-linux/scripts/launch.sh" >"$INV_LOGDIR/launcher.txt" 2>&1 &
launcher=$!
echo "When the drawing is ready, return here and press Enter. Do not enter private data."
read -r || true
watch_rc=0
if kill -0 "$launcher" 2>/dev/null; then
    echo "45 seconds. Switch to AutoCAD, open A, then Options, then Cancel."
    (cd "$folder" && WINEDEBUG=-all "$WINELOADER" "$exe" watch) >"$INV_LOGDIR/windows.txt" 2>"$INV_LOGDIR/watch.err" || watch_rc=$?
    echo "Watch finished. Close AutoCAD."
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
shopt -s nullglob
logs=("$INV_LOGDIR"/autocad-*.log)
(( ${#logs[@]} == 1 )) || { echo "Expected one AutoCAD log in $INV_LOGDIR" >&2; exit 1; }
echo "watch_exit=$watch_rc"
if [[ -f $INV_LOGDIR/windows.txt ]]; then
    python3 -B "$here/roles.py" "$INV_LOGDIR/windows.txt" "${logs[0]}" | tee "$INV_LOGDIR/summary.txt"
fi
exit "$((rc || watch_rc))"
