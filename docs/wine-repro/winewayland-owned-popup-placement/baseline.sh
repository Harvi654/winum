#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
source "$here/runtime.sh"
unset GH_TOKEN
: "${CLIP_WORK:?Set CLIP_WORK to the remote-clip directory}"
work=$(realpath -e "$CLIP_WORK")
[[ $work == /mnt/nvme/* ]] || exit 2
cd "$work"
case ${2:-popup} in
    popup) run=50489041148 commit=edf2c6c probe=owned-popup samples=8 ;;
    move) run=50504957504 commit=83f958c probe=owned-move samples=3 ;;
    alpha) run=50505905218 commit=f200e72 probe=owned-alpha samples=3 ;;
    modal) run=50519424525 commit=4665a19 probe=owned-modal samples=10 ;;
    cancel) run=50529679802 commit=29c303c probe=owned-cancel samples=10 ;;
    vk-clip) run=50626976648 commit=cac6d44 probe=vk-clip samples=5 ;;
    max-frame) run=50677423168 commit=8d4ce50 probe=max-frame samples=8 ;;
    edge-hit|edge8) run=50691266255 commit=1c6e351 probe=edge-hit samples=5 ;;
    delete-key) run=50795383705 commit=307ee07 probe=delete-key samples=7 ;;
    edit-wrap) run=51042794565 commit=ffedde6 probe=edit-wrap samples=30 ;;
    edit-long) run=51045255088 commit=a43966c probe=edit-long samples=14 ;;
    edit-control) run=51082400582 commit=35f8e0d probe=edit-control samples=6 ;;
    edit-metrics) run=51100774523 commit=6de0a19 probe=edit-metrics samples=8 ;;
    edit-boundary) run=51103577218 commit=57d9688 probe=edit-boundary samples=12 ;;
    *) exit 2 ;;
esac
bundle="$work/popup-$run"
if [[ ! -f $bundle/SHA256SUMS ]]; then
    gh run download "$run" -R Harvi654/winum -n measure-bundle -D "$bundle"
fi
(cd "$bundle" && sha256sum -c SHA256SUMS && grep -F "commit $commit" README.txt)
echo "bundle=$bundle"
if [[ ${1:-} == bundle ]]; then exit 0; fi
: "${WAYLAND_DISPLAY:?Use a Plasma Wayland terminal}"
name=winum-11.23-2-x86_64
trial=$(mktemp -d "$work/popup-test.XXXXXX")
echo "trial=$trial"
popup_runtime "${1:-baseline}" "$trial"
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
if [[ ${2:-} == edge8 ]]; then
    # Positive widths are pixels. Wine adds SM_CXDLGFRAME (3 at 96 DPI).
    "$WINELOADER" reg add 'HKCU\Control Panel\Desktop\WindowMetrics' /v BorderWidth /t REG_SZ /d 5 /f
fi
stop_server
cd "$WINEPREFIX/drive_c"
failed=0
for arch in x86_64 i686; do
    cp "$bundle/$probe-$arch.exe" .
    log="$trial/$arch.log"
    rc=0
    debug='-all,+pid,trace+loaddll,trace+waylanddrv'
    if [[ $probe == edit-boundary || $probe == edit-metrics || $probe == edit-control || $probe == edit-wrap || $probe == edit-long ]]; then debug='-all,+pid,trace+loaddll'; fi
    if [[ ${1:-} == editcost && $probe == edit-long ]]; then debug+=",trace+editcost,trace+editv6,trace+shapeprobe"; fi
    WINEDEBUG="$debug" timeout 90s "$WINELOADER" "C:\\$probe-$arch.exe" >"$log" 2>&1 || rc=$?
    echo "$arch exit=$rc"
    if [[ ${1:-} == editcost && $probe == edit-long ]]; then
        python3 -B "$here/edit-cost.py" "$log" || failed=1
    fi
    if [[ ( ${1:-} == workarea || ${1:-} == keepframe ) && $probe == max-frame ]]; then
        awk -f "$here/check-work.awk" "$log" || failed=1
    fi
    awk -v samples="$samples" '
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
      /^(FAIL|watch=|phase=|case=|application_style=|measurement=)/{sub(/\r$/,""); print}
      samples==3 && /:wayland_surface_reconfigure_subsurface hwnd=/ {
          if (match($0,/rect=[(][^ ]+/)) print "send " substr($0,RSTART,RLENGTH)
      }
      $1=="measurement=complete" && $2==("samples=" samples){done=1}
      END{printf "wayland=%d x11=%d protocol_matches=%d\n",wl,x,err; if(!wl||x||err||!done)exit 1}
    ' "$log" || failed=1
    if [[ ${2:-} == edge8 ]]; then
        python3 -B "$here/../winewayland-maximized-frame/check-routing.py" "$log" || failed=1
    fi
    if [[ $probe == delete-key && ( ${1:-} == delkey || ${1:-} == phase || ${1:-} == ime ) ]]; then
        python3 -B "$here/../winewayland-delete-translation/check.py" "$log" || failed=1
    fi
    if (( rc )); then failed=1; fi
done
if [[ $probe == vk-clip ]]; then
    python3 -B "$here/../winewayland-vulkan-child-clipping/destinations.py" "$trial"
fi
exit "$failed"
