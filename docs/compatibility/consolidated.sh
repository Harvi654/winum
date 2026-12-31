#!/usr/bin/env bash
# consolidated.sh OUTPUT
# Writes a winum tree whose patches/series is the one of the consolidated build on Wine 11.23: the released patches, those of pull request 14
# and the candidates, in the order of patches/candidates/consolidated/series. The workflow builds from it, and it can be given to Nix:
#   --override-input winum path:OUTPUT --override-input winum-install path:OUTPUT
# It fetches pull request 14 from GitHub if it isn't here. Run it in a clone of winum. AI-assisted (Claude), original code; LGPL-2.1-or-later.
set -euo pipefail
[[ $# == 1 ]] || { echo 'Usage: consolidated.sh OUTPUT' >&2; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
out="$(realpath -m -- "$1")"
list="$repo/patches/candidates/consolidated/series"
pr14=eac71115ef7f4fd8d334d70876a4a6a5e5d4d629
[[ ! -e $out ]] || { echo 'Choose a new output directory' >&2; exit 2; }
git -C "$repo" cat-file -e "$pr14^{commit}" 2>/dev/null || git -C "$repo" fetch -q --no-tags https://github.com/Harvi654/winum "$pr14"
mkdir -p -- "$out/patches"
cp -r -- "$repo/wine" "$repo/scripts" "$out/"
add() { # NAME, the patch comes from stdin
    [[ ! -e $out/patches/$1 ]] || { echo "$1 is there twice" >&2; exit 1; }
    cat > "$out/patches/$1"
    echo "$1" >> "$out/patches/series"
}
declare -A left=()
while read -r kind name sum; do
    case "$kind" in
        ''|'#'*) ;;
        without) left[$name]=1 ;;
        released)
            while read -r patch; do
                if [[ -n ${left[$patch]:-} ]]; then unset "left[$patch]"; continue; fi
                add "$patch" < "$repo/patches/$patch"
            done < <(sed 's/[[:space:]]*#.*//; /^[[:space:]]*$/d' "$repo/patches/series")
            [[ ${#left[@]} == 0 ]] || { echo "not released: ${!left[*]}" >&2; exit 1; } ;;
        pr14)
            git -C "$repo" show "$pr14:patches/candidates/$name/$name.patch" | add "$name.patch"
            echo "$sum  $out/patches/$name.patch" | sha256sum -c --quiet - ;;
        candidate) add "${name##*/}" < "$repo/patches/candidates/$name" ;;
        *) echo "Unknown line: $kind $name" >&2; exit 1 ;;
    esac
done < "$list"
echo "$out: $(wc -l < "$out/patches/series") patches, series $(cd "$out/patches" && xargs cat < series | sha256sum | cut -c1-12)"
