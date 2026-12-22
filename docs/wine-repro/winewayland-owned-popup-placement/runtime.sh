# Sourced by the two desktop checks. AI-assisted (Codex), LGPL-2.1-or-later.
# Select the package before any prefix or registry changes.
popup_runtime() {
    local mode=$1 dest=$2 run artifact commit pkg file info
    local name=winum-11.23-2-x86_64
    case "$mode" in
        baseline) run=50321031532 artifact=palette-wine commit=264edca pkg=palette-50321031532 ;;
        candidate) run=50490039904 artifact=popup-wine commit=0f42b82 pkg=popup-wine-50490039904 ;;
        move) run=50505100670 artifact=popup-move-wine commit=2b0f1e5 pkg=popup-move-50505100670 ;;
        modal) run=50520123223 artifact=popup-modal-wine commit=d2569db pkg=popup-modal-50520123223 ;;
        cancel) run=50529789772 artifact=popup-cancel-wine commit=2c34475 pkg=popup-cancel-50529789772 ;;
        flash) run=50537552413 artifact=popup-flash-debug commit=ec0b75e pkg=popup-flash-50537552413 ;;
        handoff) run=50543201010 artifact=popup-handoff-debug commit=d13a6ba pkg=popup-handoff-50543201010 ;;
        vkclip) run=50632456684 artifact=vk-clip-debug commit=272cbe3 pkg=vk-clip-50632456684 ;;
        bounds) run=50639954068 artifact=vk-bounds-debug commit=47d22d2 pkg=vk-bounds-50639954068 ;;
        vkclip2) run=50648078995 artifact=vk-clip-v2-debug commit=accf346 pkg=vk-clip-v2-50648078995 ;;
        vkclip3) run=50663240292 artifact=vk-clip-v3-debug commit=f660d13 pkg=vk-clip-v3-50663240292 ;;
        workarea) run=50677980728 artifact=max-frame-debug commit=32db64f pkg=max-frame-50677980728 ;;
        packet) run=50864182529 artifact=port-source-debug commit=be91a7c pkg=port-source-50864182529 ;;
        fallback) run=51082554554 artifact=empty-fallback commit=9b6b87c pkg=empty-fallback-51082554554 ;;
        wrap) run=51103800309 artifact=forced-wrap commit=5c982e6 pkg=forced-wrap-51103800309 ;;
        rect) run=51106205670 artifact=edit-rect commit=8190ece pkg=edit-rect-51106205670 ;;
        editcost) run=51069290907 artifact=edit-cost commit=2479491 pkg=edit-cost-51069290907 ;;
        clean) run=50909429730 artifact=webview-clean commit=185bd83 pkg=webview-clean-50909429730 ;;
        slots|presenter) run=50896831913 artifact=webview-$mode-debug commit=67c1800 pkg=webview-$mode-50896831913 ;;
        remote|finish) run=50886367636 artifact=webview-$mode-debug commit=fcd8b24 pkg=webview-$mode-50886367636 ;;
        peer) run=50873192454 artifact=pipe-peer-debug commit=a845910 pkg=pipe-peer-50873192454 ;;
        port) run=50837325512 artifact=completion-wait-debug commit=ab092a4 pkg=completion-wait-50837325512 ;;
        ime) run=50823553988 artifact=ime-delete-debug commit=b349110 pkg=ime-delete-50823553988 ;;
        phase) run=50811892887 artifact=reply-phase-debug commit=5e920dd pkg=reply-phase-50811892887 ;;
        delkey) run=50797231003 artifact=delete-translation-debug commit=75d330e pkg=delete-translation-50797231003 ;;
        metrics) run=50786729916 artifact=frame-metrics-debug commit=c225d00 pkg=frame-metrics-50786729916 ;;
        clientframe) run=50772726009 artifact=client-frame-debug commit=db51934 pkg=client-frame-50772726009 ;;
        keepframe) run=50684088600 artifact=keep-frame-debug commit=77d1438 pkg=keep-frame-50684088600 ;;
        *) echo "Use baseline, candidate, move, modal, cancel, flash, handoff, vkclip, bounds, vkclip2, vkclip3, workarea, keepframe, clientframe, metrics, delkey, phase, ime, port, packet, peer, remote, finish, slots, presenter, clean, fallback, wrap, rect or editcost." >&2; return 2 ;;
    esac
    local webview=$mode
    if [[ $mode == slots || $mode == presenter ]]; then mode=finish; fi
    if [[ $mode == remote || $mode == finish ]]; then mode=peer; fi
    local requested=$mode
    unset WINUM_FRAME_TRIAL WINUM_CLIENT_FRAME WINUM_WORK_RECT
    if [[ $mode == metrics || $mode == delkey || $mode == phase || $mode == ime || $mode == port || $mode == packet || $mode == peer ]]; then mode=vkclip3; fi
    if [[ $mode == clientframe ]]; then mode=keepframe; fi
    if [[ $mode == keepframe ]]; then mode=workarea; fi
    if [[ $mode == workarea ]]; then mode=vkclip3; fi
    local variant=$mode
    if [[ $mode == vkclip2 || $mode == vkclip3 ]]; then mode=bounds; fi
    file="$name.tar.xz"
    if [[ ! -f $pkg/$file ]]; then
        gh run download "$run" -R Harvi654/winum -n "$artifact" -D "$pkg"
    fi
    if [[ $mode == baseline ]]; then
        echo "8e8e04a05fe191933c30a5f02768e572d729ac9d7560e96825d60bae3bd037fd  $pkg/$file" | sha256sum -c -
    else
        (cd "$pkg" && grep -Ex '[0-9a-f]{64}  winum-11[.]23-2-x86_64[.]tar[.]xz' "$file.sha256" | sha256sum -c -)
    fi
    tar -xf "$pkg/$file" -C "$dest"
    info="$dest/$name/BUILDINFO"
    grep -E "^commit: +${commit}[0-9a-f]*$" "$info"
    grep -Fx 'trial-base:  144ea4e5aedb584794ced4f9b818ab5baf76158a' "$info"
    if [[ $mode == clean || $mode == fallback || $mode == wrap || $mode == rect || $mode == editcost ]]; then
        local manifest
        manifest="$(dirname "${BASH_SOURCE[0]}")/../../../patches/candidates/wayland-presenter-clean/manifest"
        if [[ $mode == editcost ]]; then
            { cat "$manifest"; echo "a59b17eb1191bd32 edit-cost.patch"; echo "51d3227dfa3c31fc edit-v6-cost.patch"; echo "47da0566a7142d47 shape-cost.patch"; } > "$dest/expected-edit"
            manifest="$dest/expected-edit"
        elif [[ $mode == wrap || $mode == rect ]]; then
            { cat "$manifest"; echo "bd985c6a6e100228 gdi32-empty-fallback.patch"; echo "3f814688f163326b comctl32-edit-forced-wrap.patch"; } > "$dest/expected-wrap"
            manifest="$dest/expected-wrap"
            if [[ $mode == rect ]]; then echo "e59c3ff8ebda1961 comctl32-edit-rect.patch" >> "$manifest"; fi
        elif [[ $mode == fallback ]]; then
            { cat "$manifest"; echo "bd985c6a6e100228 gdi32-empty-fallback.patch"; } > "$dest/expected-fallback"
            manifest="$dest/expected-fallback"
        fi
        awk '/  winewayland-client-subsurface-zorder.patch$/ {show=1} show && /^[0-9a-f]+  .*\.patch$/ {print $1, $2}' "$info" | diff -u "$manifest" - || return 1
        echo "verified=$webview run=$run"
        return 0
    fi
    cat > "$dest/expected" <<'END'
dc35aa6f5f142777 winewayland-client-subsurface-zorder.patch
f167465fb7688b04 winewayland-remote-child-zorder.patch
cb72ccfb0ca6df17 winewayland-client-subsurface-clipping.patch
32b48819c5867265 winewayland-remote-gl-clip.patch
6f6d0e4bb2d038ff win32u-cursor-foreign-process.patch
0c93a76f7fef85e8 win32u-palette-broadcast.patch
END
    if [[ $mode != baseline ]]; then
        echo '5012204b6b5c9965 winewayland-owned-popup-placement.patch' >> "$dest/expected"
    fi
    if [[ $mode == move || $mode == modal || $mode == cancel || $mode == flash || $mode == handoff || $mode == vkclip || $mode == bounds ]]; then
        echo '457db848dcbe744d winewayland-owned-subsurface-move.patch' >> "$dest/expected"
    fi
    if [[ $mode == modal || $mode == cancel || $mode == flash || $mode == handoff || $mode == vkclip || $mode == bounds ]]; then
        echo '78c4d3525cbcd79d winewayland-disabled-owned-popup.patch' >> "$dest/expected"
    fi
    if [[ $mode == cancel || $mode == flash || $mode == handoff || $mode == vkclip || $mode == bounds ]]; then
        echo '146249393f796172 winewayland-popup-dialog-hide.patch' >> "$dest/expected"
    fi
    if [[ $mode == flash || $mode == handoff || $mode == vkclip || $mode == bounds ]]; then
        echo '28ead97c669a8265 open-flash.patch' >> "$dest/expected"
    fi
    if [[ $mode == handoff || $mode == vkclip || $mode == bounds ]]; then
        echo '2ed6dc81af7fc053 win32u-remote-frame-handoff.patch' >> "$dest/expected"
    fi
    if [[ $mode == vkclip || $mode == bounds ]]; then
        if [[ $variant == vkclip2 || $variant == vkclip3 ]]; then
            echo '8bb8bc3ddf8f8514 win32u-vulkan-swapchain-extent.patch' >> "$dest/expected"
        else
            echo '4871aa8c0ad1a769 win32u-vulkan-swapchain-extent.patch' >> "$dest/expected"
        fi
        if [[ $variant == vkclip3 ]]; then
            echo 'e24556c1d3de402d winewayland-vulkan-child-clipping.patch' >> "$dest/expected"
        else
            echo '2be0222275e8bbb9 winewayland-vulkan-child-clipping.patch' >> "$dest/expected"
        fi
    fi
    if [[ $variant == vkclip3 ]]; then
        echo '3d4411a1f494f6ae vk-bounds.patch' >> "$dest/expected"
    elif [[ $mode == bounds ]]; then
        echo '8ba56ff7ebe5bcbd vk-bounds.patch' >> "$dest/expected"
    fi
    if [[ $requested == workarea || $requested == keepframe || $requested == clientframe ]]; then
        echo '23b2032202724e7d work-area.patch' >> "$dest/expected"
    fi
    if [[ $requested == keepframe || $requested == clientframe ]]; then
        echo '13d06c8bcd91d7bd keep-frame.patch' >> "$dest/expected"
    fi
    if [[ $requested == metrics || $requested == delkey || $requested == phase || $requested == ime || $requested == port || $requested == packet || $requested == peer ]]; then
        echo 'e6d47035f3a81c44 primary-work.patch' >> "$dest/expected"
        echo 'a6ca264e172b58ae configure-frame.patch' >> "$dest/expected"
        echo 'b130341793e92a2f metric-client.patch' >> "$dest/expected"
        if [[ $requested == delkey || $requested == phase || $requested == ime || $requested == port || $requested == packet || $requested == peer ]]; then
            echo "7e85225b66e1273d winewayland-delete-translation.patch" >> "$dest/expected"
            if [[ $requested == phase || $requested == ime || $requested == port || $requested == packet || $requested == peer ]]; then echo "684d779e58069938 reply-phase.patch" >> "$dest/expected"; fi
            if [[ $requested == ime || $requested == port || $requested == packet || $requested == peer ]]; then echo "b96a3320852b4535 ime-delete.patch" >> "$dest/expected"; fi
            if [[ $requested == port || $requested == packet || $requested == peer ]]; then echo "205c660f6bcd734b completion-wait.patch" >> "$dest/expected"; fi
            if [[ $requested == packet || $requested == peer ]]; then echo "080e14eba1e28e89 port-source.patch" >> "$dest/expected"; fi
            if [[ $requested == peer ]]; then echo "d148ce0dc4578ed7 pipe-peer.patch" >> "$dest/expected"; fi
        fi
    fi
    if [[ $webview == remote || $webview == finish || $webview == slots || $webview == presenter ]]; then
        echo '0b699fc19e911caf winewayland-gl-other-process.patch' >> "$dest/expected"
        if [[ $webview != remote ]]; then
            echo 'f8f74f8b73078afb win32u-remote-swapchain-finish.patch' >> "$dest/expected"
        fi
    fi
    if [[ $webview == slots || $webview == presenter ]]; then
        echo 'f908387fcaafd23a slot-wait.patch' >> "$dest/expected"
        if [[ $webview == presenter ]]; then
            echo '5c4f15bec39e0eaf presenter.patch' >> "$dest/expected"
        fi
    fi
    if [[ $requested == clientframe ]]; then
        echo '7102a1e3f0efd2b6 client-frame.patch' >> "$dest/expected"
    fi
    awk '/  winewayland-client-subsurface-zorder.patch$/ {show=1} show && /^[0-9a-f]+  .*\.patch$/ {print $1, $2}' "$info" | diff -u "$dest/expected" -
    if [[ $requested == workarea || $requested == keepframe || $requested == clientframe ]]; then export WINUM_FRAME_TRIAL=1920x1040; fi
    echo "verified=$webview run=$run"
}
