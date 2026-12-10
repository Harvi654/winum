"""Summarize Wine WGL transfer traces and the synthetic tests without printing application data."""
import re
import sys
from collections import Counter
from pathlib import Path

prefix = re.compile(r"(?:^|\s)([0-9a-fA-F]+):[0-9a-fA-F]+:(?:trace|err|warn):")
swapchain = re.compile(r":d3dkmt:d3dkmt_swapchain_(create_remote|create|acquire_image|queue_present|release_image) (?:hwnd|toplevel|local) ")
transfer = re.compile(r"remote_gl (owner_export|producer_import|owner_import) result=([01]) slot=\d+ size=(\d+x\d+)")
color = re.compile(r"\*\*\* (?:hwnd|child) [\da-fA-Fx]+ (.*?)\s*-> (0x[\da-fA-F]+|0)\b")
known_exes = re.compile(r'\\(acad|msedgewebview2|opengl32_test(?:-x86_64|-i386)?|visible-child(?:-x86_64|-i686)?)\.exe"', re.I)
counts, labels = Counter(), {}
check_lines = Counter()
for filename in sys.argv[1:]:
    with Path(filename).open(errors="replace") as log:
        for line in log:
            match = prefix.search(line)
            if match:
                pid = match[1]
                if ":loaddll:" in line:
                    exe = known_exes.search(line)
                    if exe:
                        labels[pid] = exe[1].lower()
                    if "winewayland.drv" in line.lower():
                        counts[pid, "winewayland_loaded"] += 1
                event = transfer.search(line)
                if event:
                    counts[pid, f"{event[1]} result={event[2]} size={event[3]}"] += 1
                call = swapchain.search(line)
                if call:
                    counts[pid, call[1] + "_calls"] += 1
                if "Using experimental framebuffer OpenGL surface" in line:
                    counts[pid, "framebuffer_selected"] += 1
                if "glCheckFramebufferStatus returned" in line:
                    counts[pid, "incomplete_fbo"] += 1
            if re.match(r"^(screen phase=|measurement=(complete|incomplete)\b)", line):
                print(line.rstrip())
            if "opengl.c:" in line and "Test failed:" in line:
                loc = re.search(r"opengl\.c:(\d+)", line)
                if loc and 5476 <= int(loc[1]) <= 6121:
                    check_lines["foreign assertion line " + loc[1]] += 1
            if "tests executed (" in line and ":opengl:" in line:
                print(line[line.index(":opengl:") + 1:].rstrip())
            m = color.search(line)
            if m:
                stage = re.sub(r"\b(?:0x)?[0-9a-fA-F]{4,}\b", "HWND", m[1].strip())
                check_lines[f"upstream GL {stage or 'sample'} {m[2]}"] += 1
for (pid, event), count in sorted(counts.items()):
    print(f"pid={pid} {labels.get(pid, '?')} {event} count={count}")
for name, count in sorted(check_lines.items()):
    print(f"{name} count={count}")
for event in ("owner_export", "producer_import", "owner_import"):
    print(event, *(f"result={r}:{sum(n for (_, key), n in counts.items() if key.startswith(f'{event} result={r} '))}"
                   for r in (0, 1)))
