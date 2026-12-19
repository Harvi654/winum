#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
# Reconstruct the verified 264edca trial without changing patches/series.
set -euo pipefail
out=${1:?new directory}
kind=${2:?baseline or candidate}
palette=264edcae8b1dc658c918a710104faaa57b9fa38e
clip=ac9f5f3298cd68f5f8e56b655ba0af50d40c4458
order=e01445dba19beef300b97699b41e6d1d093ef2c9
dir=patches/candidates/winewayland-client-subsurface-clipping
remote=winewayland-remote-child-zorder
name=winewayland-owned-popup-placement
mkdir "$out"
cp patches/*.patch patches/series "$out/"
git show "$order:patches/candidates/$remote/$remote.patch" > "$out/$remote.patch"
git show "$clip:$dir/winewayland-client-subsurface-clipping.patch" > "$out/winewayland-client-subsurface-clipping.patch"
git show "$clip:$dir/remote/winewayland-remote-gl-clip.patch" > "$out/winewayland-remote-gl-clip.patch"
git show "$clip:$dir/remote/series" | tail -n +2 > "$out/overlay"
sed -i "/^winewayland-client-subsurface-zorder[.]patch$/r $out/overlay" "$out/series"
git show "$palette:patches/candidates/win32u-palette-broadcast/win32u-palette-broadcast.patch" > "$out/win32u-palette-broadcast.patch"
echo win32u-palette-broadcast.patch >> "$out/series"
case "$kind" in
    baseline) ;;
    candidate)
        cp "patches/candidates/$name/$name.patch" "$out/"
        cat "patches/candidates/$name/series" >> "$out/series" ;;
    *) exit 2 ;;
esac
