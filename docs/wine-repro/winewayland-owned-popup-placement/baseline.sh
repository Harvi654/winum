#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
set -euo pipefail
umask 077
unset GH_TOKEN
: "${CLIP_WORK:?Set CLIP_WORK to the remote-clip directory}"
work=$(realpath -e "$CLIP_WORK")
[[ $work == /mnt/nvme/* ]] || exit 2
cd "$work"
bundle="$work/popup-50489041148"
if [[ ! -f $bundle/SHA256SUMS ]]; then
    gh run download 50489041148 -R Harvi654/winum -n measure-bundle -D "$bundle"
fi
(cd "$bundle" && sha256sum -c SHA256SUMS && grep -F 'commit edf2c6c' README.txt)
echo "bundle=$bundle"
if [[ ${1:-} == bundle ]]; then exit 0; fi
: "${WAYLAND_DISPLAY:?Use a Plasma Wayland terminal}"
name=winum-11.23-2-x86_64
archive=palette-50321031532/$name.tar.xz
if [[ ! -f $archive ]]; then
    gh run download 50321031532 -R Harvi654/winum -n palette-wine -D palette-50321031532
fi
echo "8e8e04a05fe191933c30a5f02768e572d729ac9d7560e96825d60bae3bd037fd  $archive" | sha256sum -c -
trial=$(mktemp -d "$work/popup-base.XXXXXX")
echo "trial=$trial"
tar -xf "$archive" -C "$trial"
grep -E '^commit: +264edca[0-9a-f]*$' "$trial/$name/BUILDINFO"
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH
export PATH="$trial/$name/bin:$PATH"
export WINELOADER="$trial/$name/bin/wine"
export WINESERVER="$trial/$name/bin/wineserver"
export WINEPREFIX="$trial/prefix"
export WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml='
export WINEDEBUG=-all
stop_server() {
    "$WINESERVER" -k 2>/dev/null || true
    "$WINESERVER" -w
}
trap stop_server EXIT
"$WINELOADER" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
stop_server
cd "$WINEPREFIX/drive_c"
failed=0
for arch in x86_64 i686; do
    cp "$bundle/owned-popup-$arch.exe" .
    log="$trial/$arch.log"
    rc=0
    WINEDEBUG='-all,+pid,trace+loaddll,trace+waylanddrv' timeout 90s "$WINELOADER" "C:\\owned-popup-$arch.exe" >"$log" 2>&1 || rc=$?
    echo "$arch exit=$rc"
    awk '
      /:loaddll:.*winewayland[.]drv/{wl++}
      /:loaddll:.*winex11[.]drv/{x++}
      /protocol error|no parent|out of buffer/{err++}
      /:WAYLAND_WindowPosChanged hwnd /{
          split($0,a," hwnd "); split(a[2],b," "); hwnd=b[1]
          split($0,a,"new_rects [{] window "); split(a[2],b,", client")
          rect[hwnd]=b[1]
      }
      /:wayland_surface_update_state_toplevel hwnd=|:wayland_win_data_update_wayland_state hwnd=.* subsurface owner=/{
          split($0,a," hwnd="); split(a[2],b," "); hwnd=b[1]
          role=($0 ~ /subsurface owner=/ ? "sub" : "top")
          if (last[hwnd]!=role && rect[hwnd]!="") {
              printf "role W%d %s %s\n", (hwnd in id ? id[hwnd] : (id[hwnd]=++n)),role,rect[hwnd]
              last[hwnd]=role
          }
      }
      /^(phase=|application_style=|measurement=)/{sub(/\r$/,""); print}
      /^measurement=complete samples=8/{done=1}
      END{printf "wayland=%d x11=%d protocol_matches=%d\n",wl,x,err; if(!wl||x||err||!done)exit 1}
    ' "$log" || failed=1
    if (( rc )); then failed=1; fi
done
exit "$failed"
