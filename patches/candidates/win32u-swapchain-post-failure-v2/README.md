# An image that could not be queued to the presenter, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-4. It replaces
[v1](../win32u-swapchain-post-failure/README.md), which stays as it was reviewed. Goes on top of
[win32u-swapchain-orphans-v6](../win32u-swapchain-orphans-v6/README.md).

In plain words: if the program can't hand over a picture, it takes the sheet back. If even that fails, it now
throws the whole pad away and asks for a new one, instead of waiting forever for a sheet that is lost.

## Measured, 2026-12-26

cycles.c with [fault.c](../../../docs/wine-repro/wayland-k1/fault.c), container without a GPU:

| | v1 | v2 |
| --- | --- | --- |
| both (R49): three times a frame can't be posted and the image can't be taken back, the presenter lives | the producer hangs, stopped after 15 s (x86_64) | three new swapchains, all 12 frames drawn, nothing left (x86_64, i686) |
| post: only the message fails | ok | ok |
| allowed, denied: the presenter is gone | ok | ok |

## Limits

- **A destruction that can't be posted is still open**, as with v1 (cycles.c, destroy: 7 more handles until the producer ends).
- From the source, not measured: d3dkmt_swapchain_release_image() ignores what the signal and the unlock return. If the signal of the last
  image failed, a producer that waits for it would go on waiting, because it only looks at the images again after a signal. If the unlock failed,
  the mutex would stay locked. Both need a bad handle or a server without memory. No patch before a measurement.
- All failures are made by the test. No program was seen with them.

<!-- winum-test: l3-only: messages between Wine processes, no Windows counterpart -->
