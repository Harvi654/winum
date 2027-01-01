# A program ends when the mode of the screen changes while it draws, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) in place of [version 1](../win32u-scaled-surface-target/README.md), which stays as it is in step29 and step30. Not in patches/series. The problem is described with version 1.

In plain words: a window is drawn into a picture of its own size, and that is copied into a second one with the size of the screen. Version 1 made sure that nobody copies while the second picture is replaced. But a thread could still have asked for the second picture just before, and go on using it after it was thrown away.

## What was wrong with version 1

R158 of the [review of step30](../../../docs/compatibility/review-step30.md). get_driver_window_surface() read the scale and the target without the lock. create_window_surface() took a reference after that, and apply_window_pos() gave the target to the driver without any.

Two threads can be there at the same time: UpdateLayeredWindow() replaces the surface in the thread that calls it, and a change of the mode in the thread of the window.

**Reproduced** with [layered-target](../../../docs/wine-repro/win32u-scaled-surface/README.md#layered-target) and a pause of 4 ms at the two places: access violation in 2 of 2 runs, KWin and Weston. Without the pause step30 came to its end in 2 of 2. Wine 11.23 without any of our patches ended early without a pause. So it is a fault of Wine that is hard to meet.

## The fix

get_driver_window_surface() takes the lock of the scaled surface, and gives the target with a reference. Both callers release it, apply_window_pos() after the driver has used it. The lock isn't held while the driver is called.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning. The full build, both architectures: step31, run 53175614511 |
| L1 | nothing to measure, the surfaces are inside Wine |
| L2 | here, KWin 5.27, x86_64, against step30: user32 msg the same 59 failures at the same lines; win 15 and 18, the three lines 11516 to 11524 come and go in both; win32u d3dkmt 0 failures |
| L3 | layered-target with the same pauses: 2 of 2 right (KWin, Weston). Without them, in the whole of step31: KWin i686, Weston x86_64 right. mode-flush right in KWin |
| L4 | [step31](../../../docs/compatibility/review-step30.md#l4-of-step31), 2027-01-01, the maintainer: Inventor 2027 with DirectX 12 and 11 and AutoCAD 2027 all right. The fault itself was never seen in a program |

<!-- winum-test: l3-only: a race inside Wine between two threads and a surface that Windows doesn't have, the tests are layered-target and mode-flush -->

## Open

[A layered window is cut off](../../../docs/wine-repro/win32u-layered-format/README.md#open) after a change of the mode, until it is drawn or sized again.
