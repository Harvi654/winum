"""K1-N4 external observer. Keep the trace local and report fixed tokens only."""
import os
from pathlib import Path
import re
import subprocess
import sys
import time

LOCK = ("lock-resume", "lock-before", "lock-after")
ISOLATED = ("present-resume", "present-loss") + LOCK
MODES = ISOLATED + ("resume", "async", "ancestor", "sync", "destroy", "loss")
MARK = re.compile(rb"K1N4 (warm|pause|enter|returned|draw_error|burst_done|helper_done|gate_timeout|"
                  rb"parked|unparked|no_presenter|park_failed|park_timeout|ui_pumped|host_gone2|host_gone4|"
                  rb"no_chain_lock|lock_failed|locked|signal|unlock|cpu_idle|cpu_busy|"
                  rb"helper_exit_[0-9]{1,10}|witness_failed|live2|live4|action|self_exit|destroyed|positioned|position_error|resume|done|helper_failed)\b")
SLOT = re.compile(rb":d3dkmt:d3dkmt_swapchain_(queue_present|release_image) local \S+ index (0x[0-9a-f]+|[0-9]+)", re.I)
THREAD = re.compile(rb"([0-9a-f]+:[0-9a-f]+):trace:d3dkmt:"
                    rb"(d3dkmt_swapchain_acquire_image local|NtGdiDdDDI(Acquire|Release)KeyedMutex2 params) ", re.I)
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


def mutex_call(line, producer):
    """Return (producer thread, event) for the thread that acquires images."""
    match = THREAD.match(line)
    if not match:
        return producer, None
    if match[2].lower().startswith(b"d3dkmt_swapchain"):
        return match[1], None
    if match[1] != producer:
        return producer, None
    return producer, "mutex_enter" if match[3].lower() == b"acquire" else "mutex_leave"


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


def lock_result(mode, rc, after):
    """H1. The host held the chain's mutex. Say where the producer ended up."""
    signal = mode != "lock-before"
    prefix = ["locked"] + ["signal"] * signal
    if mode == "lock-resume":
        prefix += ["unlock", "resume", "unparked"]
    else:
        prefix += ["self_exit"]
    if "park_timeout" in after or [e for e in after if e in prefix] != prefix:
        return "incomplete"
    calls = [e for e in after if e in ("signal", "mutex_enter", "mutex_leave")]
    if signal and calls[:2] != ["signal", "mutex_enter"]:
        return "incomplete"
    if mode == "lock-resume":
        # The mutex was only granted once released, and nothing was freed by the test.
        if "mutex_leave" not in after or after.index("mutex_leave") < after.index("unlock"):
            return "incomplete"
        rest = [e for e in after if e not in ("locked", "signal", "unlock", "mutex_enter", "mutex_leave", "wait")]
        return isolated_result("present-resume", rc, rest)
    if rc != 71:
        return "incomplete"
    if "draw_error" in after:
        return "draw_error"
    if "returned" in after:
        return "returned_after_action"
    if not all(e in after for e in ("host_gone2", "live2", "host_gone4", "live4")):
        return "incomplete"
    if "cpu_busy" in after:
        return "retry_loop"
    if "cpu_idle" not in after:
        return "incomplete"
    if not signal:
        return "blocked_on_fence" if not calls else "incomplete"
    return "blocked_on_mutex" if calls == ["signal", "mutex_enter"] else "still_in_draw"


def candidate_check(mode, outcome, after, cancel_ms=None):
    if mode in ("present-resume", "lock-resume"):
        return outcome == "resumed" and not {"cancel", "lock_lost"} & set(after)
    if mode not in ("present-loss", "lock-before", "lock-after") or outcome != "returned_after_action":
        return False
    if cancel_ms is None or not 0 <= cancel_ms <= 1000:
        return False
    if any(e.startswith("q") or e in ("chain", "draw_error", "witness_failed") for e in after):
        return False
    end = "lock_lost" if mode == "lock-after" else "cancel"
    order = ["self_exit", end, "returned", "burst_done", "helper_done", "helper_exit_0"]
    return [e for e in after if e in order + ["cancel", "lock_lost"] or e.startswith("helper_exit_")] == order


def observe(mode, presenter, path, candidate=False):
    isolated = mode in ISOLATED
    loss = mode.endswith("loss") or mode in ("lock-before", "lock-after")
    producer = None
    control = Path("n4-go")
    if control.exists() or Path.cwd() != Path(os.environ["WINEPREFIX"]) / "drive_c":
        raise RuntimeError("Expected a fresh trial drive")
    env = dict(os.environ, WINEDEBUG="-all,+pid,trace+loaddll,trace+wgl,trace+d3dkmt,trace+msg")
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
                    event = parse(line)
                    if mode in LOCK:
                        producer, call = mutex_call(line, producer)
                        # The warmup and burst take it briefly every time.
                        if call and "locked" in events:
                            events.append(call)
                    if event and (event not in ("wayland", "x11") or event not in events):
                        events.append(event)
                        if event == "self_exit":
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
                        deadline = now + 5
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
    if "action" in events:
        idx = events.index("action")
        status = gate(events[:idx], presenter, isolated)
        after = events[idx+1:]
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
        judge = lock_result if mode in LOCK else isolated_result
        outcome = judge(mode, rc, after) if status == "waiting" else "incomplete"
        complete = complete and outcome not in ("incomplete", "timeout")
        result = f"result={outcome} "
        if loss:
            result += f"helper_exit={helper_exit if helper_exit is not None else '-'} "
            result += f"cancel_ms={round(cancel_ms, 2) if cancel_ms is not None else '-'} "
        if candidate:
            passed = complete and candidate_check(mode, outcome, after, cancel_ms)
            result += f"progress_check={int(passed)} "
            if mode not in LOCK:  # H1 reports a known gap without failing the run.
                complete = passed
    exit_code = "deadline" if rc is None else str(rc)
    print(f"mode={mode} gate={status} host_exit={exit_code} observed_ms={elapsed} "
          f"{result}chains={events.count('chain')} wait_calls={events.count('wait')} "
          f"fourth_return={fourth} live_draw_s={4 if 'live4' in after else 2 if 'live2' in after else '-'} "
          f"events={','.join(events[events.index('pause'):] if 'pause' in events else events[-20:])[:500]}",
          flush=True)
    return complete


if __name__ == "__main__":
    mode, variant, path = sys.argv[1:]
    if mode not in MODES or variant not in ("a09", "a09-a19", "host-exit", "host-exit-v2"):
        sys.exit(2)
    if (mode in ISOLATED and variant == "a09") or (variant.startswith("host-exit") and mode not in ISOLATED):
        sys.exit(2)
    sys.exit(0 if observe(mode, variant != "a09", Path(path), variant.startswith("host-exit")) else 2)
