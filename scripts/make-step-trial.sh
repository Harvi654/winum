#!/bin/bash
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# Makes the commit of a branch that is only there to be built: a Wayland trial of topic/compatibility-guide, and the msi
# and short name candidates after it. Nothing is copied by hand: the Wayland part comes from the commands of the
# workflow that builds that trial, read from the same commit. So both parts stay as they are on their own branches.
#
#   bash scripts/make-step-trial.sh STEP COMMIT NEWDIR
#
#   STEP    the trial, for example step14
#   COMMIT  the commit of topic/compatibility-guide that its build was made from, in full
#   NEWDIR  a new directory: a clone with one commit on top of HEAD. patches/series there names every patch.
#
# The build is named <version>-<build>-trial-msi-STEP. The clone has only the workflow build-step-trial.yml, kept in
# scripts/lib/, so pushing it starts one build and no other one.
set -euo pipefail
HERE="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
step="${1:?step}" wayland="${2:?commit}" new="${3:?new directory}"
[[ "$step" =~ ^step[0-9]+$ && "$wayland" =~ ^[0-9a-f]{40}$ ]] || { echo "usage: make-step-trial.sh stepN COMMIT NEWDIR" >&2; exit 2; }
[ ! -e "$new" ] || { echo "$new is there already" >&2; exit 1; }
git -C "$HERE" cat-file -e "$wayland^{commit}"
workflow=.github/workflows/test-pr14-comparison.yml
git -C "$HERE" show "$wayland:$workflow" | grep -qE "^ *variant: \[$step\]" || { echo "$wayland does not build $step" >&2; exit 1; }
commit="$(git -C "$HERE" rev-parse HEAD)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# 1. the Wayland trial, by its own commands, in a clone of its own commit
# (fetched and not cloned: this works from a shallow clone too)
PR14="$(git -C "$HERE" show "$wayland:$workflow" | sed -n 's/^      PR14: \([0-9a-f]\{40\}\)$/\1/p')"
git -C "$HERE" cat-file -e "$PR14^{commit}" || { echo "git fetch origin $PR14 first" >&2; exit 1; }
git init -q "$work/wayland"
git -C "$work/wayland" fetch -q "$HERE" "$wayland" "$PR14" 2> "$work/log" || { cat "$work/log" >&2; exit 1; }
git -C "$work/wayland" checkout -q --detach "$wayland"
python3 -I - "$work/wayland/$workflow" "$work" <<'PY'
import re, sys
text = open(sys.argv[1]).read()
block = text.split("      - name: Assemble trial in a disposable directory\n        run: |\n")
assert len(block) == 2, "the workflow has another form"
lines = []
for line in block[1].splitlines(True):
    if line.strip() and not line.startswith(" " * 10):
        break
    lines.append(line[10:] if line.strip() else line)
code = "".join(lines)
# the clone has every commit already, and the settings of the user stay as they are
for old, new in (('git config --global --add safe.directory "$GITHUB_WORKSPACE"\n', ""), ('git fetch --no-tags origin "$PR14"\n', "")):
    assert code.count(old) == 1, old
    code = code.replace(old, new)
open(sys.argv[2] + "/assemble.sh", "w").write(code)
env = dict(re.findall(r"^      (PR14|BASE): ([0-9a-f]{40})$", text, re.M))
assert len(env) == 2, "PR14 and BASE"
open(sys.argv[2] + "/env", "w").write("".join(f"export {k}={v}\n" for k, v in env.items()))
PY
# shellcheck disable=SC1091
source "$work/env"
(cd "$work/wayland" && VARIANT="$step" bash -eo pipefail "$work/assemble.sh" > "$work/log" 2>&1) || { tail "$work/log" >&2; exit 1; }

# 2. this repository, with that series in the place of its own, and the candidates after it
# The Wayland trial began with this very series; tests-first is not used by a build.
git -C "$HERE" diff --exit-code "$BASE" "$commit" -- patches/series wine/version.env 'patches/*.patch' ':!patches/candidates/**' ':!patches/debug/**' >/dev/null ||
    { echo "the series of $commit is not the one $step was made from" >&2; exit 1; }
bash "$HERE/scripts/make-trial.sh" msi-ntdll "$new" >/dev/null
cd "$new"
# shellcheck disable=SC1091
source scripts/lib/wine-patches.sh
sed -n '/^# trial, not a release/,$p' patches/series > "$work/ours"
git -C "$HERE" show "$commit:patches/series" | sed -e 's/#.*//' -e 's/[[:space:]]//g' -e '/^$/d' | sort > "$work/base"
for name in $(wine_series "$work/wayland/trial"); do
    # a name both parts have must be the same patch
    if [ -e "patches/$name" ] && ! cmp -s "patches/$name" "$work/wayland/trial/$name"; then echo "two different $name" >&2; exit 1; fi
    cp "$work/wayland/trial/$name" "patches/$name"
done
{ echo "# $step of $wayland"; wine_series "$work/wayland/trial"; cat "$work/ours"; } > patches/series
[ -z "$(wine_series patches | sort | uniq -d)" ] || { echo "a patch is in the series twice" >&2; exit 1; }
sed -i "s/-trial-msi-ntdll/-trial-msi-$step/" wine/version.env
sed -i "/^commit: /a trial-variant: msi-$step\nwayland:     $step of $wayland\nmsi:         $commit" scripts/build-wine.sh
grep -q "^trial-variant: msi-$step\$" scripts/build-wine.sh
git rm -q -r .github/workflows
mkdir -p .github/workflows
sed "s/@STEP@/$step/" scripts/lib/build-step-trial.yml > .github/workflows/build-step-trial.yml
git add -A .github patches wine scripts
git -c user.name=Harvi654 -c user.email=202698022+Harvi654@users.noreply.github.com -c commit.gpgsign=false commit -q --amend --reset-author \
    -m "Build $step together with the msi candidates" -m "Only to be built, never to be merged. The Wayland patches are $step of
$wayland, the msi and ntdll candidates
are those of $commit. Made by
scripts/make-step-trial.sh, which makes the same tree again.

Co-Authored-By: Claude <noreply@anthropic.com>"
echo "$step + msi: $(wine_series patches | wc -l) patches, $(wine_series "$work/wayland/trial" | wc -l) of $step, $(sed '/^#/d' "$work/ours" | wc -l) msi and ntdll; tree $(git rev-parse HEAD^{tree})"
