"""Synthetic traces for cycles.py."""
import random
import re

from cycles import ENDS, SAID, WARM, judge


HOST = "0020:0150:trace:d3dkmt:"


def give_back(local, slot, who=HOST):
    return [f"{who}d3dkmt_swapchain_release_image local {local:#x} index {slot}", f"{who}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
            f"{who}NtGdiDdDDISignalSynchronizationObjectFromCpu params 0x1", f"{who}NtGdiDdDDIReleaseKeyedMutex2 params 0x1"]


def log(end="kill", images=None, handles=None, closed=32, codes=None, edit=None, shared=None, again=(), idle=38):
    """A clean run. edit(lines) may break it."""
    want_codes, draws, _ = ENDS[end]
    warm = WARM.get(end, 1)
    # the late ones lost frames, the last ones had no presenter
    images = images or {"late": [12] + [11] * 15, "vanish": [14] * 16, "busy": [12, 14, 14, 14], "allowed": [12, 15], "denied": [12, 15],
                        "pair": [12, 12, 23], "open": [12] * 3, "export": [12, 12, 6]}.get(end, draws)
    draws = draws or [n + 3 for n in images]    # two requests and one acquire are refused
    codes = codes or want_codes
    alone = end in ("allowed", "denied")
    out = []
    asked = {}

    def request(who, n):
        asked[n] = asked.get(n, 0) + 1
        return [f"{who}d3dkmt_swapchain_create_remote hwnd 0x1 size 0x2 local 0x3"]

    def host_works(n, what="create"):
        return f"0020:0150:trace:wgl:{what}_opengl_swapchain{'s' if what == 'cancel' else ''} toplevel 0x1 hwnd 0x2 request {asked[n] << 32 | 0x100 + n:#x}"

    def create(n, local, share):
        return [host_works(n), f"{HOST}d3dkmt_swapchain_create Created swapchain 0x7f/{local:#x} global {share:#x}"]

    late_images = []
    for n, count in enumerate(images):
        gone = alone and n
        tested = n >= warm
        lack = draws[n] - count - bool(gone) - (end == "vanish")
        p, local, there = f"{0x100+n:04x}:{0x200+n:04x}:trace:d3dkmt:", 0x40 * (n + 1), (shared or {}).get(n, n)
        q = p.replace(":02", ":03")
        if end in ("late", "busy", "pair", "open"):
            for i in range(lack):
                out += request(p, n)
                if end in ("late", "open") and n == warm and not i:
                    out += create(n, 0x6000, 0x6002)
                    if end == "open":
                        out += [f"K1N4 fault open {p[:9]}", f"{p[:9]}:warn:d3dkmt:d3dkmt_swapchain_open Failed to open swapchain, status 0xc0000017"]
                    out += [host_works(n, "cancel"), f"{HOST}d3dkmt_swapchain_destroy local 0x6000"]
                if end != "open":
                    out.append("wait")
        elif lack and not gone and end != "vanish":
            for _ in range(lack):
                out += request(p, n) + ["wait"]    # the first one, while the presenter starts
                if end == "export":
                    out += [host_works(n), f"K1N4 fault export 0020:0150 attempt={asked[n]} image={(asked[n] - 1) % 3 + 1}", "wait"]
        if end == "open" and tested:
            out.append(f"K1N4 idle handles={idle}")
        # the other thread asks while the first one still waits
        if n in again:
            out += request(q, n) + create(n, 0x7000, 0x7002) + [f"{q}d3dkmt_swapchain_open Opened global 0x7002 swapchain 0x55/0x80 size (1,1)"]
        out += request(p, n) + create(n, local, 0x40 * there + 2) + \
            [f"{p}d3dkmt_swapchain_open Opened global {0x40 * there + 2:#x} swapchain 0x55/0x40 size (1,1)"]
        # the frame of the one before was not shown when this swapchain came
        out += late_images
        late_images = []
        for i in range(count):
            slot = i % 3
            if end == "destroy" and tested and i == count - 1:
                # another size: the host frees the swapchain, then the producer finds out, and can't say that it gives it up
                slot = 0
                out += [f"{HOST}d3dkmt_swapchain_destroy local {local:#x}", f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1",
                        f"{p}d3dkmt_swapchain_destroy_remote local 0x40", f"K1N4 fault destroy {p[:9]}"]
                local += 0x1000
                host_local = local
                out += request(p, n) + create(n, local, local + 2) + [f"{p}d3dkmt_swapchain_open Opened global {local + 2:#x} swapchain 0x55/0x40 size (1,1)"]
            who, mine, host_local = (q, "0x80", 0x7000) if n in again and i < 12 else (p, "0x40", local)
            out += [f"{who}d3dkmt_swapchain_acquire_image local {mine} index 0x1", f"{who}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{who}NtGdiDdDDIReleaseKeyedMutex2 params 0x1", f"{who}d3dkmt_swapchain_acquire_image returning 0 index {slot}",
                    f"{who}d3dkmt_swapchain_queue_present local {mine} index {slot}"]
            if end == "reuse" and n == 0 and i >= count - 2 or alone and n and i >= count - 3 or end == "vanish" and i == count - 1:
                continue
            if end in ("post", "both") and tested and 3 <= i < 6:
                out.append(f"K1N4 fault post {p[:9]}")
                if end == "post":
                    out += give_back(0x40, slot, p)
                    continue
                # the image is lost, and with it this swapchain
                out += give_back(0x40, slot, p)[:2] + [f"K1N4 fault lock {p[:9]}", f"{p[:9]}:warn:d3dkmt:d3dkmt_swapchain_release_image Failed to lock swapchain 0x40, status 0xc0000017",
                        f"{p}d3dkmt_swapchain_destroy_remote local 0x40", f"{HOST}d3dkmt_swapchain_destroy local {local:#x}"]
                local += 0x1000
                out += request(p, n) + create(n, local, local + 2) + [f"{p}d3dkmt_swapchain_open Opened global {local + 2:#x} swapchain 0x55/0x40 size (1,1)"]
                continue
            if end in ("other", "change") and n == 2 and i == count - 1:
                late_images = give_back(host_local, slot) + [f"{HOST}d3dkmt_swapchain_destroy local {local:#x}"]
                if end == "change":
                    out.insert(-5, "K1N4 changed")
                continue
            out += give_back(host_local, slot)
        if alone and n:
            out += [f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1", f"{p}NtGdiDdDDIAcquireKeyedMutex2 params 0x1",
                    f"{p}NtGdiDdDDIReleaseKeyedMutex2 params 0x1", f"{p}wait_for_sync_cpu params 0x1",
                    f"{p}d3dkmt_swapchain_acquire_image Remote swapchain host exited"]
        if end == "vanish":
            out.append(f"{p}d3dkmt_swapchain_acquire_image local 0x40 index 0x1")
        if end == "vanish" or gone:
            for _ in range(lack):
                out += request(p, n)
        if alone and n:
            out += ["K1N4 presenter_lost", "K1N4 more 105 ms"]
        if end == "reuse" and not n:
            out.append("K1N4 more 105 ms")
        if n in again:
            out += [f"{HOST}d3dkmt_swapchain_destroy local 0x7000", "K1N4 threads drew 12 12"]
        if end == "waitfail" and tested:
            out += ["K1N4 fault waitfail 0020:0150", "K1N4 failed wait 0020:0150"]
        if end == "destroy" and tested:
            out.append(f"K1N4 idle handles={idle + 7}")
        out.append(f"K1N4 drew {SAID.get(end, draws)[n]}")
        if not (alone and n) and not late_images:
            out.append(f"{HOST}d3dkmt_swapchain_destroy local {local:#x}")
        out.append(f"K1N4 cycle code={codes[n]} handles={(handles or [44] + [38] * 15)[n]}")
    out += late_images
    if end in ("idle", "waitfail"):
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
        kw.setdefault("again", (2,))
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
    lines[:] = [l.replace("request 0x2000001", "request 0x1000001") for l in lines]
assert problems(images=[11] + [12] * 15, edit=silent) == ["images"]
assert problems("slow", images=[12, 99], edit=silent) == ["images"]
# One frame of the first producer may be missing, but only for a request that got no answer. The creation may still come.
late = ["0020:0150:trace:wgl:create_opengl_swapchain toplevel 0x1 hwnd 0x2 request 0x100000100",
        "0020:0150:trace:d3dkmt:d3dkmt_swapchain_create Created swapchain 0x7f/0x4000 global 0x8002",
        "0020:0150:trace:wgl:cancel_opengl_swapchains toplevel 0x1 hwnd 0x2 request 0x100000100",
        "0020:0150:trace:d3dkmt:d3dkmt_swapchain_destroy local 0x4000"]
def add_late(lines):
    lines[1:1] = late
assert problems(images=[11] + [12] * 15) == []
assert problems(images=[11] + [12] * 15, edit=add_late) == []
assert "lost" in problems(edit=add_late)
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
# The first swapchain stayed until its images were shown, after the second one was created. Or they were shown before that.
def stayed(lines, slots=(0, 1)):
    i = next(i for i, l in enumerate(lines) if "swapchain_destroy local 0x40" in l)
    gone = lines.pop(i)
    j = next(j for j, l in enumerate(lines) if "Created swapchain 0x7f/0x80 " in l) + 1
    lines[j:j] = give_back(0x40, slots[0]) + give_back(0x40, slots[1]) + [gone]
assert problems("reuse", shared={}, edit=stayed) == []
assert problems("reuse", shared={}, edit=lambda l: [stayed(l), l.remove(next(x for x in l if "release_image local 0x40 index 1" in x))]) != []
# On KDE the presenter was faster than the second producer, so the old images did not meet the new swapchain.
def shown(lines):
    i = next(i for i, l in enumerate(lines) if "swapchain_destroy local" in l)
    for slot in (1, 0):
        lines[i:i] = [f"0020:0150:trace:d3dkmt:{x}" for x in (f"d3dkmt_swapchain_release_image local 0x40 index {slot}",
                      "NtGdiDdDDIAcquireKeyedMutex2 params 0x1", "NtGdiDdDDIReleaseKeyedMutex2 params 0x1")]
# On a busy machine the first request already gave up, and its swapchain was made and destroyed. That changes nothing.
def late_start(lines):
    stayed(lines, (2, 0))
    first = f"toplevel 0x1 hwnd 0x2 request {1 << 32 | 0x100:#x}"
    lines[1:1] = [f"0020:0150:trace:wgl:create_opengl_swapchain {first}", f"{HOST}d3dkmt_swapchain_create Created swapchain 0x7f/0x6000 global 0x6002",
                  f"0020:0150:trace:wgl:cancel_opengl_swapchains {first}", f"{HOST}d3dkmt_swapchain_destroy local 0x6000"]
assert problems("reuse", shared={}, images=[13, 12], edit=late_start) == []
assert "swapchains" in problems("reuse", shared={}, images=[13, 12], edit=lambda l: [late_start(l), l.pop(4)])
assert problems("reuse", edit=shown) == ["missed"]
assert problems("reuse", shared={}, edit=shown) == ["missed"]
# A cancellation must not take a swapchain that the producer has or is about to open.
assert problems("late", edit=lambda l: l.append("0101:0201:warn:d3dkmt:d3dkmt_swapchain_open Failed to open swapchain, status 0xc000000d")) == ["lost"]
assert problems("late", edit=drop("release_image", 20)) == ["images"]
assert "mixed" in problems("reuse", edit=lambda l: l.append(l[3].replace("0100:", "0101:")))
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
assert problems("pair", images=[12, 12, 22]) == ["images", "lost"]
assert problems("pair", again=()) == ["lost"]
assert "missed" in problems("pair", images=[12, 12, 24])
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
# The old swapchain stays, because nobody said that it is not used any more.
def stays(lines):
    i = max(i for i, l in enumerate(lines[:next(i for i, l in enumerate(lines) if "K1N4 idle" in l)]) if "swapchain_destroy local" in l)
    lines.insert(-1, lines.pop(i))
assert "swapchains" in problems("destroy", edit=stays)
assert "faults" in problems("post", edit=drop("fault"))
# R33. The swapchain of a killed producer stays until something else happens in the host.
assert problems("idle", idle=45) == ["handles"]
assert problems("idle", edit=drop("K1N4 idle")) == ["handles"]
# R37. Two swapchains, but one thread drew everything. Or it was the other thread that lost its first frame.
def one_thread(lines):
    lines[:] = [l.replace("0102:0302:", "0102:0202:").replace("local 0x80", "local 0x80") if "swapchain_c" not in l and "_open" not in l else l for l in lines]
assert "lost" in problems("pair", edit=one_thread)
def other_lost(lines):
    i, j = [i for i, l in enumerate(lines) if "0102:" in l and "create_remote" in l][:2]
    lines[i], lines[j] = lines[j], lines[i]
assert "lost" in problems("pair", edit=other_lost)
assert problems("pair", edit=swap("threads drew 12 12", "threads drew 11 13")) == ["lost"]
assert problems("pair", edit=drop("threads drew")) == ["lost"]
# R38. The swapchain was still there in the quiet time, and went only later. The first run of the host is no measure.
def later(lines):
    i = max(i for i, l in enumerate(lines) if "swapchain_destroy local" in l)
    lines.insert(len(lines) - 1, lines.pop(i))
for name in ("idle", "waitfail"):
    assert problems(name, edit=later) == ["swapchains"], name
assert problems("open", edit=not_cancelled) == ["swapchains"]
assert problems("idle", idle=43) == ["handles"]
# R39. The presenter tries again and again without a pause.
assert problems("waitfail", edit=lambda l: l.insert(-2, "K1N4 fault waitstorm 0020:0150")) == ["storm"]
# R45. The image was lost, or it did not wait at the time of the other thing.
for name in ("other", "change"):
    def lose(lines):
        i = max(i for i, l in enumerate(lines) if "0102:" in l and "queue_present" in l)
        j = next(j for j in range(i, len(lines)) if "release_image local 0xc0" in lines[j])
        del lines[j:j + 4]
    assert problems(name, edit=lose) == ["images"], name
    def in_time(lines):
        i = max(i for i, l in enumerate(lines) if "0102:" in l and "queue_present" in l)
        j = next(j for j in range(i, len(lines)) if "release_image local 0xc0" in lines[j])
        moved = lines[j:j + 4]
        del lines[j:j + 4]
        lines[i + 1:i + 1] = moved
    assert problems(name, edit=in_time) == ["missed"], name
assert problems("change", edit=drop("changed")) == ["missed"]
# R46. The faults have to hit the images that did not come back, in the right thread.
def early(lines):
    marks = [l for l in lines if "fault post" in l]
    lines[:] = marks + [l for l in lines if "fault post" not in l]
assert "faults" in problems("post", edit=early)
def by_host(lines):    # as if the presenter had got them
    for i, l in enumerate(lines):
        if "fault post" in l:
            lines[i + 1:i + 5] = give_back(0xc0, int(lines[i + 1][-1]))
assert "images" in problems("post", edit=by_host)
assert "faults" in problems("post", edit=swap("fault post 0102:0202", "fault post 0102:0302"))
assert "faults" in problems("both", edit=drop("fault lock"))
# R49. The swapchain with the lost image stays in use.
assert problems("both", edit=drop("destroy local 0xc0")) != []
# R47. A second try for the mutex is fine after a timeout, and only then.
def again_after(wait, where):
    def edit(lines):
        i = next(i for i, l in enumerate(lines) if where in l) + 1
        lines[i:i + 1] = [lines[i]] + ["wait"] * wait + [lines[i]]
    return edit
for name, where in ("kill", "release_image"), ("post", "0102:0202:trace:d3dkmt:d3dkmt_swapchain_release_image"), ("kill", "acquire_image local"):
    assert problems(name, edit=again_after(1, where)) == [], (name, where)
    assert problems(name, edit=again_after(0, where)) == ["images"], (name, where)
# R48. The swapchain came and went before the request that it is supposed to belong to.
def too_early(lines):
    i = next(i for i, l in enumerate(lines) if "0101:" in l and "create_remote" in l)
    lines[i:i + 5] = lines[i + 1:i + 5] + lines[i:i + 1]
assert "lost" in problems("late", edit=too_early)
def not_asked(lines):    # nobody cancelled it
    del lines[next(i for i, l in enumerate(lines) if "cancel_opengl" in l)]
for name in ("late", "open"):
    assert problems(name, edit=not_asked) == ["swapchains"], name
# R53. The first thread uses the swapchain of the other one, or they exchanged them.
def same_chain(lines):
    lines[:] = [l.replace("local 0x80", "local 0x40") if "0102:0302:" in l else l for l in lines if "local 0x7000 index" not in l]
assert "images" in problems("pair", edit=same_chain)
def exchanged(lines):
    where = {"0102:0302:": ("local 0x80", "local 0x40"), "0102:0202:": ("local 0x40", "local 0x80")}
    host = {"local 0x7000 index": "local 0xc0 index", "local 0xc0 index": "local 0x7000 index"}
    for i, l in enumerate(lines):
        if l[:10] in where and "_open" not in l:
            lines[i] = l.replace(*where[l[:10]])
        for old, new in host.items():
            if old in l:
                lines[i] = l.replace(old, new)
                break
assert "images" in problems("pair", edit=exchanged)
# R54. All three images were lost in one swapchain, or it was used once more before it was given up.
def one_replacement(lines):
    first = next(i for i, l in enumerate(lines) if "0102:0202:" in l and "destroy_remote" in l)
    count = next(i for i in range(first, len(lines)) if "_open Opened" in lines[i]) - first + 1
    places = [i for i, l in enumerate(lines) if "0102:0202:" in l and "destroy_remote" in l]
    for i in reversed(places[:2]):
        del lines[i:i + count]
    lines[:] = [l.replace("destroy local 0x20c0", "destroy local 0xc0").replace("0x400000102", "0x200000102") for l in lines]
assert "images" in problems("both", edit=one_replacement)
def once_more(lines):
    i = next(i for i, l in enumerate(lines) if "0102:0202:" in l and "destroy_remote" in l)
    lines.insert(i, "0102:0202:trace:d3dkmt:d3dkmt_swapchain_acquire_image local 0x40 index 0x1")
assert "images" in problems("both", edit=once_more)
# R55. The quiet time came after the producer ended, or after it asked again.
def after_end(lines):
    mark = lines.pop(next(i for i, l in enumerate(lines) if "K1N4 idle" in l))
    lines.insert(-1, mark)
assert problems("open", edit=after_end) == ["missed"]
assert problems("destroy", edit=after_end) == ["swapchains"]    # it still has its own one before
def after_retry(lines):
    i = next(i for i, l in enumerate(lines) if "K1N4 idle" in l)
    lines.insert(i + 1, lines.pop(i))
assert problems("open", edit=after_retry) == ["missed"]
# R56. The cancellation came before the request, or for a request that was answered.
def cancel_first(lines):
    i = next(i for i, l in enumerate(lines) if "cancel_opengl" in l)
    j = next(j for j, l in enumerate(lines) if "0101:" in l and "create_remote" in l)
    lines.insert(j, lines.pop(i))
assert "lost" in problems("late", edit=cancel_first)
assert "lost" in problems("kill", edit=lambda l: l.insert(-1, "0020:0150:trace:wgl:cancel_opengl_swapchains toplevel 0x1 hwnd 0x2 request 0x100000101"))
# R57. Some other thread failed, or the presenter looks more often than it should, or never.
assert "faults" in problems("waitfail", edit=swap("fault waitfail 0020:0150", "fault waitfail 0101:0201"))
assert "faults" in problems("waitfail", edit=lambda l: l.__setitem__(slice(None), [x.replace("wait 0020:0150", "wait 0020:0024") for x in l]))
assert problems("waitfail", edit=lambda l: l.insert(-2, "K1N4 failed wait 0020:0150")) == []
assert problems("waitfail", edit=lambda l: l.__setitem__(slice(-2, -2), ["K1N4 failed wait 0020:0150"] * 9)) == ["storm"]
assert problems("waitfail", edit=lambda l: l.__setitem__(slice(None), [x for x in l if "failed wait" not in x])) == ["faults"]
# R58. The other window changed before the swapchain with the last frame existed.
def too_soon(lines):
    lines.remove("K1N4 changed")
    lines.insert([i for i, l in enumerate(lines) if "K1N4 cycle" in l][1] + 1, "K1N4 changed")
assert problems("change", edit=too_soon) == ["missed"]
# R59. A log that ends anywhere must be refused, and not stop the judge.
for name in ENDS:
    whole = log(name, **({"shared": {1: 0}} if name == "reuse" else {"again": (2,)} if name == "pair" else {}))
    for part in [b""] + [b"\n".join(whole.split(b"\n")[:n]) for n in (1, 5, 20, 100)]:
        assert judge(name, 1, part)[0] and judge(name, 0, part)[0], name
# R61 to R67. The new swapchain was destroyed instead of the old one, or it did not show its frame yet.
def other_survives(lines):
    old, new = (next(i for i, l in enumerate(lines) if f"swapchain_destroy local {x}" in l) for x in ("0xc0", "0x10c0"))
    lines.insert(next(i for i, l in enumerate(lines) if "K1N4 idle" in l), lines.pop(new))
    lines.insert(next(i for i, l in enumerate(lines) if "K1N4 idle" in l) + 1, lines.pop(old))
assert problems("destroy", edit=other_survives) == ["swapchains"]
def too_early(lines):
    mark = lines.pop(next(i for i, l in enumerate(lines) if "K1N4 idle" in l))
    lines.insert(max(i for i, l in enumerate(lines) if "Opened" in l) + 1, mark)
assert problems("destroy", edit=too_early) == ["swapchains"]
def not_shown(lines):
    i = next(i for i, l in enumerate(lines) if "K1N4 idle" in l)
    lines.insert(max(j for j, l in enumerate(lines[:i]) if "queue_present" in l) + 1, lines.pop(i))
assert problems("destroy", edit=not_shown) == ["swapchains"]
# It was cancelled, and the producer opened it all the same.
def cancelled_and_opened(lines):
    i = next(i for i, l in enumerate(lines) if "Created swapchain" in l)
    request = next(l for l in reversed(lines[:i]) if "create_opengl_swapchain" in l)
    lines.insert(i + 1, request.replace("create_opengl_swapchain", "cancel_opengl_swapchains"))
for name in ("kill", "quit", "late"):
    assert "lost" in problems(name, edit=cancelled_and_opened), name
# The images were made by another thread, one failure is missing, or something stays.
assert "faults" in problems("export", edit=swap("fault export 0020:0150", "fault export 0102:0202"))
assert "faults" in problems("export", edit=drop("fault export"))
assert problems("export", handles=[44, 38, 41], closed=41) == ["handles"]
# R73. The failures have to be in the cycle that is tested, one for each of its first six requests, and each time the next image.
def faults_first(lines):
    """As the eleventh review did it: all six before the first cycle ends."""
    faults = [l for l in lines if "fault export" in l]
    lines[:] = [l for l in lines if "fault export" not in l]
    i = next(i for i, l in enumerate(lines) if l.startswith("K1N4 cycle"))
    lines[i:i] = faults
def faults_together(lines):
    """In the right cycle, but all for the first request."""
    faults = [l for l in lines if "fault export" in l]
    i = next(i for i, l in enumerate(lines) if "fault export" in l)
    lines[:] = [l for l in lines if "fault export" not in l]
    lines[i:i] = faults
def faults_after(lines):
    """The host had not begun with the request."""
    i = next(i for i, l in enumerate(lines) if "fault export" in l)
    lines[i - 1], lines[i] = lines[i], lines[i - 1]
for edit in faults_first, faults_together, faults_after, swap("image=2", "image=1"), swap("attempt=4", "attempt=3"), \
        swap(" attempt=1 image=1", ""):
    assert "faults" in problems("export", edit=edit), edit
for name in ("open", "post", "destroy", "both"):
    def one_first(lines, name=name):
        faults = [l for l in lines if "K1N4 fault" in l]
        lines[:] = [l for l in lines if "K1N4 fault" not in l]
        i = next(i for i, l in enumerate(lines) if l.startswith("K1N4 cycle"))
        lines[i:i] = faults
    assert "faults" in problems(name, edit=one_first), name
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
        if re.search(r"NtGdiDdDDI(Acquire|Release)KeyedMutex2|d3dkmt_swapchain_(create|create_remote|open|destroy|destroy_remote|acquire_image|queue_present|release_image) |^K1N4", line):
            kinds.setdefault(re.sub(r"0x[0-9a-f]+|\d+", "#", line if line.startswith("K1N4") else line.split(":", 3)[-1]), []).append(i)
    passed = set()
    for kind, places in kinds.items():
        for i in random.sample(places, min(4, len(places))):
            for how, text in ("less", lines[:i] + lines[i + 1:]), ("more", lines[:i + 1] + lines[i:]):
                if not judge(end, 0, "\n".join(text).encode())[0]:
                    passed.add((how, kind))
    return passed


random.seed(35)
for name in ENDS:
    more = {"reuse": {"shared": {1: 0}}, "pair": {"again": (2,)}}.get(name, {})
    # A window that vanished may or may not refuse one more draw. What a finished producer said last only informs.
    allowed = set()
    if name == "vanish":
        # Without its line, the last image looks like one that was not shown any more.
        # That one more draw may also be a request.
        allowed.add(("more", "trace:d#dkmt:d#dkmt_swapchain_create_remote hwnd # size # local #"))
        allowed |= {("less", f"trace:d#dkmt:d#dkmt_swapchain_{call} local # index #") for call in ("acquire_image", "release_image")}
    if name == "both":
        # The line of fault.c counts, the warning of Wine about it only informs.
        allowed |= {(how, "warn:d#dkmt:d#dkmt_swapchain_release_image Failed to lock swapchain #, status #") for how in ("less", "more")}
    if name == "waitfail":
        # One more is as good.
        allowed.add(("more", "K#N# failed wait #:#"))
    found = broken(name, log(name, **more).decode().split("\n")) - allowed
    assert not found, (name, found)
