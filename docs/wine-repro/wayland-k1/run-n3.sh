#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
root=$(realpath "${1:?usage: run-n3.sh WORK_DIRECTORY}")
run=51661323775
state=$(gh api "repos/Harvi654/winum/actions/runs/$run" --jq '.conclusion // .status')
if [[ $state != success ]]; then
    echo "Build $run: $state. Run this command again after a successful build."
    exit 1
fi
batch=$(mktemp -d "$root/k1-n3.XXXXXX")
echo "batch=$batch"
echo "Keep the test desktop clear and K1 focused for both trials."
for variant in a09 a09-a19; do
    rc=0
    bash "$here/run.sh" "$batch" "--$variant" --n3 | tee "$batch/$variant.txt" || rc=$?
    trial=$(sed -n '1s/^trial=//p' "$batch/$variant.txt")
    if [[ $trial == "$batch"/k1.* && -f $trial/summary.txt ]]; then
        cat "$trial/summary.txt" >> "$batch/summary.txt"
        export K1_CACHE="$trial"
    fi
    if ((rc)); then
        echo "Incomplete $variant. Check $batch/$variant.txt."
        exit "$rc"
    fi
done
echo "combined_summary=$batch/summary.txt"
