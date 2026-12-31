#!/usr/bin/env bash
# trial-tree.sh OUTPUT [VARIANT]
# Writes a winum tree whose patches/series is the one of a trial build, to build it from source, for example with Nix:
#   --override-input winum path:OUTPUT --override-input winum-install path:OUTPUT
# The patches are put together by the step of test-pr14-comparison.yml that the build uses, so both have the same. It fetches pull request 14 from
# GitHub. Run it in a clone of winum. AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -euo pipefail
[[ $# == 1 || $# == 2 ]] || { echo 'Usage: trial-tree.sh OUTPUT [VARIANT]' >&2; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
out="$(realpath -m -- "$1")"
workflow="$repo/.github/workflows/test-pr14-comparison.yml"
[[ ! -e $out ]] || { echo 'Choose a new output directory' >&2; exit 2; }
current="$(sed -n 's/^ *variant: \[\(.*\)\]$/\1/p' "$workflow")"
export VARIANT="${2:-$current}"
eval "$(sed -n 's/^ *\(BASE\|PR14\): *\([0-9a-f]\{40\}\)$/export \1=\2/p' "$workflow")"
: "${BASE:?}" "${PR14:?}"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
git clone -q --shared -- "$repo" "$work/winum"
git -C "$work/winum" remote set-url origin https://github.com/Harvi654/winum
export GITHUB_WORKSPACE="$work/winum" HOME="$work"
# the lines of the step, without their indentation
awk '/- name: Assemble trial in a disposable directory/ { step = 1; next }
     step && /^ *run: \|$/ { body = 1; next }
     body && /^      - / { exit }
     body { print substr($0, 11) }' "$workflow" > "$work/assemble.sh"
grep -q '^mkdir trial$' "$work/assemble.sh"
(cd "$work/winum" && bash -e "$work/assemble.sh" > "$work/log" 2>&1) || { tail -5 "$work/log" >&2; exit 1; }
mkdir -p -- "$out/patches"
cp -r -- "$repo/wine" "$out/"
sed 's/[[:space:]]*#.*//; /^[[:space:]]*$/d' "$work/winum/trial/series" > "$out/patches/series"
while read -r patch; do cp -- "$work/winum/trial/$patch" "$out/patches/"; done < "$out/patches/series"
echo "$out: $VARIANT, $(wc -l < "$out/patches/series") patches, series $(cd "$out/patches" && xargs cat < series | sha256sum | cut -c1-12)"
