"""Synthetic traces for cycles.py."""
from cycles import ENDS, judge


def log(end="kill", images=None, handles=None, closed=32, codes=None, edit=None, shared=None):
    """A clean run. edit(lines) may break it."""
    want_codes, want = ENDS[end]
    images = images or [n or 5 for n in want]
    codes = codes or want_codes
    alone = end in ("allowed", "denied")
    out = []
    h = "0020:0150:trace:d3dkmt:"
    for n, count in enumerate(images):
        p, local, there = f"{0x100+n:04x}:{0x200+n:04x}:trace:d3dkmt:", 0x40 * (n + 1), (shared or {}).get(n, n)
        out += [f"{h}d3dkmt_swapchain_create Created swapchain 0x7f/{local:#x} global {0x40 * there + 2:#x}",
                f"{p}d3dkmt_swapchain_open Opened global {0x40 * there + 2:#x} swapchain 0x55/0x40 size (1,1)"]
        for i in range(count):
            slot = i % 3
            out += [f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1", f"{p}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{p}NtGdiDdDDIReleaseKeyedMutex2 params 0x1", f"{p}d3dkmt_swapchain_acquire_image returning 0 index {slot}",
                    f"{p}d3dkmt_swapchain_queue_present local 0x40 index {slot}"]
            if end == "reuse" and n == 0 and i >= count - 2:
                continue
            out += [f"{h}d3dkmt_swapchain_release_image local {local:#x} index {slot}", f"{h}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{h}NtGdiDdDDISignalSynchronizationObjectFromCpu params 0x1", f"{h}NtGdiDdDDIReleaseKeyedMutex2 params 0x1"]
        if alone and n:
            out += ["K1N4 presenter_lost", "K1N4 more 105 ms"]
        out.append("K1N4 drew 12")
        if not (alone and n):
            out.append(f"{h}d3dkmt_swapchain_destroy local {local:#x}")
        out.append(f"K1N4 cycle code={codes[n]} handles={(handles or [44] + [38] * 15)[n]}")
    if end == "slow":
        out.append("K1N4 stopped 40 failed 0")
    out.append(f"K1N4 closed handles={closed}")
    if edit:
        edit(out)
    return "\n".join(out).encode()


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
    return judge(end, rc, log(end, **kw))[0]


for name in ENDS:
    assert problems(name) == [], (name, problems(name))
assert problems(rc=1) == ["host"]
assert problems(edit=lambda l: l.append("K1N4 producer_stuck")) == ["host"]
assert problems(codes=[0] * 16) == ["producers"]
# R29. Each producer has to queue its own images: a total that fits is not enough.
assert problems(images=[12] * 14 + [11, 13]) == ["images"]
assert problems(images=[11] + [12] * 15) == ["images"]
assert problems("slow", images=[12, 99]) == ["images"]
# One frame of the first producer may be missing, but only together with a creation that came too late.
late = ["0020:0150:trace:d3dkmt:d3dkmt_swapchain_create Created swapchain 0x7f/0x4000 global 0x8002",
        "0020:0150:trace:d3dkmt:d3dkmt_swapchain_destroy local 0x4000"]
def add_late(lines):
    lines[:0] = late
assert problems(images=[11] + [12] * 15, edit=add_late) == []
assert problems(images=[10] + [12] * 15, edit=add_late) == ["images"]
assert problems(images=[12, 11] + [12] * 14, edit=add_late) == ["images"]
assert problems("slow", images=[12, 99], edit=add_late) == []
assert problems("slow", images=[11, 99], edit=add_late) == ["images"]
assert problems("slow", images=[12, 98], edit=add_late) == ["images"]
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
assert "mixed" in problems("reuse", edit=lambda l: l.append(l[1].replace("0100:", "0101:")))
for name in ("allowed", "denied"):
    assert "loss" in problems(name, edit=drop("K1N4 more"))
    assert "loss" in problems(name, edit=swap("more 105", "more 7900"))
    assert "loss" in problems(name, edit=drop("presenter_lost"))
# The presenter must really have been stopped, each time.
assert problems("slow", edit=swap("stopped 40 failed 0", "stopped 40 failed 1")) == ["stops"]
assert problems("slow", edit=swap("stopped 40", "stopped 0")) == ["stops"]
assert problems("slow", edit=drop("K1N4 stopped")) == ["stops"]
assert len(judge("kill", 0, b"")[0]) >= 4
