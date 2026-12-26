# Remote swapchains nobody uses, v2

Status: frozen, replaced by [v3](../win32u-swapchain-orphans-v3/README.md): its
cancellation could free a swapchain in use. Not in patches/series. It replaced
[v1](../win32u-swapchain-orphans/README.md), which stays frozen, and applies
after [win32u-swapchain-host-exit-v5](../win32u-swapchain-host-exit-v5/README.md).

In plain words: the presenter keeps pictures for each program that draws. v1
threw them away when the window was gone. v2 also does so when the program is
gone or gave up, and it no longer mixes up mail for an old owner with a new one.

## What changed since v1

[cycles.c](../../../docs/wine-repro/wayland-k1/cycles.c), container, 2026-12-25,
x86_64. The last column was the same on i686.

| | Measured with v1 | v2 |
| --- | --- | --- |
| R27, `foreign`: the window belongs to the host, 16 producers are killed | 6 handles more for each, 41 to 131 | 43 each time, 36 at the end |
| R27, `late`: the presenter creates after the producer gave up | 2 of 18 swapchains stayed until the window was closed | none |
| R27, `vanish`: the window is destroyed while a live producer draws | nothing left, no hang | the same |
| R26, `reuse`: old messages, and a new swapchain with the same global handle | they gave back an image in use, then destroyed the new swapchain | ignored |

R26 needs the global handles to come round (1024 at first) while the messages
wait. The test arranges that, so it shows that the damage is real, not how often
it happens.

A live swapchain now costs the host one more handle, for the producer process.
If the host may not open that process, only the window counts, as in v1. That
case was not measured.
