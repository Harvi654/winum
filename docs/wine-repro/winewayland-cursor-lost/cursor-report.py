#!/usr/bin/env python3
"""When was the pointer not seen, and what came before? AI-assisted (Claude), LGPL-2.1-or-later.

   cursor-report.py LOG      LOG has WAYLAND_DEBUG=1 and WINEDEBUG=trace+cursor,warn+cursor (l4.sh with L4_TRACE=cursor)

For each time that the pointer is in a window and the compositor was told to show nothing: how long, how often the mouse was moved, how
often a button was pressed before it was seen again, and the lines about cursors before, meanwhile and at the end. No name or title is printed."""
import collections
import re
import sys

# libwayland writes the time as [1234567.890], since 1.26 as [15:25:01.123456], and since 1.25 it can use colours
colour = re.compile(rb"\x1b\[[0-9;]*m")
event = re.compile(rb"\[\s*(?:(\d+):(\d+):)?(\d+\.\d+)\].*?(?:wl_pointer[@#]\d+\.(enter|leave|motion|button|set_cursor)\((.*)\)|wp_cursor_shape_device_v1[@#]\d+\.(set_shape)\((.*)\))")
wine = re.compile(rb"(?:trace|warn|err):cursor:(wayland_set_cursor|WAYLAND_SetCursor|cursor_image_init|pointer_handle_enter|process_wine_setcursor|NtUserSetCursor|NtUserShowCursor|NtUserDestroyCursor)\s(.*)")
before, kinds, spans = collections.deque(maxlen=12), collections.Counter(), []
inside, hidden = False, None


def note(text):
    """The same line again is only counted."""
    for lines in [before] + ([hidden["during"]] if hidden else []):
        if lines and lines[-1][0] == text:
            lines[-1][1] += 1
        else:
            lines.append([text, 1])


def seen(now):
    global hidden
    if hidden:
        spans.append((now - hidden["start"], hidden))
    hidden = None


now = 0.0
for line in open(sys.argv[1], "rb"):
    if m := event.search(colour.sub(b"", line)):
        now = (int(m[1]) * 3600 + int(m[2]) * 60 + float(m[3])) * 1000 if m[1] else float(m[3])
        kind, args = (m[4] or m[6]).decode(), m[5] or m[7] or b""
        if kind == "enter":
            inside = True
            note("the pointer comes into a window")
        elif kind == "leave":
            seen(now)
            inside = False
        elif kind == "set_cursor" and b"nil" in args:
            kinds["nothing"] += 1
            if not hidden:
                hidden = {"start": now, "moves": 0, "clicks": 0, "before": [list(x) for x in before], "during": []}
        elif kind in ("set_cursor", "set_shape"):
            kinds["picture" if kind == "set_cursor" else "shape"] += 1
            note("picture" if kind == "set_cursor" else f"shape {args.decode().split(',')[-1].strip()}")
            seen(now)
        elif hidden and kind == "motion":
            hidden["moves"] += 1
        elif hidden and kind == "button" and args.rstrip().endswith(b"1"):
            hidden["clicks"] += 1
            note("A BUTTON IS PRESSED")
    elif m := wine.search(line):
        note(f"{m[1].decode()} {m[2].decode(errors='replace').strip()[:90]}")
if hidden:
    spans.append((now - hidden["start"], hidden))
print("pointer set to: " + ", ".join(f"{k} {n}" for k, n in sorted(kinds.items())) + f"; not seen {len(spans)} times")
if not kinds:
    text = open(sys.argv[1], "rb").read()
    print(f"INVALID, no line about the pointer was understood. In the log: {len(text)} bytes, wl_pointer {text.count(b'wl_pointer')}, "
          f"trace:cursor {text.count(b'trace:cursor')}")
    sys.exit(3)
for length, span in sorted(spans, key=lambda s: (-s[1]['moves'], -s[0]))[:4]:
    print(f"not seen for {length / 1000:.1f} s, {span['moves']} moves, {span['clicks']} clicks. Before:")
    for text, count in span["before"]:
        print(f"    {text}" + (f"  ({count} times)" if count > 1 else ""))
    print("  Meanwhile, the last line is what ended it:")
    during = span["during"]
    for text, count in during if len(during) <= 24 else during[:12] + [["...", 1]] + during[-12:]:
        print(f"    {text}" + (f"  ({count} times)" if count > 1 else ""))
