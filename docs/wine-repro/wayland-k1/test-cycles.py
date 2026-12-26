"""Synthetic traces for cycles.py."""
import random
import re

from cycles import ENDS, SAID, judge


def log(end="kill", images=None, handles=None, closed=32, codes=None, edit=None, shared=None, again=(), idle=38):
    """A clean run. edit(lines) may break it."""
    want_codes, draws, _ = ENDS[end]
    # the late ones lost frames, the last ones had no presenter
    images = images or {"late": [12] + [11] * 15, "vanish": [14] * 16, "busy": [12, 14, 14, 14], "allowed": [12, 15], "denied": [12, 15],
                        "pair": [12, 23], "open": [12, 12]}.get(end, draws)
    draws = draws or [n + 3 for n in images]    # two requests and one acquire are refused
    codes = codes or want_codes
    alone = end in ("allowed", "denied")
    out = []
    h = "0020:0150:trace:d3dkmt:"
    for n, count in enumerate(images):
        gone = alone and n
        lack = draws[n] - count - bool(gone) - (end == "vanish")
        p, local, there = f"{0x100+n:04x}:{0x200+n:04x}:trace:d3dkmt:", 0x40 * (n + 1), (shared or {}).get(n, n)
        request = f"{p}d3dkmt_swapchain_create_remote hwnd 0x1 size 0x2 local 0x3"
        if end in ("late", "busy", "pair", "open"):
            for i in range(lack):
                out.append(request)
                if end in ("late", "open") and n == 1 and not i:
                    out += [f"{h}d3dkmt_swapchain_create Created swapchain 0x7f/0x6000 global 0x6002",
                            f"{h}d3dkmt_swapchain_destroy local 0x6000"]
                    if end == "open":
                        out += ["K1N4 fault open", f"{p[:9]}:warn:d3dkmt:d3dkmt_swapchain_open Failed to open swapchain, status 0xc0000017"]
                if end != "open":
                    out.append("wait")
        elif lack and not gone and end != "vanish":
            out += [request, "wait"] * lack    # the first one, while the presenter starts
        out += [request, f"{h}d3dkmt_swapchain_create Created swapchain 0x7f/{local:#x} global {0x40 * there + 2:#x}",
                f"{p}d3dkmt_swapchain_open Opened global {0x40 * there + 2:#x} swapchain 0x55/0x40 size (1,1)"]
        if n in again:
            q = p.replace(":02", ":03")
            out += [request.replace(p, q), f"{h}d3dkmt_swapchain_create Created swapchain 0x7f/0x7000 global 0x7002",
                    f"{q}d3dkmt_swapchain_open Opened global 0x7002 swapchain 0x55/0x80 size (1,1)",
                    f"{h}d3dkmt_swapchain_destroy local 0x7000"]
        for i in range(count):
            slot = i % 3
            out += [f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1", f"{p}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{p}NtGdiDdDDIReleaseKeyedMutex2 params 0x1", f"{p}d3dkmt_swapchain_acquire_image returning 0 index {slot}",
                    f"{p}d3dkmt_swapchain_queue_present local 0x40 index {slot}"]
            if end == "reuse" and n == 0 and i >= count - 2 or alone and n and i >= count - 3 or end == "vanish" and i == count - 1:
                continue
            out += [f"{h}d3dkmt_swapchain_release_image local {local:#x} index {slot}", f"{h}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{h}NtGdiDdDDISignalSynchronizationObjectFromCpu params 0x1", f"{h}NtGdiDdDDIReleaseKeyedMutex2 params 0x1"]
        if alone and n:
            out += [f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1", f"{p}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{p}NtGdiDdDDIReleaseKeyedMutex2 params 0x1", f"{p}wait_for_sync_cpu params 0x1",
                    f"{p}d3dkmt_swapchain_acquire_image Remote swapchain host exited"]
        if end == "vanish":
            out.append(f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1")
        if end == "vanish" or gone:
            out += [request] * lack
        if alone and n:
            out += ["K1N4 presenter_lost", "K1N4 more 105 ms"]
        if end == "reuse" and not n:
            out.append("K1N4 more 105 ms")
        if end in ("post", "destroy") and n:
            out += [f"K1N4 fault {end}"] * (3 if end == "post" else 1)
        out.append(f"K1N4 drew {SAID.get(end, draws)[n]}")
        if not (alone and n):
            out.append(f"{h}d3dkmt_swapchain_destroy local {local:#x}")
        out.append(f"K1N4 cycle code={codes[n]} handles={(handles or [44] + [38] * 15)[n]}")
    if end in ("idle", "open", "destroy"):
        out.append(f"K1N4 idle handles={idle}")
    if end == "slow":
        out.append("K1N4 stopped 40 failed 0")
    out.append(f"K1N4 closed handles={closed}")
    if edit:
        edit(out)
    time, lines = 1.0, []
    for line in out:
        time += .1 if line.startswith("wait") else .00001
        if not line.startswith("wait"):
            lines.append(f"{time:.5f}:{line}" if re.match("[0-9a-f]{4}:", line) else line)
    return "\n".join(lines).encode()


def drop(text, which=0):
    def edit(lines):
        del lines[[i for i, l in enumerate(lines) if text in l][which]]
    return edit


def swap(old, new):
    def edit(lines):
        i = next(i for i, l in enumerate(lines) if old in l)
        lines[i] = lines[i].replace(old, new)
    return edit


def problems(end="kill", rc=0, **kw):
    if end == "reuse":
        kw.setdefault("shared", {1: 0})
    if end == "pair":
        kw.setdefault("again", (1,))
    return judge(end, rc, log(end, **kw))[0]


for name in ENDS:
    assert problems(name) == [], (name, problems(name))
assert problems(rc=1) == ["host"]
assert problems(edit=lambda l: l.append("K1N4 producer_stuck")) == ["host"]
assert problems(codes=[0] * 16) == ["producers"]
# R29. Each producer has to queue its own images: a total that fits is not enough.
assert problems(images=[12] * 14 + [11, 13]) == ["images"]
def silent(lines):    # a frame that is missing although every request was answered
    del lines[next(i for i, l in enumerate(lines) if l == "wait") - 1]
assert problems(images=[11] + [12] * 15, edit=silent) == ["images"]
assert problems("slow", images=[12, 99], edit=silent) == ["images"]
# One frame of the first producer may be missing, but only for a request that got no answer. The creation may still come.
late = ["0020:0150:trace:d3dkmt:d3dkmt_swapchain_create Created swapchain 0x7f/0x4000 global 0x8002",
        "0020:0150:trace:d3dkmt:d3dkmt_swapchain_destroy local 0x4000"]
def add_late(lines):
    lines[1:1] = late
assert problems(images=[11] + [12] * 15) == []
assert problems(images=[11] + [12] * 15, edit=add_late) == []
assert problems(edit=add_late) == ["lost"]
assert problems(images=[10] + [12] * 15) == ["images"]
assert problems(images=[12, 11] + [12] * 14) == ["images"]
assert problems("slow", images=[12, 99]) == []
assert problems("slow", images=[11, 99]) == []
assert problems("slow", images=[12, 98]) == ["images"]
# A release that only began, or that failed, gives nothing back.
def unlocked(lines):
    del lines[next(i for i, l in enumerate(lines) if "release_image" in l) + 1]
assert "images" in problems(edit=unlocked)
def unfinished(lines):
    del lines[next(i for i, l in enumerate(lines) if "release_image" in l) + 3]
assert "images" in problems(edit=unfinished)
assert "images" in problems(edit=drop("release_image", 5))
assert "mutex" in problems(edit=lambda l: l.append("0020:0150:warn:d3dkmt:d3dkmt_swapchain_release_image Failed to lock swapchain 0x40, status 0x80"))
def twice(lines):
    i = next(i for i, l in enumerate(lines) if "release_image" in l)
    lines[i+4:i+4] = lines[i:i+4]
assert "images" in problems(edit=twice)
assert "images" in problems(edit=swap("queue_present local 0x40 index 0", "queue_present local 0x40 index 1"))
# What the measurement found before the fixes.
leak = list(range(44, 44 + 6 * 16, 6))
assert problems(handles=leak, closed=leak[-1], edit=lambda l: [drop("swapchain_destroy local")(l) for _ in range(16)]) == ["handles", "swapchains"]
assert problems("foreign", handles=leak, closed=35) == ["handles"]
assert problems(closed=39) == ["handles"]
assert problems("reuse", shared={}) == ["setup"]
# On KDE the presenter was faster than the second producer, so the old images did not meet the new swapchain.
def shown(lines):
    i = next(i for i, l in enumerate(lines) if "swapchain_destroy local" in l)
    for slot in (1, 0):
        lines[i:i] = [f"0020:0150:trace:d3dkmt:{x}" for x in (f"d3dkmt_swapchain_release_image local 0x40 index {slot}",
                      "NtGdiDdDDIAcquireKeyedMutex2 params 0x1", "NtGdiDdDDIReleaseKeyedMutex2 params 0x1")]
assert problems("reuse", edit=shown) == ["missed"]
# A cancellation must not take a swapchain that the producer has or is about to open.
assert problems("late", edit=lambda l: l.append("0101:0201:warn:d3dkmt:d3dkmt_swapchain_open Failed to open swapchain, status 0xc000000d")) == ["lost"]
assert problems("late", edit=drop("release_image", 20)) == ["images"]
assert "mixed" in problems("reuse", edit=lambda l: l.append(l[2].replace("0100:", "0101:")))
for name in ("allowed", "denied"):
    assert "loss" in problems(name, edit=drop("K1N4 more"))
    assert "loss" in problems(name, edit=swap("more 105", "more 7900"))
    assert "loss" in problems(name, edit=drop("presenter_lost"))
# The presenter must really have been stopped, each time.
assert problems("slow", edit=swap("stopped 40 failed 0", "stopped 40 failed 1")) == ["stops"]
assert problems("slow", edit=swap("stopped 40", "stopped 0")) == ["stops"]
assert problems("slow", edit=drop("K1N4 stopped")) == ["stops"]
assert len(judge("kill", 0, b"")[0]) >= 4

# R32. The other thread lost its swapchain, or an image of it. Nothing was late: that tests nothing.
assert problems("pair", images=[12, 22]) == ["images"]
assert problems("pair", again=()) == ["lost"]
assert problems("pair", images=[12, 24]) == ["missed"]
def no_late(lines):    # all requests of the producers are answered in time, or dropped before the creation began
    lines[:] = [l for l in lines if "0x6000" not in l]
assert problems("late", edit=no_late) == ["missed"]
assert problems("late", images=[12] * 16) == ["missed"]
# R41. The run that Codex made: 16 created, 16 opened, 177 of 192 frames. So was a run of our own that we had called ok.
assert judge("late", 0, log("late", edit=no_late))[1] == {"created": 16, "opened": 16, "late": 0, "destroyed": 16, "queued": 177, "began": 177, "given": 177, "left": 0}
# Only the creation that starts the presenter was late.
assert problems("late", images=[11] + [12] * 15, edit=add_late) == ["missed"]
# The request was refused at once, it did not run into the limit.
def at_once(lines):
    lines[:] = [l for l in lines if l != "wait"]
for name in ("late", "busy", "pair"):
    assert problems(name, edit=at_once) == ["missed"], name
# What a producer says about its draws has to be true, for each of them.
for name in ENDS:
    for value in (0, 11, 13):
        for n in (0, -1):
            assert problems(name, edit=lambda l: l.__setitem__([i for i, x in enumerate(l) if x.startswith("K1N4 drew")][n], f"K1N4 drew {value}")) != [] or \
                value == (SAID.get(name) or ENDS[name][1] or [14 + 3] * 16)[n], (name, value, n)
assert problems("busy", images=[12, 20, 20, 20]) == ["missed"]
# R42. The swapchain that could not be opened stays, until the producer asks again or for good.
assert problems("open", idle=47) == ["handles"]
def not_cancelled(lines):
    i = next(i for i, l in enumerate(lines) if "destroy local 0x6000" in l)
    j = max(i for i, l in enumerate(lines) if "swapchain_create Created" in l)
    lines.insert(j + 1, lines.pop(i))
assert problems("open", edit=not_cancelled) == ["swapchains"]
assert problems("late", edit=not_cancelled) != []
assert "lost" in problems("open", edit=drop("Failed to open"))
# R43.
assert problems("destroy", idle=47) == ["handles"]
assert "setup" in problems("post", edit=drop("fault"))
# R33. The swapchain of a killed producer stays until something else happens in the host.
assert problems("idle", idle=45) == ["handles"]
assert problems("idle", edit=drop("K1N4 idle")) == ["handles"]
# R35. The producer that finds the presenter gone has to be the one that lost it, and only once.
assert "loss" in problems("allowed", edit=drop("host exited"))
assert "loss" in problems("kill", edit=swap("returning 0 index 0", "Remote swapchain host exited"))
assert problems(edit=lambda l: l.insert(-1, "K1N4 something new")) == ["log"]
assert problems(edit=lambda l: l.append("K1N4 drew 12")) != []
assert problems(edit=lambda l: l.insert(5, "0100:0200:trK1N4 0020:0150:trace:d3dkmt:d3dkmt_swapchain_destroy local 0x40")) == ["log"]


def broken(end, lines):
    """Take away or repeat each kind of line at a few places. Return the kinds for which the run still passes."""
    kinds = {}
    for i, line in enumerate(lines):
        if re.search(r"NtGdiDdDDI(Acquire|Release)KeyedMutex2|d3dkmt_swapchain_(create|create_remote|open|destroy|acquire_image|queue_present|release_image) |^K1N4", line):
            kinds.setdefault(re.sub(r"0x[0-9a-f]+|\d+", "#", line.split(":", 3)[-1]), []).append(i)
    passed = set()
    for kind, places in kinds.items():
        for i in random.sample(places, min(4, len(places))):
            for how, text in ("less", lines[:i] + lines[i + 1:]), ("more", lines[:i + 1] + lines[i:]):
                if not judge(end, 0, "\n".join(text).encode())[0]:
                    passed.add((how, kind))
    return passed


random.seed(35)
for name in ENDS:
    more = {"reuse": {"shared": {1: 0}}, "pair": {"again": (1,)}}.get(name, {})
    # A window that vanished may or may not refuse one more draw. What a finished producer said last only informs.
    # An acquire of a mutex may time out and be repeated, so a second one is nothing special.
    allowed = {("more", "trace:d#dkmt:NtGdiDdDDIAcquireKeyedMutex# params #")}
    if name == "vanish":
        # Without its line, the last image looks like one that was not shown any more.
        # That one more draw may also be a request.
        allowed.add(("more", "trace:d#dkmt:d#dkmt_swapchain_create_remote hwnd # size # local #"))
        allowed |= {("less", f"trace:d#dkmt:d#dkmt_swapchain_{call} local # index #") for call in ("acquire_image", "release_image")}
    found = broken(name, log(name, **more).decode().split("\n")) - allowed
    assert not found, (name, found)
