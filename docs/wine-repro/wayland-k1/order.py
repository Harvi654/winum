"""Summarize K1 client requests in log order, without inferring visibility."""
import re
import sys
from pathlib import Path

# Only emit fixed labels and numeric fields. Object numbers are connection-local.
surface = r"wl_surface[@#](\d+)"
sub = r"wl_subsurface[@#](\d+)"
viewport = r"wp_viewport[@#](\d+)"
rules = [
    ("create sub={} child={} parent={}", r"wl_subcompositor[@#]\d+\.get_subsurface\(new id " + sub + ", *" + surface + ", *" + surface),
    ("viewport={} surface={}", r"wp_viewporter[@#]\d+\.get_viewport\(new id " + viewport + ", *" + surface),
    ("viewport={} size={}x{}", viewport + r"\.set_destination\((-?\d+), *(-?\d+)"),
    ("sub={} pos={},{}", sub + r"\.set_position\((-?\d+), *(-?\d+)"),
    ("sub={} {} surface={}", sub + r"\.place_(above|below)\(" + surface),
    ("sub={} {}", sub + r"\.(destroy|set_sync|set_desync)\("),
    ("surface={} {}", surface + r"\.(commit|destroy)\("),
    ("surface={} attach={}", surface + r"\.attach\((wl_buffer[@#]\d+|nil|null|\(nil\))"),
    ("queue_call", r":d3dkmt:d3dkmt_swapchain_queue_present\b"),
    ("release_call", r":d3dkmt:d3dkmt_swapchain_release_image\b"),
]
rules = [(label, re.compile(pattern)) for label, pattern in rules]
stamp = re.compile(r"\[\s*(\d+\.\d+)\]")


def events(lines):
    for line in lines:
        if ":d3dkmt:" not in line and "wl_" not in line and "wp_viewport" not in line:
            continue
        for label, pattern in rules:
            match = pattern.search(line)
            if match:
                time = stamp.search(line[:match.start()])
                yield (float(time[1]) if time else None), label.format(*match.groups())
                break


def report(lines):
    start = None
    count = 0
    for time, event in events(lines):
        if start is None:
            start = time
        offset = "-" if time is None else str(round(time - start))
        print(f"  ms={offset} {event}")
        count += 1
    print(f"events={count}")


if __name__ == "__main__":
    root = Path(sys.argv[1])
    for arch in ("x86_64", "i686"):
        print(f"mode=alpha8 arch={arch}")
        with (root / "alpha8" / (arch + ".log")).open(errors="replace") as stream:
            report(stream)
