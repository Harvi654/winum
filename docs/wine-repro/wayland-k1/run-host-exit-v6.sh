#!/usr/bin/env bash
# The thread watch (v4) and the orphans patch, all isolated scenarios and the cycles in one Wayland session. AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
root=$(realpath "${1:?usage: run-host-exit-v6.sh WORK_DIRECTORY}")
batch=$(mktemp -d "$root/k1-v6.XXXXXX")
echo "batch=$batch"
failed=0
for suite in n4a n4a-lock cycles; do
    rc=0
    bash "$here/run.sh" "$batch" --host-exit-v6 "--$suite" | tee "$batch/$suite.txt" || rc=$?
    trial=$(sed -n '1s/^trial=//p' "$batch/$suite.txt")
    if [[ $trial != "$batch"/k1.* || ! -f $trial/summary.txt ]]; then
        echo "Setup failed. Check $batch/$suite.txt." >&2
        exit 1
    fi
    cat "$trial/summary.txt" >> "$batch/summary.txt"
    if ((rc)); then failed=1; fi
done
echo "combined_summary=$batch/summary.txt"
exit "$failed"
