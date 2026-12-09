#!/usr/bin/env python3
# Original, AI-assisted (Claude), LGPL-2.1-or-later.
"""Which Vulkan child is on top: subsurface stacking from a WAYLAND_DEBUG log.

Reads the client side of a WAYLAND_DEBUG=1 log of present-stack-vk (stderr
of `wine present-stack-vk.exe auto [raise|nested]` under winewayland) and
replays the subsurface requests: get_subsurface (a new subsurface is the
topmost of its siblings), place_above, place_below and the destroys. The
client surfaces of the two children are the first two surfaces made
subsurfaces of the same parent (A first). The stacking is taken at each
commit of B's surface (each frame B presents) while both subsurfaces exist;
the last one counts - the frame shown when `auto` reads the screen, before B
is removed. The script prints which child is the higher one and, with
--expect, checks it.

Requests are applied when they are sent, not on the parent's commit; Wine
commits the parent right after placing, so the order is the same.

With --errors-only (present-churn-vk), only the invalid requests and
protocol errors are looked for. With --order as well, each
"churn-order: XL XU" line present-churn-vk writes to the same stream is a
check: of the subsurfaces with a last set_position at x = XL and x = XU
(within 3 pixels) and the same parent, the first must be the lower one.

Usage: wl-stack.py LOG [--expect A|B | --errors-only [--order]]
Exit status: 0 = as expected (or no --expect), 1 = not as expected (or an
order check failed, or none could be made), 2 = the log does not show both
children, 3 = a stacking request with a surface that is not a sibling, or a
protocol error from the compositor.
"""
import argparse
import re
import sys

# "-> wl_subsurface@40.place_above(wl_surface@20)"; libwayland 1.23+ writes
# "#" instead of "@" and may add a queue name in braces.
REQ = re.compile(r"->\s+(?:\{[^}]*\}\s+)?(\w+)[@#](\d+)\.(\w+)\((.*)\)\s*$")
# an event from the compositor: "wl_display@1.error(...)" ends the connection
PROTOCOL_ERROR = re.compile(r"wl_display[@#]1\.error\(")
OBJ = re.compile(r"(new id )?(\w+)[@#](\d+)")
ORDER = re.compile(r"churn-order: (-?\d+) (-?\d+)")
NUM = re.compile(r"-?\d+")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--expect", choices=["A", "B"])
    ap.add_argument("--errors-only", action="store_true")
    ap.add_argument("--order", action="store_true")
    args = ap.parse_args()

    uid = {}         # wl_surface protocol id -> unique surface number
    next_uid = [0]
    subs = {}        # wl_subsurface protocol id -> (child uid, parent uid)
    stacks = {}      # parent uid -> list of uids, bottom first, parent included
    children = []    # (child uid, parent uid) of the first two client subsurfaces
    result = None
    invalid = 0
    frames, shown, done = 0, "", False
    pos = {}         # wl_subsurface protocol id -> last set_position (x, y)
    checks, wrong, missing = 0, [], []

    def find(x):
        return [(sub, c, p) for sub, (c, p) in subs.items() if sub in pos and abs(pos[sub][0] - x) <= 3]

    def surface(pid):
        if pid not in uid:
            next_uid[0] += 1
            uid[pid] = next_uid[0]
        return uid[pid]

    def remove(child, parent):
        if parent in stacks and child in stacks[parent]:
            stacks[parent].remove(child)

    with open(args.log, errors="replace") as f:
        for line in f:
            if PROTOCOL_ERROR.search(line) and "->" not in line:
                print(f"protocol error: {line.strip()}")
                invalid += 1
            o = ORDER.search(line)
            if o and args.order:
                xl, xu = int(o.group(1)), int(o.group(2))
                pairs = [(lo, up) for lo in find(xl) for up in find(xu) if lo[2] == up[2] and lo[0] != up[0]]
                checks += 1
                if len(pairs) != 1:
                    missing.append(f"check {checks}: {len(pairs)} candidate pairs for x {xl} below x {xu}")
                else:
                    (_, lc, parent), (_, uc, _) = pairs[0]
                    stack = stacks.get(parent, [])
                    if lc not in stack or uc not in stack or stack.index(lc) > stack.index(uc):
                        wrong.append(f"check {checks}: x {xl} is above x {xu}")
                continue
            m = REQ.search(line)
            if not m:
                continue
            iface, oid, req, rest = m.group(1), m.group(2), m.group(3), m.group(4)
            objs = OBJ.findall(rest)
            if iface == "wl_compositor" and req == "create_surface" and objs:
                next_uid[0] += 1
                uid[objs[0][2]] = next_uid[0]
            elif iface == "wl_subcompositor" and req == "get_subsurface" and len(objs) >= 3:
                sub, child, parent = objs[0][2], surface(objs[1][2]), surface(objs[2][2])
                subs[sub] = (child, parent)
                stack = stacks.setdefault(parent, [parent])
                if child in stack:
                    stack.remove(child)
                stack.append(child)
                if len(children) < 2 and child not in [c for c, _ in children] and \
                        (not children or children[0][1] == parent):
                    children.append((child, parent))
            elif iface == "wl_subsurface" and req in ("place_above", "place_below") and oid in subs and objs:
                child, parent = subs[oid]
                sibling = surface(objs[0][2])
                stack = stacks.setdefault(parent, [parent])
                if sibling not in stack or sibling == child:
                    print(f"invalid: {req} with a surface that is not a sibling: {line.strip()}")
                    invalid += 1
                    continue
                if child in stack:
                    stack.remove(child)
                i = stack.index(sibling)
                stack.insert(i + 1 if req == "place_above" else i, child)
            elif iface == "wl_surface" and req == "commit" and len(children) == 2 and \
                    uid.get(oid) == children[1][0] and not done:
                parent = children[1][1]
                stack = stacks.get(parent, [])
                a, b = children[0][0], children[1][0]
                if a in stack and b in stack:
                    result = "B" if stack.index(b) > stack.index(a) else "A"
                    frames += 1
                    shown = " ".join("top" if s == parent else "A" if s == a else "B" if s == b else f"s{s}"
                                     for s in stack)
            elif iface == "wl_subsurface" and req == "set_position":
                nums = NUM.findall(rest)
                if len(nums) >= 2:
                    pos[oid] = (int(nums[0]), int(nums[1]))
            elif iface == "wl_subsurface" and req == "destroy" and oid in subs:
                child, parent = subs.pop(oid)
                pos.pop(oid, None)
                if len(children) == 2 and child in (children[0][0], children[1][0]):
                    done = True
                remove(child, parent)
            elif iface == "wl_surface" and req == "destroy":
                s = uid.pop(oid, None)
                if s is not None:
                    for parent in list(stacks):
                        remove(s, parent)
                    stacks.pop(s, None)

    if invalid:
        print(f"INVALID: {invalid} invalid stacking request(s) or protocol error(s)")
        return 3
    if args.errors_only:
        print(f"no invalid stacking request and no protocol error "
              f"({len(subs)} subsurfaces left, {next_uid[0]} surfaces seen)")
        if args.order:
            for text in (missing + wrong)[:5]:
                print(text)
            print(f"order checks: {checks}, wrong order: {len(wrong)}, not found: {len(missing)}")
            if not checks or wrong or missing:
                print("ORDER NOT AS EXPECTED")
                return 1
        return 0
    if result is not None:
        print(f"stack at B's last frame of {frames} (bottom first): {shown}")
    if result is None:
        print(f"the log does not show both children ({len(children)} client subsurfaces found)")
        return 2
    print(f"higher child: {result}")
    if args.expect and result != args.expect:
        print(f"NOT AS EXPECTED (expected {args.expect})")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
