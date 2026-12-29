#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# Makes a copy of this repository whose patches/series has the msi and short name candidates at its end, for a trial
# build. The series of this repository is not changed, and the copy is never pushed.
#
#   bash scripts/make-trial.sh msi|msi-ntdll NEWDIR
#
#   msi        patches/series and the msi candidates
#   msi-ntdll  the same and ntdll-short-name-extension
#
# The copy is one commit on top of HEAD, so scripts/build-wine.sh, scripts/make-wine-source.sh and
# scripts/test-series.sh work in it as they are. Its build is named <version>-<build>-trial-<variant>: a trial is not a
# release, and its patches have not passed all validation levels (see their pages in patches/candidates/).
set -euo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
variant="${1:?msi or msi-ntdll}" new="${2:?new directory}"
case "$variant" in
    msi)       topics=(msi-related-products msi-enum-components-speed msi-stubs) ;;
    msi-ntdll) topics=(msi-related-products msi-enum-components-speed ntdll-short-name-extension msi-stubs) ;;
    *) echo "variant: msi or msi-ntdll" >&2; exit 2 ;;
esac
[ ! -e "$new" ] || { echo "$new is there already" >&2; exit 1; }
commit="$(git -C "$HERE" rev-parse HEAD)"
date="$(git -C "$HERE" log -1 --format=%cI "$commit")"
git clone -q --no-checkout "$HERE" "$new"
git -C "$new" checkout -q --detach "$commit"
cd "$new"

# shellcheck disable=SC1091
source scripts/lib/wine-patches.sh
echo "# trial, not a release: candidates of $commit" >> patches/series
for topic in "${topics[@]}"; do
    names="$(wine_series "patches/candidates/$topic")"
    for name in $names; do
        [ ! -e "patches/$name" ] || { echo "patches/$name is there already" >&2; exit 1; }
        cp "patches/candidates/$topic/$name" "patches/$name"
        echo "$name" >> patches/series
    done
    # A test of patches/tests-first that goes to the place where a candidate has its own: the candidate brings the same
    # test for the new place. It has to add exactly the same lines.
    for file in "patches/candidates/$topic/tests-first/"*.patch; do
        [ -e "$file" ] || continue
        old="patches/tests-first/${file##*/}"
        cmp -s <(grep '^[+-]' "$old" | grep -v '^\(+++\|---\) ') <(grep '^[+-]' "$file" | grep -v '^\(+++\|---\) ') ||
            { echo "$file is not the same test as $old" >&2; exit 1; }
        cp "$file" "$old"
    done
done
sed -i -E "s/^(WINUM_BUILD=\"?[0-9]+)/\1-trial-$variant/" wine/version.env
grep -q "trial-$variant" wine/version.env || { echo "wine/version.env has no build number" >&2; exit 1; }
export GIT_AUTHOR_DATE="$date" GIT_COMMITTER_DATE="$date"
git add patches wine/version.env
git -c user.name=winum-trial -c user.email=trial@invalid -c commit.gpgsign=false \
    commit -q -m "Trial $variant of $commit, never pushed"
echo "trial $variant of $commit: $(wine_series patches | wc -l) patches, $(wine_series "$HERE/patches" | wc -l) of them from patches/series"
