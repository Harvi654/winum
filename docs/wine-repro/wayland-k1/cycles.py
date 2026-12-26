"""Run cycles.c and judge what the host keeps. Usage in drive_c: cycles.py END LOG
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os
from pathlib import Path
import re
import subprocess
import sys

# Exit codes of the producers, in the order they end, and how many images each one must queue: a number, or the fewest and the most.
SOME = (1, 12)
ENDS = {"quit": ([0] * 16, [12] * 16), "kill": ([71] * 16, [12] * 16), "locked": ([71] * 16, [12] * 16),
        "slow": ([0] * 2, [12, 100]), "foreign": ([71] * 16, [12] * 16), "vanish": ([0] * 16, [(1, 20000)] * 16),
        "busy": ([0] * 4, [12] + [(1, 20)] * 3), "late": ([0] * 16, [12] + [SOME] * 15), "reuse": ([0] * 2, [14, 12]),
        "allowed": ([0] * 2, [12, (12, 18)]), "denied": ([0] * 2, [12, (12, 18)]), "pair": ([0] * 2, [12, (23, 24)]),
        "idle": ([0, 71], [12, 12])}
ALONE = ("allowed", "denied")  # the presenter ends, so nobody is left to return images or free the last swapchain
MARKS = re.compile(r"(cycle code=\d+|closed|idle) handles=\d+|drew \d+|more \d+ ms|stopped \d+ failed \d+|presenter_lost|producer_stuck|aim_failed")
HEX = rb"(0x[0-9a-f]+|[0-9]+)"
LINE = re.compile(rb"([0-9a-f]+):([0-9a-f]+):(\w+):(\w+):(\w+) (.*)", re.I)


def number(text):
    return int(text, 0)


class Trace:
    """Follow each image by its swapchain: acquired, queued, then given back by the host.

    A log that lacks a line, or has one twice, must not pass. Each step has to fit to the ones before it, and at the
    end the caller compares what is left.

    An image counts as given back when the host thread that began it has released the mutex of the swapchain again.
    That is no proof of anything on the screen."""

    def __init__(self, log):
        self.problems = set()
        self.host = None
        self.shared = {}    # global -> chain
        self.local = {}     # (process, local) -> chain
        self.state = {}     # (chain, index) -> acquired or queued, free if missing
        self.acquiring = {}  # thread -> [chain, mutex steps], for the producers
        self.giving = {}    # thread -> [chain, index, mutex taken]
        self.created = self.destroyed = self.began = self.given = 0
        self.gone = []      # chains of the producers that found the presenter gone
        self.refused = []   # chains that no longer fit to the window, a producer then stops before it takes the mutex
        self.asked = set()  # threads that asked for a mutex and did not release it
        self.used = set()   # chains that a producer opened
        self.current = {}   # producer thread -> the chain it opened last
        self.replaced = set()
        self.queued = {}    # producer process -> images, in the order they began
        self.opened = {}    # producer process -> chains
        self.globals = []
        self.marks = []
        for line in log.split(b"\n"):
            if line.startswith(b"K1N4 "):
                self.marks.append(line[5:].strip().decode("ascii", "replace"))
            elif match := LINE.match(line):
                self.call(*match.groups())
            elif b"K1N4 " in line or b":d3dkmt:" in line:
                self.problems.add("log")    # two lines in one, so something is missing
        if any(not MARKS.fullmatch(mark) for mark in self.marks):
            self.problems.add("log")
        for chain, mutex in self.acquiring.values():
            self.refuse(chain, mutex)
        if self.giving or "acquired" in self.state.values():
            self.problems.add("images")
        # the images that the host never gave back, for each swapchain
        self.left = [chain for (chain, _), state in self.state.items() if state == "queued"]

    def call(self, pid, tid, level, channel, name, text):
        thread, name = (pid, tid), name.decode()
        if level == b"warn" and text.startswith(b"Failed to lock swapchain"):
            self.problems.add("mutex")
        # The host answered in time, but threw the swapchain away before the producer could open it.
        if level == b"warn" and name == "d3dkmt_swapchain_open" and text.startswith(b"Failed to open"):
            self.problems.add("lost")
        if level != b"trace" or channel != b"d3dkmt":
            return
        if name == "NtGdiDdDDIAcquireKeyedMutex2":
            self.asked.add(thread)
        elif name == "NtGdiDdDDIReleaseKeyedMutex2":
            if thread not in self.asked:
                self.problems.add("mutex")
            self.asked.discard(thread)
        if name == "NtGdiDdDDIAcquireKeyedMutex2" and thread in self.giving:
            if self.giving[thread][2]:
                self.problems.add("images")
            self.giving[thread][2] = True
        elif name == "NtGdiDdDDIAcquireKeyedMutex2" and thread in self.acquiring:
            self.acquiring[thread][1] += "a"
        elif name == "NtGdiDdDDIReleaseKeyedMutex2" and thread in self.acquiring:
            self.acquiring[thread][1] += "r"
        elif name == "wait_for_sync_cpu" and thread in self.acquiring:
            self.acquiring[thread][1] += "w"
        elif name == "NtGdiDdDDIReleaseKeyedMutex2" and thread in self.giving:
            chain, index, taken = self.giving.pop(thread)
            if not taken or self.state.pop((chain, index), None) != "queued":
                self.problems.add("images")
            self.given += 1
        elif not name.startswith("d3dkmt_swapchain_"):
            return
        elif match := re.match(rb"Created swapchain \S+/" + HEX + rb" global " + HEX, text):
            self.host = self.host or pid
            self.created += 1
            if (pid, number(match[1])) in self.local:
                self.problems.add("swapchains")
            self.globals.append(number(match[2]))
            self.local[pid, number(match[1])] = self.shared[number(match[2])] = self.created
            if pid != self.host:
                self.problems.add("host")
        elif match := re.match(rb"Opened global " + HEX + rb" swapchain \S+/" + HEX, text):
            chain = self.shared.get(number(match[1]), 0)
            if not chain or pid == self.host or (pid, number(match[2])) in self.local or chain in self.used:
                self.problems.add("setup")
            self.used.add(chain)
            if thread in self.current:
                self.replaced.add(self.current[thread])
            self.current[thread] = chain
            self.local[pid, number(match[2])] = chain
            self.opened[pid] = self.opened.get(pid, 0) + 1
            self.queued.setdefault(pid, 0)
        elif name == "d3dkmt_swapchain_destroy" and (match := re.match(rb"local " + HEX, text)):
            if self.local.pop((pid, number(match[1])), None) is None:
                self.problems.add("swapchains")
            self.destroyed += 1
        elif name == "d3dkmt_swapchain_acquire_image":
            if match := re.match(rb"local " + HEX, text):
                chain = self.local.get((pid, number(match[1])), 0)
                if thread in self.acquiring:
                    # after a refusal the producer goes on with a new one
                    if self.acquiring[thread][0] == chain:
                        self.problems.add("images")
                    self.refuse(*self.acquiring.pop(thread))
                self.acquiring[thread] = [chain, ""]
            elif text.startswith(b"returning "):
                chain, mutex = self.acquiring.pop(thread, (0, ""))
                if match := re.match(rb"returning 0 index " + HEX, text):
                    self.step(chain, number(match[1]), None, "acquired")
                # it may ask for the mutex again, and it may wait for an image and then look again
                if not re.fullmatch("(a+rw)*a+r", mutex):
                    self.problems.add("images")
            elif text.startswith(b"Remote swapchain"):
                self.gone.append(self.acquiring.pop(thread, (0, ""))[0])
        elif match := re.match(rb"local " + HEX + rb" index " + HEX, text):
            chain, index = self.local.get((pid, number(match[1])), 0), number(match[2])
            if name == "d3dkmt_swapchain_queue_present":
                self.step(chain, index, "acquired", "queued")
                self.queued[pid] = self.queued.get(pid, 0) + 1
            elif name == "d3dkmt_swapchain_release_image":
                if thread in self.giving:
                    self.problems.add("images")
                self.giving[thread] = [chain, index, False]
                self.began += 1

    def refuse(self, chain, mutex):
        if mutex or not chain:
            self.problems.add("images")
        self.refused.append(chain)

    def step(self, chain, index, before, now):
        if not chain or index > 2 or self.state.get((chain, index)) != before:
            self.problems.add("images")
        self.state[chain, index] = now


def judge(end, rc, log):
    """Return the problems, and the numbers for the report."""
    codes, images = ENDS[end]
    trace = Trace(log)
    marks = "\n".join(trace.marks)
    cycles = [(int(c), int(h)) for c, h in re.findall(r"^cycle code=(\d+) handles=(\d+)$", marks, re.M)]
    handles = [h for _, h in cycles]
    closed = [int(h) for h in re.findall(r"^closed handles=(\d+)$", marks, re.M)]
    drew = [int(n) for n in re.findall(r"^drew (\d+)$", marks, re.M)]
    queued = list(trace.queued.values())
    problems = set(trace.problems)
    if rc or "producer_stuck" in marks or "aim_failed" in marks or len(closed) != 1 or not trace.marks[-1].startswith("closed"):
        problems.add("host")
    if [c for c, _ in cycles] != codes or len(drew) != len(codes):
        problems.add("producers")
    # The compositor may resize a new window once, then a first swapchain is replaced.
    if len(queued) != len(codes) or not trace.created:
        problems.add("setup")
    # The first creation also starts the presenter. If that takes over 100 ms, the producer goes on without the frame.
    late = trace.created - sum(trace.opened.values())
    # The same goes for a presenter that is slow on purpose. One frame for each producer, and one late creation for each frame.
    for n in range(min(len(queued), len(images)) if end == "slow" else 1 if queued else 0):
        if late > 0 and isinstance(images[n], int) and queued[n] == images[n] - 1:
            images = images[:n] + [queued[n]] + images[n + 1:]
            late -= 1
    ranges = [(want, want) if isinstance(want, int) else want for want in images]
    if len(queued) != len(images) or any(not low <= got <= high for got, (low, high) in zip(queued, ranges)):
        problems.add("images")
    # An image may stay queued only if its swapchain, its window or the presenter is gone on purpose.
    may_stay = {"vanish": range(1, trace.created + 1), "reuse": [1], "allowed": [trace.created], "denied": [trace.created]}
    if trace.given + len(trace.left) != sum(queued) or any(chain not in may_stay.get(end, ()) for chain in trace.left):
        problems.add("images")
    # Exactly one draw finds the presenter gone. No other producer may think so.
    if trace.gone != ([trace.created] if end in ALONE else []):
        problems.add("loss")
    # Once per producer the window is gone. Otherwise only a replaced swapchain is refused, never one that is still in use.
    if len(trace.refused) > len(codes) or end != "vanish" and set(trace.refused) & set(range(trace.created + 1)) - trace.replaced:
        problems.add("images")
    if trace.created - trace.destroyed != (1 if end in ALONE else 0):
        problems.add("swapchains")
    if end == "slow":
        stops = [(int(a), int(b)) for a, b in re.findall(r"^stopped (\d+) failed (\d+)$", marks, re.M)]
        if len(stops) != 1 or stops[0][0] < 5 or stops[0][1]:
            problems.add("stops")
    if end == "reuse":
        if len(re.findall(r"^more \d+ ms$", marks, re.M)) != 1:
            problems.add("setup")
        # The second swapchain must get the global handle of the first, and nobody may destroy it early.
        if len(trace.globals) < 2 or trace.globals[-2] != trace.globals[-1]:
            problems.add("setup")
        # Both old images were shown before the second creation came. That is fine, but it tests nothing.
        elif trace.given == sum(queued) and sum(trace.opened.values()) == 2:
            problems.add("missed")
        elif sum(trace.opened.values()) != 2 or trace.given != sum(queued) - 2:
            problems.add("mixed")
    # Nothing was late, or in the case of two threads not only the first creation, so it tests nothing.
    if end == "late" and queued[1:] and min(queued[1:]) == 12 or end == "pair" and queued[1:] == [24]:
        problems.add("missed")
    # The other thread has to keep its swapchain, and the first one asks again only once.
    if end == "pair" and list(trace.opened.values())[1:] != [2]:
        problems.add("lost")
    if end == "idle":
        idle = [int(h) for h in re.findall(r"^idle handles=(\d+)$", marks, re.M)]
        if len(idle) != 1 or not handles or idle[0] > handles[0]:
            problems.add("handles")
    if end in ALONE:
        lost = re.findall(r"^more (\d+) ms$", marks, re.M)
        if marks.count("presenter_lost") != 1 or len(lost) != 1 or int(lost[0]) > 3000:
            problems.add("loss")
    # What a run still uses may differ for the first ones, which load libraries and start the presenter.
    elif len(cycles) == 16 and len(set(handles[4:])) != 1:
        problems.add("handles")
    if end not in ALONE and (not closed or not handles or closed[0] > handles[-1]):
        problems.add("handles")
    numbers = {"created": trace.created, "opened": sum(trace.opened.values()), "late": trace.created - sum(trace.opened.values()), "destroyed": trace.destroyed,
               "queued": sum(queued), "began": trace.began, "given": trace.given, "left": len(trace.left)}
    return sorted(problems), numbers, handles + closed


def main(end, path):
    """Only a run that did not test anything is repeated, and only a few times."""
    for n in range(5):
        problems = run(end, f"{path}.missed{n}" if n else path)
        if problems != ["missed"]:
            break
    return 1 if problems else 0


def run(end, path):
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
    return problems


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ENDS:
        sys.exit(2)
    sys.exit(main(*sys.argv[1:]))
