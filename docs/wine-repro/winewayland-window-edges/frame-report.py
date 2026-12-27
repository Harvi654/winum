#!/usr/bin/env python3
"""What a program asks when it calculates its frame, and what happens at the edges of its window.

   frame-report.py LOG      the log of l4.sh with L4_TRACE=frame

AI-assisted (Claude), LGPL-2.1-or-later. Reads the calls that Wine's +relay writes: names of functions of Windows, numbers, results. Prints counts only.

1. The functions of the list in l4.sh with their results.
2. For the window that calculates its frame most often and is large: each different set of calls during WM_NCCALCSIZE.
3. For the same window: what WM_NCHITTEST answered, and which clicks and commands for the edges came."""
import re
import sys
from collections import Counter, defaultdict

CALL = re.compile(r"([0-9a-f]+):Call ([\w-]+)\.(\w+)\((.*?)\) ret=")
RET = re.compile(r"([0-9a-f]+):Ret  ([\w-]+)\.(\w+)\(\) retval=([0-9a-f]+)")
MESSAGE = re.compile(r"([0-9a-f]+):(Call|Ret ) (?:window|dialog) proc \S+ \(hwnd=(\w+),msg=(\w+)(?: \[\w+\])?,wp=([0-9a-f]+),lp=([0-9a-f]+)\)(?: retval=([0-9a-f]+))?")
HITS = {-2: "error", -1: "transparent", 0: "nowhere", 1: "client", 2: "caption", 3: "menu", 8: "minimize", 9: "maximize", 10: "left", 11: "right", 12: "top", 13: "top left", 14: "top right",
        15: "bottom", 16: "bottom left", 17: "bottom right", 18: "border", 20: "close"}
# which arguments say what is asked; the others are handles and addresses
ASKED = {"GetSystemMetrics": (0,), "GetSystemMetricsForDpi": (0, 1), "SystemParametersInfoA": (0,), "SystemParametersInfoW": (0,), "SystemParametersInfoForDpi": (0,), "SHAppBarMessage": (0,),
         "DwmGetWindowAttribute": (1,), "DwmSetWindowAttribute": (1,), "AdjustWindowRect": (1, 2), "AdjustWindowRectEx": (1, 2, 3), "AdjustWindowRectExForDpi": (1, 2, 3, 4), "DefWindowProcA": (1,), "DefWindowProcW": (1,)}


def number(text, bits):
    value = int(text, 16) & ((1 << bits) - 1)
    return value - (1 << bits) if value >> (bits - 1) else value


def name(function, arguments):
    arguments = arguments.split(",")
    shown = [arguments[i].lstrip("0") or "0" for i in ASKED.get(function, ()) if i < len(arguments)]
    return function + (f"({', '.join(shown)})" if shown else "")


functions = defaultdict(Counter)    # function: results
open_calls = defaultdict(list)      # thread: functions
frames = defaultdict(list)          # thread: [window, calls, position], nested
sets = defaultdict(Counter)         # window: (calls, result)
hits = defaultdict(Counter)
events = defaultdict(Counter)
seen = defaultdict(int)

with open(sys.argv[1], errors="replace") as log:
    for line in log:
        if "Call " not in line and "Ret  " not in line:
            continue
        if m := MESSAGE.search(line):
            thread, kind, hwnd, message, wp, lp, result = m.groups()
            if message == "WM_NCCALCSIZE":
                if kind == "Call":
                    frames[thread].append((hwnd, []))
                elif frames[thread]:
                    window, calls = frames[thread].pop()
                    if frames[thread] and frames[thread][-1][0] == window:
                        frames[thread][-1][1].extend(calls)  # the same message, handed on
                    else:
                        sets[window][tuple(calls), "wp=1" if int(wp, 16) else "wp=0"] += 1
            elif kind == "Ret ":
                if message == "WM_NCHITTEST":
                    hits[hwnd][HITS.get(number(result, 32), number(result, 32))] += 1
                elif message in ("WM_NCLBUTTONDOWN", "WM_NCLBUTTONDBLCLK"):
                    events[hwnd][f"{message} {HITS.get(int(wp, 16), int(wp, 16))}"] += 1
                elif message == "WM_SYSCOMMAND" and int(wp, 16) & 0xfff0 in (0xf000, 0xf010, 0xf020, 0xf030, 0xf120):
                    events[hwnd][f"WM_SYSCOMMAND {int(wp, 16):x}"] += 1
                elif message in ("WM_ENTERSIZEMOVE", "WM_EXITSIZEMOVE", "WM_SIZING", "WM_CAPTURECHANGED", "WM_GETMINMAXINFO", "WM_LBUTTONDOWN"):
                    events[hwnd][message] += 1
        elif m := CALL.search(line):
            thread, _, function, arguments = m.groups()
            called = name(function, arguments)
            open_calls[thread].append((function, called))
            if frames[thread]:
                frames[thread][-1][1].append(called)
        elif m := RET.search(line):
            thread, _, function, result = m.groups()
            while open_calls[thread]:
                opened, called = open_calls[thread].pop()
                if opened == function:
                    functions[called][result.lstrip("0")[-8:] or "0"] += 1
                    break

print("FUNCTIONS: calls, results")
for called, results in sorted(functions.items()):
    values = ", ".join(f"{k} x{v}" for k, v in results.most_common(3)) + (f", and {len(results) - 3} others" if len(results) > 3 else "")
    print(f" {called:44} {sum(results.values()):7}  {values}")
# frame windows get clicks or tests on their edges, or calculate with the longest set of calls
rank = sorted(sets, key=lambda w: (len(hits[w]) > 1, sum(sets[w].values()), sum(hits[w].values())), reverse=True)
for number_, window in enumerate(rank[:3], 1):
    print(f"\nWINDOW {number_}: WM_NCCALCSIZE {sum(sets[window].values())} times")
    for (calls, wp), count in sets[window].most_common(4):
        short = []
        for call in calls:
            if short and short[-1][0] == call:
                short[-1][1] += 1
            else:
                short.append([call, 1])
        print(f"  {count} times, {wp}: " + (" ".join(c + (f" x{n}" if n > 1 else "") for c, n in short[:40]) or "nothing of the list"))
    print("  hit tests: " + (", ".join(f"{k} {v}" for k, v in hits[window].most_common()) or "none"))
    print("  events: " + (", ".join(f"{k} {v}" for k, v in sorted(events[window].items())) or "none"))
if not functions:
    sys.exit("INVALID there are no calls in this log")
