#!/usr/bin/env python3
"""Runs layered-steps.exe and compares screenshots. AI-assisted (Claude), original code; LGPL-2.1-or-later.

  layered-steps.py run DIRECTORY COMMAND...    DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor
  layered-steps.py compare DIRECTORY1 DIRECTORY2
"""
import os
import subprocess
import sys


def run(directory, command):
    env = {name: value for name, value in os.environ.items() if name != "DISPLAY"}
    os.makedirs(directory, exist_ok=True)
    program = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
    steps = 0
    for line in program.stdout:
        if not line.startswith("STEP"):
            continue
        print(line.strip(), flush=True)
        subprocess.run(["import", "-window", "root", f"{directory}/s{line.split()[1]}.png"], check=True)
        steps += 1
        program.stdin.write("\n")
        program.stdin.flush()
    print("complete" if steps == 15 else f"INVALID, {steps} steps of 15")
    return steps != 15


def compare(first, second):
    different = []
    for step in range(1, 16):
        result = subprocess.run(["compare", "-metric", "AE", f"{first}/s{step}.png", f"{second}/s{step}.png", "null:"],
                                capture_output=True, text=True)
        if result.returncode > 1:
            sys.exit(f"INVALID, step {step}: {result.stderr.strip()}")
        if result.returncode:
            different.append((step, result.stderr.split()[0]))
    print("different steps and pixels:", different or "none")
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 4 and sys.argv[1] == "run":
        sys.exit(run(sys.argv[2], sys.argv[3:]))
    if len(sys.argv) == 4 and sys.argv[1] == "compare":
        sys.exit(compare(sys.argv[2], sys.argv[3]))
    sys.exit(__doc__)
