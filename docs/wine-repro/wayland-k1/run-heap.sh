#!/usr/bin/env bash
# Does the host corrupt its heap, with and without the server and swapchain candidates?
# The same scenario many times, in turn with both builds, plain and with the malloc checks of glibc.
# Usage: run-heap.sh WORK_DIRECTORY [ROUNDS]. HEAP_TRIALS="CONTROL CANDIDATE" reuses two trial directories.
# AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
umask 077
here=$(dirname "$(realpath "$0")")
root=$(realpath "${1:?usage: run-heap.sh WORK_DIRECTORY [ROUNDS]}")
rounds=${2:-25}
name=winum-11.23-2-x86_64
batch=$(mktemp -d "$root/k1-heap.XXXXXX")
echo "batch=$batch"
checks="GLIBC_TUNABLES=glibc.malloc.check=3 LD_PRELOAD=libc_malloc_debug.so.0"
if env $checks true 2>&1 | grep -q .; then
    echo "libc_malloc_debug.so.0 cannot be loaded." >&2
    exit 1
fi
read -r -a trials <<< "${HEAP_TRIALS:-}"
if ((${#trials[@]} != 2)); then
    trials=()
    for variant in a09-a19 host-exit-v8; do
        # Its result does not matter here, only the prepared directory.
        bash "$here/run.sh" "$batch" "--$variant" --n4a > "$batch/setup-$variant.txt" 2>&1 || true
        trial=$(sed -n '1s/^trial=//p' "$batch/setup-$variant.txt")
        if ! grep -q '^observer_failed=' "$trial/summary.txt"; then
            echo "Setup failed. Check $batch/setup-$variant.txt." >&2
            exit 1
        fi
        trials+=("$trial")
    done
fi
unset DISPLAY WINEARCH WINEDLLPATH WINEPATH WAYLAND_DEBUG
export WINEDLLOVERRIDES='winemenubuilder.exe=d;mscoree,mshtml=' WINEDEBUG=-all
for ((round = 1; round <= rounds; ++round)); do
    for arch in x86_64 i686; do
        for check in plain checked; do
            for n in 0 1; do
                trial=${trials[n]}
                build=control variant=a09-a19
                if ((n)); then build=candidate variant=host-exit-v8; fi
                export WINELOADER="$trial/$name/bin/wine" WINESERVER="$trial/$name/bin/wineserver" WINEPREFIX="$trial/prefix"
                cd "$WINEPREFIX/drive_c"
                rm -f n4-go
                # The same program for both. The one that run.sh gives to the control is older.
                cp "${trials[1]}/bundle/k1-n4-$arch.exe" k1.exe
                cp k1.exe order-helper.exe
                log="$batch/$build-$arch-$check-$round.log"
                extra=
                if [[ $check == checked ]]; then extra=$checks; fi
                out=$(env $extra timeout -k 3 40 python3 -B "$here/n4.py" lock-resume "$variant" "$log" 2>&1) || true
                "$WINESERVER" -k 2>/dev/null || true
                timeout 15 "$WINESERVER" -w || true
                finished=0
                if grep -aq '^K1N4 done' "$log"; then finished=1; fi
                heap=0
                if grep -aqE 'malloc_|malloc\(\)|corrupted|double free|free\(\)|realloc\(\)' "$log"; then heap=1; fi
                code=$(grep -o 'host_exit=[^ ]*' <<< "$out" | head -1) || code=host_exit=-
                echo "build=$build arch=$arch malloc=$check finished=$finished $code heap_error=$heap" >> "$batch/runs.txt"
                if ((!heap && finished)) && [[ $code == host_exit=0 ]]; then rm -f "$log"; fi
            done
        done
    done
done
echo "rounds=$rounds"
sort "$batch/runs.txt" | uniq -c
grep -ahoE '(malloc_|malloc\(\)|corrupted|double free|free\(\)|realloc\(\)).{0,80}' "$batch"/*.log 2>/dev/null | sort | uniq -c || true
echo "summary=$batch/runs.txt"
