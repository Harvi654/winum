#!/usr/bin/env python3
"""When was the pointer not seen, and what came before? AI-assisted (Claude), LGPL-2.1-or-later.

   cursor-report.py LOG      LOG has WAYLAND_DEBUG=1 and WINEDEBUG=trace+cursor,warn+cursor (l4.sh with L4_TRACE=cursor)

For each time that the pointer is in a window and the compositor was told to show nothing: how long, how often the mouse was moved, how
often a button was pressed before it was seen again, and the last lines about cursors before. No name or title is printed."""
import collections
import re
import sys

event = re.compile(rb"^\s*\[\s*([0-9.]+)\].*?(?:wl_pointer[@#]\d+\.(enter|leave|motion|button|set_cursor)\((.*)\)|wp_cursor_shape_device_v1[@#]\d+\.(set_shape)\((.*)\))")
wine = re.compile(rb"(?:trace|warn|err):cursor:(wayland_set_cursor|WAYLAND_SetCursor|cursor_image_init|pointer_handle_enter|process_wine_setcursor|NtUserSetCursor|NtUserShowCursor|NtUserDestroyCursor)\s(.*)")
before, kinds, spans = collections.deque(maxlen=8), collections.Counter(), []
inside, hidden = False, None


def seen(now):
    global hidden
    if hidden:
        spans.append((now - hidden["start"], hidden))
    hidden = None


now = 0.0
for line in open(sys.argv[1], "rb"):
    if m := event.match(line):
        now, kind, args = float(m[1]), (m[2] or m[4]).decode(), m[3] or m[5] or b""
        if kind == "enter":
            inside = True
            before.append("the pointer comes into a window")
        elif kind == "leave":
            seen(now)
            inside = False
        elif kind == "set_cursor" and b"nil" in args:
            kinds["nothing"] += 1
            if not hidden:
                hidden = {"start": now, "moves": 0, "clicks": 0, "before": list(before)}
        elif kind in ("set_cursor", "set_shape"):
            kinds["picture" if kind == "set_cursor" else "shape"] += 1
            before.append("picture" if kind == "set_cursor" else f"shape {args.decode().split(',')[-1].strip()}")
            seen(now)
        elif hidden and kind == "motion":
            hidden["moves"] += 1
        elif hidden and kind == "button" and args.rstrip().endswith(b"1"):
            hidden["clicks"] += 1
    elif m := wine.search(line):
        before.append(f"{m[1].decode()} {m[2].decode(errors='replace').strip()[:90]}")
if hidden:
    spans.append((now - hidden["start"], hidden))
print("pointer set to: " + ", ".join(f"{k} {n}" for k, n in sorted(kinds.items())) + f"; not seen {len(spans)} times")
if not kinds:
    print("INVALID, the log has nothing about the pointer")
    sys.exit(3)
for length, span in sorted(spans, key=lambda s: (-s[1]['moves'], -s[0]))[:6]:
    print(f"not seen for {length / 1000:.1f} s, {span['moves']} moves, {span['clicks']} clicks. Before:")
    for text in span["before"]:
        print("    " + text)
