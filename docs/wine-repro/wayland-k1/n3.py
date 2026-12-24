"""Summarize remote K1-N3 trace order without emitting raw logs."""
import re
import sys
from pathlib import Path
from trace import counts

steps = ["green", "change", "quiet", "wait", "late", "resume", "blue"]
tags = {
    b"K1N3 sample green": "green", b"K1N3 step 2": "change",
    b"K1N3 sample quiet": "quiet", b"K1N3 step 3": "wait",
    b"K1N3 sample late": "late", b"K1N3 step 4": "resume",
    b"K1N3 sample blue": "blue", b"K1N3 hold": "hold",
    b"K1N3 timer detach": "timer_detach",
    b"swapchain presenter window ": "presenter",
    b":d3dkmt:d3dkmt_swapchain_queue_present ": "queue",
}
pattern = re.compile(b"|".join(map(re.escape, tags)))


def timeline(lines, presenter):
    events = [tags[m.group()] for line in lines for m in pattern.finditer(line)]
    if [v for v in events if v in steps] != steps:
        return False, "markers"
    if ("presenter" in events) != presenter:
        return False, "presenter_route"
    start, end = events.index("change"), events.index("resume")
    valid = (events[:events.index("green")].count("queue") == 1 and
             events[end:events.index("blue")].count("queue") == 1 and
             events.count("queue") == 2)
    quiet = events[start:end]
    return valid, ("events=" + ",".join(events[:40]) +
                   f" quiet_holds={quiet.count('hold')} quiet_expiries={quiet.count('timer_detach')}")


def check(directory, variant):
    complete = True
    for arch in ("x86_64", "i686"):
        with (directory / (arch + ".log")).open("rb") as stream:
            valid, detail = timeline(stream, variant == "a09-a19")
            stream.seek(0)
            data = counts(stream)
        valid = (valid and data["queued"] == data["release"] == 2 and
                 not any(data[key] for key in ("failed_create", "acquire_failed", "protocol_error", "fb_error")))
        print(f"n3={directory.name}/{arch} trace_complete={int(valid)} {detail}")
        complete &= valid
    return complete


if __name__ == "__main__":
    sys.exit(0 if check(Path(sys.argv[1]), sys.argv[2]) else 2)
