#!/usr/bin/env bash
# AI-assisted (Codex), LGPL-2.1-or-later.
set -euo pipefail
work=$(realpath -e "${CLIP_WORK:?}")
log=$(realpath -e "${1:?Pass the interrupted run log directory}")
[[ $work == /mnt/nvme/* && $log == "$work"/repeat.??????/acad.?????? ]] || exit 2
exec 9>"$work/auto-repeat.lock"
flock -n 9 || { echo "Trial still active"; exit 1; }
file="$work/restore-registry.sh"
if [[ -f $log/restored.sh && ! -e $file ]]; then
    echo registry=previously_restored
    exit 0
fi
[[ -f $file && -O $file && ! -L $file && ! -e $log/restored.sh && $log/launcher.txt -nt $file ]] ||
    { echo "Cannot associate recovery file with trial"; exit 1; }
server=$(sed -nE 's|^export WINEPREFIX=/mnt/nvme/acad-wl WINESERVER=([^ ]+) WINELOADER=.*|\1|p' "$file")
[[ $server == "$work"/runtime.??????/winum-11.23-2-x86_64/bin/wineserver && -x $server ]] || exit 2
export WINEPREFIX=/mnt/nvme/acad-wl
# Keep the lock in this shell only. Wine helpers can outlive registry queries.
timeout 5s "$server" -w 9>&- || { echo "Prefix still busy"; exit 1; }
source "$(dirname "$0")/restore-normal.sh"
restore_normal "$file" "$server" 9>&- || { echo "Recovery verification failed. Recovery file retained." >&2; exit 1; }
mv "$file" "$log/restored.sh"
echo registry=restored
timeout 30s "$server" -w 9>&- || { echo "Settings restored. Wait for the prefix to exit before launching."; exit 1; }
