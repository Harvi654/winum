#!/usr/bin/env bash
# Run in Bash on the KDE Wayland desktop.
set -euo pipefail
umask 077
diag="$(cd "$(dirname "$(realpath "${BASH_SOURCE[0]}")")" && pwd)"
: "${GL_WORK:?Set GL_WORK to the new trial directory on /mnt/nvme}"
GL_WORK="$(realpath -e "$GL_WORK")"
[[ "$GL_WORK" == /mnt/nvme/* ]] || { echo "Use a directory on /mnt/nvme." >&2; exit 1; }
cd "$GL_WORK"
run=48676761292
repo=Harvi654/winum
base=144ea4e5aedb584794ced4f9b818ab5baf76158a
name=winum-11.23-2-x86_64
mkdir -p tmp
export TMPDIR="$GL_WORK/tmp"

verify_info() {
    grep -Fxq "trial-base:  $base" "$1"
    grep -Eq '^commit: +230e2de[0-9a-f]*$' "$1"
    local patch
    for patch in d3dcompiler-blob-part-root-signature win32u-blank-separator-chars winewayland-client-subsurface-zorder win32u-cursor-foreign-process remote-gl-owner-trace; do
        grep -Eq "^[[:xdigit:]]{16}  ${patch}[.]patch$" "$1" || return 1
    done
}

if [[ ${1:-} == prepare ]]; then
    gh run download "$run" -R "$repo" -n remote-gl-owner-wine -D package
    (cd package && sha256sum -c "$name.tar.xz.sha256")
    tar -xf "package/$name.tar.xz"
    cmp "package/BUILDINFO" "$name/BUILDINFO"
    verify_info "$name/BUILDINFO"
    echo "Verified run $run, release base $base and debug overlay."
    exit
fi
[[ ${1:-} == acad ]] || { echo 'Usage: trial.sh prepare|acad' >&2; exit 2; }
verify_info "$name/BUILDINFO"
: "${WAYLAND_DISPLAY:?Start this from the KDE Wayland session}"
unset DISPLAY
export PATH="$GL_WORK/$name/bin:$PATH"
export WINELOADER="$GL_WORK/$name/bin/wine"
export WINESERVER="$GL_WORK/$name/bin/wineserver"
export WINEPREFIX=/mnt/nvme/acad-wl
export INV_PREFIX="$WINEPREFIX"
export INV_WINE=system
export INV_PRODUCT=autocad
export INV_APP=autocad
export INV_EXPERIMENTAL_PRODUCTS=1
export WINEDLLOVERRIDES='concrt140=native,builtin'
export WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl
export WINEDEBUG='-all,+timestamp,+pid,trace+remote_gl,err+wgl,trace+loaddll'
test -d "$WINEPREFIX/drive_c"
test -r "$HOME/inventor-on-linux/scripts/launch.sh"
mkdir "$GL_WORK/acad"
export INV_LOGDIR="$GL_WORK/acad"
key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
reg() { LC_ALL=C WINEDEBUG=-all "$WINELOADER" reg "$@"; }
# The launcher runs its own prefix shutdown on exit. Do not mix live sessions.
timeout 5s "$WINESERVER" -w || { echo 'Close the previous acad-wl session first.' >&2; exit 1; }
restore="$INV_LOGDIR/restore-registry.sh"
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
    trap 'bash "$restore" >/dev/null || { echo "Registry restore failed. Run: bash $restore" >&2; exit 1; }' EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    reg add "$key" /v EmulateModeset /t REG_SZ /d y /f >/dev/null
fi
rc=0
bash "$HOME/inventor-on-linux/scripts/launch.sh" >/dev/null 2>&1 || rc=$?
if [[ -f $restore ]]; then
    bash "$restore" >/dev/null
    trap - EXIT INT TERM
fi
shopt -s nullglob
logs=("$INV_LOGDIR"/autocad-*.log)
(( ${#logs[@]} == 1 )) || { echo "Expected one AutoCAD log, found ${#logs[@]}." >&2; exit 1; }
printf 'launcher_exit=%d\n' "$rc" >"$GL_WORK/summary.txt"
python3 "$diag/summary.py" "${logs[0]}" >>"$GL_WORK/summary.txt"
cat "$GL_WORK/summary.txt"
