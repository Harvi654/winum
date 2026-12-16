"""Summarize only numerical observations from local trial logs."""
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path


def summarize_probe(path):
    counts = Counter()
    hidden_slots = Counter()
    for line in path.open(errors="replace"):
        if match := re.search(r":wgl:(\w+) glCheckFramebufferStatus returned (0x[\da-f]+)", line):
            counts[f"{match[1]}_{match[2]}"] += 1
        if match := re.search(r":wgl:(color|depth)_format_from_pfd .*bits ([0-9/]+)", line):
            counts[f"{match[1]}_{match[2]}"] += 1
        if match := re.search(r"Discarding hidden remote frame (?:0x)?[\da-f]+ slot (\d+)", line):
            hidden_slots[match[1]] += 1
        if "Created external swapchain " in line:
            counts["created"] += 1
        if ":egldrv_texture_import Imported texture " in line:
            counts["imported"] += 1
    print(path.stem, *[f"{name}={n}" for name, n in sorted(counts.items())],
          "hidden_slots=" + ",".join(f"{k}:{n}" for k, n in sorted(hidden_slots.items())))


def inspect(work):
    for directory in sorted(work.glob("gl-prefix.*")):
        for arch in ("x86_64", "i686"):
            if (path := directory / (arch + ".log")).is_file():
                summarize_probe(path)
    for path in sorted(work.glob("vk-prefix.*/foreign.log")):
        lines = path.read_text(errors="replace").splitlines()
        print("foreign", "started=" + str(sum("started for child B" in s for s in lines)),
              "created=" + str(sum("helper: child B " in s and "created" in s for s in lines)),
              "not_found=" + str(sum("child B of the helper not found" in s for s in lines)),
              "invalid_parent=" + str(sum("FAIL helper CreateWindow" in s and s.endswith(" 1400") for s in lines)))
    for path in sorted(work.glob("vk-prefix.*/layered.log")):
        lines = path.read_text(errors="replace").splitlines()
        print("layered", "drag_frames=" + str(sum("(drag" in s for s in lines)),
              "popup_reports=" + str(sum("layered popup:" in s for s in lines)),
              "update_errors=" + str(sum("UpdateLayeredWindow failed" in s for s in lines)))


def summarize_acad(path):
    # The trial enables the window and Wayland channels only in acad.exe.
    prefix = re.compile(r"(\d+)\.(\d{3}):([\da-f]+):([\da-f]+):trace:\w+:(\w+) (.*)")
    events = defaultdict(Counter)
    pending = {}
    local_handles = {}
    remote = set()
    rectangles = {}
    placements = Counter()
    pairs = Counter()
    stack = {}
    totals = Counter()
    slowest = Counter()
    for line in path.open(errors="replace"):
        if not (match := prefix.match(line.lstrip())):
            continue
        sec, ms, pid, tid, func, data = match.groups()
        second = int(sec)
        now = second * 1000 + int(ms)
        thread = (pid, tid)
        if func == "create_opengl_swapchain" and data.startswith("toplevel "):
            if child := re.search(r"hwnd ((?:0x)?[0-9a-f]+)", data):
                remote.add((pid, int(child[1], 16)))
        elif func == "client_surface_update_locked":
            rect = re.search(r"updating ((?:0x)?[0-9a-f]+)/.*monitor_rect (\(-?\d+,-?\d+\)-\(-?\d+,-?\d+\))", data)
            if rect:
                rectangles[pid, int(rect[1], 16)] = rect[2]
        elif func == "NtUserSetWindowPos":
            events[second]["pos"] += 1
        elif func == "wayland_restack_client_surfaces" and " windows=" in data:
            stack[thread] = []
            events[second]["restacks"] += 1
            if count := re.search(r"windows=(\d+)", data):
                events[second]["windows"] += int(count[1])
        elif func == "wayland_restack_client_surfaces" and data.startswith("client hwnd="):
            if child := re.match(r"client hwnd=((?:0x)?[0-9a-f]+)", data):
                key = (pid, int(child[1], 16))
                order = stack.get(thread, [])
                if key in remote:
                    placements[rectangles.get(key, "unknown")] += 1
                elif order:
                    # Count a local client above an earlier remote one. Rectangles
                    # are the latest raw client bounds, before compositor clipping.
                    for lower in order:
                        if lower in remote:
                            pairs[rectangles.get(lower, "unknown"), rectangles.get(key, "unknown")] += 1
                order.append(key)
        elif func == "wayland_client_surface_update":
            events[second]["updates"] += 1
        elif func == "d3dkmt_swapchain_create_remote":
            events[second]["create_requests"] += 1
        elif func == "create_opengl_swapchain" and data.startswith("Created external"):
            events[second]["created"] += 1
        elif func == "d3dkmt_swapchain_acquire_image":
            key = ("acquire", thread)
            if data.startswith("local "):
                pending[key] = now
            elif data.startswith("returning ") and key in pending:
                elapsed = now - pending.pop(key)
                slowest["acquire_ms"] = max(slowest["acquire_ms"], elapsed)
                events[second]["acquire_100ms"] += int(elapsed >= 100)
        elif func == "present_opengl_swapchain" and data.startswith("toplevel "):
            # A present with an expired chain can return before release.
            # Match the global handle and slot to the owner's local release.
            if present := re.search(r"global (\w+) index (\w+)", data):
                pending["present", thread] = (now, present[1], present[2])
        elif func == "d3dkmt_swapchain_create" and data.startswith("Created swapchain "):
            if created := re.search(r"/(\w+) global (\w+)", data):
                local_handles[pid, created[1]] = created[2]
        elif func == "d3dkmt_swapchain_release_image":
            events[second]["release_entries"] += 1
            start = pending.pop(("present", thread), None)
            release = re.match(r"local (\w+) index (\w+)", data)
            if start and release and local_handles.get((pid, release[1])) == start[1] and release[2] == start[2]:
                elapsed = now - start[0]
                slowest["present_to_release_ms"] = max(slowest["present_to_release_ms"], elapsed)
                events[second]["paired"] += 1
                events[second]["present_100ms"] += int(elapsed >= 100)
        elif func == "present_opengl_swapchain" and data.startswith("Discarding hidden"):
            events[second]["drops"] += 1
    if not events:
        sys.exit("No matching diagnostic events in AutoCAD log.")
    for row in events.values():
        totals.update(row)
    for name in ("pos", "restacks", "windows", "updates", "create_requests", "created", "release_entries",
                 "paired", "drops", "acquire_100ms", "present_100ms"):
        peak = max(row[name] for row in events.values())
        print(f"{name} total={totals[name]} peak_per_second={peak}")
    print("maximum", *[f"{k}={v}" for k, v in sorted(slowest.items())])
    for rect, n in placements.most_common(4):
        print(f"remote_rect={rect} placements={n}")
    for (lower, upper), n in pairs.most_common(4):
        print(f"remote_rect={lower} higher_local_rect={upper} count={n}")
    # Show the busiest tree walks and any long frame processing intervals.
    busy = sorted(events, key=lambda s: events[s]["windows"], reverse=True)[:3]
    slow = [s for s in sorted(events) if events[s]["acquire_100ms"] or events[s]["present_100ms"]]
    for second in sorted(set(busy + slow[:5])):
        print(f"t=+{second - min(events)}s", *[f"{k}={v}" for k, v in sorted(events[second].items()) if v])


if __name__ == "__main__":
    target = Path(sys.argv[1])
    if target.is_dir():
        inspect(target)
    else:
        summarize_acad(target)
