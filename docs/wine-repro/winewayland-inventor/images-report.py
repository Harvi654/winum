#!/usr/bin/env python3
"""Where did the images of the swapchains between two processes go? For R173 and R174. AI-assisted (Claude), LGPL-2.1-or-later.

   images-report.py LOG-OR-DIRECTORY [all]      a log with trace+d3dkmt,warn+d3dkmt, or the logs/... directory of l4.sh

One line for all swapchains, and one for each that isn't ordinary, with "all" for each. Only counts and the numbers of images are printed.
  queued      the process that draws began to hand it over. If that fails it takes the image back
  returned    given back by the process of the window, after it showed them or couldn't
  taken back  given back by the process that draws, it couldn't use or queue them
  failed      couldn't be given back by the process of the window
  not taken   couldn't be given back by the process that draws
  pending     queued and not given back when the process of the window destroyed the swapchain. Destroying it frees them
  unknown     queued, and none of these. After the swapchain was destroyed the messages for it are left alone, so a few are right
"""
import os
import re
import sys

name = sys.argv[1]
if os.path.isdir(name):
    # the one of the program, as l4.sh finds it. The launcher has others there
    logs = sorted(os.path.join(folder, f) for folder, _, files in os.walk(name) for f in files if re.match(r"(inventor|autocad)-.*\.log$", f))
    if not logs: sys.exit("no log of Inventor or AutoCAD there")
    name = logs[-1]
    print("log:", os.path.basename(name))
LINE = re.compile(r"(?:^|[^0-9a-f])([0-9a-f]{4}):([0-9a-f]{4}):(?:trace|warn):d3dkmt:(d3dkmt_swapchain_\w+) (.*)")
chains, hosts, clients, asking, last_release = [], {}, {}, {}, {}


class Chain:
    def __init__(self, number):
        self.number, self.queued, self.returned, self.taken, self.failed, self.kept, self.acquired = number, 0, 0, 0, 0, 0, []
        self.unposted, self.slots, self.pending, self.destroyed, self.opened = 0, {}, None, False, 0


with open(name, errors="replace") as log:
    for line in log:
        found = LINE.search(line)
        if not found: continue
        pid, tid, function, text = found.groups()
        function = function[len("d3dkmt_swapchain_"):]
        if function == "create" and (m := re.match(r"Created swapchain \S+/(0x\w+) global (0x\w+)", text)):
            chains.append(Chain(len(chains) + 1))
            hosts[pid, m[1]] = hosts[m[2]] = chains[-1]
        elif function == "open" and (m := re.match(r"Opened global (0x\w+) swapchain \S+/(0x\w+)", text)):
            if m[1] in hosts:
                clients[pid, m[2]] = hosts[m[1]]
                hosts[m[1]].opened += 1
        elif function == "acquire_image" and (m := re.match(r"local (0x\w+)", text)): asking[pid, tid] = clients.get((pid, m[1]))
        elif function == "acquire_image" and (m := re.match(r"returning 0 index (\d+)", text)):
            if chain := asking.get((pid, tid)):
                chain.acquired.append(int(m[1]))
                chain.slots[int(m[1])] = "drawn"
        elif function == "queue_present" and (m := re.match(r"local (0x\w+) index (\w+)", text)):
            if chain := clients.get((pid, m[1])):
                chain.queued += 1
                # the log of another process may be written first
                if chain.slots.get(int(m[2], 0)) == "early": chain.slots[int(m[2], 0)] = "free"
                else: chain.slots[int(m[2], 0)] = "queued"
        elif function == "release_image" and (m := re.match(r"local (0x\w+) index (\w+)", text)):
            own = clients.get((pid, m[1]))
            chain, index = own or hosts.get((pid, m[1])), int(m[2], 0)
            if not chain: continue
            if own:
                chain.taken += 1
                chain.unposted += chain.slots.get(index) == "queued"
            else: chain.returned += 1
            last_release[pid, tid] = chain, index, bool(own)
            chain.slots[index] = "early" if not own and chain.slots.get(index) != "queued" else "free"
        elif function == "release_image" and "Failed to lock" in text and (pid, tid) in last_release:
            chain, index, own = last_release.pop((pid, tid))
            if own:
                chain.taken -= 1
                chain.kept += 1
            else:
                chain.returned -= 1
                chain.failed += 1
            chain.slots[index] = "lost"
        elif function == "destroy" and (m := re.match(r"local (0x\w+)", text)):
            if chain := hosts.pop((pid, m[1]), None):
                chain.destroyed = True
                chain.pending = sum(s == "queued" for s in chain.slots.values())


def unknown(c): return c.queued - c.returned - c.failed - c.unposted - (c.pending or 0)


def line(c):
    used = "".join(str(i) for i in range(3) if i in c.acquired) or "-"
    slots = ", ".join(f"{i} {c.slots[i]}" for i in sorted(c.slots))
    left = "" if c.destroyed else ", not destroyed in this log"
    return (f"  swapchain {c.number}: acquired {len(c.acquired)} (images {used}), queued {c.queued}, returned {c.returned}, taken back {c.taken}, failed {c.failed}, "
            f"not taken {c.kept}, pending {'-' if c.pending is None else c.pending}, unknown {unknown(c)}{left}. Last state: {slots or 'never used'}")


def total(what): return sum(getattr(c, what) or 0 for c in chains)


print(f"images: swapchains={len(chains)} destroyed={sum(c.destroyed for c in chains)} queued={total('queued')} returned={total('returned')} "
      f"taken_back={total('taken')} failed={total('failed')} not_taken={total('kept')} pending_at_destroy={total('pending')} unknown={sum(map(unknown, chains))}")
shown = 0
for c in chains:
    if (c.queued != c.returned or c.taken or c.kept or c.failed) and shown < 12 or sys.argv[2:] == ["all"]:
        print(line(c))
        shown += 1
