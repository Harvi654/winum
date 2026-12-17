"""Correlate the existing AutoCAD trace across processes without emitting raw lines."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys


prefix = re.compile(r"\s*(\d+)\.(\d{3}):([0-9a-f]+):([0-9a-f]+):trace:\w+:(\w+) (.*)")
opened = re.compile(r"Opened global (\w+) swapchain [^/]+/(\w+) size")
created = re.compile(r"Created swapchain [^/]+/(\w+) global (\w+)")
queued = re.compile(r"local (\w+) index (\w+)")
presented = re.compile(r"toplevel \S+ global (\w+) index (\w+)")


def summarize(path):
    handles = {}
    pending = {}
    frames = []
    active = {}
    wait_start = {}
    fence_time = Counter()
    slow = []
    gaps = []
    last = {}
    positions = []
    restacks = []
    releases = defaultdict(list)
    destroyed = defaultdict(list)
    counts = Counter()
    origin = None

    with path.open(errors="replace") as lines:
        for line in lines:
            if not (match := prefix.match(line)):
                continue
            seconds, fraction, pid, tid, function, data = match.groups()
            now = int(seconds) * 1000 + int(fraction)
            thread = (pid, tid)
            if origin is None:
                origin = now
            # A gap is silence on the traced channels. It can include idle time.
            if thread in last:
                previous, before = last[thread]
                if now - previous >= 100:
                    gaps.append((previous, now, thread, before, function))
            last[thread] = (now, function)
            if function == "NtUserSetWindowPos":
                positions.append(now)
            elif function == "wayland_restack_client_surfaces" and " windows=" in data:
                restacks.append(now)
            elif function == "d3dkmt_swapchain_create" and (m := created.match(data)):
                handles[pid, m[1]] = m[2]
            elif function == "d3dkmt_swapchain_open" and (m := opened.match(data)):
                handles[pid, m[2]] = m[1]
            elif function == "d3dkmt_swapchain_queue_present" and (m := queued.match(data)):
                counts["queued"] += 1
                chain = handles.get((pid, m[1]))
                if chain:
                    # Each slot can have just one outstanding frame on a live chain.
                    pending[chain, m[2]] = now
                else:
                    counts["unmapped"] += 1
            elif function == "present_opengl_swapchain" and (m := presented.match(data)):
                start = pending.pop((m[1], m[2]), None)
                if start is not None and start <= now:
                    frames.append((start, now, m[1], thread))
            elif function == "d3dkmt_swapchain_release_image" and (m := queued.match(data)):
                chain = handles.get((pid, m[1]))
                if chain:
                    releases[chain].append(now)
            elif function == "d3dkmt_swapchain_destroy" and data.startswith("local "):
                chain = handles.pop((pid, data.split()[1]), None)
                if chain:
                    destroyed[chain].append(now)
            elif function == "d3dkmt_swapchain_acquire_image":
                if data.startswith("local "):
                    chain = handles.get((pid, data.split()[1]))
                    active[thread] = (now, chain, 0)
                    wait_start.pop(thread, None)
                    fence_time[thread] = 0
                elif data.startswith("returning ") and thread in active:
                    start, chain, waits = active.pop(thread)
                    counts["completed"] += 1
                    if now - start >= 100:
                        status = data.split()[1]
                        if not re.fullmatch(r"(?:0x)?[0-9a-f]+", status):
                            status = "unknown"
                        slow.append((start, now, chain, waits, fence_time[thread], status))
            elif function == "NtGdiDdDDIAcquireKeyedMutex2" and thread in wait_start:
                # The acquire loop retries the keyed mutex just after the CPU wait.
                fence_time[thread] += now - wait_start.pop(thread)
            elif function == "NtGdiDdDDIWaitForSynchronizationObjectFromCpu" and thread in active:
                wait_start[thread] = now
                start, chain, waits = active[thread]
                active[thread] = (start, chain, waits + 1)

    if not counts["completed"]:
        return False

    print(f"acquires={counts['completed']} slow={len(slow)} queued={counts['queued']} "
          f"unmapped={counts['unmapped']} queue_present_pairs={len(frames)} "
          f"max_queue_to_present_ms={max((b - a for a, b, _, _ in frames), default='unknown')}")
    slow.sort(key=lambda row: row[1] - row[0], reverse=True)
    for start, end, chain, waits, wait_ms, status in slow[:12]:
        # Include a late presentation that was queued before acquire began.
        overlap = [(a, b, owner) for a, b, global_id, owner in frames
                   if global_id == chain and a < end and b > start]
        owners = {owner for _, _, owner in overlap}
        silence, before, after = max(
            ((min(b, end) - max(a, start), before, after)
             for a, b, thread, before, after in gaps if thread in owners and a < end and b > start),
            default=(0 if owners else "unknown", "-", "-"))
        destroy_count = sum(start <= t <= end for t in destroyed[chain])
        delay = max((b - a for a, b, _ in overlap), default="unknown")
        release_count = sum(start <= t <= end for t in releases[chain])
        print(f"t=+{start - origin}ms acquire_ms={end - start} status={status} destroys={destroy_count} "
              f"fence_entries={waits} wait_to_retry_ms={wait_ms} "
              f"mapped={int(chain is not None)} releases={release_count} "
              f"overlap_frames={len(overlap)} max_queue_ms={delay} owner_gap_ms={silence} edges={before}/{after} "
              f"pos={sum(start <= t <= end for t in positions)} "
              f"restacks={sum(start <= t <= end for t in restacks)}")
    return True


if __name__ == "__main__":
    target = Path(sys.argv[1])
    paths = [target]
    if target.is_dir():
        paths = sorted(target.glob("acad.*/autocad-*.log"), key=lambda p: p.stat().st_mtime, reverse=True)
    if not any(summarize(path) for path in paths):
        sys.exit("No timestamped acquire pairs in these logs. Check ORDER_WORK.")
