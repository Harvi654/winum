"""K1-N4 external observer. Keep the trace local and report fixed tokens only."""
import os
from pathlib import Path
import re
import subprocess
import sys
import time

LOCK = ("lock-resume", "lock-before", "lock-after", "lock-owned", "lock-presenter")
ENDING = ("exit-slow", "presenter-loss")
ISOLATED = ("present-resume", "present-loss", "present-reparent") + LOCK + ENDING
REPARENT = ("present-reparent", "lock-owned")
MODES = ISOLATED + ("resume", "async", "ancestor", "sync", "destroy", "loss")
MARK = re.compile(rb"K1N4 (warm|pause|enter|returned|draw_error|burst_done|helper_done|gate_timeout|"
                  rb"parked|unparked|no_presenter|park_failed|park_timeout|ui_pumped|host_gone2|host_gone4|"
                  rb"no_chain_lock|lock_failed|locked|reparent|signal|unlock|cpu_idle|cpu_busy|"
                  rb"helper_exit_[0-9]{1,10}|witness_failed|live2|live4|action|detached|detach|presenter_lost|self_exit|destroyed|positioned|position_error|resume|done|helper_failed)\b")
SLOT = re.compile(rb":d3dkmt:d3dkmt_swapchain_(queue_present|release_image) local \S+ index (0x[0-9a-f]+|[0-9]+)", re.I)
THREAD = re.compile(rb"([0-9a-f]+:[0-9a-f]+):trace:", re.I)
MUTEX = re.compile(rb":trace:d3dkmt:NtGdiDdDDI(Acquire|Release)KeyedMutex2 params ", re.I)
NT_WAIT = re.compile(rb":trace:sync:NtWaitForSingleObject (handle|->) ", re.I)
HEX = rb"(0x[0-9a-f]+|[0-9]+)"
CHAIN = [(name, re.compile(rb"trace:d3dkmt:" + text, re.I)) for name, text in (
    ("create", rb"d3dkmt_swapchain_create Created swapchain \S+/" + HEX + rb" global " + HEX),
    ("open", rb"d3dkmt_swapchain_open Opened global " + HEX + rb" swapchain \S+/" + HEX),
    ("destroy", rb"d3dkmt_swapchain_destroy local " + HEX),
    ("release", rb"d3dkmt_swapchain_release_image local " + HEX + rb" index " + HEX),
    ("acquire", rb"d3dkmt_swapchain_acquire_image local " + HEX),
    ("result", rb"d3dkmt_swapchain_acquire_image returning " + HEX + rb" index " + HEX),
    ("queue", rb"d3dkmt_swapchain_queue_present local " + HEX + rb" index " + HEX))]
LOST = 0xc01e0116  # STATUS_GRAPHICS_ALLOCATION_CONTENT_LOST, the host invalidated the chain
# Only the thread that acquires images may report these.
PRODUCER = ("acquire", "acquired", "wait", "cancel", "lock_lost")
TAGS = {
    b":d3dkmt:wait_for_sync_cpu params ": "wait",
    b":d3dkmt:d3dkmt_swapchain_acquire_image remote swapchain host exited": "cancel",
    b":d3dkmt:d3dkmt_swapchain_acquire_image remote swapchain lock abandoned": "lock_lost",
    b"created external swapchain": "chain",
    b"swapchain presenter window ": "presenter",
    b":d3dkmt:d3dkmt_swapchain_acquire_image local ": "acquire",
    b":d3dkmt:d3dkmt_swapchain_acquire_image returning ": "acquired",
    b":d3dkmt:NtGdiDdDDIWaitForSynchronizationObjectFromCpu ".lower(): "wait",
    b":d3dkmt:d3dkmt_swapchain_destroy ": "destroy_chain",
    b":d3dkmt:NtGdiDdDDISignalSynchronizationObjectFromCpu ".lower(): "signal",
    b":msg:send_inter_thread_message ": "send_pos",
    b"winewayland.drv": "wayland",
    b"winex11.drv": "x11",
}


def parse(line):
    if match := MARK.match(line):
        return match[1].decode()
    if match := SLOT.search(line):
        return ("q" if match[1].lower() == b"queue_present" else "r") + str(int(match[2], 0))
    line = line.lower()
    for tag, name in TAGS.items():
        if tag in line and (name != "send_pos" or b"msg 80000001 " in line):
            return name
    return None


class Producer:
    """Bind events to the thread that acquired the first image."""

    def __init__(self):
        self.thread = None
        self.in_mutex = False

    def event(self, line, event):
        match = THREAD.match(line)
        thread = match[1] if match else None
        if self.thread is None and event == "acquire":
            self.thread = thread
        if event in PRODUCER and (thread is None or thread != self.thread):
            return ["foreign_" + event]
        if thread is None or thread != self.thread:
            return [event] if event else []
        if match := MUTEX.search(line):
            self.in_mutex = match[1].lower() == b"acquire"
            return ["mutex_enter" if self.in_mutex else "mutex_leave"]
        # The client waits here only on a handle the server returned for a
        # pending acquire, so this shows a registered wait.
        if self.in_mutex and (match := NT_WAIT.search(line)):
            return ["mutex_wait" if match[1].lower() == b"handle" else "mutex_wake"]
        if event in PRODUCER:
            self.in_mutex = False
        return [event] if event else []


class Chains:
    """Follow each swapchain by its handles. Report cN_what for the Nth chain, c0_what if unknown.

    Handles are only valid in their process, and a value can come back for a later chain.
    The producer acquires an image and queues it, then the host releases it. A chain that breaks
    this order for one of its three images only reports cN_mixed from then on.

    The trace of a release comes before the work. It counts as cN_release once the same thread
    hands the mutex of the chain back, and as cN_refused if it never does. All chains must come
    from one host process. A chain that ends with an image in use reports cN_unfinished."""

    NEXT = {"acquired": (None, "acquired"), "queue": ("acquired", "queue"),
            "release": ("queue", None), "refused": ("queue", "refused")}

    def __init__(self):
        self.count = 0
        self.host = {}      # (process, local) -> chain
        self.shared = {}    # global -> chain
        self.client = {}    # (process, local) -> chain
        self.current = {}   # thread -> chain of its acquire
        self.images = {}    # (chain, index) -> what happened to it last, None if free
        self.mixed = set()  # chains that broke the order
        self.thread = None  # the one that acquired the first image
        self.owner = None   # the host process
        self.trying = {}    # thread -> [chain, index, mutex taken] of its release

    def step(self, chain, name, index):
        before, now = self.NEXT[name]
        if index > 2 or self.images.get((chain, index)) != before:
            self.mixed.add(chain)
        self.images[chain, index] = now
        return self.name(chain, name)

    def name(self, chain, name):
        return f"c{chain}_{'mixed' if chain in self.mixed and chain else name}"

    def settle(self, thread, line=b""):
        """What became of the release that this thread began."""
        if thread not in self.trying:
            return []
        chain, index, taken = self.trying[thread]
        match = MUTEX.search(line)
        if match and match[1].lower() == b"acquire" and not taken:
            self.trying[thread][2] = True
            return []
        done = match and match[1].lower() == b"release" and taken
        if not done and not match and line and not any(p.search(line) for _, p in CHAIN):
            return []
        del self.trying[thread]
        return [self.step(chain, "release" if done else "refused", index)]

    def finish(self):
        """At the end of the trace. cN_pending is an acquire without a result."""
        events = [e for thread in list(self.trying) for e in self.settle(thread)]
        return events + [f"c{chain}_pending" for chain in self.current.values()]

    def event(self, line):
        thread = THREAD.match(line)
        return (self.settle(thread[1], line) if thread else []) + self.call(line)

    def call(self, line):
        for name, pattern in CHAIN:
            if match := pattern.search(line):
                break
        else:
            return []
        thread = THREAD.match(line)
        if not thread:
            return ["c0_" + name]
        thread = thread[1]
        process = thread.split(b":")[0]
        value = [int(v, 0) for v in match.groups()]
        if name == "create":
            self.owner = self.owner or process
            if self.owner != process:
                return ["c0_create"]
            self.count += 1
            self.host[process, value[0]] = self.shared[value[1]] = chain = self.count
        elif name == "open":
            chain = self.client[process, value[1]] = self.shared.get(value[0], 0)
        elif name == "destroy":
            chain = self.host.pop((process, value[0]), 0)
            if any(state in ("acquired", "queue") for (n, _), state in self.images.items() if n == chain):
                return [self.name(chain, "unfinished"), self.name(chain, name)]
        elif name == "release":
            chain = self.host.get((process, value[0]), 0)
            if chain:
                self.trying[thread] = [chain, value[1], False]
                return []
        elif name == "acquire":
            self.current[thread] = chain = self.client.get((process, value[0]), 0)
            # Every chain must be used by the thread that used the first one.
            self.thread = self.thread or thread
            return [] if self.thread == thread else ["c0_acquire"]
        elif name == "result":
            chain = self.current.pop(thread, 0)
            name = "acquired" if value[0] == 0 else "lost" if value[0] == LOST else "failed"
        else:
            chain = self.client.get((process, value[0]), 0)
            if self.thread != thread:
                chain = 0
        if name in self.NEXT:
            return [self.step(chain, name, value[1])]
        return [self.name(chain, name)]


def slots(events):
    busy = set()
    for event in events:
        if not re.fullmatch("[qr][0-9]+", event):
            continue
        slot = int(event[1:])
        if slot > 2 or (slot in busy) == (event[0] == "q"):
            return None
        busy.symmetric_difference_update({slot})
    return busy


def gate(events, presenter, isolated=False):
    if foreign(events):
        return "identity"
    if events.count("pause") != 1 or events.count("warm") != 1:
        return "setup"
    split = events.index("pause")
    warm, burst = events[:split], events[split+1:]
    if isolated:
        if (not presenter or warm.count("parked") != 1 or events.count("parked") != 1
                or "unparked" in events or "park_timeout" in events or burst.count("ui_pumped") != 1):
            return "park"
        burst = [e for e in burst if e != "ui_pumped"]
    if ("wayland" not in warm or "x11" in events or events.count("chain") != 1
            or events.count("presenter") != int(presenter) or "destroy_chain" in events):
        return "route"
    if slots(warm) != set() or sum(e.startswith("q") for e in warm) != 8:
        return "warmup"
    if burst.count("enter") != 4 or "draw_error" in burst:
        return "burst"
    busy = slots(burst)
    if (busy == set() and burst.count("returned") == 4 and "burst_done" in burst
            and sum(e.startswith("q") for e in burst) == 4):
        return "unexpected_drain" if isolated else "drained"
    last = burst[len(burst)-burst[::-1].index("enter"):]
    if (busy == {0, 1, 2} and burst.count("returned") == 3 and
            sum(e.startswith("q") for e in burst) == 3 and
            last[:2] == ["acquire", "wait"] and "acquired" not in last):
        return "waiting"
    return "unconfirmed"


def isolated_result(mode, rc, after):
    if "park_timeout" in after:
        return "timeout"
    if mode == "present-resume":
        if (rc == 0 and after[:2] == ["resume", "unparked"] and after.count("returned") == 1
                and "burst_done" in after and "helper_done" in after and "done" in after
                and slots(["q0", "q1", "q2"] + after) == set()
                and sum(e.startswith("q") for e in after) == 1 and "draw_error" not in after):
            return "resumed"
    elif rc == 71 and after[:1] == ["self_exit"] and "unparked" not in after:
        if "draw_error" in after:
            return "draw_error"
        if "returned" in after:
            return "returned_after_action"
        if all(e in after for e in ("host_gone2", "live2", "host_gone4", "live4")):
            return "still_in_draw"
    return "incomplete"


def ending_result(mode, rc, after):
    """M2 and M3. The presenter is gone, but its process still exists. Does the producer notice?"""
    slow = mode == "exit-slow"
    first = ["self_exit", "detach"] if slow else ["presenter_lost"]
    if after[:len(first)] != first or foreign(after) or {"unparked", "park_timeout"} & set(after):
        return "incomplete"
    if slow and (after.count("detached") != 1 or rc != 71):
        return "incomplete"
    seen = after[:after.index("detached")] if slow else after
    if "host_gone2" in seen or "host_gone4" in seen:
        return "incomplete"
    if "draw_error" in seen:
        return "draw_error"
    if "returned" in seen:
        return "returned_after_action" if slow or rc == 0 else "incomplete"
    return "still_in_draw" if "live4" in seen and (slow or rc in (27, None)) else "incomplete"


def foreign(events):
    return any(e.startswith("foreign_") for e in events)


MUTEX_CALLS = ("mutex_enter", "mutex_wait", "mutex_wake", "mutex_leave")
# What must have happened, and nothing else on the mutex, before the host acts.
HELD = {"lock-before": ["locked"],
        "lock-after": ["locked", "signal", "mutex_enter", "mutex_wait"],
        "lock-resume": ["locked", "signal", "mutex_enter", "mutex_wait"],
        "lock-presenter": ["locked", "signal", "mutex_enter", "mutex_wait"]}
ACTION = {"lock-resume": "unlock", "lock-presenter": "presenter_lost"}


def without_retries(events):
    """A wait for the mutex may end after a while and begin again. Keep its first begin and its last end."""
    kept, calls = [], []  # calls: the places of the mutex calls in kept
    for event in events:
        if event in MUTEX_CALLS:
            if event == "mutex_enter" and calls and kept[calls[-1]] == "mutex_wake":
                event = "again"
            elif event == "mutex_wait" and calls and kept[calls[-1]] == "again":
                kept[calls.pop()] = kept[calls.pop()] = None
                continue
            calls.append(len(kept))
        kept.append(event)
    return [e for e in kept if e not in (None, "again")]


def lock_result(mode, rc, after):
    """H1. The host held the chain's mutex. Say where the producer ended up."""
    action = ACTION.get(mode, "self_exit")
    watched = ("locked", "signal", "unlock", "self_exit", "presenter_lost") + MUTEX_CALLS + PRODUCER
    if foreign(after) or "park_timeout" in after or after.count(action) != 1:
        return "incomplete"
    split = after.index(action)
    if [e for e in after[:split] if e in watched] != HELD[mode]:
        return "incomplete"
    later = after[split+1:]
    if mode == "lock-resume":
        # The mutex was only granted once released, and nothing was freed by the test.
        if [e for e in later if e in watched][:2] != ["mutex_wake", "mutex_leave"]:
            return "incomplete"
        rest = [e for e in after if e not in ("locked", "signal", "unlock", "wait") + MUTEX_CALLS]
        return isolated_result("present-resume", rc, rest)
    alone = mode == "lock-presenter"  # the rest of the host lives on
    if (rc not in (0, 27, None) if alone else rc != 71) or "unparked" in after:
        return "incomplete"
    if "draw_error" in after:
        return "draw_error"
    if "returned" in after:
        return "returned_after_action" if rc in (0, 71) else "incomplete"
    gone = {"host_gone2", "host_gone4"}
    if not {"live2", "live4"} <= set(later) or gone & set(later) != (set() if alone else gone):
        return "incomplete"
    if "cpu_busy" in later:
        return "retry_loop"
    if "cpu_idle" not in later:
        return "incomplete"
    if [e for e in later if e in watched]:
        return "still_in_draw"
    return "blocked_on_fence" if mode == "lock-before" else "blocked_on_mutex"


def reparent_result(mode, rc, after):
    """R05. The live host drops the chain. With lock-owned its own handle keeps the mutex."""
    order = ["locked"] * (mode == "lock-owned") + ["resume", "unparked", "reparent"]
    if (foreign(after) or {"park_timeout", "draw_error", "position_error", "cancel", "lock_lost"} & set(after)
            or [e for e in after if e in order + ["locked"]] != order):
        return "incomplete"
    if any(e.startswith("c0_") or e.endswith(("_mixed", "_unfinished")) for e in after):
        return "incomplete"
    # The host still holds the mutex in lock-owned, so it cannot give back the images of the old chain.
    # Nowhere else may a release fail.
    wrong = {"c1_release"} if mode == "lock-owned" else {"c1_refused"}
    if wrong & set(after) or any(re.fullmatch("c([2-9]|[1-9][0-9]+)_refused", e) for e in after):
        return "incomplete"
    if "c1_destroy" in after and "c1_release" in after[after.index("c1_destroy"):]:
        return "incomplete"
    chain = [e for e in after if re.fullmatch("c[0-9]+_[a-z]+", e) and not e.endswith(("_release", "_refused"))]
    later = after[after.index("reparent")+1:]
    done = ["returned", "burst_done", "helper_done", "done"]
    # Without the lock the producer returns first. It must live on through the teardown.
    end = done if mode == "lock-owned" else done[2:]
    if rc == 0 and [e for e in after if e in done] == done and [e for e in later if e in done] == end:
        if mode == "lock-owned":
            # The teardown ends the wait on the old chain, then the draw gets an image of a new one.
            first = ["c1_destroy", "c1_lost", "c2_create", "c2_open", "c2_acquired", "c2_queue"]
            proof = [e for e in later if e in first + ["returned"]] == first + ["returned"]
            proof = proof and "c2_release" in later
            expected = first + ["c2_destroy"]
        else:
            # Control. The image is free before the teardown, which then has nobody to wake.
            expected = ["c1_acquired", "c1_queue", "c1_destroy"]
            proof = "c1_destroy" in later and "c1_queue" in after[:after.index("returned")]
        if proof and chain == expected:  # also without an acquire that never ended
            return "recovered"
    if (rc in (27, None) and not {"returned", "acquired"} & set(after) and "live4" in later
            and [e for e in chain if e != "c1_pending"] == ["c1_destroy"] and "c1_destroy" in later and "cpu_idle" in later):
        return "stranded"
    return "incomplete"


def candidate_check(mode, outcome, after, cancel_ms=None):
    if foreign(after):
        return False
    if mode in REPARENT:
        return outcome == "recovered"
    if mode in ENDING:
        # In exit-slow the draw must return while the process is still ending. The helper itself may take
        # longer: its window is a child of the dying one, and to destroy it waits for that process.
        order = (["self_exit", "detach", "cancel", "returned", "burst_done", "detached", "helper_done", "helper_exit_0"]
                 if mode == "exit-slow" else
                 ["presenter_lost", "cancel", "returned", "burst_done", "helper_done", "done"])
        if mode == "exit-slow" and "detached" in after and "burst_done" in after[:after.index("detached")]:
            after = [e for e in after if e != "detached"] + ["detached"]
            order = [e for e in order if e != "detached"] + ["detached"]
        return (outcome == "returned_after_action" and cancel_ms is not None and 0 <= cancel_ms <= 1000
                and [e for e in after if e in set(order) | set(PRODUCER) | {"chain"}
                     or re.match("q[0-9]|helper_exit_", e)] == order)
    if mode in ("present-resume", "lock-resume"):
        return outcome == "resumed" and not {"cancel", "lock_lost"} & set(after)
    if mode not in ("present-loss", "lock-before", "lock-after", "lock-presenter") or outcome != "returned_after_action":
        return False
    if cancel_ms is None or not 0 <= cancel_ms <= 1000:
        return False
    if any(e.startswith("q") or e in ("chain", "draw_error", "witness_failed", "park_timeout") for e in after):
        return False
    order = HELD.get(mode, []) + [ACTION.get(mode, "self_exit")]
    # A producer that asks for the host once in a while may notice its end just before the mutex is abandoned.
    end = "lock_lost" if mode == "lock-after" and "cancel" not in after else "cancel"
    order += ["mutex_wake", end] if mode in ("lock-after", "lock-presenter") else [end]
    order += ["returned", "burst_done", "helper_done", "done" if mode == "lock-presenter" else "helper_exit_0"]
    watched = set(order) | set(PRODUCER)
    if mode in LOCK:
        watched |= set(MUTEX_CALLS)
    return [e for e in after if e in watched or e.startswith("helper_exit_")] == order


def tokens(line, mode, producer, chains, events):
    """The events of one trace line that this mode records."""
    named = chains.event(line)
    if mode not in REPARENT or "action" not in events:
        named = []
    # The warmup and burst take the mutex briefly every time.
    return [e for e in producer.event(line, parse(line)) + named
            if not (e in MUTEX_CALLS and "locked" not in events)
            and not (e in ("wayland", "x11") and e in events)]


def ending(mode, chains, events):
    return chains.finish() if mode in REPARENT and "action" in events else []


def replay(mode, rc, path):
    """Judge the log of an earlier reparent run again. Return (outcome, events after the action)."""
    producer, chains, events = Producer(), Chains(), []
    for line in path.read_bytes().split(b"\n"):
        events += tokens(line, mode, producer, chains, events)
    events += ending(mode, chains, events)
    if events.count("action") != 1:
        return "incomplete", []
    split = events.index("action")
    after = events[split+1:]
    if gate(events[:split], True, True) != "waiting":
        return "incomplete", after
    return reparent_result(mode, rc, after), after


def observe(mode, presenter, path, candidate=None):
    isolated = mode in ISOLATED
    loss = mode in ("loss", "present-loss") or mode in ("lock-before", "lock-after", "exit-slow")
    producer = Producer()
    chains = Chains()
    control = Path("n4-go")
    if control.exists() or Path.cwd() != Path(os.environ["WINEPREFIX"]) / "drive_c":
        raise RuntimeError("Expected a fresh trial drive")
    env = dict(os.environ, WINEDEBUG="-all,+pid,trace+loaddll,trace+wgl,trace+d3dkmt,trace+msg" + (",trace+sync" if mode in LOCK else ""))
    events = []
    deadline = time.monotonic() + 30
    waiting = opened = exit_seen = cancel_ms = None
    helper_exit = None
    status = "setup"
    partial = b""
    with path.open("xb") as log:
        proc = subprocess.Popen([env["WINELOADER"], r"C:\k1.exe", mode], env=env,
                                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        # One pipe serializes small writes by the helper, host and Wine.
        # Only the observer writes to the log. Drain through process exit.
        reader = proc.stdout
        os.set_blocking(reader.fileno(), False)
        try:
            while True:
                rc = proc.poll()
                chunk = reader.read(262144) or b""
                log.write(chunk)
                lines = (partial + chunk).split(b"\n")
                partial = lines.pop()
                for line in lines:
                    for event in tokens(line, mode, producer, chains, events):
                        events.append(event)
                        if event in ("self_exit", "presenter_lost"):
                            exit_seen = time.monotonic()
                        elif event in ("cancel", "lock_lost") and exit_seen is not None:
                            cancel_ms = (time.monotonic() - exit_seen) * 1000
                        elif event.startswith("helper_exit_"):
                            helper_exit = int(event.split("_")[-1])
                now = time.monotonic()
                if opened is None and rc is None:
                    status = gate(events, presenter, isolated)
                    waiting = (waiting or now) if status == "waiting" else None
                    if status == "drained" or (waiting and now - waiting >= .4):
                        opened = now
                        deadline = now + (8 if mode in ENDING + ("lock-presenter",) else 5)
                        control.touch(exist_ok=False)
                finished = helper_exit is not None if isolated else "helper_done" in events
                if not chunk and rc is not None and (not loss or rc != 71 or finished):
                    break
                if now >= deadline:
                    break
                if not chunk:
                    time.sleep(.01)
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=3)
            reader.close()
    if opened is not None:
        control.unlink()
    events += ending(mode, chains, events)
    if "action" in events:
        idx = events.index("action")
        status = gate(events[:idx], presenter, isolated)
        after = events[idx+1:]
        if mode in LOCK:
            after = without_retries(after)
    else:
        status = "missing_action_" + status
        after = []
    elapsed = round((now-opened)*1000) if opened else 0
    if status == "drained":
        fourth = "before_action"
    elif "returned" in after or "draw_error" in after:
        fourth = "after_action"
    else:
        fourth = "unobserved"
    # A missing marker on a normally exiting host is a measurement gap.
    complete = status in ("waiting", "drained") and (
        rc != 0 or ("done" in after and fourth != "unobserved")) and (
        (loss and rc == 71 and "self_exit" in after) or
        (not loss and rc in (0, 27, None) and "position_error" not in after))
    result = ""
    if isolated:
        judge = lock_result if mode in LOCK else ending_result if mode in ENDING else isolated_result
        outcome = judge(mode, rc, after) if status == "waiting" and mode not in REPARENT else "incomplete"
        if status == "waiting" and mode in REPARENT:
            outcome = reparent_result(mode, rc, after)
        complete = complete and outcome not in ("incomplete", "timeout")
        result = f"result={outcome} "
        if loss or mode == "lock-presenter":
            result += f"helper_exit={helper_exit if helper_exit is not None else '-'} "
            result += f"cancel_ms={round(cancel_ms, 2) if cancel_ms is not None else '-'} "
        if candidate:
            passed = complete and candidate_check(mode, outcome, after, cancel_ms)
            result += f"progress_check={int(passed)} "
            # v1 is kept as the record of H1. Every other failure fails the run.
            if candidate == "host-exit" and mode == "lock-after" and outcome == "blocked_on_mutex":
                result += "known_gap=H1 "
            else:
                complete = passed
    exit_code = "deadline" if rc is None else str(rc)
    print(f"mode={mode} gate={status} host_exit={exit_code} observed_ms={elapsed} "
          f"{result}chains={events.count('chain')} wait_calls={events.count('wait')} "
          f"fourth_return={fourth} live_draw_s={4 if 'live4' in after else 2 if 'live2' in after else '-'} "
          f"events={','.join(events[events.index('pause'):] if 'pause' in events else events[-20:])[:900]}",
          flush=True)
    return complete


if __name__ == "__main__":
    if sys.argv[1:2] == ["--replay"]:
        # Logs of run.sh: DIRECTORY/ARCH-MODE.log, with the exit codes in summary.txt.
        root, failed = Path(sys.argv[2]), 0
        found = re.findall(r"^arch=(\S+) scenario=(\S+)\nmode=\S+ gate=\S+ host_exit=(\S+)",
                           (root / "summary.txt").read_text(), re.M)
        found = [f for f in found if f[1] in REPARENT]
        for arch, mode, code in found:
            outcome, after = replay(mode, None if code == "deadline" else int(code), root / f"{arch}-{mode}.log")
            failed |= not candidate_check(mode, outcome, after)
            print(f"replay={arch}/{mode} result={outcome} events={','.join(after)}")
        sys.exit(1 if failed or not found else 0)
    mode, variant, path = sys.argv[1:]
    if mode not in MODES or variant not in ("a09", "a09-a19", "host-exit", "host-exit-v2", "host-exit-v3", "host-exit-v4", "host-exit-v5", "host-exit-v6", "host-exit-v7", "host-exit-v8"):
        sys.exit(2)
    if (mode in ISOLATED and variant == "a09") or (variant.startswith("host-exit") and mode not in ISOLATED):
        sys.exit(2)
    sys.exit(0 if observe(mode, variant != "a09", Path(path), variant if variant.startswith("host-exit") else None) else 2)
