# An image that failed doesn't take the last picture away

**Replaced on 2026-12-30 by [win32u-failed-present-v2](../win32u-failed-present-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, waits for review and for L4. Not in patches/series. In step12. Answers R97 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: a window with two Vulkan surfaces. If the image of the second one failed, the picture of the first one was gone too.

## The problem

win32u_vkQueuePresentKHR() told the driver "shown" before it looked at the result. The driver then hides the other surfaces of the window. **Measured with a failure put into the test build**, as Mesa gives none here. The order is the same in Wine 11.23, read, not run.

## The fix

The result is looked at first.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [present-failed](../../../docs/wine-repro/winewayland-present-race/README.md): step10 3 of 4, corrected 4 of 4, x86_64 and i686 |
| L4 | not run |

<!-- winum-test: l3-only: trial only. A failed present can't be asked for with a valid call -->

## Open

- The picture is gone already when a second surface is created, before any image. Seen, not corrected, not measured on Windows.
- With OpenGL the driver is told before eglSwapBuffers() has a result. Read, not run.
