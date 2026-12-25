"""Synthetic logs for cycles.py."""
from cycles import judge

def log(producers=16, code=71, images=12, created=None, destroyed=None, handles=None, closed=32, extra=()):
    lines = ["d3dkmt_swapchain_create Created"] * (producers if created is None else created)
    lines += ["d3dkmt_swapchain_open Opened"] * producers
    lines += ["d3dkmt_swapchain_destroy local"] * (producers if destroyed is None else destroyed)
    for what in ("acquire_image returning 0 index 1", "queue_present local", "release_image local"):
        lines += ["d3dkmt_swapchain_" + what] * images * producers
    lines += ["K1N4 drew 12"] * producers
    lines += [f"K1N4 cycle code={code} handles={h}" for h in handles or [44] + [38] * (producers - 1)]
    return "\n".join(lines + [f"K1N4 closed handles={closed}", *extra]).encode()

assert judge("kill", 0, log())[0] == []
assert judge("quit", 0, log(code=0))[0] == []
assert judge("slow", 0, log(2, 0))[0] == []
assert judge("kill", 1, log())[0] == ["host"]
assert judge("kill", 0, log(extra=["K1N4 producer_stuck"]))[0] == ["host"]
assert judge("kill", 0, log(code=0))[0] == ["producers"]
assert judge("kill", 0, log(created=17))[0] == ["swapchains"]
assert judge("kill", 0, log(extra=["d3dkmt_swapchain_release_image local"]))[0] == ["images"]
# What the measurement found before the fix: six handles and one swapchain per killed producer.
leak = list(range(44, 44 + 6 * 16, 6))
assert judge("kill", 0, log(handles=leak, closed=leak[-1], destroyed=0))[0] == ["swapchains", "handles"]
assert judge("kill", 0, log(closed=39))[0] == ["handles"]
assert judge("kill", 0, b"")[0] == ["host", "producers", "setup", "handles"]
