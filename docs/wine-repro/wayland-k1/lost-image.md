# An image that can't be given back (R169)

For [win32u-swapchain-lost-image](../../../patches/candidates/win32u-swapchain-lost-image/README.md). [cycles.c](cycles.c) starts a process that draws 12 frames into a window of the first one, which lives on. [fault.c](fault.c) refuses the mutex of the swapchain in the process of the window, as a server without memory does:

- `refuse`: once.
- `refuse3`: three times in a row, so none of the three images is left.
- `refuseall`: always from then on, also when the swapchain is destroyed.

    LD_PRELOAD=$PWD/fault.so WINEDEBUG=-all,+pid,trace+d3dkmt,warn+d3dkmt timeout 60 wine cycles.exe refuse3

2027-01-01, Weston 13 without a graphics card. Two processes come first that aren't disturbed, then the one that is:

| | step31 | with the patch, x86_64 and i686 |
| --- | --- | --- |
| refuse | all frames, one swapchain, 2 of 3 images used (x86_64) | the same (x86_64) |
| refuse3 | **6 of 12 frames, then the process that draws waits for ever.** Stopped after 15 s, exit code 21 (x86_64) | all frames, one new swapchain |
| refuseall | not run | all frames, two new swapchains |
| handles of the first process before and after | | the same |

What became of the images with refuse3 and the patch, by [images-report.py](../winewayland-inventor/images-report.py): 36 queued, 33 returned, 3 failed, 0 pending, 0 unknown.

## The swapchain ends, and nobody is told (R180)

A hypothesis of the [review of step34](../../compatibility/review-step34.md): the process of the window ends a swapchain, the lock is refused, and the process that draws waits. Three new cases of cycles.c, each also without fault.c as the control. 2027-01-01, Weston without a graphics card, x86_64:

| | What happens | step34 | with [win32u-swapchain-destroy-refused](../../../patches/candidates/win32u-swapchain-destroy-refused/README.md) |
| --- | --- | --- | --- |
| gone | three images are away and the producer waits. Its window is destroyed, and every lock is refused from then on | ends. The images are handled before the swapchain ends, and the first one that can't be returned wakes the producer | the same |
| overtaken | the same, a swapchain for another window comes first, one lock is refused | ends, for the same reason | the same |
| **back** | the window gets another size and the swapchain ends, its lock is refused. Then the window has its old size again, and the producer draws on | **it waits for ever** after three images | all frames, one new swapchain |
| back, without fault.c | | all frames | all frames |

So the case of the review can't be made in this way, but the fault is real. The first version of "gone" stopped the presenter in the middle of its work, where it may hold a lock of win32u, and the host stood still without any fault. Now it is stopped when it has nothing to do.

### The message is overwritten (R183)

From the [review of step35](../../compatibility/review-step35.md). "backfail" is "back", and the first frame after that can't be imported in the process that draws, so it gives the image back itself. 2027-01-02, Weston without a graphics card, x86_64, a test build where the import can be told to fail, as for [import-failed](../win32u-gl-import-failed/README.md):

| | step35 | with [version 2](../../../patches/candidates/win32u-swapchain-destroy-refused-v2/README.md) |
| --- | --- | --- |
| backfail, the lock is refused | **waits for ever** | all frames, one new swapchain, no handle left |
| backfail, without fault.c | all frames | all frames |

## A note on fault.c

The first run of "refuse" showed nothing: fault.c refused the creation of an image in place of the mutex, because both ends are armed in the same way. That is corrected in the file.
