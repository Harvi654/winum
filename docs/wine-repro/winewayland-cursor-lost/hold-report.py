#!/usr/bin/env python3
"""Which window held the mouse for long, and what happened around it? AI-assisted (Claude), LGPL-2.1-or-later.

   hold-report.py LOG [SECONDS]      LOG is one of l4.sh with L4_TRACE=cursor; holds shorter than SECONDS (0.7) are only counted

For the three longest holds: from 1.5 s before the mouse was taken until 0.5 s after it was let go, in the order of the log, the buttons of the
mouse, windows that come to the foreground, the cursor, and what happened to the window that held it, to others only as a number. Of a program only
the name of its file is printed, of a window and a thread only its number."""
import re
import sys

colour = re.compile(rb"\x1b\[[0-9;]*m")
wayland = re.compile(rb"wl_pointer[@#]\d+\.(enter|leave|button)\((.*)\)")
who = re.compile(rb"^\s*(\d+\.\d+):([0-9a-f]{4,}):([0-9a-f]{4,}):")
loaded = re.compile(rb'Loaded L"[^"]*\\([^"\\]+\.exe)"', re.I)
winevent = re.compile(rb"trace:hook:NtUserNotifyWinEvent ([0-9a-f]+), ([^,]+), (-?\d+), (-?\d+)")
other = re.compile(rb"trace:cursor:(NtUserSetCursor|NtUserShowCursor|pointer_handle_enter)\s(.*)")
EVENTS = {0x3: "comes to the foreground", 0x8: "TAKES THE MOUSE", 0x9: "LETS THE MOUSE GO", 0xa: "is being moved or sized", 0xb: "isn't moved or sized any more", 0x4: "opens a menu", 0x5: "closes a menu",
          0x8000: "made", 0x8001: "destroyed", 0x8002: "shown", 0x8003: "hidden", 0x8005: "gets the focus", 0x800a: "enabled or disabled", 0x800f: "gets another parent"}
ALWAYS = {0x3, 0x4, 0x5, 0x8, 0x9, 0xa, 0xb, 0x8005}

programs, made, lines, holds = {}, {}, [], []
now, held, down = 0.0, None, set()
for line in open(sys.argv[1], "rb"):
    if m := who.match(line):
        now, pid, tid = float(m[1]), m[2], m[3].decode()
        name = programs.get(pid, "?")
        if m := winevent.search(line):
            code, window, thing = int(m[1], 16), m[2].decode(), int(m[3])
            if code not in EVENTS or (code >= 0x8000 and code != 0x8005 and thing):
                continue
            if code == 0x8000:
                made[window] = (name, tid, now)
            lines.append((now, window, code, f"window {window} {EVENTS[code]}   [{name}, thread {tid}]"))
            if code == 8:
                if held and held["window"] != window:
                    holds.append({**held, "end": now})
                    held = None
                held = held or {"window": window, "start": now, "down": sorted(down), "tid": tid, "name": name}
            elif code in (9, 0x8001) and held and held["window"] == window:
                holds.append({**held, "end": now})
                held = None
        elif m := other.search(line):
            lines.append((now, None, 0, f"{m[1].decode()} {m[2].decode(errors='replace').strip()[:60]}   [{name}, thread {tid}]"))
        elif m := loaded.search(line):
            programs.setdefault(pid, m[1].decode(errors="replace"))
    elif m := wayland.search(colour.sub(b"", line)):
        kind, args = m[1].decode(), m[2].decode().split(",")
        if kind == "button" and len(args) == 4:
            pressed = args[3].strip() == "1"
            (down.add if pressed else down.discard)(args[2].strip())
            text = f"MOUSE BUTTON {args[2].strip()} {'pressed' if pressed else 'released'}"
        else:
            text = f"the pointer {'enters a' if kind == 'enter' else 'leaves the'} surface" + (f", button {', '.join(sorted(down))} still down" if down else "")
        lines.append((now, None, 0, text))
if held:
    holds.append({**held, "end": now, "open": True})
least = float(sys.argv[2]) if len(sys.argv) > 2 else 0.7
long = [h for h in holds if h["end"] - h["start"] >= least]
print(f"the mouse was held {len(holds)} times, {len(long)} times for {least} s or longer")
if not lines:
    print("INVALID, the log has no windows. It has to be one with trace+hook")
    sys.exit(3)
for hold in sorted(long, key=lambda h: h["start"] - h["end"])[:3]:
    window, start, end = hold["window"], hold["start"], hold["end"]
    name, tid, born = made.get(window, ("?", "?", start))
    print(f"\n== {end - start:.2f} s by window {window}, made {start - born:.2f} s before by {name}, thread {tid}"
          f"{', never let go' if hold.get('open') else ''}. Buttons at the start: {', '.join(hold['down']) or 'none'}")
    out, skipped = [], 0
    for when, which, code, text in lines:
        if which == window and when < start - 1.5 and code >= 0x8000:
            out.append([when, text, 1])
        if not start - 1.5 <= when <= end + 0.5:
            continue
        if which and which != window and code not in ALWAYS:
            skipped += 1
            continue
        if out and out[-1][1] == text:
            out[-1][2] += 1
        elif len(out) > 1 and out[-2][1] == text:
            out[-2][2] += 1  # two lines that take turns
        else:
            out.append([when, text, 1])
    for i, (when, text, count) in enumerate(out):
        if 60 <= i < len(out) - 40:
            if i == 60:
                print(f"  ... {len(out) - 100} lines left out")
            continue
        print(f"  {when - start:+8.3f}  {text}" + (f"  ({count} times)" if count > 1 else ""))
    print(f"  Other windows made, shown, hidden, enabled, disabled or destroyed meanwhile: {skipped}")
