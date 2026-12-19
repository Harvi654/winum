# Sourced in the disposable KWin test harness. AI-assisted (Codex), LGPL-2.1-or-later.
popup_check()
{
    local arch=$1 log="$OUTDIR/popup-$1.out" result=0
    start_compositor "popup-$arch" || return 1
    WINEDEBUG='-all,+pid,trace+loaddll,trace+waylanddrv' timeout -k 5 60 ./wine \
        "$HERE/probes/owned-popup-$arch.exe" > "$log" 2>&1 || result=1
    ./server/wineserver -w
    stop_compositor "popup-$arch"
    tr -d '\r' < "$log" | grep -E '^phase=|^application_style=|^measurement='
    grep -q 'winewayland[.]drv' "$log" || result=1
    grep -q 'measurement=complete samples=8' "$log" || result=1
    grep -q 'application_style=16080000/00000000' "$log" || result=1
    if grep -Ei 'protocol error|no parent|out of buffer' "$log"; then result=1; fi
    if [[ $VARIANT == candidate ]]; then
        grep -q 'phase=active-restack .*active=self focus=edit .*edit_len=1' "$log" || result=1
        grep -q 'phase=nested .*active=strip focus=edit' "$log" || result=1
        for phase in owned-menu application-menu captioned unowned; do
            grep -q "phase=$phase .*active=self .*hit_self=1" "$log" || result=1
        done
    fi
    echo "$arch popup result=$result compositor_ended=$COMP_ENDED"
    [[ $result == 0 && $COMP_ENDED == 0 ]]
}
popup_check x86_64 || rc=1
popup_check i686 || rc=1

move_check()
{
    local arch=$1 log="$OUTDIR/move-$1.out" result=0
    start_compositor "move-$arch" || return 1
    WINEDEBUG='-all,+pid,trace+loaddll,trace+waylanddrv' timeout -k 5 60 ./wine \
        "$HERE/probes/owned-move-$arch.exe" > "$log" 2>&1 || result=1
    ./server/wineserver -w
    stop_compositor "move-$arch"
    tr -d '\r' < "$log" | grep -E '^phase=|^measurement=|:wayland_surface_reconfigure_subsurface hwnd='
    grep -q 'winewayland[.]drv' "$log" || result=1
    grep -q 'measurement=complete samples=3 uploads=2' "$log" || result=1
    if grep -Ei 'protocol error|no parent|out of buffer' "$log"; then result=1; fi
    # This is a driver request check at scale 1, not a pixel measurement.
    if [[ $VARIANT == candidate ]]; then
        awk '/^phase=grow / {grow=1}
             grow && /:wayland_surface_reconfigure_subsurface hwnd=.* rect=\(0,-160\)-\(320,0\)/ {sent=1}
             /^phase=move-quiet / {ok=sent; grow=0}
             END {exit !ok}' "$log" || result=1
    fi
    echo "$arch move result=$result compositor_ended=$COMP_ENDED"
    [[ $result == 0 && $COMP_ENDED == 0 ]]
}
move_check x86_64 || rc=1
move_check i686 || rc=1

modal_check()
{
    local arch=$1 probe=$2 log="$OUTDIR/$2-$1.out" result=0
    start_compositor "$probe-$arch" || return 1
    WINEDEBUG='-all,+pid,trace+loaddll,trace+waylanddrv' timeout -k 5 60 ./wine \
        "$HERE/probes/owned-$probe-$arch.exe" > "$log" 2>&1 || result=1
    ./server/wineserver -w
    stop_compositor "$probe-$arch"
    tr -d '\r' < "$log" | grep -E '^case=|^phase=|^measurement='
    grep -q 'winewayland[.]drv' "$log" || result=1
    grep -q 'measurement=complete samples=10' "$log" || result=1
    if grep -Ei 'protocol error|no parent|out of buffer' "$log"; then result=1; fi
    if [[ $probe == cancel ]]; then
        [[ $(grep -c '^phase=hidden-live owner=strip ' "$log") == 2 ]] || result=1
    fi
    awk -v variant="$VARIANT" '
        /:WAYLAND_WindowPosChanged hwnd / {
            split($0,a," hwnd "); split(a[2],b," ")
            strip[b[1]]=index($0,"window (120,440)-(600,476)")
            dialog[b[1]]=index($0,"window (240,160)-(500,340)")
        }
        /:wayland_surface_update_state_toplevel hwnd=|:wayland_win_data_update_wayland_state hwnd=.* subsurface owner=/ {
            split($0,a," hwnd="); split(a[2],b," "); h=b[1]
            if ($0 ~ /subsurface owner=/) {if (strip[h]) sub_seen[h]=1}
            else {if (strip[h]) promoted++; if (dialog[h]) top_seen[h]=1}
        }
        END {
            printf "strip_sub=%d strip_top=%d dialog_top=%d\n", length(sub_seen),promoted,length(top_seen)
            if (length(sub_seen)!=2 || length(top_seen)!=2 || (variant=="candidate" && promoted)) exit 1
        }' "$log" || result=1
    echo "$arch $probe result=$result compositor_ended=$COMP_ENDED"
    [[ $result == 0 && $COMP_ENDED == 0 ]]
}
for probe in modal cancel; do
    modal_check x86_64 "$probe" || rc=1
    modal_check i686 "$probe" || rc=1
done
