#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
root=$(realpath "${1:?usage: run-n4.sh WORK_DIRECTORY}")
batch=$(mktemp -d "$root/k1-n4.XXXXXX")
echo "batch=$batch"
failed=0
for variant in a09 a09-a19; do
    rc=0
    bash "$here/run.sh" "$batch" "--$variant" --n4 | tee "$batch/$variant.txt" || rc=$?
    trial=$(sed -n '1s/^trial=//p' "$batch/$variant.txt")
    if [[ $trial != "$batch"/k1.* || ! -f $trial/summary.txt ]]; then
        echo "Setup failed. Check $batch/$variant.txt." >&2
        exit 1
    fi
    cat "$trial/summary.txt" >> "$batch/summary.txt"
    export K1_CACHE="$trial"
    if ((rc)); then failed=1; fi
done
echo "combined_summary=$batch/summary.txt"
exit "$failed"
