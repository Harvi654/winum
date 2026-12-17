#!/usr/bin/env bash
# Run in Bash on the KDE Wayland desktop.
set -euo pipefail
umask 077
: "${ORDER_WORK:?Set ORDER_WORK to the new trial directory on /mnt/nvme}"
ORDER_WORK="$(realpath -e "$ORDER_WORK")"
[[ "$ORDER_WORK" == /mnt/nvme/* ]] || { echo "Use a directory on /mnt/nvme." >&2; exit 1; }
diag="$(dirname "$(realpath "$0")")"
cd "$ORDER_WORK"
if [[ ${1:-} == inspect ]]; then
    exec python3 "$diag/observations.py" "$ORDER_WORK"
fi
if [[ ${1:-} == timing ]]; then
    exec python3 "$diag/timing.py" "$ORDER_WORK"
fi
run=48698137703
repo=Harvi654/winum
base=144ea4e5aedb584794ced4f9b818ab5baf76158a
name=winum-11.23-2-x86_64
mkdir -p tmp
export TMPDIR="$ORDER_WORK/tmp"

verify_info() {
    grep -Fxq "trial-base:  $base" "$1"
    grep -Eq '^commit: +e01445d[0-9a-f]*$' "$1"
    local patch
    for patch in d3dcompiler-blob-part-root-signature win32u-blank-separator-chars winewayland-client-subsurface-zorder win32u-cursor-foreign-process winewayland-remote-child-zorder; do
        grep -Eq "^[[:xdigit:]]{16}  ${patch}[.]patch$" "$1" || return 1
    done
}

if [[ ${1:-} == prepare ]]; then
    gh run download "$run" -R "$repo" -n remote-child-order-wine -D package
    (cd package && sha256sum -c "$name.tar.xz.sha256")
    (cd package && printf '%s  %s\n' 2abec8e4d5736fb74fc7a9e76456ddf62298b1a0b3378d9c1d390ab12af4dc72 "$name.tar.xz" | sha256sum -c -)
    tar -xf "package/$name.tar.xz"
    cmp "package/BUILDINFO" "$name/BUILDINFO"
    verify_info "$name/BUILDINFO"
    echo "Verified run $run, release base $base and candidate overlay."
    gh run download 48734295768 -R "$repo" -n measure-bundle -D gl
    gh run download 48439517925 -R "$repo" -n measure-bundle -D vk
    (cd gl && sha256sum -c SHA256SUMS)
    (cd vk && sha256sum -c SHA256SUMS)
    exit
fi
case ${1:-} in gl|gl-rgba8|vk|acad|acad-trace) ;; *) echo 'Usage: trial.sh prepare|inspect|timing|gl|gl-rgba8|vk|acad|acad-trace' >&2; exit 2 ;; esac
verify_info "$name/BUILDINFO"
: "${WAYLAND_DISPLAY:?Start this from the KDE Wayland session}"
unset DISPLAY
export PATH="$ORDER_WORK/$name/bin:$PATH"
export WINELOADER="$ORDER_WORK/$name/bin/wine"
export WINESERVER="$ORDER_WORK/$name/bin/wineserver"
export WINEDEBUG=-all
if [[ $1 == gl || $1 == gl-rgba8 || $1 == vk ]]; then
    gl_args=(--separate-helper)
    gl_bundle="$ORDER_WORK/gl"
    if [[ $1 == gl-rgba8 ]]; then
        gl_bundle="$(mktemp -d "$ORDER_WORK/rgba8-bundle.XXXXXX")"
        gh run download 50106415672 -R "$repo" -n measure-bundle -D "$gl_bundle"
        (cd "$gl_bundle" && sha256sum -c SHA256SUMS)
        gl_args+=(--rgba8)
    fi
    export WINEPREFIX="$(mktemp -d "$ORDER_WORK/$1-prefix.XXXXXX")"
    "$WINELOADER" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
    dir="$WINEPREFIX/drive_c/order"
    mkdir "$dir"
    cd "$dir"
    if [[ $1 != vk ]]; then
        "$WINELOADER" reg add 'HKCU\Software\Wine\AppDefaults\order-helper.exe\X11 Driver' /v EmulateModeset /t REG_SZ /d y /f
        for arch in x86_64 i686; do
            cp "$gl_bundle/visible-child-$arch.exe" visible-child.exe
            cp visible-child.exe order-helper.exe
            rc=0
            WINEDEBUG='-all,+pid,trace+wgl,err+wgl' timeout -k 5 90 "$WINELOADER" 'C:\order\visible-child.exe' "${gl_args[@]}" >"$WINEPREFIX/$arch.out" 2>"$WINEPREFIX/$arch.log" || rc=$?
            tr -d '\r' <"$WINEPREFIX/$arch.out" | grep -E '^(phase=|measurement=|producer_format=)' || true
            printf '%s exit=%d hidden_drops=%d incomplete_fbo=%d\n' "$arch" "$rc" "$(grep -cF 'Discarding hidden remote frame' "$WINEPREFIX/$arch.log" || true)" "$(grep -cF 'glCheckFramebufferStatus returned' "$WINEPREFIX/$arch.log" || true)"
            "$WINESERVER" -k 2>/dev/null || true
            "$WINESERVER" -w
        done
    else
        cp "$ORDER_WORK/vk/present-stack-vk-x86_64.exe" "$ORDER_WORK/vk/present-drag-vk-x86_64.exe" .
        vk() {
            local label="$1" rc=0
            shift
            printf '%s\n' "$label"
            "$WINELOADER" "$@" >"$WINEPREFIX/$label.log" 2>&1 || rc=$?
            tr -d '\r' <"$WINEPREFIX/$label.log" | grep -E 'before B:|with B:|destroyed after [0-9]+ presents|helper process ended|layered popup:|^summary:|^FAIL' || true
            printf '%s exit=%d\n' "$label" "$rc"
        }
        stack='C:\order\present-stack-vk-x86_64.exe'
        for placement in plain raise nested foreign; do
            args=()
            if [[ $placement != plain ]]; then args+=("$placement"); fi
            vk "$placement" "$stack" manual "${args[@]}"
        done
        vk layered 'C:\order\present-drag-vk-x86_64.exe' child layered
    fi
    exit
fi
export WINEPREFIX=/mnt/nvme/acad-wl
export INV_PREFIX="$WINEPREFIX"
export INV_WINE=system
export INV_PRODUCT=autocad
export INV_APP=autocad
export INV_EXPERIMENTAL_PRODUCTS=1
export WINEDLLOVERRIDES='concrt140=native,builtin'
export WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl
export WINEDEBUG='-all,+pid,trace+loaddll,err+wgl'
if [[ $1 == acad-trace ]]; then
    export WINEDEBUG="$WINEDEBUG,+timestamp,acad.exe:trace+win,acad.exe:trace+waylanddrv,acad.exe:trace+wgl,acad.exe:trace+d3dkmt,msedgewebview2.exe:trace+d3dkmt"
fi
test -d "$WINEPREFIX/drive_c"
test -r "$HOME/inventor-on-linux/scripts/launch.sh"
export INV_LOGDIR="$(mktemp -d "$ORDER_WORK/acad.XXXXXX")"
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
printf 'launcher_exit=%d\n' "$rc" >"$ORDER_WORK/summary.txt"
awk '/loaddll:.*winewayland\.drv/{w++} /loaddll:.*winex11\.drv/{x++} /glCheckFramebufferStatus returned/{f++} END{printf "winewayland_loads=%d x11_loads=%d incomplete_fbo=%d\n",w,x,f}' "${logs[0]}" >>"$ORDER_WORK/summary.txt"
if [[ $1 == acad-trace ]]; then
    python3 "$diag/observations.py" "${logs[0]}" >>"$ORDER_WORK/summary.txt"
fi
cat "$ORDER_WORK/summary.txt"
