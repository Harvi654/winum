#!/usr/bin/env bash
# Run submit.exe with the published winum and with the measurement build.
# AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
umask 077
repo=Harvi654/winum
run=51837997475
revision=f7e8f9b85d46ada8e602462d18e04aff1d7ebba6
name=winum-11.23-2-x86_64
base_sha=21a7a57e5cce86ad3bf727d64e23e2be292952c7a39c4bd641eb5eb60d0a6262
root=$(realpath "${1:?usage: run.sh WORK_DIRECTORY}")
trial=$(mktemp -d "$root/vk-mutex.XXXXXX")
echo "trial=$trial"
cd "$trial"
state=$(gh api "repos/$repo/actions/runs/$run" --jq '[.path,.head_sha,.conclusion] | join(" ")')
if [[ $state != ".github/workflows/build-vulkan-keyed-mutex.yml $revision success" ]]; then
    echo "Build $run is not ready or failed verification." >&2
    exit 1
fi
artifact=$(gh api "repos/$repo/actions/runs/$run/artifacts" --jq '.artifacts[] | select(.name == "vulkan-keyed-mutex" and .expired == false) | [.id,.digest] | @tsv')
[[ $artifact =~ ^([0-9]+)[[:space:]]sha256:([a-f0-9]{64})$ ]] || exit 1
gh api "repos/$repo/actions/artifacts/${BASH_REMATCH[1]}/zip" > build.zip
echo "${BASH_REMATCH[2]}  build.zip" | sha256sum -c -
mkdir build released measure
bsdtar -xf build.zip -C build
(cd build && sha256sum -c SHA256SUMS)
tar -xf "build/$name.tar.xz" -C measure
gh release download winum-11.23-2 -R "$repo" -p "$name.tar.xz" -D released
echo "$base_sha  released/$name.tar.xz" | sha256sum -c -
tar -xf "released/$name.tar.xz" -C released
export WINEDLLOVERRIDES='mscoree,mshtml=;winemenubuilder.exe=d' WINEDEBUG=-all
for wine in released measure; do
    export WINEPREFIX=$trial/prefix-$wine
    bin=$trial/$wine/$name/bin
    "$bin/wineboot" -i > "$wine-boot.txt" 2>&1
    for arch in x86_64 i686; do
        out=$wine-$arch.txt
        rc=0
        timeout 280 "$bin/wine" "build/submit-$arch.exe" 2>&1 | tr -d '\r' > "$out" || rc=$?
        { echo "wine=$wine arch=$arch exit=$rc"; cat "$out"; } >> summary.txt
    done
    "$bin/wineserver" -k || true
done
echo "summary=$trial/summary.txt"
