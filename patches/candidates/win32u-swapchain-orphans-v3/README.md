# Remote swapchains nobody uses, v3

Status: candidate, waits for review. Not in patches/series. It replaces
[v2](../win32u-swapchain-orphans-v2/README.md), which stays frozen, and applies
after [win32u-swapchain-host-exit-v5](../win32u-swapchain-host-exit-v5/README.md).

In plain words: a program that waited too long for its pictures says "never
mind". v2 sent that by slow mail, so the next request overtook it, and "never
mind" then hit the new pictures. v3 sends both the same way, in order.

## What changed since v2

| | v2 | v3 |
| --- | --- | --- |
| cycles.c, late, KDE x86_64 (one run) | 2 images of new swapchains lost | nothing lost, but no creation was late |
| the same, i686 (one run) | nothing lost | nothing lost, one creation was late |
| cycles.c, late, container | the producer could not open its new swapchain, in both runs that were looked at | 8 runs, both architectures: each producer kept its first one, no stray left |

The old judge let the container runs pass, as it took the lost swapchains for
late ones. It now reports `lost` for them.

Everything else is as in v2: the serial number (R26) and the process of the
producer (R27).

## Limits

- The cancellation names the window and the process. If a second swapchain of
  the same window has an image that the presenter did not look at yet, that
  image can be lost. Not seen.
- If the presenter needs longer than 100 ms for a creation, the producer goes on
  without that frame, as in unpatched Wine.
