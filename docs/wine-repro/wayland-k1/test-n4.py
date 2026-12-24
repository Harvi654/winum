"""K1-N4 fixtures: real observer with a disposable trace writer, no Wine."""
from contextlib import redirect_stdout, chdir
from io import StringIO
from pathlib import Path
import tempfile
from unittest.mock import patch
from n4 import parse, gate, observe, isolated_result, candidate_check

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
for result, tag in (("draw_error", "draw_error"), ("returned_after_action", "returned")):
    proof = ["self_exit", "cancel", tag]
    assert candidate_check("present-loss", result, proof)
    for bad in (["self_exit", tag], ["self_exit", tag, "cancel"], proof + ["q0"], proof + ["chain"]):
        assert not candidate_check("present-loss", result, bad)
