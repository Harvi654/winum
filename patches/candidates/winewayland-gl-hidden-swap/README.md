# SwapBuffers in a window that isn't shown

Status: candidate, reviewed on 2026-12-28 (R88: [nothing is lost with Mesa](../../../docs/compatibility/review-step5.md)). Not in patches/series. After
[winewayland-client-surface-order](../winewayland-client-surface-order/README.md), but doesn't need it.

In step6 and builds before it, as a part of the whole. That was right in AutoCAD and Inventor on KDE with step5 (2026-12-28). That says that nothing got worse, not that this patch was tested by itself.

In plain words: a program draws a frame and waits until the monitor has shown it. If its window is covered, nobody ever says so, and it waited forever. If it was the thread that also handles the mouse, the whole program stood still.

## Cause

With a swap interval (1 is the default) eglSwapBuffers() waits for the frame callback of the frame before. A compositor sends none for a surface that isn't shown. A hidden window has no subsurface. Since B02 of pull request 14 a window that is covered as a whole has none either,
so there it is a **regression of the pr14 builds**; for windows that are hidden the source says the same for the release, not run.

Our earlier [win32u-remote-gl-hidden-swap](../win32u-remote-gl-hidden-swap/README.md) corrects the same wait for windows of another process.

## The fix

The driver waits by itself: up to 100 ms, and 17 ms for each frame as long as nothing is shown. A callback that comes ends that at once.

## Measured, 2026-12-27, container

[order-race](../../../docs/wine-repro/winewayland-child-order/README.md) `still`: four threads draw into four windows, two of them covered by a panel. Nothing else happens.

| | covered | visible |
| --- | --- | --- |
| before, x86_64 | **1 frame, then never again** | about 59 per second |
| with this, x86_64 | 54 per second | 58 |
| with this, i686 | 53, 54 | 58 |

`storm`: before, two of four threads stood at one frame until the end. With this all go on, 46 to 51 per second, x86_64 and i686. In two of three runs one thread had more, 229 and 285: **not explained**, it isn't held back somewhere while windows get other parents.

## Open

- cycles.c, 22 ends, both architectures: all right with both patches. 15 runs on x86_64 had to be repeated, the disk of the machine was full and they hadn't started.
- **Vulkan has the same wait** in the library of the graphics driver (FIFO). Not changed and not measured. DXVK and vkd3d-proton present from threads of their own.
- That a minimized window goes on drawing on KDE. By design it should.
- What Windows does: SwapBuffers comes back. How fast in a covered window isn't measured.
- Smoothness with a real graphics card: the wait is now ours, so a comparison with the old build is needed.
