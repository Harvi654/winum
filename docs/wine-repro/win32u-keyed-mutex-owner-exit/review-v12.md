# Answers to the eleventh review

Codex reviewed de5fcf1 (R68 to R78). The maintainer gave the go-ahead for [the consolidation](../../compatibility/consolidation.md) with pr14-core-7 as its base. Nothing is approved for patches/series. The reviewed patches stay as they
are; what follows is in new versions, in the build pr14-core-8 (run 52143726632).

"Measured" is the container if nothing else is said: Weston, no graphics card, x86_64 and i686.

| Finding | Kind | Now |
| --- | --- | --- |
| R68, list of foreign drawables read without its lock | **confirmed**: 4 data races under ThreadSanitizer, no wrong result seen | [v3](../../../patches/candidates/win32u-gl-foreign-window-v3/README.md): 0 |
| R69, the shape for the mouse loses holes | **confirmed, measured**: a hole of 201 points closed, wrong up to 64 points from an edge | [v2](../../../patches/candidates/winewayland-window-shape-input-v2/README.md): 1 point there, no wrong point in 6000 random shapes. There has to be a limit, below |
| R70, no memory for the shape | **confirmed, measured**: the window takes the mouse everywhere | v2 keeps the old shape and tries again with the next flush |
| R71, life of the region | right from the source. **No failing case found**: 7 changes in the life of a window pass with v1 too | v2 checks it at every commit of contents, for GDI, OpenGL, Vulkan and the empty buffer |
| R72, scale with a fraction | **limit of the protocol**: whole units, so 1 to 2 pixels at an edge at 1.25 to 2 | documented, a thin part keeps one unit |
| R73, the judge accepts failures at the wrong place | **confirmed**: it accepted a run whose six failures all came before the cycle under test | attempt and image are recorded and judged, negative tests. **Repeated: 22 ends, both architectures, 44 of 44** |
| R74, what the shape test does not ask | right | [hit-paths.c](../winewayland-window-shape-input/README.md#hit-pathsc), 29 cases. Windows next |
| R75, under-cursor.sh | right | the next window in the order is recorded, one process is chosen. The page no longer says that this very case happened in Inventor |
| R76, timeline.c | right, one part not changed | numbers for each line, all pointers. `syscall()` with six arguments stays: glibc's own does the same |
| R77, timeline-report.py | right | "inconclusive" when lines are missing, "given to a surface" instead of "shown" |
| R78, busy-report.py | right, **measured**: it missed a thread that computed for 1.5 s | new threads all the time, ended ones kept, `--pid` |

## R73: what the old answers are worth

The runs of 2026-12-26 did not record attempt and image, so they can't be judged again. They were made in the same way as the repeated ones, which are right, but only the repeated ones count from now on. The first new rule was too strict: it wanted all three
images to be shown afterwards. Only the first one ever is, because the presenter gives it back before the next frame. So the rule is that the swapchain of the seventh request is the one that is used.

Two corrections of what was written:

- "12 frames drawn" in [failed-create](../../../patches/candidates/win32u-d3dkmt-failed-create/README.md) are 12 swaps, 6 of them the failures.
- R63: a trace shows which swapchain was made and that its frames were handed over and given back. It does not show that they were seen on a monitor.

`last` on x86_64 and `late` on i686 failed once each while other tests ran on the same machine, and passed alone. Both are about a time limit of 100 ms.

## R69: why a limit

Time until the compositor has answered, for a region of N parts: 1024 1.8 ms, 2048 4.3, 4096 20.8, 8192 52.6. With 16384 the connection breaks, which ends the program. v1 and v2 have the same limit of 2048. v1 fell back to one part for each line at once, v2 fills gaps, the smallest first, until it fits.

## R71: what was looked at

region-log.py reads from the protocol which region a surface has at each commit with an image. A window that was hidden, shown, and given another owner had three surfaces, each with the right region at its first image. The same place in v1 was only reached
through the flush, which also works in all cases that were tried. So v2 is a safer order, not a fix of something seen.

## Beside the review

- **Dialogs behind their owner, measured without a CAD program:** 100% visible before, 6% and 0% after a click on the owner, while Wine says "above" ([dialog-owner](../winewayland-dialog-owner/README.md)). Step 5.
- **AutoCAD, first step:** the six patches that stand alone were [read and measured](../../compatibility/review-autocad-step1.md).
- **[Who owns which picture](../../compatibility/surface-ownership.md)**: asked for before step 3. Two things came up while it was written:
  - **measured then, a defect of every pr14 build:** overlapping GPU areas are not in the order of the windows, whichever drew last goes below ([child-order](../winewayland-child-order/README.md)). The released winum-11.23-2 has them right.
    So the reference for Inventor is worse there than the release. v3 on the other hand doesn't hide what is covered. Step 3 needs both, and [has them now](../../../patches/candidates/winewayland-client-surface-order/README.md), in pr14-core-9 and step3;
  - the host gives an image back when its swap returns. Whether the graphics card has read it by then depends on the driver. From the source, a question for NVIDIA, not tested.

## Other runs with pr14-core-8

cycles.c 22 ends, also with step1, x86_64 and i686, all fine. foreign.c 9 cases, 4 of 4 each. resize.c `race` 0 of 497 bad. owners.c `chain` and `hidden` as before. `resize.exe local` still loses frames.

**Not run:** Inventor and AutoCAD, KWin, a real graphics card, Chromium with v3, the cost of the shape in v2 with the old measuring program.

## Not changed

DESTROY that can't be posted while window and process live. A failure of the lock or the fence of a swapchain, and no memory. Vulkan R04 and R23. The context after a failed export is not asked for directly. process_mouse_message() waits for the results from Windows.

## For the next review

1. The two new versions, as differences to those that were read: [win32u-gl-foreign-window-v3](../../../patches/candidates/win32u-gl-foreign-window-v3/README.md), [winewayland-window-shape-input-v2](../../../patches/candidates/winewayland-window-shape-input-v2/README.md).
2. The judge: is there still a run that it accepts and should not?
3. The remarks on A16, A21 and A22, which Codex wrote.
4. The section "What the one solution has to decide" of the page about the pictures. Order and locks are written since then, the clip and the surface without a picture are not.
5. [winewayland-client-surface-order](../../../patches/candidates/winewayland-client-surface-order/README.md): the order of the locks, windows of another process, and whether anything of A01 is missing.
6. [winewayland-gl-hidden-swap](../../../patches/candidates/winewayland-gl-hidden-swap/README.md): the limits of 100 and 17 ms, and whether the wait can lose frames that are shown. 285 frames per second in one thread while everything changes are not explained.
7. Vulkan with FIFO in a covered window: the same question, not touched.
