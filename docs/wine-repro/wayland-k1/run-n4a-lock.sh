#!/usr/bin/env bash
# H1, both runtimes in one Wayland session. AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
root=$(realpath "${1:?usage: run-n4a-lock.sh WORK_DIRECTORY}")
batch=$(mktemp -d "$root/k1-lock.XXXXXX")
echo "batch=$batch"
failed=0
for variant in a09-a19 host-exit; do
    rc=0
    bash "$here/run.sh" "$batch" "--$variant" --n4a-lock | tee "$batch/$variant.txt" || rc=$?
    trial=$(sed -n '1s/^trial=//p' "$batch/$variant.txt")
    if [[ $trial != "$batch"/k1.* || ! -f $trial/summary.txt ]]; then
        echo "Setup failed. Check $batch/$variant.txt." >&2
        exit 1
    fi
    cat "$trial/summary.txt" >> "$batch/summary.txt"
    if ((rc)); then failed=1; fi
done
echo "combined_summary=$batch/summary.txt"
exit "$failed"
