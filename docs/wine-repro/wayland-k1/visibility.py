"""K1-N2 transport and surface requests, in file order. No raw lines."""
from pathlib import Path
import re
import sys

from order import events

created = re.compile(r":wgl:create_opengl_swapchain\s+Created external swapchain (\S+)")
freed = re.compile(r":wgl:free_opengl_swapchain\s+swapchain (\S+) local ")
attachment = re.compile(r"surface=(\d+) attach=(.+)")


def timeline(lines):
    live = {}
    pending = set()
    generation = queues = releases = 0
    for line in lines:
        match = created.search(line)
        if match:
            generation += 1
            if match[1] in live:
                yield "ambiguous_live_handle"
            live[match[1]] = generation
            yield f"create_chain={generation}"
        match = freed.search(line)
        if match and generation:
            yield f"free_chain={live.pop(match[1], '?')}"
        if "Discarding hidden remote frame" in line:
            yield "discard_hidden"
        for _, event in events((line,)):
            if event == "queue_call":
                queues += 1
                yield f"queue={queues}"
            elif event == "release_call":
                releases += 1
                yield f"release={releases}"
            elif event.startswith("create sub=") or event.startswith("sub=") and event.endswith(" destroy"):
                yield event
            elif generation:
                match = attachment.fullmatch(event)
                if match:
                    pending.add(match[1])
                    yield event
                elif event.startswith("surface="):
                    surface = event.split()[0].split("=")[1]
                    if surface in pending:
                        yield event
                        pending.remove(surface)
                elif event.startswith("viewport=") and event.endswith(" size=240x160"):
                    yield event
    yield f"creates={generation} queues={queues} releases={releases} unmatched_creates={len(live)}"
    if not generation or queues != 2 or releases != 2:
        yield "incomplete_markers"


if __name__ == "__main__":
    for number, root in enumerate(sys.argv[1:], 1):
        folder = Path(root) / "repaint"
        if not folder.is_dir():
            folder = Path(root) / "hide"
        for arch in ("x86_64", "i686"):
            print(f"trial={number} arch={arch}")
            with (folder / (arch + ".log")).open(errors="replace") as stream:
                for item in timeline(stream):
                    print(" ", item)
