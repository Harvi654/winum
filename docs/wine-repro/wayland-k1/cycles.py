"""Run cycles.c and judge what the host keeps. Usage in drive_c: cycles.py END LOG
The ends open, post, destroy, both, export and waitfail need LD_PRELOAD=fault.so, see fault.c.
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os
from pathlib import Path
import re
import subprocess
import sys

# Exit codes of the producers, in the order they end; how often each one draws, and how often it says so;
# and the fewest and the most draws of those that are tested for which one got no swapchain. The ones before only warm up.
ENDS = {"quit": ([0] * 16, [12] * 16, (0, 0)), "kill": ([71] * 16, [12] * 16, (0, 0)), "locked": ([71] * 16, [12] * 16, (0, 0)),
        "slow": ([0] * 2, [12, 100], (0, 1)), "foreign": ([71] * 16, [12] * 16, (0, 0)), "vanish": ([0] * 16, None, (0, 20000)),
        "busy": ([0] * 4, [12, 20, 20, 20], (1, 19)), "late": ([0] * 16, [12] * 16, (0, 11)), "reuse": ([0] * 2, [14, 12], (0, 0)),
        "allowed": ([0] * 2, [12, 18], (0, 5)), "denied": ([0] * 2, [12, 18], (0, 5)), "pair": ([0] * 3, [12, 12, 24], (1, 1)),
        "idle": ([0, 0, 71], [12] * 3, (0, 0)), "last": ([0] * 3, [12] * 3, (0, 0)), "open": ([0] * 3, [12, 12, 13], (1, 1)),
        "post": ([0] * 3, [12] * 3, (0, 0)), "destroy": ([0] * 3, [12, 12, 13], (0, 0)), "both": ([0] * 3, [12] * 3, (0, 0)),
        "export": ([0] * 3, [12] * 3, (6, 6)),
        "waitfail": ([0, 0, 71], [12] * 3, (0, 0)), "other": ([0] * 4, [12] * 4, (0, 0)), "change": ([0] * 3, [12] * 3, (0, 0))}
WARM = dict.fromkeys(("pair", "idle", "last", "open", "post", "destroy", "both", "export", "waitfail", "other", "change"), 2)  # the others 1
SAID = {"reuse": [12, 12], "allowed": [12, 12], "denied": [12, 12]}  # the others say how often they drew
LATE = ("late", "busy", "pair")  # what got no swapchain has to be the first request, and it has to run into its limit of 100 ms
FAULTS = {"open": ["open"], "post": ["post"] * 3, "destroy": ["destroy"], "both": ["post", "lock"] * 3, "export": ["export"] * 6, "waitfail": ["waitfail"]}  # made by fault.c
IDLE = ("idle", "open", "destroy", "waitfail")  # nothing happens in the host for a second
RETRY = .09     # a mutex is asked for again only after its timeout of 100 ms
ALONE = ("allowed", "denied")  # the presenter ends, so nobody is left to return images or free the last swapchain
MARKS = re.compile(r"(cycle code=\d+|closed|idle) handles=\d+|drew \d+|more \d+ ms|stopped \d+ failed \d+|presenter_lost|producer_stuck|aim_failed|threads drew \d+ \d+|changed|(fault \w+|failed wait) [0-9a-f]+:[0-9a-f]+( attempt=\d+ image=\d+)?")
HEX = rb"(0x[0-9a-f]+|[0-9]+)"
LINE = re.compile(rb" *(\d+\.\d+):([0-9a-f]+):([0-9a-f]+):(\w+):(\w+):(\w+) (.*)", re.I)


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
        self.giving = {}    # thread -> [chain, index, when it asked for the mutex last]
        self.making = {}    # host thread -> the request that it works on, as (process, number)
        self.source = {}    # chain -> that request
        self.cancelled = set()  # requests
        self.last = {}      # thread -> its last d3dkmt_swapchain call, as (name, chain, index)
        self.faults = []    # what fault.c did, in this order
        self.faulty_cycles = set()  # how many producers had ended before each of them
        self.exports = []   # for each image that could not be made: the request that the host worked on, the attempt and the image
        self.presenters = set()     # the threads that created the swapchains
        self.failed_waits = []      # how many marks there were before each one, and its thread
        self.returned = []  # chains of the images that a producer took back, because it could not post them
        self.lost = []      # and could not take back
        self.retire = {}    # producer thread -> the chain that it can't use any more
        self.threads = {}   # producer thread -> images
        # for each mark: created, destroyed, the chains with queued images, the requests of the newest producer, the chains that
        # exist, and for each chain how many images it got, at that time
        self.at = []
        self.images = {}    # chain -> images
        self.waiting_at = {}    # chain -> chains with queued images when it was created
        self.created = self.destroyed = self.began = self.given = 0
        self.gone = []      # chains of the producers that found the presenter gone
        self.refused = []   # chains that no longer fit to the window, a producer then stops before it takes the mutex
        self.asked = set()  # threads that asked for a mutex and did not release it
        self.used = set()   # chains that a producer opened
        self.current = {}   # producer thread -> the chain it opened last
        self.replaced = set()
        self.requests = {}  # producer process -> [thread, time, answered, how long it took], for each request for a swapchain
        self.waiting = {}   # thread -> its last request, until its next line
        self.failed = 0     # swapchains that were created, but the producer could not open them
        self.ended = {}     # chain -> how many were created when it was destroyed
        self.queued = {}    # producer process -> images, in the order they began
        self.opened = {}    # producer process -> chains
        self.globals = []
        self.marks = []
        for line in log.split(b"\n"):
            if line.startswith(b"K1N4 "):
                self.marks.append(line[5:].strip().decode("ascii", "replace"))
                self.at.append((self.created, self.destroyed, self.queued_chains(), len(list(self.requests.values())[-1]) if self.requests else 0,
                                set(range(1, self.created + 1)) - set(self.ended), dict(self.images)))
                if match := re.fullmatch(r"failed wait ([0-9a-f]+):([0-9a-f]+)", self.marks[-1]):
                    self.failed_waits.append((len(self.marks) - 1, (int(match[1], 16), int(match[2], 16))))
                if match := re.fullmatch(r"fault (\w+) ([0-9a-f]+):([0-9a-f]+)(?: attempt=(\d+) image=(\d+))?", self.marks[-1]):
                    self.fault(match[1], (int(match[2], 16), int(match[3], 16)), int(match[4] or 0), int(match[5] or 0))
            elif match := LINE.match(line):
                self.call(*match.groups())
            elif b"K1N4 " in line or b":d3dkmt:" in line or b":wgl:" in line:
                self.problems.add("log")    # two lines in one, so something is missing
        if any(not MARKS.fullmatch(mark) for mark in self.marks):
            self.problems.add("log")
        for chain, mutex, _ in self.acquiring.values():
            self.refuse(chain, mutex)
        if self.giving or "acquired" in self.state.values():
            self.problems.add("images")
        # the images that the host never gave back, for each swapchain
        self.left = self.queued_chains()

    def queued_chains(self):
        return [chain for (chain, _), state in self.state.items() if state == "queued"]

    def fault(self, name, thread, attempt=0, image=0):
        """Each one belongs to the call that the thread is in."""
        self.faults.append(name)
        if not name.startswith("wait"):     # these fail in every cycle, and are looked at in judge()
            self.faulty_cycles.add(sum(mark.startswith("cycle") for mark in self.marks))
        call, chain, index = self.last.get(thread, ("", 0, 0))
        if name == "post":
            if call != "d3dkmt_swapchain_queue_present" or self.state.get((chain, index)) != "queued":
                self.problems.add("faults")
            self.state[chain, index] = "unsent"
        elif name == "lock":
            if call != "d3dkmt_swapchain_release_image" or self.state.get((chain, index)) != "unsent" or thread not in self.giving:
                self.problems.add("faults")
            self.giving.pop(thread, None)
            self.asked.discard(thread)
            self.state[chain, index] = "lost"
            self.lost.append(chain)
            self.retire[thread] = chain
        elif name.startswith("wait") or name == "export":
            if thread not in self.presenters:
                self.problems.add("faults")
            if name == "export":
                # The host said for which request it works. One failure ends that, so a second one has to have its own.
                self.exports.append((self.making.pop(thread, (0, 0)), attempt, image))
        elif call != {"open": "d3dkmt_swapchain_create_remote", "destroy": "d3dkmt_swapchain_destroy_remote"}.get(name, call):
            self.problems.add("faults")

    def call(self, time, pid, tid, level, channel, name, text):
        pid = int(pid, 16)
        thread, name, time = (pid, int(tid, 16)), name.decode(), float(time)
        if thread in self.waiting:
            request = self.waiting.pop(thread)
            request[3] = time - request[1]
        if level == b"warn" and text.startswith(b"Failed to lock swapchain") and self.last.get(thread, ("", 0, 0))[1] not in self.lost:
            self.problems.add("mutex")
        # The host answered in time, but threw the swapchain away before the producer could open it.
        if level == b"warn" and name == "d3dkmt_swapchain_open" and text.startswith(b"Failed to open"):
            self.failed += 1
        # The host says for which request it works, first in the thread of the toplevel window, then in the presenter.
        if level == b"trace" and name in ("create_opengl_swapchain", "cancel_opengl_swapchains") and \
                (match := re.match(rb"toplevel \S+ hwnd \S+ request " + HEX, text)):
            request = number(match[1]) & 0xffffffff, number(match[1]) >> 32
            if name == "create_opengl_swapchain":
                self.making[thread] = request
            else:
                # only a request that was made by now, and that got no answer
                made = self.requests.get(request[0], [])
                if not 0 < request[1] <= len(made) or made[request[1] - 1][2]:
                    self.problems.add("lost")
                self.cancelled.add(request)
        if level != b"trace" or channel != b"d3dkmt":
            return
        if name == "NtGdiDdDDIAcquireKeyedMutex2":
            self.asked.add(thread)
        elif name == "NtGdiDdDDIReleaseKeyedMutex2":
            if thread not in self.asked:
                self.problems.add("mutex")
            self.asked.discard(thread)
        if name == "NtGdiDdDDIAcquireKeyedMutex2" and thread in self.giving:
            if self.giving[thread][2] and time - self.giving[thread][2] < RETRY:
                self.problems.add("images")
            self.giving[thread][2] = time
        elif name == "NtGdiDdDDIAcquireKeyedMutex2" and thread in self.acquiring:
            if self.acquiring[thread][1].endswith("a") and time - self.acquiring[thread][2] < RETRY:
                self.problems.add("images")
            self.acquiring[thread][1] += "a"
            self.acquiring[thread][2] = time
        elif name == "NtGdiDdDDIReleaseKeyedMutex2" and thread in self.acquiring:
            self.acquiring[thread][1] += "r"
        elif name == "wait_for_sync_cpu" and thread in self.acquiring:
            self.acquiring[thread][1] += "w"
        elif name == "NtGdiDdDDIReleaseKeyedMutex2" and thread in self.giving:
            chain, index, taken = self.giving.pop(thread)
            # Only what could not be posted goes back to the producer directly.
            if not taken or self.state.pop((chain, index), None) != ("queued" if pid == self.host else "unsent"):
                self.problems.add("images")
            if pid == self.host:
                self.given += 1
            else:
                self.returned.append(chain)
        elif not name.startswith("d3dkmt_swapchain_"):
            return
        elif name in ("d3dkmt_swapchain_destroy_remote", "d3dkmt_swapchain_create_remote"):
            self.last[thread] = name, 0, 0
            if match := re.match(rb"local " + HEX, text):
                chain = self.local.pop((pid, number(match[1])), None)
                if not chain or self.retire.get(thread, chain) != chain:
                    self.problems.add("swapchains")
        if not name.startswith("d3dkmt_swapchain_"):
            return
        # A swapchain with an image that is lost has to be given up before anything else.
        if self.retire.pop(thread, None) and name not in ("d3dkmt_swapchain_destroy_remote", "d3dkmt_swapchain_release_image"):
            self.problems.add("images")
        if name == "d3dkmt_swapchain_create_remote":
            self.waiting[thread] = [thread, time, False, 0]
            self.requests.setdefault(pid, []).append(self.waiting[thread])
        elif match := re.match(rb"Created swapchain \S+/" + HEX + rb" global " + HEX, text):
            self.host = self.host or pid
            self.presenters.add(thread)
            self.created += 1
            if (pid, number(match[1])) in self.local:
                self.problems.add("swapchains")
            self.globals.append(number(match[2]))
            self.local[pid, number(match[1])] = self.shared[number(match[2])] = self.created
            if pid != self.host:
                self.problems.add("host")
            self.waiting_at[self.created] = self.queued_chains()
            # It belongs to a request that a producer has made by now.
            self.source[self.created] = process, count = self.making.pop(thread, (0, 0))
            if not 0 < count <= len(self.requests.get(process, [])):
                self.problems.add("lost")
        elif match := re.match(rb"Opened global " + HEX + rb" swapchain \S+/" + HEX, text):
            chain = self.shared.get(number(match[1]), 0)
            if not chain or pid == self.host or (pid, number(match[2])) in self.local or chain in self.used:
                self.problems.add("setup")
            self.used.add(chain)
            # A producer cancels only what it has given up, so it can't open that any more.
            if self.source.get(chain) in self.cancelled:
                self.problems.add("lost")
            mine = [request for request in self.requests.get(pid, []) if request[0] == thread]
            if not mine or mine[-1][2] or self.source.get(chain) != (pid, 1 + next(i for i, r in enumerate(self.requests[pid]) if r is mine[-1])):
                self.problems.add("setup")
            else:
                mine[-1][2] = True
            if thread in self.current:
                self.replaced.add(self.current[thread])
            self.current[thread] = chain
            self.local[pid, number(match[2])] = chain
            self.opened[pid] = self.opened.get(pid, 0) + 1
            self.queued.setdefault(pid, 0)
        elif name == "d3dkmt_swapchain_destroy" and (match := re.match(rb"local " + HEX, text)):
            chain = self.local.pop((pid, number(match[1])), None)
            if chain is None:
                self.problems.add("swapchains")
            self.ended[chain] = self.created, chain in self.used or self.source.get(chain) in self.cancelled
            self.destroyed += 1
        elif name == "d3dkmt_swapchain_acquire_image":
            if match := re.match(rb"local " + HEX, text):
                chain = self.local.get((pid, number(match[1])), 0)
                if thread in self.acquiring:
                    # after a refusal the producer goes on with a new one
                    if self.acquiring[thread][0] == chain:
                        self.problems.add("images")
                    self.refuse(*self.acquiring.pop(thread)[:2])
                self.acquiring[thread] = [chain, "", 0]
            elif text.startswith(b"returning "):
                chain, mutex, _ = self.acquiring.pop(thread, (0, "", 0))
                if match := re.match(rb"returning 0 index " + HEX, text):
                    self.step(chain, number(match[1]), None, "acquired")
                # it may ask for the mutex again, and it may wait for an image and then look again
                if not re.fullmatch("(a+rw)*a+r", mutex):
                    self.problems.add("images")
            elif text.startswith(b"Remote swapchain"):
                self.gone.append(self.acquiring.pop(thread, (0, ""))[0])
        elif match := re.match(rb"local " + HEX + rb" index " + HEX, text):
            chain, index = self.local.get((pid, number(match[1])), 0), number(match[2])
            self.last[thread] = name, chain, index
            if name == "d3dkmt_swapchain_queue_present":
                self.step(chain, index, "acquired", "queued")
                # each thread uses the swapchain that it asked for
                if self.current.get(thread) != chain:
                    self.problems.add("images")
                self.queued[pid] = self.queued.get(pid, 0) + 1
                self.images[chain] = self.images.get(chain, 0) + 1
                self.threads[thread] = self.threads.get(thread, 0) + 1
            elif name == "d3dkmt_swapchain_release_image":
                if thread in self.giving:
                    self.problems.add("images")
                self.giving[thread] = [chain, index, 0]
                self.began += pid == self.host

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
    codes, draws, lacks = ENDS[end]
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
    if trace.failed != (end == "open"):
        problems.add("lost")
    if trace.faults != FAULTS.get(end, []):
        problems.add("storm" if "waitstorm" in trace.faults else "faults")
    # What fails has to be in the cycle that is tested, not in one that warms up.
    if trace.faulty_cycles - {WARM.get(end, 1)}:
        problems.add("faults")
    # The last producer asks seven times. For its first six requests image 1, 2, 3, 1, 2, 3 can't be made, in this order, and nothing of them is left. The seventh
    # gets a swapchain, which needs all three images, and the rest of the frames goes through it. Not each image has to be used: the presenter gives one back before the
    # next frame, and then the producer gets the same one.
    if end == "export":
        tested = list(trace.requests)[-1] if trace.requests else 0
        if trace.exports != [((tested, n + 1), n + 1, n % 3 + 1) for n in range(6)]:
            problems.add("faults")
        mine = [chain for chain, source in trace.source.items() if source[0] == tested]
        if [trace.source[chain] for chain in mine] != [(tested, 7)] or mine[0] not in trace.used:
            problems.add("swapchains")
    if drew != (draws and SAID.get(end, draws) or drew) or not all(drew):
        problems.add("producers")
    # Each draw queues an image, or it asked for a swapchain and got none, or it found the presenter gone. So a line
    # that is missing, or a draw that did nothing, does not fit. Only when the window vanishes, one more draw is refused.
    for n, (process, images) in enumerate(trace.queued.items()):
        requests = trace.requests.get(process, [])
        lack = sum(not answered for _, _, answered, _ in requests)
        rest = (draws or drew)[n:n + 1] or [0]
        rest = rest[0] - images - lack - (n == 1 and end in ALONE)
        if rest not in ((0, 1) if end == "vanish" else (0,)) or images < 1:
            problems.add("images")
        # The first creation also starts the presenter. If that takes over 100 ms, the producer goes on without the frame.
        low, high = lacks if n >= WARM.get(end, 1) or end == "vanish" else (0, 0 if n else 1)
        if lack > high:
            problems.add("images")
        # Nothing was late, so it tests nothing.
        if lack < low or n >= WARM.get(end, 1) and lack and end in LATE and (requests[0][2] or requests[0][3] < .09):
            problems.add("missed")
    # A swapchain that no producer opened belongs to a request that got no answer.
    late = trace.created - sum(trace.opened.values())
    if late > sum(not request[2] for requests in trace.requests.values() for request in requests) or late < (end == "open"):
        problems.add("lost")
    # Its cancellation comes before the next creation. The first one may come through the thread of the toplevel window.
    if any(trace.ended.get(chain) != (chain, True) for chain in set(range(2, trace.created + 1)) - trace.used):
        problems.add("swapchains")
    # At least one creation has to come after its producer gave up, besides the one that starts the presenter. Mostly it did
    # not begin, then it is dropped with its sender.
    if end == "late" and not set(range(2, trace.created + 1)) - trace.used:
        problems.add("missed")
    # An image that could not be sent either comes back at once, or its swapchain is given up.
    if len(trace.returned) != 3 * (end == "post") or len(trace.lost) != 3 * (end == "both") or "unsent" in trace.state.values() or \
            any(chain not in trace.ended for chain in trace.lost) or len(set(trace.lost)) != len(trace.lost):
        problems.add("images")
    # An image may stay queued only if its swapchain, its window or the presenter is gone on purpose.
    may_stay = {"vanish": range(1, trace.created + 1), "reuse": [1], "allowed": [trace.created], "denied": [trace.created]}
    if trace.given + len(trace.left) + len(trace.returned) + len(trace.lost) != sum(queued) or any(chain not in may_stay.get(end, ()) for chain in trace.left):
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
        # Since win32u-swapchain-orphans-v6 the first swapchain stays until its last images are shown. So the second one gets
        # another global handle, and this does not test the serial number any more.
        # A request that came while the presenter started may have left a swapchain that nobody opened, and that was destroyed.
        chains = sorted(trace.used)
        if len(chains) == 2 and trace.globals[chains[0] - 1] != trace.globals[chains[1] - 1] and not trace.left:
            if trace.waiting_at[chains[1]] != [chains[0]] * 2:
                problems.add("missed")
        # Before, the second swapchain must get the global handle of the first, and nobody may destroy it early.
        elif len(trace.globals) < 2 or trace.globals[-2] != trace.globals[-1]:
            problems.add("setup")
        # Both old images were shown before the second creation came. That is fine, but it tests nothing.
        elif trace.given == sum(queued) and sum(trace.opened.values()) == 2:
            problems.add("missed")
        elif sum(trace.opened.values()) != 2 or trace.given != sum(queued) - 2:
            problems.add("mixed")
    # The first thread loses one frame and asks again only once. The other one keeps its swapchain and loses nothing.
    if end == "pair" and not trace.queued:
        problems.add("lost")
    elif end == "pair":
        process = list(trace.queued)[-1]
        mine = [[thread, answered] for thread, _, answered, _ in trace.requests.get(process, [])]
        order = [thread for thread, _ in mine]
        if list(trace.opened.values())[2:] != [2] or [answered for _, answered in mine] != [False, True, True] or \
                len(set(order)) != 2 or order.count(order[0]) != 2:
            problems.add("lost")
        elif [trace.threads.get(thread) for thread in dict.fromkeys(order)] != [11, 12] or \
                re.findall(r"^threads drew (\d+) (\d+)$", marks, re.M) != [("12", "12")]:
            problems.add("lost")
    # The last image was still waiting in the queue when the other thing happened, and its producer was gone.
    if end in ("other", "change"):
        ends = [n for n, mark in enumerate(trace.marks) if mark.startswith("cycle")]
        gone = len(ends) > 2 and trace.at[ends[2]][2]
        if not gone or len(gone) != 1 or gone[0] not in trace.used or \
                end == "other" and trace.waiting_at.get(trace.created) != gone or \
                end == "change" and (trace.marks.count("changed") != 1 or "changed" not in trace.marks[ends[1]:ends[2]] or
                                     trace.at[trace.marks.index("changed")][2] or trace.at[trace.marks.index("changed")][0] < gone[0]):
            problems.add("missed")
    if end in IDLE:
        idle = [(n, int(mark[13:])) for n, mark in enumerate(trace.marks) if mark.startswith("idle handles=")]
        # A producer that still runs has a handle for its process and one for its thread. The second producer that
        # only warms up gives the number to compare with. With destroy it also has its second swapchain, that is seven handles.
        if len(idle) != 1 or len(handles) < 2 or idle[0][1] > handles[1] + {"open": 2, "destroy": 9}.get(end, 0):
            problems.add("handles")
        # What the producer gave up has to be gone by then, not only at the end.
        elif trace.at[idle[0][0]][0] != trace.at[idle[0][0]][1] + (end == "destroy") or trace.at[idle[0][0]][0] < 3 + (end == "destroy"):
            problems.add("swapchains")
        else:
            # The producer of open and destroy is still there, and has not asked again. The others ended before.
            order = [mark.split()[0] for mark in trace.marks[:idle[0][0]]]
            if (order.count("cycle"), order.count("drew")) != {"open": (2, 2), "destroy": (2, 2)}.get(end, (3, 3)) or \
                    trace.at[idle[0][0]][3] != {"open": 1, "destroy": 2}.get(end, trace.at[idle[0][0]][3]):
                problems.add("missed")
            # With destroy the one that is left has to be the new one, and it has shown its frame.
            if end == "destroy" and (trace.at[idle[0][0]][4] != {trace.created} or trace.at[idle[0][0]][2] or
                                     trace.at[idle[0][0]][5].get(trace.created) != 1):
                problems.add("swapchains")
            # The waits of the last cycle have to fail. Half a second later the presenter looks, finds nobody and is done.
            # So in the quiet second it fails again only a few times, if at all.
            if end == "waitfail":
                before = [sum(mark.startswith("cycle") for mark in trace.marks[:n]) for n, thread in trace.failed_waits if n < idle[0][0]]
                if before.count(3) > 4:
                    problems.add("storm")
                if 2 not in before or {thread for n, thread in trace.failed_waits} - trace.presenters:
                    problems.add("faults")
    if end in ALONE:
        lost = re.findall(r"^more (\d+) ms$", marks, re.M)
        if marks.count("presenter_lost") != 1 or len(lost) != 1 or int(lost[0]) > 3000:
            problems.add("loss")
    # What a run still uses may differ for the first ones, which load libraries and start the presenter.
    elif len(cycles) == 16 and len(set(handles[4:])) != 1:
        problems.add("handles")
    # The images that could be made for a swapchain that failed are gone with it.
    if end == "export" and (len(handles) != 3 or handles[2] > handles[1]):
        problems.add("handles")
    if end not in ALONE and (not closed or not handles or closed[0] > handles[-1]):
        problems.add("handles")
    numbers = {"created": trace.created, "opened": sum(trace.opened.values()), "late": late, "destroyed": trace.destroyed,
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
    env = dict(os.environ, WINEDEBUG="-all,+timestamp,+pid,trace+d3dkmt,warn+d3dkmt,err+d3dkmt,trace+wgl")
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
