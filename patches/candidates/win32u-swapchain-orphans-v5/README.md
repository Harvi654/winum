# Remote swapchains nobody uses, v5

Status: candidate, waits for review. Not in patches/series and in no build yet. It replaces
[v4](../win32u-swapchain-orphans-v4/README.md), which stays frozen and is in pr14-core-3, and applies
after [win32u-swapchain-host-exit-v5](../win32u-swapchain-host-exit-v5/README.md). For pull request 14 there are
[other context lines](../pr14-with-core/win32u-swapchain-orphans-v5-on-pr14.patch).

In plain words: the other program made the pictures in time, but ours could not open
the parcel. Nobody told the other one, so it kept the pictures. Now ours says "never mind" here too. And v4 could throw the very last picture of a program away; that is repaired.

## Measured, 2026-12-26

cycles.c with [fault.c](../../../docs/wine-repro/wayland-k1/fault.c), which makes one open fail after a creation that succeeded.
Container without a GPU, on the tree of pull request 14, together with
[win32u-swapchain-post-failure](../win32u-swapchain-post-failure/README.md):

| open (R42) | v4 | v5 |
| --- | --- | --- |
| x86_64, one second later, the producer lives | 45 handles | not more than 38 |
| i686 | 47 | not more than 40 |
| the next creation | works, the first swapchain still stays until the producer ends | works, the first one is gone before |

| last: the presenter stands still while a producer draws its last frame and ends in the usual way | v3 | v4 | v5 |
| --- | --- | --- | --- |
| x86_64 and i686 | the last image is shown | it is lost | it is shown |

So v4 had a defect that v3 did not have. A run of `slow` found it, `last` makes it happen each time. pr14-core-3 has it. In Inventor it can only
hit the last picture of a browser process that ends.

All ends of cycles.c, x86_64 and i686, one run each: ok, except `destroy`, which is open ([why](../win32u-swapchain-post-failure/README.md)).
The first run of `late` on i686 had no late creation and tested nothing, three more had one each and are ok.

## Limits

- A new creation still frees the swapchains of ended producers at once, as in v3. With two producers in different windows, the last image of one can be lost that way (source only).
- Those of v4. An open that fails after a successful creation was only made by the test, no program was seen with it.
- KDE with a real GPU: not run. The patch without pull request 14 was only applied; its d3dkmt.c is then the same file as the tested one.
