"""K1-N4 fixtures: real observer with a disposable trace writer, no Wine."""
from contextlib import redirect_stdout, chdir
from io import StringIO
from pathlib import Path
import tempfile
from unittest.mock import patch
from n4 import ending_result, parse, gate, observe, isolated_result, candidate_check, lock_result, reparent_result, replay, Chains, Producer, without_retries

q = "0001:0002:trace:d3dkmt:d3dkmt_swapchain_queue_present local 0x7 index "
r = "0008:0009:trace:d3dkmt:d3dkmt_swapchain_release_image local 0x4 index "
acq = "0001:0002:trace:d3dkmt:d3dkmt_swapchain_acquire_image local 0x7 index ABC"
wait = "0001:0002:trace:d3dkmt:NtGdiDdDDIWaitForSynchronizationObjectFromCpu params ABC"
presenter = "trace:wgl:run_swapchain_presenter swapchain presenter window ABC"
signal = "trace:d3dkmt:NtGdiDdDDISignalSynchronizationObjectFromCpu params ABC"
assert parse(signal.encode()) == "signal"
assert parse(b"trace:msg:send_inter_thread_message hwnd 123 msg 80000001 (foo)") == "send_pos"
warm = ["trace:loaddll: Loaded winewayland.drv", "K1N4 warm",
        "trace:wgl:create_opengl_swapchain Created external swapchain ABC/0x23"] + [q+"0", r+"0"]*8
paused = warm + ["K1N4 pause"]
for i in ("0", "0x1", "0x2"):
    paused.extend(["K1N4 enter", acq, q+i, "K1N4 returned"])
blocked = paused + ["K1N4 enter", acq, wait]
drained = [presenter] + paused + [r+"0",r+"1",r+"2","K1N4 enter",acq,q+"0",
                                   "K1N4 returned","K1N4 burst_done",r+"0"]


def check(lines, a19=False):
    return gate([parse(line.encode()) for line in lines], a19)


assert check(blocked) == "waiting"
assert check(blocked[:-1]) == "unconfirmed"
assert check(blocked + [r+"1"]) != "waiting"
assert check(blocked + ["trace:d3dkmt:d3dkmt_swapchain_acquire_image returning 0 index 1"]) != "waiting"
assert check(blocked + [warm[2]]) == "route"
assert check(blocked[:4]+blocked[5:]) == "warmup"
assert check(drained) == "route" and check(drained, True) == "drained"
assert check(drained[:-1], True) != "drained"
assert parse(b"K1N4 live2") == "live2"
assert parse(b"K1N4 live4") == "live4"
# The first A19 run had all four release calls but lost producer markers.
assert check([line for line in drained if line != "K1N4 burst_done"], True) != "drained"
assert check([line for line in drained if line != "K1N4 enter"], True) == "burst"

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    drive = root / "drive_c"
    drive.mkdir()
    writer = root / "wine"
    for idx, lines in enumerate((blocked, drained)):
        writer.write_text("""#!/bin/sh
cat >&2 <<'TRACE'
""" + "\n".join(lines) + """
TRACE
while [ ! -e n4-go ]; do sleep 0.02; done
echo 'K1N4 action' >&2
echo 'K1N4 resume' >&2
echo 'K1N4 live2' >&2
echo 'K1N4 returned' >&2
echo 'K1N4 done' >&2
""")
        writer.chmod(0o700)
        with patch.dict("os.environ", WINEPREFIX=tmp, WINELOADER=str(writer)), chdir(drive), redirect_stdout(StringIO()) as out:
            assert observe("resume", bool(idx), root / str(idx))
            assert not Path("n4-go").exists()
        assert ("gate=drained" if idx else "gate=waiting") in out.getvalue()
        assert "ABC" not in out.getvalue()
        assert "live_draw_s=2" in out.getvalue()
        assert (root / str(idx)).read_bytes().endswith(b"K1N4 done\n")

held = [parse(line.encode()) for line in [presenter]+blocked]
held.insert(held.index("pause"), parse(b"K1N4 parked"))
assert gate(held, True, True) == "park"
held.append(parse(b"K1N4 ui_pumped"))
assert gate(held, True, True) == "waiting"
assert gate(held, False, True) != "waiting"
assert gate(held + ["unparked"], True, True) == "park"
assert gate(held + ["r1", "q1", "returned", "burst_done", "r0", "r1", "r2"], True, True) == "unexpected_drain"
resumed = ["resume", "unparked", "r1", "q1", "returned", "burst_done", "r0", "r1", "r2", "helper_done", "done"]
assert isolated_result("present-resume", 0, resumed) == "resumed"
for tag in ("r2", "unparked", "returned", "done"):
    assert isolated_result("present-resume", 0, [e for e in resumed if e != tag]) == "incomplete"
gone = ["self_exit", "host_gone2", "live2", "host_gone4", "live4"]
assert isolated_result("present-loss", 71, gone) == "still_in_draw"
assert isolated_result("present-loss", 71, gone[:-2]+["live4"]) == "incomplete"
assert isolated_result("present-loss", 71, gone+["returned"]) == "returned_after_action"
assert isolated_result("present-loss", 71, ["self_exit", "draw_error"]) == "draw_error"
assert isolated_result("present-loss", 0, gone) == "incomplete"

assert parse(b"trace:d3dkmt:wait_for_sync_cpu params 123") == "wait"
assert parse(b"trace:d3dkmt:d3dkmt_swapchain_acquire_image Remote swapchain host exited") == "cancel"
assert candidate_check("present-resume", "resumed", resumed)
assert not candidate_check("present-resume", "resumed", resumed + ["cancel"])
assert not candidate_check("present-loss", "still_in_draw", gone)
assert parse(b"K1N4 helper_exit_3221225477") == "helper_exit_3221225477"
proof = ["self_exit", "cancel", "returned", "burst_done", "helper_done", "helper_exit_0"]
def check_loss(events, ms=10):
    return candidate_check("present-loss", isolated_result("present-loss", 71, events), events, ms)


assert check_loss(proof) and check_loss(proof, 1000)
assert not check_loss(proof, 4000)
for tag in proof:
    assert not check_loss([e for e in proof if e != tag])
for bad in (proof[:3], proof[:-1]+["helper_exit_3221225477"], proof + ["chain"],
            proof + ["q0"], proof + ["cancel"], ["self_exit", "cancel", "draw_error", "helper_exit_14"]):
    assert not check_loss(bad)


# Exercise the pipe reader with the host exiting before the independent witness.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    drive = root / "drive_c"
    drive.mkdir()
    writer = root / "wine"
    cancel = "0001:0002:trace:d3dkmt:d3dkmt_swapchain_acquire_image Remote swapchain host exited"
    for idx, (delay, code) in enumerate(((0, 0), (0, 55), (1.1, 0))):
        writer.write_text("""#!/bin/sh
cat >&2 <<'TRACE'
""" + "\n".join([presenter]+warm+["K1N4 parked"]+blocked[len(warm):]+["K1N4 ui_pumped"]) + """
TRACE
while [ ! -e n4-go ]; do sleep 0.02; done
echo 'K1N4 action' >&2
echo 'K1N4 self_exit' >&2
(
sleep """ + str(delay) + """
echo '""" + cancel + """' >&2
echo 'K1N4 returned' >&2
echo 'K1N4 burst_done' >&2
echo 'K1N4 helper_done' >&2
sleep 0.1
echo 'K1N4 helper_exit_""" + str(code) + """' >&2
) &
exit 71
""")
        writer.chmod(0o700)
        with patch.dict("os.environ", WINEPREFIX=tmp, WINELOADER=str(writer)), chdir(drive), redirect_stdout(StringIO()) as out:
            assert observe("present-loss", True, root / str(idx), "host-exit") == (idx == 0)
        assert f"progress_check={int(idx == 0)}" in out.getvalue()
        assert f"helper_exit={code} " in out.getvalue()

# H1. The host holds the chain's mutex. Only the producer thread counts.
P = b"0001:0002"
enter = "0001:0002:trace:d3dkmt:NtGdiDdDDIAcquireKeyedMutex2 params ABC"
leave = "0001:0002:trace:d3dkmt:NtGdiDdDDIReleaseKeyedMutex2 params ABC"
nt_wait = "0001:0002:trace:sync:NtWaitForSingleObject handle ABC, alertable 0, timeout (infinite)"
nt_wake = "0001:0002:trace:sync:NtWaitForSingleObject -> 0"
lost = "0001:0002:trace:d3dkmt:d3dkmt_swapchain_acquire_image Remote swapchain lock abandoned"


def feed(*lines):
    """Producer events of a trace, after the producer was identified."""
    who = Producer()
    assert who.event(acq.encode(), "acquire") == ["acquire"]
    return [e for line in lines for e in who.event(line.encode(), parse(line.encode()))]


assert feed(enter, nt_wait, nt_wake, lost) == ["mutex_enter", "mutex_wait", "mutex_wake", "lock_lost"]
assert feed(enter, leave) == ["mutex_enter", "mutex_leave"]
# Waits outside the mutex call, and those of other threads, prove nothing.
assert feed(nt_wait, nt_wake) == []
assert feed(enter, nt_wait.replace("0002", "0009")) == ["mutex_enter"]
assert feed(enter.replace("0002", "0009"), nt_wait) == []
assert feed(enter, leave, nt_wait) == ["mutex_enter", "mutex_leave"]
# Another thread cannot supply the end of the wait or take over the role.
assert feed(lost.replace("0002", "0009")) == ["foreign_lock_lost"]
assert feed(cancel.replace("0002", "0009")) == ["foreign_cancel"]
assert feed(cancel.replace("0001:0002:", "")) == ["foreign_cancel"]
assert feed(acq.replace("0002", "0009"), enter.replace("0002", "0009")) == ["foreign_acquire"]

end = ["returned", "burst_done", "helper_done", "helper_exit_0"]
good = {"lock-before": ["locked", "self_exit", "cancel"] + end,
        "lock-after": ["locked", "signal", "mutex_enter", "mutex_wait", "self_exit", "mutex_wake", "lock_lost"] + end}


def passes(mode, events, ms=5):
    return candidate_check(mode, lock_result(mode, 71, events), events, ms)


for mode, events in good.items():
    assert lock_result(mode, 71, events) == "returned_after_action" and passes(mode, events)
    assert not passes(mode, events, None) and not passes(mode, events, 1001)
    # Every event is needed, once, in this order.
    for n, tag in enumerate(events):
        assert not passes(mode, events[:n] + events[n+1:]), (mode, "missing", tag)
        assert not passes(mode, events[:n] + [tag] + events[n:]), (mode, "twice", tag)
        if n:
            assert not passes(mode, events[:n-1] + [tag, events[n-1]] + events[n+1:]), (mode, "swapped", tag)
    for n in range(len(events) + 1):
        for extra in ("mutex_enter", "mutex_leave", "mutex_wait", "mutex_wake", "acquire", "acquired", "wait",
                      "cancel", "lock_lost", "q1", "chain", "draw_error", "helper_exit_5", "foreign_lock_lost",
                      "foreign_cancel", "foreign_acquire", "park_timeout"):
            assert not passes(mode, events[:n] + [extra] + events[n:]), (mode, n, extra)
    assert not passes(mode, events[:-1] + ["helper_exit_5"])
# The two sequences from the review of v2, R03.
for events in ("locked signal self_exit mutex_enter lock_lost returned burst_done helper_done helper_exit_0",
               "locked signal mutex_enter mutex_leave self_exit lock_lost returned burst_done helper_done helper_exit_0"):
    assert lock_result("lock-after", 71, events.split()) == "incomplete"
    assert not candidate_check("lock-after", "returned_after_action", events.split(), 5)

witness = ["host_gone2", "live2", "host_gone4", "live4", "cpu_idle"]
after_lock = good["lock-after"][:5] + witness
assert lock_result("lock-after", 71, after_lock) == "blocked_on_mutex"
assert lock_result("lock-after", 71, after_lock[:-1] + ["cpu_busy"]) == "retry_loop"
assert lock_result("lock-after", 71, after_lock[:5] + ["mutex_wake"] + witness) == "still_in_draw"
for tag in after_lock:
    assert lock_result("lock-after", 71, [e for e in after_lock if e != tag]) == "incomplete"
before_lock = ["locked", "self_exit"] + witness
assert lock_result("lock-before", 71, before_lock) == "blocked_on_fence"
assert lock_result("lock-before", 71, after_lock) == "incomplete"

freed = (["locked", "signal", "mutex_enter", "mutex_wait", "unlock", "mutex_wake", "mutex_leave", "wait"] +
         resumed[:2] + ["mutex_enter", "mutex_leave"] + resumed[2:])
assert lock_result("lock-resume", 0, freed) == "resumed"
assert candidate_check("lock-resume", "resumed", freed)
for tag in freed[:7]:
    assert lock_result("lock-resume", 0, [e for n, e in enumerate(freed) if n != freed.index(tag)]) == "incomplete"
early = freed[:4] + ["mutex_wake", "mutex_leave", "unlock"] + freed[7:]
assert lock_result("lock-resume", 0, early) == "incomplete"
for extra in ("cancel", "lock_lost", "foreign_lock_lost"):
    assert not candidate_check("lock-resume", "resumed", freed + [extra])


# M2 and M3. The presenter is gone before its process.
slow = ["self_exit", "detach", "cancel", "returned", "burst_done", "helper_done", "helper_exit_0", "detached"]
alone = ["presenter_lost", "cancel", "returned", "burst_done", "helper_done", "done"]
late = slow[:5] + ["detached"] + slow[5:7]
assert candidate_check("exit-slow", ending_result("exit-slow", 71, late), late, 5)
for place in range(2, 5):  # the draw waited for the end of the process
    wrong = slow[:place] + ["detached"] + slow[place:7]
    assert not candidate_check("exit-slow", ending_result("exit-slow", 71, wrong), wrong, 5)
for mode, rc, good_run in (("exit-slow", 71, slow), ("presenter-loss", 0, alone)):
    def passes(run, code=rc, ms=5):
        return candidate_check(mode, ending_result(mode, code, run), run, ms)
    assert passes(good_run)
    assert not passes(good_run, ms=None) and not passes(good_run, ms=1001) and not passes(good_run, 5)
    for n, tag in enumerate(good_run):
        assert not passes(good_run[:n] + good_run[n+1:]), (mode, tag)
        if n and tag != "detached":
            assert not passes(good_run[:n-1] + [tag, good_run[n-1]] + good_run[n+1:]), (mode, tag)
    for extra in ("q0", "chain", "lock_lost", "acquired", "draw_error", "foreign_acquire", "unparked", "host_gone2"):
        assert not passes(good_run[:3] + [extra] + good_run[3:]), (mode, extra)
assert ending_result("exit-slow", 71, ["self_exit", "detach", "live2", "live4", "detached", "cancel", "returned"]) == "still_in_draw"
assert ending_result("presenter-loss", 27, ["presenter_lost", "live2", "live4", "helper_failed"]) == "still_in_draw"
assert ending_result("exit-slow", 71, ["self_exit", "detach", "live2", "detached", "returned"]) == "incomplete"


# R05. A live host whose own handle keeps the mutex. R09: the producer needs an image of a new chain.
for events in ("locked resume unparked acquired q0 reparent destroy_chain returned burst_done helper_done done",
               "locked resume unparked reparent destroy_chain returned burst_done helper_done done",
               "locked resume unparked reparent destroy_chain destroy_chain returned burst_done helper_done done"):
    assert reparent_result("lock-owned", 0, events.split()) == "incomplete"
owned = ["locked", "resume", "unparked", "c1_refused", "reparent", "c1_destroy", "c1_lost", "c2_create", "c2_open",
         "c2_acquired", "c2_queue", "returned", "burst_done", "c2_release", "c2_destroy", "helper_done", "done"]
assert reparent_result("lock-owned", 0, owned) == "recovered" and candidate_check("lock-owned", "recovered", owned)
free = ["resume", "unparked", "c1_release", "c1_acquired", "c1_queue", "returned", "burst_done", "c1_release",
        "reparent", "c1_destroy", "helper_done", "done"]
assert reparent_result("present-reparent", 0, free) == "recovered"
for mode, good_run in (("lock-owned", owned), ("present-reparent", free)):
    for n, tag in enumerate(good_run):
        if not tag.endswith(("_release", "_refused")):
            assert reparent_result(mode, 0, good_run[:n] + good_run[n+1:]) == "incomplete", tag
            assert reparent_result(mode, 0, good_run[:n] + [tag] + good_run[n:]) == "incomplete", tag
        # Events of host and producer after the draw returned are not ordered against each other.
        if n and n <= good_run.index("returned"):
            swapped = good_run[:n-1] + [tag, good_run[n-1]] + good_run[n+1:]
            if not {tag, good_run[n-1]} & {"c1_release", "c1_refused"}:
                assert reparent_result(mode, 0, swapped) == "incomplete", (tag, good_run[n-1])
    for extra in ("cancel", "lock_lost", "draw_error", "foreign_acquire", "park_timeout", "locked", "c0_acquired",
                  "c0_queue", "c1_acquired", "c1_queue", "c1_failed", "c2_failed", "c3_create", "c3_acquired"):
        assert reparent_result(mode, 0, good_run + [extra]) == "incomplete", extra
assert reparent_result("lock-owned", 0, [e for e in owned if e != "c2_release"]) == "incomplete"
assert reparent_result("lock-owned", 0, free) == reparent_result("present-reparent", 0, owned) == "incomplete"
stuck = owned[:6] + ["live2", "live4", "cpu_idle"]
assert reparent_result("lock-owned", None, stuck) == reparent_result("lock-owned", 27, stuck) == "stranded"
assert not candidate_check("lock-owned", "stranded", stuck)
for extra in ("returned", "c1_lost", "c2_create", "c2_acquired", "c1_release", "c2_refused"):
    assert reparent_result("lock-owned", None, stuck + [extra]) == "incomplete"
assert reparent_result("lock-owned", 0, stuck) == "incomplete"

# The same run as a trace. Handles name the chain, and only in their own process.
host, child = "0020:0154:trace:d3dkmt:", "0138:013c:trace:d3dkmt:"


def created(local, name):
    return host + f"d3dkmt_swapchain_create Created swapchain 0x7f00/{local} global {name}"


def opened(name, local, by=child):
    return by + f"d3dkmt_swapchain_open Opened global {name} swapchain 0x5500/{local} size (240,160)"


def draws(local, status="0", index="0", by=child):
    lines = [by + f"d3dkmt_swapchain_acquire_image local {local} index 0x7f40",
             by + f"d3dkmt_swapchain_acquire_image returning {status} index {index}"]
    return lines + ([by + f"d3dkmt_swapchain_queue_present local {local} index {index}"] if status == "0" else [])


def names(lines, end=False):
    """Every release is followed by its mutex calls, as in a real trace. A tuple gives fewer of them."""
    chains, events = Chains(), []
    for line in expand(lines):
        events += chains.event(line.encode())
    return events + (chains.finish() if end else [])


def expand(lines):
    for line in lines:
        text, calls = (line, 2) if isinstance(line, str) else line
        yield text
        if "d3dkmt_swapchain_release_image" in text:
            head = text.split("d3dkmt_swapchain")[0] + "NtGdiDdDDI"
            yield from [head + "AcquireKeyedMutex2 params 0x1", head + "ReleaseKeyedMutex2 params 0x1"][:calls]


destroy, shown = host + "d3dkmt_swapchain_destroy local ", host + "d3dkmt_swapchain_release_image local {} index 0"
start = [created("0x40000200", "0x40000142"), opened("0x40000142", "0x40000000")] + draws("0x40000000") + [
    shown.format("0x40000200")]
assert names(start) == ["c1_create", "c1_open", "c1_acquired", "c1_queue", "c1_release"]
# A chain that ends with an image nobody showed says so.
assert names(start[:-1] + [destroy + "0x40000200"])[4:] == ["c1_unfinished", "c1_destroy"]
gone = draws("0x40000000", "0xc01e0116", "32")
again = [created("0x40000200", "0x400002c2"), opened("0x400002c2", "0x40000000")]
moved = ["c1_destroy", "c1_lost", "c2_create", "c2_open"]
# The handle values of the old chain may come back.
tail = [destroy + "0x40000200"] + gone + again
assert names(start + tail + draws("0x40000000") + [shown.format("0x40000200")])[5:] == moved + [
    "c2_acquired", "c2_queue", "c2_release"]
# An image of a chain nobody opened, of another process or by another thread proves nothing.
other = "0138:0999:trace:d3dkmt:"
assert names(start + tail + draws("0x40000040"))[9:] == ["c0_acquired", "c0_queue"]
assert names(start + tail + draws("0x40000000", by=other))[9:] == ["c0_acquire", "c2_acquired", "c0_queue"]
assert names(start + [child + "d3dkmt_swapchain_destroy local 0x40000200"])[5:] == ["c0_destroy"]
assert names(start + [opened("0x40000999", "0x40000040")])[5:] == ["c0_open"]
assert names(start + draws("0x40000000", "0xc0000001"))[5:] == ["c1_failed"]
assert names(["trace:d3dkmt:d3dkmt_swapchain_queue_present local 0x7 index 0"]) == ["c0_queue"]

# R16. An image is acquired, queued and released in this order, each with its own index.
fresh = start + tail


def image(what, index, local="0x40000200"):
    where = {"queue": child + "d3dkmt_swapchain_queue_present local 0x40000000",
             "release": host + "d3dkmt_swapchain_release_image local " + local}[what]
    return f"{where} index {index}"


got = draws("0x40000000")[:2]
assert names(fresh + got + [image("queue", 0), image("release", 0)])[9:] == ["c2_acquired", "c2_queue", "c2_release"]
for wrong in ([image("queue", 0), image("release", 1)],    # another image
              [image("release", 0), image("queue", 0)],    # shown before it was drawn
              [image("queue", 1), image("release", 1)],    # never acquired
              [image("queue", 0), image("queue", 0)],
              [image("queue", 0), image("release", 0), image("release", 0)],
              [image("queue", 0)] + got,                   # still in use
              [image("queue", 3)]):
    assert "c2_mixed" in names(fresh + got + wrong), wrong
# Two images may be shown in turn, and one image twice.
two = draws("0x40000000") + draws("0x40000000", index="0x1") + [image("release", 0), image("release", "0x1")]
assert "c2_mixed" not in names(fresh + two + draws("0x40000000") + [image("release", 0)])
# What the old chain did with an image says nothing about the new one, and a mixed chain stays mixed.
assert names(fresh + [image("release", 0)])[9:] == ["c2_mixed"]
assert names(start + [image("release", 1)] + tail)[5:] == ["c1_mixed", "c1_mixed", "c1_mixed", "c2_create", "c2_open"]


def whole(*last, new=None, end=(), last_host=host):
    """The outcome of a complete lock-owned trace. The last lines are what happens to the new image."""
    first = "0x40000000"
    lines = [presenter, start[0], warm[0], "K1N4 warm", warm[2], start[1]]
    for _ in range(8):
        lines += draws(first) + [shown.format("0x40000200")]
    lines += ["K1N4 parked", "K1N4 pause"]
    for n in range(3):
        lines += ["K1N4 enter"] + draws(first, index=str(n)) + ["K1N4 returned"]
    lines += ["K1N4 enter", draws(first)[0], child + "NtGdiDdDDIWaitForSynchronizationObjectFromCpu params ABC"]
    lines += ["K1N4 " + e for e in ("ui_pumped", "action", "locked", "resume", "unparked")]
    lines += [(image("release", n), 1) for n in range(3)]  # the lock is held, so they fail
    lines += ["K1N4 reparent", tail[0], gone[1]] + (new or again) + got + list(last)
    lines += ["K1N4 returned", "K1N4 burst_done", destroy.replace(host, last_host) + "0x40000200", "K1N4 helper_done", "K1N4 done", *end]
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "log"
        path.write_text("\n".join(expand(lines)) + "\n")
        return replay("lock-owned", 0, path)[0]


assert whole(image("queue", 0), image("release", 0)) == "recovered"
assert whole(image("queue", 0), image("release", 1)) == "incomplete"
assert whole(image("release", 0), image("queue", 0)) == "incomplete"
assert whole(image("queue", 0)) == "incomplete"

# R18. The new chain must come from the host that had the old one.
stranger = [again[0].replace("0020:0154:", "0999:0154:"), again[1]]
assert names(start + tail[:3] + stranger)[-2:] == ["c0_create", "c0_open"]
assert whole(image("queue", 0), image("release", 0), new=stranger) == "incomplete"
# Not even if that process does everything else with the new chain, too.
also = image("release", 0).replace("0020:0154:", "0999:0154:")
assert whole(image("queue", 0), also, new=stranger, last_host="0999:0154:trace:d3dkmt:") == "incomplete"
# R19. The trace of a release is only an attempt. It counts once the mutex is handed back.
for calls in (0, 1):
    assert names(fresh + got + [image("queue", 0), (image("release", 0), calls)], True)[9:] == [
        "c2_acquired", "c2_queue", "c2_refused"]
    assert whole(image("queue", 0), (image("release", 0), calls)) == "incomplete"
    # The next attempt settles the one before.
    assert names(fresh + got + [image("queue", 0), (image("release", 0), calls), image("release", 0)])[11:] == [
        "c2_refused", "c2_mixed"]
# Nothing may be left over: an acquire without a result, or an image that was never shown.
assert whole(image("queue", 0), image("release", 0), got[0]) == "incomplete"
assert whole(image("queue", 0), image("release", 0), end=[got[0]]) == "incomplete"
second = draws("0x40000000", index="1")
assert whole(image("queue", 0), image("release", 0), *second) == "incomplete"
assert whole(image("queue", 0), image("release", 0), *second[:2]) == "incomplete"
assert whole(image("queue", 0), image("release", 0), *second, image("release", 1)) == "incomplete"  # drew twice


def trial(variant, mode, before, later, code=71):
    """Run the real observer on a written trace. Return (accepted, report)."""
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        drive = root / "drive_c"
        drive.mkdir()
        writer = root / "wine"
        writer.write_text("#!/bin/sh\ncat >&2 <<'TRACE'\n" +
                          "\n".join([presenter]+warm+["K1N4 parked"]+blocked[len(warm):]+["K1N4 ui_pumped"]) +
                          "\nTRACE\nwhile [ ! -e n4-go ]; do sleep 0.02; done\ncat >&2 <<'TRACE'\n" +
                          "\n".join(["K1N4 action"] + before) + "\nTRACE\n" +
                          "(sleep .1; cat >&2 <<'TRACE'\n" + "\n".join(later) + "\nTRACE\n) &\n" + f"exit {code}\n")
        writer.chmod(0o700)
        with patch.dict("os.environ", WINEPREFIX=tmp, WINELOADER=str(writer)), chdir(drive), \
                redirect_stdout(StringIO()) as out:
            accepted = observe(mode, True, root / "log", variant)
    assert "0001:0002" not in out.getvalue() and "ABC" not in out.getvalue()
    return accepted, out.getvalue()


hold = ["K1N4 locked", "K1N4 signal", enter, nt_wait, "K1N4 self_exit"]
stall = ["K1N4 " + e for e in witness]
finish = ["K1N4 " + e for e in end]
ok, report = trial("host-exit-v2", "lock-after", hold, [nt_wake, lost] + finish)
assert ok and "progress_check=1" in report
# A failed mandatory case fails the run. Only the recorded v1 gap is reported without failing.
ok, report = trial("host-exit-v2", "lock-after", hold, stall)
assert not ok and "result=blocked_on_mutex " in report and "progress_check=0" in report and "known_gap" not in report
ok, report = trial("host-exit", "lock-after", hold, stall)
assert ok and "result=blocked_on_mutex " in report and "progress_check=0 known_gap=H1" in report
ok, report = trial("host-exit", "lock-before", ["K1N4 locked", "K1N4 self_exit"], stall)
assert not ok and "result=blocked_on_fence " in report and "known_gap" not in report
ok, report = trial(None, "lock-after", hold, stall)
assert ok and "progress_check" not in report
# The end of the wait must come from the producer.
ok, report = trial("host-exit-v2", "lock-after", hold, [nt_wake, lost.replace("0002", "0009")] + finish)
assert not ok and "progress_check=0" in report
# No server wait was seen.
ok, report = trial("host-exit-v2", "lock-after", hold[:3] + hold[4:], [lost] + finish)
assert not ok and "result=incomplete" in report


# R24. Only the presenter ends, while another handle of its process holds the mutex.
held = ["locked", "signal", "mutex_enter", "mutex_wait", "presenter_lost"]
good_run = held + ["mutex_wake", "cancel", "returned", "burst_done", "helper_done", "done"]
def passes(run, code=0, ms=100):
    return candidate_check("lock-presenter", lock_result("lock-presenter", code, run), run, ms)
assert passes(good_run)
assert not passes(good_run, 71) and not passes(good_run, 27) and not passes(good_run, ms=None) and not passes(good_run, ms=1001)
for n, tag in enumerate(good_run):
    assert not passes(good_run[:n] + good_run[n+1:]), tag
for extra in ("q0", "chain", "lock_lost", "acquired", "draw_error", "foreign_acquire", "unparked", "mutex_leave"):
    assert not passes(good_run[:6] + [extra] + good_run[6:]), extra
stuck = held + ["live2", "live4", "cpu_idle"]
assert lock_result("lock-presenter", 27, stuck + ["helper_failed"]) == "blocked_on_mutex"
assert lock_result("lock-presenter", 27, stuck + ["host_gone4"]) == "incomplete"
assert lock_result("lock-presenter", 27, held + ["live2"]) == "incomplete"
# A wait that ends by itself and begins again is one wait. Nothing else may disappear.
again = ["mutex_wake", "mutex_enter", "mutex_wait"]
for place in (4, 5):
    assert without_retries(good_run[:place] + again * 3 + good_run[place:]) == good_run
assert without_retries(held + ["mutex_wake", "mutex_enter", "lock_lost"]) == held + ["mutex_wake", "lock_lost"]
assert without_retries(held + ["mutex_wake", "live2", "mutex_enter", "mutex_leave"]) == held + ["mutex_wake", "live2", "mutex_leave"]
twice = ["mutex_enter", "mutex_wait", "mutex_wake", "mutex_leave"] * 2 + ["mutex_enter", "mutex_leave"]
assert without_retries(twice) == twice

# In lock-after either end is right, but only one of them.
def after_exit(*end):
    run = held[:4] + ["self_exit", "mutex_wake", *end, "returned", "burst_done", "helper_done", "helper_exit_0"]
    return candidate_check("lock-after", lock_result("lock-after", 71, run), run, 100)
assert after_exit("lock_lost") and after_exit("cancel")
assert not after_exit() and not after_exit("lock_lost", "cancel") and not after_exit("cancel", "lock_lost") and not after_exit("cancel", "cancel")
