#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
# In a disposable patch directory, assemble the trial without editing the checkout.
set -euo pipefail
out=${1:?new directory}
kind=${2:?baseline, candidate or package}
mkdir "$out"
cp patches/*.patch patches/series "$out/"
name=win32u-palette-broadcast.patch
patch=patches/candidates/win32u-palette-broadcast/$name
case $kind in
    baseline) sed '/^diff --git a\/dlls\/win32u\//,$d' "$patch" > "$out/$name" ;;
    candidate|package) cp "$patch" "$out/" ;;
    *) exit 2 ;;
esac
if [[ $kind == package ]]; then
    clip=ac9f5f3298cd68f5f8e56b655ba0af50d40c4458
    order=e01445dba19beef300b97699b41e6d1d093ef2c9
    dir=patches/candidates/winewayland-client-subsurface-clipping
    remote=winewayland-remote-child-zorder
    git show "$order:patches/candidates/$remote/$remote.patch" > "$out/$remote.patch"
    git show "$clip:$dir/winewayland-client-subsurface-clipping.patch" > "$out/winewayland-client-subsurface-clipping.patch"
    git show "$clip:$dir/remote/winewayland-remote-gl-clip.patch" > "$out/winewayland-remote-gl-clip.patch"
    git show "$clip:$dir/remote/series" | tail -n +2 > "$out/overlay"
    sed -i "/^winewayland-client-subsurface-zorder[.]patch$/r $out/overlay" "$out/series"
fi
echo "$name" >> "$out/series"
