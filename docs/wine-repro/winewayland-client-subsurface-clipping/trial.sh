#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
set -euo pipefail
umask 077
unset GH_TOKEN
: "${WAYLAND_DISPLAY:?Run in the Plasma Wayland session}"
case ${1:-x86_64} in
    x86_64|i686) arch=${1:-x86_64} ;;
    *) echo 'Usage: trial.sh [x86_64|i686]' >&2; exit 2 ;;
esac
repo=Harvi654/winum
work="$(mktemp -d /mnt/nvme/clip-kde.XXXXXX)"
name=winum-11.23-2-x86_64
echo "work=$work"
cd "$work"
gh run download 50122134381 -R "$repo" -n client-clip-wine -D package
gh run download 50115057738 -R "$repo" -n measure-bundle -D bundle
echo "9b6c5bcb491ad81fef86e800cc7625a9e8fbca63a8deb73dcb46728a3112f5b0  package/$name.tar.xz" | sha256sum -c -
echo '7de476102041f5caa1dfa7a0b4c2b725f46afd765462ace3ae337c68fa8e1ffc  bundle/SHA256SUMS' | sha256sum -c -
(cd bundle && sha256sum -c SHA256SUMS)
tar -xf "package/$name.tar.xz"
info="$name/BUILDINFO"
grep -E '^commit: +f0475d2[0-9a-f]*$' "$info"
grep -Fx 'trial-base:  144ea4e5aedb584794ced4f9b818ab5baf76158a' "$info"
grep -A1 '  winewayland-client-subsurface-zorder.patch$' "$info" | grep -F 'winewayland-client-subsurface-clipping.patch'
grep -F 'win32u-cursor-foreign-process.patch' "$info"

unset DISPLAY WINEARCH WINEPATH WINEDLLPATH
export WINEPREFIX="$work/prefix"
export PATH="$work/$name/bin:$PATH"
export WINELOADER="$work/$name/bin/wine"
export WINESERVER="$work/$name/bin/wineserver"
export WINEDLLOVERRIDES='mscoree,mshtml='
export WINEDEBUG=-all
cleanup() {
    "$WINESERVER" -k >/dev/null 2>&1 || true
    timeout 15 "$WINESERVER" -w >/dev/null 2>&1 || true
}
trap cleanup EXIT
"$WINELOADER" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f >setup.log 2>&1
"$WINESERVER" -w
mkdir "$WINEPREFIX/drive_c/clip"
cp "bundle/client-clip-$arch.exe" "$WINEPREFIX/drive_c/clip/probe.exe"
export WINEDEBUG=-all,+pid,trace+loaddll,err+waylanddrv
echo 'Press Space once AFTER each phase line, including restore-draw. Esc cancels.'
rc=0
"$WINELOADER" 'C:\clip\probe.exe' --step 2>driver.log | while IFS= read -r line; do
    printf '%s\n' "${line%$'\r'}"
done | tee phases.txt || rc=$?
count() { grep -Eic "$1" driver.log || true; }
wl="$(count 'winewayland[.]drv')"
x11="$(count 'winex11[.]drv')"
optional="err:waylanddrv:wayland_process_init Wayland compositor doesn't support optional zwlr_data_control_manager_v1 [(]clipboard functionality will be limited[)][[:space:]]*$"
clipboard="$(count "$optional")"
matches="$(count 'protocol error|no parent|out of buffer|err:waylanddrv:')"
errors=$((matches - clipboard))
echo "arch=$arch exit=$rc wayland=$wl x11=$x11 clipboard_optional=$clipboard errors=$errors"
(( rc == 0 && wl > 0 && x11 == 0 && errors == 0 ))
grep -Fxq 'measurement=complete samples=8 swaps=4' phases.txt
