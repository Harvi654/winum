#!/usr/bin/env python3
"""Runs window-states.exe and prints a table: what the program wanted, what Windows functions say, what the driver asked the compositor for,
what it answered, and what Wine keeps. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   window-states.py wine window-states.exe [modes|taskbar]   in a Wayland session
   window-states.py LOG                                 the stderr of a run, also one from Windows

N normal, M maximized, F fullscreen, T tiled, R resizing. A line is marked with ! if the state isn't the one that the program wanted, and with ~ if the
compositor has another state than the window at the end of the step."""
import os
import re
import subprocess
import sys

if len(sys.argv) == 2 and os.path.isfile(sys.argv[1]): lines = open(sys.argv[1], errors="replace").read().splitlines()
else:
    env = dict(os.environ, WAYLAND_DEBUG="1", WINEDEBUG="-all,err+all,trace+waylanddrv")
    lines = []
    with subprocess.Popen(sys.argv[1:], env=env, stderr=subprocess.PIPE) as run:
        for line in run.stderr:
            lines.append(line.decode(errors="replace").rstrip("\r\n"))
            if lines[-1].startswith("NOTE click"): print(lines[-1][5:], flush=True)  # somebody has to do it now
REQUEST = re.compile(r"-> xdg_toplevel[@#](\d+)\.((?:un)?set_(?:maximized|minimized|fullscreen))\(")
ANSWER = re.compile(r"xdg_toplevel_handle_configure hwnd=(\S+) (\d+)x(\d+),(0x\w+|0)")
KEPT = re.compile(r"wayland_surface_update_state_toplevel hwnd=(\S+) window_state=(0x\w+|0) \w+->state=(0x\w+|0)")
STATE = re.compile(r"STATE wanted (\w) is (\w)(\w?) window (\S+ \S+) client (\S+) normal (\S+) sizes (\S+)")


def states(value):
    value = int(value, 0)
    return "".join(c for i, c in enumerate("MRTF") if value >> i & 1) or "N"


step, rows, asked, answers, kept, errors, bad, different = None, 0, [], [], None, 0, 0, 0
print(f"{'':2} {'nr step':44} {'wants':5} {'is':3} {'WM_SIZE':7} {'window':20} {'client':10} {'asked for':34} {'answers':44} Wine keeps")
for line in lines:
    if line.startswith("STEP "): step, asked, answers, kept = line[5:].strip(), [], [], None
    elif m := REQUEST.search(line): asked.append(m[2].replace("set_", "", 1) if m[2].startswith("set_") else "un" + m[2][6:])
    elif m := ANSWER.search(line): answers.append(f"{states(m[4])}{m[2]}x{m[3]}" if m[2] != "0" else states(m[4]))
    elif m := KEPT.search(line): kept = f"window {states(m[2])}, compositor {states(m[3])}"
    elif ":err:" in line and not re.search("wayland_process_init|process_run_key|ZwLoadDriver", line) or "wl_display" in line and ".error(" in line:
        errors += 1
        print("  ", line[:150])
    elif line.startswith(("SCREEN", "NOTE", "DONE")): print("  ", line.strip())
    elif m := STATE.search(line):
        rows += 1
        wrong = m[1] != m[2]
        last = re.match("[NMRTF]+", answers[-1])[0] if answers else None
        # of the last answer in this step only. Minimized and hidden windows have no state that could be compared
        other = last is not None and m[2] in "nm" and ("M" in last) != (m[2] == "m")
        bad += wrong; different += other
        short = lambda l, n: " ".join(l if len(l) <= n else l[:1] + [".."] + l[1 - n:])
        print(f"{'!' if wrong else ' '}{'~' if other else ' '} {step:44} {m[1]:5} {(m[2] + m[3]):3} {m[7]:7} {m[4]:20} {m[5]:10} {short(asked, 3) or '-':34} "
              f"{short(answers, 4) or '-':44} {kept or '-'}")
print(f"steps={rows} not_as_wanted={bad} compositor_differs={different} errors={errors}")
