# Remote swapchains nobody uses, v4

Status: candidate, waits for review. Not in patches/series. It replaces
[v3](../win32u-swapchain-orphans-v3/README.md), which stays frozen, and applies
after [win32u-swapchain-host-exit-v5](../win32u-swapchain-host-exit-v5/README.md). In the trial build
pr14-core-3, with [other context lines](../pr14-with-core/win32u-swapchain-orphans-v4-on-pr14.patch).

In plain words: a program that waited too long for its pictures says "never mind". In v3
that hit all pictures it had ordered for that window, also those that another part of the
program had just received. Now each order has a number. And when a program is
killed, its pictures are cleaned up at once, not only when something else happens.

## Measured, 2026-12-26

[cycles.c](../../../docs/wine-repro/wayland-k1/cycles.c), container without a GPU, on the tree of pull request 14:

| | v3 | v4 |
| --- | --- | --- |
| pair (R32): two threads draw to one window, only the first creation is late; x86_64 and i686 | the other thread could not open its swapchain and lost a frame | it keeps it, only the late frame is missing |
| idle (R33): producer killed, then one second without events; x86_64 | 43 handles instead of 36 | 36 |
| idle, i686 | 45 instead of 38 | 38 |
| the other eleven, x86_64 | ok, slow and locked not repeated | ok |
| kill, late, vanish; i686 | not repeated | ok |

One run each. The K1-N4 scenarios were not repeated.

## Limits

- In a 32-bit build of Wine the message has no room for the number, then it works like v3. The usual build has a 64-bit
  win32u for 32-bit programs too, that is the i686 row.
- The presenter waits for up to 63 producers. Those above that are cleaned up as in v3.
- Without the presenter thread nothing waits for the producers, as in v3.
- If a creation needs longer than 100 ms, the producer goes on without that frame, as in unpatched Wine.
- KDE with a real GPU: not run. The patch without pull request 14 was only applied and checked for syntax.
