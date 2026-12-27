#!/usr/bin/env python3
"""Which input region has each surface when its contents are committed? AI-assisted (Claude), LGPL-2.1-or-later.
   region-log.py FILE      the output of a program that ran with WAYLAND_DEBUG=1
One line for each surface and each change: how many commits with an image, the size on the screen, the parts of the region and the box around them."""
import re
import sys

regions, pending, shown = {}, {}, {}
order = []


def entry(surface):
    return pending.setdefault(surface, {"region": None, "size": None, "image": False})


for line in open(sys.argv[1], errors="replace"):
    match = re.search(r"-> (\w+)[@#](\d+)\.(\w+)\((.*)\)", line)
    if not match:
        continue
    kind, number, name, rest = match.groups()
    ids = re.findall(r"[@#](\d+)", rest)
    if name == "create_region":
        regions[ids[0]] = []
    elif name == "create_surface":
        pending.pop(ids[0], None)
        shown.pop(ids[0], None)
    elif kind == "wl_region" and name == "add":
        regions[number].append(tuple(map(int, rest.split(","))))
    elif name == "get_viewport":
        entry(ids[1])["viewport"] = ids[0]
    elif name == "set_destination":
        for state in pending.values():
            if state.get("viewport") == number:
                state["size"] = tuple(map(int, rest.split(",")))
    elif kind == "wl_surface" and name == "set_input_region":
        entry(number)["region"] = regions.get(ids[0]) if ids else None
    elif kind == "wl_surface" and name == "attach":
        entry(number)["image"] = "nil" not in rest
    elif kind == "wl_surface" and name == "commit":
        state = entry(number)
        if not state["image"]:
            continue
        region = state["region"]
        text = "whole" if region is None else "nothing" if not region else \
            f"{len(region)} parts {min(r[0] for r in region)},{min(r[1] for r in region)}-{max(r[0] + r[2] for r in region)},{max(r[1] + r[3] for r in region)}"
        now = f"{state['size']} {text}"
        if shown.get(number, [None])[0] != now:
            shown[number] = [now, 0]
            order.append((number, shown[number]))
        shown[number][1] += 1
for number, (text, commits) in order:
    print(f"surface {number}: {commits} commits with an image, size and region {text}")
