# An image that could not be queued to the presenter

Status: candidate, waits for review. Not in patches/series and in no build yet. Goes on top of
[win32u-swapchain-orphans-v5](../win32u-swapchain-orphans-v5/README.md).

In plain words: a program has three sheets of paper for its pictures. It hands one over with a
message and gets it back later. If the message can't be sent, that sheet is lost, and after three
lost ones the program waits forever. Now it takes the sheet back itself and leaves out that picture.

## Measured, 2026-12-26

cycles.c with [fault.c](../../../docs/wine-repro/wayland-k1/fault.c), container without a GPU, x86_64 and i686:

| | orphans-v4 | with orphans-v5 and this patch |
| --- | --- | --- |
| post: three messages in a row fail, the presenter lives | the producer hangs, stopped after 15 s | it goes on, every image comes back |
| allowed, denied: the thread of the presenter is gone | ok | ok |

A first version gave the image back in any case. Then `allowed` and `denied` failed: the producer never ran out of images
and drew for a presenter that was gone. Hence the look at the presenter.

## Limits

- The failure is made by the test. With a living target, Wine posts fail only when wineserver has no memory (source). No hang of a
  program is attributed to this.
- **The destruction (WM_WINE_SWAPCHAIN_DESTROY) has the same weakness and is not fixed.** Measured with `destroy`: the swapchain stays with 7 handles until the
  producer ends, then orphans-v4 and later clean it up. A second message would most likely fail for the same reason.
- KDE with a real GPU: not run.
