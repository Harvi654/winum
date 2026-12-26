#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
repo=Harvi654/winum
name=winum-11.23-2-x86_64
root=$(realpath "${1:?usage: run.sh WORK_DIRECTORY [--download-only|--rgb10|--b01|--a01-b01|--a09|--a09-a19|--host-exit|--host-exit-v2|--host-exit-v3|--host-exit-v4|--host-exit-v5|--host-exit-v6|--host-exit-v7|--host-exit-v8] [--default-routing|--hide|--repaint|--auto|--n3|--n4|--n4a|--n4a-lock|--cycles]}")
program=k1
routing=forced
modes=(original alpha8)
auto=0
n3=0
n4=0
scenarios=(resume async ancestor sync destroy loss)
if [[ $# == 3 && $3 == --n4a && ( $2 == --a09-a19 || $2 == --host-exit || $2 == --host-exit-v2 || $2 == --host-exit-v3 || $2 == --host-exit-v4 || $2 == --host-exit-v[5678] ) ]]; then
    n4=2
    n3=1
    routing=default
    scenarios=(present-resume present-loss)
    if [[ $2 == --host-exit-v[345678] ]]; then scenarios+=(present-reparent); fi
    if [[ $2 == --host-exit-v[678] ]]; then scenarios+=(exit-slow presenter-loss); fi
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --n4a-lock && ( $2 == --a09-a19 || $2 == --host-exit || $2 == --host-exit-v2 || $2 == --host-exit-v3 || $2 == --host-exit-v4 || $2 == --host-exit-v[5678] ) ]]; then
    n4=3
    n3=1
    routing=default
    scenarios=(lock-resume lock-before lock-after)
    if [[ $2 == --host-exit-v[345678] ]]; then scenarios+=(lock-owned); fi
    if [[ $2 == --host-exit-v[78] ]]; then scenarios+=(lock-presenter); fi
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --cycles && $2 == --host-exit-v[5678] ]]; then
    n4=4
    n3=1
    routing=default
    scenarios=(quit kill locked slow)
    if [[ $2 == --host-exit-v[78] ]]; then scenarios+=(busy foreign vanish late reuse allowed denied); fi
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --n4 && ( $2 == --a09 || $2 == --a09-a19 ) ]]; then
    n4=1
    n3=1  # Same two Wine runtimes as N3.
    routing=default
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --n3 && ( $2 == --a09 || $2 == --a09-a19 || $2 == --download-only ) ]]; then
    auto=1
    n3=1
    routing=default
    modes=(move frame)
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --auto && ( $2 == --b01 || $2 == --a01-b01 || $2 == --download-only ) ]]; then
    auto=1
    routing=default
    modes=(original hide repaint)
    set -- "$1" "$2"
elif [[ $# == 3 && ( $3 == --hide || $3 == --repaint ) && ( $2 == --b01 || $2 == --a01-b01 || $2 == --download-only ) ]]; then
    program=k1-${3#--}
    routing=default
    modes=("${3#--}")
    set -- "$1" "$2"
elif [[ $# == 3 && $3 == --default-routing && ( $2 == --b01 || $2 == --a01-b01 ) ]]; then
    routing=default
    modes=(alpha8)
    set -- "$1" "$2"
fi
[[ -d $root && $# -le 2 && ( $# == 1 || $2 == --download-only || $2 == --rgb10 || $2 == --b01 || $2 == --a01-b01 || $n3 == 1 ) ]] || exit 2
here=$(dirname "$(realpath "$0")")
umask 077
trial=$(mktemp -d "$root/k1.XXXXXX")
if [[ -n ${K1_CACHE:-} ]]; then K1_CACHE=$(realpath "$K1_CACHE"); fi
cd "$trial"
echo "trial=$trial"
fetch_zip() {
    local id=$1 digest=$2 file=$3
    if [[ -n ${K1_CACHE:-} && -f $K1_CACHE/$file ]]; then
        cp --reflink=auto -- "$K1_CACHE/$file" "$file"
    else
        gh api "repos/$repo/actions/artifacts/$id/zip" > "$file"
    fi
    echo "$digest  $file" | sha256sum -c -
}
if [[ $n4 == 4 || ( $n4 -ge 2 && ${2:-} == --host-exit-v[678] ) ]]; then
    measure=k1-n4-cycles-3.zip
    fetch_zip 17888411183 1270ac6860ef4fb430d6188ea47eebe11ce282bf6c32107e1e7cf54abcd9fdc3 "$measure"
elif [[ $n4 -ge 2 && ${2:-} == --host-exit-v[345] ]]; then
    measure=k1-n4a-reparent.zip
    fetch_zip 17855503752 15affc65953375454c5d768554b48976100c19a90fc3ac2ebc4863c006337176 "$measure"
elif ((n4 == 3)); then
    measure=k1-n4a-lock.zip
    fetch_zip 17847684276 031744b64a1acd3302524e2efb5ee8bb2b045d77f8faa5c9b4cb8ad9b36b871c "$measure"
elif ((n4 == 2)); then
    measure=k1-n4a-witness.zip
    fetch_zip 17805521232 25b4d151b30f3d27772b861972513f0419b4f9ee183e2fe76a642fa13c3521ad "$measure"
elif ((n4)); then
    measure=k1-n4.zip
    fetch_zip 17803625099 c0506302df72b4914c21e503a277a71708873a558ff9030fb8739d043a1526c7 "$measure"
elif ((n3)); then
    measure=k1-n3.zip
    fetch_zip 17798383238 242e78d2990473d0801f8435b1c4f5048854d9db2c733cb906146aa6d55793a7 "$measure"
elif ((auto)); then
    measure=k1-auto.zip
    fetch_zip 17707407581 3bdfca86939ba7c1fd30fa5b63699a146185f2f9207e202fb1a9e2e25714fa85 "$measure"
elif [[ $program == k1-repaint ]]; then
    measure=k1-repaint.zip
    fetch_zip 17704659062 c84db5b66738e12ebc903bf0560287467be8db71615186936d4bc8c013787a21 "$measure"
elif [[ $program == k1-hide ]]; then
    fetch_zip 17703931366 87b2f3a29a92dea170a54fea596ae3f25211686d0dd892a8c2c5e446c5ca3889 k1-hide.zip
    measure=k1-hide.zip
else
    measure=measure.zip
    fetch_zip 17665918978 3165b51740058d1e47531198311086d65c23544c3086441c32222574d8b410b6 measure.zip
fi
python3 -m zipfile -e "$measure" bundle
(cd bundle && sha256sum -c SHA256SUMS)
if ((!n4)); then echo "windows=$trial/$measure"; fi
if [[ ${2:-} == --download-only ]]; then exit 0; fi
: "${WAYLAND_DISPLAY:?Start this test in a Wayland session}"
if ((auto)); then
    command -v spectacle >/dev/null && python3 -c 'from PIL import Image' && [[ -w /dev/shm ]] ||
        { echo 'Need KDE Spectacle, Python Pillow and writable /dev/shm.' >&2; exit 2; }
    echo 'Sampling active window only. Keep K1 focused and unobscured. Do not switch windows.'
fi
archive="$name.tar.xz"
variant=${2:-}
variant=${variant#--}
if [[ -n $variant ]]; then
    if ((n3)); then
        run=51661323775
        revision=29240992e1c35cfd2a63b8ba9b23217881761680
        workflow=test-k1-n3.yml
        if [[ $variant == host-exit ]]; then
            run=51675898810
            revision=0fd88eb5a22044c3ca2911eb6f48f6c1dbc9cfb5
            workflow=test-k1-host-exit.yml
        elif [[ $variant == host-exit-v2 ]]; then
            run=51787780796
            revision=88fab6e0fefa48eca96301148d085c6b838d48b0
            workflow=test-k1-host-exit-v2.yml
        elif [[ $variant == host-exit-v3 ]]; then
            run=51805720889
            revision=a2d91a26df001e74f3b2f44cf1097ef99d0f7461
            workflow=test-k1-host-exit-v3.yml
        elif [[ $variant == host-exit-v4 ]]; then
            run=51820788787
            revision=8c32d62982eeab4aeaeb39e17da6b81ff7acf2d2
            workflow=test-k1-host-exit-v4.yml
        elif [[ $variant == host-exit-v5 ]]; then
            run=51835333128
            revision=5292e27bc3896b7108e919a1abb78ad6d6948f1b
            workflow=test-k1-host-exit-v5.yml
        elif [[ $variant == host-exit-v6 ]]; then
            run=51856057158
            revision=c072780aa8288a020a122955e33aa01df37de246
            workflow=test-k1-host-exit-v6.yml
        elif [[ $variant == host-exit-v7 ]]; then
            run=51867036781
            revision=7f7cc8febde737aece04f153d80a16cd58b02596
            workflow=test-k1-host-exit-v7.yml
        elif [[ $variant == host-exit-v8 ]]; then
            run=51887040191
            revision=b338b3afb7083f4213f382069500c17a7e4350b1
            workflow=test-k1-host-exit-v8.yml
        fi
        endpoint="repos/$repo/actions/runs/$run"
        state=$(gh api "$endpoint" --jq '[.path,.head_sha,.conclusion] | join(" ")')
        if [[ $state != ".github/workflows/$workflow $revision success" ]]; then
            echo "K1 build $run is not ready or failed verification." >&2
            exit 1
        fi
        artifact=$(gh api "$endpoint/artifacts" --jq ".artifacts[] | select(.name == \"k1-$variant\" and .expired == false) | [.id,.digest] | @tsv")
        [[ $artifact =~ ^([0-9]+)[[:space:]]sha256:([a-f0-9]{64})$ ]] || exit 1
        id=${BASH_REMATCH[1]}
        digest=${BASH_REMATCH[2]}
    elif [[ $variant == rgb10 ]]; then
        run=51345097442
        revision=2f0c58ec4bd276d9fb67cdda12c7a3c0d339a74e
        id=17669859079
        digest=c962fe975249ff0ef26372391fccbbae1d2a139a6d944ab3b5a40c9d2bcb7f5f
    else
        run=51386864975
        revision=33c2ccafa77213d7e002c6cd0ebc04c49ab505a5
        if [[ $variant == b01 ]]; then
            id=17687014989
            digest=d1130a32f9276e6d3f8cc3eab2e092dc6ff8ba49c50ce76e36383dda7230e623
        else
            id=17688468087
            digest=6c5e4c5853974783eadcfc873b76b7d59ca7b8e1928218ffcfe281fa9cc03d41
        fi
    fi
    runtime_zip=runtime.zip
    if ((n3)); then runtime_zip="k1-$variant.zip"; fi
    fetch_zip "$id" "$digest" "$runtime_zip"
    python3 -m zipfile -e "$runtime_zip" .
    sha256sum -c "$archive.sha256"
    tar -xf "$archive"
    grep -Fx 'trial-base:  b70da6799a6f115b0f900c2ad6c8a446880e4e9a' "$name/BUILDINFO"
    grep -Fx 'bce5c1d726400bd0  win32u-rgb10-framebuffer.patch' "$name/BUILDINFO"
    commit=$(awk '$1 == "commit:" {print $2}' "$name/BUILDINFO")
    [[ $commit =~ ^[a-f0-9]{7,40}$ && $revision == "$commit"* ]] || exit 1
    if [[ $variant != rgb10 ]]; then
        grep -Fx '0b699fc19e911caf  winewayland-gl-other-process.patch' "$name/BUILDINFO"
        if ((n3)); then
            grep -Fx '2ed6dc81af7fc053  win32u-remote-frame-handoff.patch' "$name/BUILDINFO"
            grep -Fx '3a06503a2a896bb9  k1-n3-trace.patch' "$name/BUILDINFO"
            if [[ $variant == host-exit ]]; then
                grep -Fx '382f17094b7b22fa  win32u-swapchain-host-exit.patch' "$name/BUILDINFO"
            elif [[ $variant == host-exit-v2 ]]; then
                grep -Fx '070cfb93511b4e90  server-keyed-mutex-handle-owner.patch' "$name/BUILDINFO"
                grep -Fx 'bb2031efdb98608c  win32u-swapchain-host-exit.patch' "$name/BUILDINFO"
            elif [[ $variant == host-exit-v[345678] ]]; then
                server=2d035f92b32cf930
                if [[ $variant == host-exit-v4 ]]; then server=f19e335b3e838da3; fi
                if [[ $variant == host-exit-v[5678] ]]; then server=c453de070d9b5b04; fi
                exit_patch=81110ee84a91ff1a
                if [[ $variant == host-exit-v6 ]]; then
                    exit_patch=d29818a5e58f5bfa
                    grep -Fx 'da1b426233386ce2  win32u-swapchain-orphans.patch' "$name/BUILDINFO"
                elif [[ $variant == host-exit-v[78] ]]; then
                    exit_patch=d103369f4778374a
                    orphans=b67c96621b990997
                    if [[ $variant == host-exit-v8 ]]; then
                        orphans=fdbf9ce9cc5593bd
                        grep -Fx '8bbe00e55d5fa0cb  server-d3dkmt-fence-waiters.patch' "$name/BUILDINFO"
                    fi
                    grep -Fx "$orphans  win32u-swapchain-orphans.patch" "$name/BUILDINFO"
                    grep -Fx '2e4bb7ac84fa64fb  win32u-remote-gl-hidden-swap.patch' "$name/BUILDINFO"
                fi
                grep -Fx "$server  server-keyed-mutex-handle-owner.patch" "$name/BUILDINFO"
                grep -Fx '208ef9b7688b3b37  server-keyed-mutex-64bit-key.patch' "$name/BUILDINFO"
                grep -Fx "$exit_patch  win32u-swapchain-host-exit.patch" "$name/BUILDINFO"
            fi
            if [[ $variant == a09-a19 || $variant == host-exit* ]]; then
                grep -Fx '3a27777d3a3a4fdf  win32u-presenter.patch' "$name/BUILDINFO"
            elif grep -Fq 'win32u-presenter.patch' "$name/BUILDINFO"; then
                exit 1
            fi
        fi
        if [[ $variant == a01-b01 || $n3 == 1 ]]; then
            grep -Fx 'f167465fb7688b04  winewayland-remote-child-zorder.patch' "$name/BUILDINFO"
        elif grep -Fq 'winewayland-remote-child-zorder.patch' "$name/BUILDINFO"; then
            echo "Unexpected A01 patch" >&2
            exit 1
        fi
    fi
    echo "runtime=$variant run=$run commit=$commit" | tee "$trial/summary.txt"
else
    if [[ -f $root/$archive ]]; then
        archive="$root/$archive"
    else
        gh release download winum-11.23-2 -R "$repo" -p "$archive"
    fi
    printf '%s  %s\n' 21a7a57e5cce86ad3bf727d64e23e2be292952c7a39c4bd641eb5eb60d0a6262 "$archive" | sha256sum -c -
    tar -xf "$archive"
    echo 'runtime=release version=11.23-2' | tee "$trial/summary.txt"
fi
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH WAYLAND_DEBUG
export PATH="$trial/$name/bin:$PATH"
export WINELOADER="$trial/$name/bin/wine" WINESERVER="$trial/$name/bin/wineserver"
export WINEPREFIX="$trial/prefix" WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml=' WINEDEBUG=-all
test -x "$WINELOADER" && test -x "$WINESERVER" || exit 1
cleanup() {
    "$WINESERVER" -k 2>/dev/null || true
    timeout 15 "$WINESERVER" -w || true
}
trap cleanup EXIT
"$WINELOADER" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
if [[ $routing == forced ]]; then
    "$WINELOADER" reg add 'HKCU\Software\Wine\AppDefaults\order-helper.exe\X11 Driver' /v EmulateModeset /t REG_SZ /d y /f
fi
echo "helper_routing=$routing" | tee -a "$trial/summary.txt"
timeout 30 "$WINESERVER" -w
cd "$WINEPREFIX/drive_c"
failed=0
if ((n4)); then
    for arch in x86_64 i686; do
        if ((n4 == 4)); then program=k1-cycles; else program=k1-n4; fi
        cp "$trial/bundle/$program-$arch.exe" k1.exe
        cp k1.exe order-helper.exe
        for mode in "${scenarios[@]}"; do
            echo "arch=$arch scenario=$mode" | tee -a "$trial/summary.txt"
            rc=0
            if ((n4 == 4)); then
                observer=(timeout -k 3 120 python3 -B "$here/cycles.py" "$mode")
            else
                observer=(timeout -k 3 40 python3 -B "$here/n4.py" "$mode" "$variant")
            fi
            "${observer[@]}" "$trial/$arch-$mode.log" | tee -a "$trial/summary.txt" || rc=$?
            cleanup
            timeout 15 "$WINESERVER" -w
            if ((rc)); then
                echo "incomplete=$arch/$mode observer_exit=$rc" | tee -a "$trial/summary.txt"
                failed=1
                # The cycles do not depend on each other.
                ((n4 == 4)) || break
            fi
        done
    done
    echo "observer_failed=$failed" | tee -a "$trial/summary.txt"
    echo "summary=$trial/summary.txt"
    exit "$failed"
fi
run_case() {
    local arch=$1 mode=$2 option=$3 rc=0 log="$trial/$2/$1.log"
    cp "$trial/bundle/$program-$arch.exe" k1.exe
    cp k1.exe order-helper.exe
    echo "arch=$arch mode=$mode. Keep the scene unobscured."
    launch_probe() {
        MESA_DEBUG=1 WAYLAND_DEBUG=client WINEDEBUG='-all,+pid,trace+loaddll,trace+wgl,fixme+wgl,warn+wgl,err+wgl,err+waylanddrv,trace+d3dkmt,warn+d3dkmt,err+d3dkmt,trace+waylanddrv,trace+win' \
            timeout -k 5 90 "$WINELOADER" 'C:\k1.exe' "$option" 2>"$log"
    }
    if ((auto)); then
        launch_probe | timeout -k 2 98 python3 -B "$here/capture.py" "$mode" > "$trial/$mode/$arch.out" || rc=$?
    else
        launch_probe > "$trial/$mode/$arch.out" || rc=$?
    fi
    cleanup
    timeout 15 "$WINESERVER" -w
    {
        echo "arch=$arch mode=$mode exit=$rc"
        tr -d '\r' < "$trial/$mode/$arch.out" | grep -E '^(case=|measurement=|diagnostic=|visual=|visual_status=|visual_local_remote_diffs=)' || true
        for pattern in winewayland.drv winex11.drv 'Created external swapchain' 'place_above('; do
            printf '%s count=%s\n' "$pattern" "$(grep -icF "$pattern" "$log" || true)"
        done
    } | tee -a "$trial/summary.txt"
    if [[ $routing == default ]] && ! grep -Fq 'toplevel belongs to another process, presenting remotely' "$log"; then
        echo 'Missing B01 routing trace.' >&2
        failed=1
    fi
    if ((rc)) || ! grep -qiF winewayland.drv "$log" || grep -qiF winex11.drv "$log" ||
       ! grep -qF 'Created external swapchain' "$log"; then
        echo 'Remote Wayland measurement incomplete.' >&2
        failed=1
    fi
}
for mode in "${modes[@]}"; do
    if ((auto)); then
        program=k1
        if [[ $mode != original ]]; then program=k1-$mode; fi
    fi
    mkdir "$trial/$mode"
    option=--separate-helper
    if [[ $mode == alpha8 ]]; then option=--alpha-helper; fi
    for arch in x86_64 i686; do
        run_case "$arch" "$mode" "$option"
    done
    echo "trace=$mode" | tee -a "$trial/summary.txt"
    python3 -B "$here/trace.py" "$trial/$mode" | tee -a "$trial/summary.txt"
    if ((n3)); then
        python3 -B "$here/n3.py" "$trial/$mode" "$variant" | tee -a "$trial/summary.txt" || failed=1
    fi
done
if ((auto)); then
    grep -E '^(runtime=|n3=|arch=.*exit=|visual=|visual_status=|visual_local_remote_diffs=)' "$trial/summary.txt" > "$trial/colors.txt"
    echo "run_failed=$failed" | tee -a "$trial/colors.txt" "$trial/summary.txt"
    echo "colors=$trial/colors.txt"
elif [[ $program == k1-repaint ]]; then
    echo 'Record green, hidden, hidden-yellow, shown and blue in each scene.'
    python3 -B "$here/visibility.py" "$trial" | tee -a "$trial/summary.txt"
elif [[ $program == k1-hide ]]; then
    echo 'Check all four phases in each scene. Report unchanged phases too.'
elif [[ $routing == default ]]; then
    python3 -B "$here/restack.py" "$trial" | tee -a "$trial/summary.txt"
elif [[ $variant == b01 || $variant == a01-b01 ]]; then
    python3 -B "$here/order.py" "$trial" | grep -E '^(mode=|events=)|create sub=| above | below |queue_call|release_call|attach=wl_buffer' | tee -a "$trial/summary.txt"
fi
echo "summary=$trial/summary.txt"
exit "$failed"
