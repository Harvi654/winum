"""Show the remote-only raise window without printing raw trace lines."""
from pathlib import Path
import re
import sys

from order import events

create = re.compile(r"create sub=(\d+) child=(\d+) parent=(\d+)")
placement = re.compile(r"sub=(\d+) (above|below) surface=(\d+)")
route = re.compile(r":wgl:get_window_unused_drawable\b.*toplevel belongs to another process, presenting remotely")


def summarize(lines):
    calls = sum(bool(route.search(line)) for line in lines)
    items = [event for _, event in events(lines)]
    q = [i for i, event in enumerate(items) if event == "queue_call"]
    r = [i for i, event in enumerate(items) if event == "release_call"]
    yield f"b01_calls={calls} queue={len(q)} release={len(r)}"
    if len(q) != 3 or len(r) != 3 or not q[0] < r[0] < q[1] < r[1] < q[2] < r[2]:
        yield "window=ambiguous"
        return
    parents = {}
    for event in items[:r[0]]:
        m = create.fullmatch(event)
        if m:
            sub, child, parent = m.groups()
            yield event
            if sub in parents:
                yield "window=ambiguous"
                return
            parents[sub] = parent
    pending = set()
    for event in items[r[0]+1:q[1]]:
        if create.fullmatch(event) or event.endswith(" destroy"):
            yield "window=ambiguous"
            return
        m = placement.fullmatch(event)
        if m:
            parent = parents.get(m[1])
            if not parent:
                yield "window=ambiguous"
                return
            pending.add(parent)
            yield event
        elif event.endswith(" commit"):
            surface = event.split()[0].split("=")[1]
            if surface in pending:
                yield f"parent_commit={surface}"
                pending.remove(surface)
    yield f"pending_parents={len(pending)}"


if __name__ == "__main__":
    for number, root in enumerate(sys.argv[1:], 1):
        for arch in ("x86_64", "i686"):
            print(f"trial={number} arch={arch}")
            with (Path(root) / "alpha8" / (arch + ".log")).open(errors="replace") as stream:
                lines = [line for line in stream if route.search(line) or ":d3dkmt:" in line
                         or "wl_subsurface" in line or "wl_surface" in line]
            for item in summarize(lines):
                print(" ", item)
