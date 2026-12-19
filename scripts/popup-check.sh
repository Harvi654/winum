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
