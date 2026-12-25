"""Run cycles.c and judge what the host keeps. Usage in drive_c: cycles.py END LOG
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os
from pathlib import Path
import re
import subprocess
import sys

ENDS = {"quit": (16, 0), "kill": (16, 71), "locked": (16, 71), "slow": (2, 0)}  # producers, their exit code
COUNTS = {"created": rb"d3dkmt_swapchain_create Created", "opened": rb"d3dkmt_swapchain_open Opened",
          "destroyed": rb"d3dkmt_swapchain_destroy local", "queued": rb"d3dkmt_swapchain_queue_present local",
          "released": rb"d3dkmt_swapchain_release_image local", "acquired": rb"d3dkmt_swapchain_acquire_image returning 0 ",
          "drew": rb"K1N4 drew ", "stuck": rb"K1N4 producer_stuck"}


def judge(end, rc, log):
    """Return the problems, and the numbers for the report."""
    producers, expected = ENDS[end]
    n = {name: len(re.findall(pattern, log)) for name, pattern in COUNTS.items()}
    cycles = [(int(c), int(h)) for c, h in re.findall(rb"K1N4 cycle code=(\d+) handles=(\d+)", log)]
    handles = [h for _, h in cycles]
    closed = [int(h) for h in re.findall(rb"K1N4 closed handles=(\d+)", log)]
    problems = []
    if rc or n["stuck"] or len(closed) != 1:
        problems.append("host")
    if [c for c, _ in cycles] != [expected] * producers or n["drew"] != producers:
        problems.append("producers")
    # The compositor may resize a new window once, then a first swapchain is replaced.
    if n["opened"] < producers or not n["queued"]:
        problems.append("setup")
    if n["queued"] != n["acquired"] or n["queued"] != n["released"]:
        problems.append("images")
    if n["created"] != n["destroyed"]:
        problems.append("swapchains")
    steady = handles[4:] if end != "slow" else handles[1:]
    if len(set(steady)) != 1 or not closed or closed[0] > steady[-1]:
        problems.append("handles")
    return problems, n, handles + closed


def main(end, path):
    env = dict(os.environ, WINEDEBUG="-all,+pid,trace+d3dkmt,warn+d3dkmt,err+d3dkmt")
    with Path(path).open("xb") as log:
        try:
            rc = subprocess.run([env["WINELOADER"], r"C:\k1.exe", end], env=env, stdin=subprocess.DEVNULL,
                                stdout=log, stderr=subprocess.STDOUT, timeout=100).returncode
        except subprocess.TimeoutExpired:
            rc = -1
    problems, n, handles = judge(end, rc, Path(path).read_bytes())
    print(f"cycles={end} result={'+'.join(problems) or 'ok'} host_exit={rc} " +
          " ".join(f"{k}={v}" for k, v in n.items()) + f" handles={','.join(map(str, handles))}", flush=True)
    return 1 if problems else 0


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ENDS:
        sys.exit(2)
    sys.exit(main(*sys.argv[1:]))
