# Review of step30

[Guide](README.md) · [Review of step26](review-step26.md) · [What was asked](review-request-step30.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step30, 2027-01-01. Its decision: **step30 becomes the main reference for tests** and isn't changed, step26 stays as the frozen build for comparison, and new corrections go into **step31**. Nothing is approved for patches/series.

"Measured" means that the fault was seen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R158** | the target of a scaled surface is taken without a lock and used without a reference | **Measured** with two threads and a pause at the two places: 2 of 2 runs ended with an access violation. With the correction and the same pauses 2 of 2 are right. Wine 11.23 has the fault too | corrected, [win32u-scaled-surface-target-v2](../../patches/candidates/win32u-scaled-surface-target-v2/README.md) |
| **R159** | two refused messages in a row lose the change of another thread | **Measured,** 6 of 6 wrong. The page claimed too much and is corrected. No change of the code: the server refuses only without memory, and the next change of the window makes up for it | documented as a limit, [win32u-one-state-update-v2](../../patches/candidates/win32u-one-state-update-v2/README.md) |
| **R160** | the repetition has no limit | **Measured, no hang:** 3 s of refusals with three threads, the longest call 0.88 s, without refusals 0.06 s. The change after it arrives. That is the result of this experiment, **no guarantee of a maximum** | closed, no change |
| **R161** | down, down, up after two refused releases | **Measured in the model:** 644 of 20 000 orders, each after a refused release, none without. Intended: without the second "down" two clicks become a drag. Wine 11.23 sends the same (source). The model counts it now, and a second "down" without that reason is a fault | documented, [winewayland-lost-release-v7](../../patches/candidates/winewayland-lost-release-v7/README.md) |
| **R162** | a mutex that was refused once is never asked for again | **Measured in the model,** 3 623 of 20 000 orders wrong, now 0 | corrected, the same patch. What is left is an [accepted deviation](#accepted-by-the-maintainer) |
| **R163** | an image that can't be imported is presented | **Measured:** the window became black if it fails in the process that draws. If it fails in the process of the window, the last picture stayed here by chance. Both sides look at the result now, drop the frame and give the image back | corrected, [win32u-swapchain-import-failed](../../patches/candidates/win32u-swapchain-import-failed/README.md). Not with a real graphics card |
| **R164** | results that nobody looks at: signal, release, the message that ends a swapchain | see [below](#r164-which-of-them-can-fail) | closed for the message, which is measured. The other two are source |
| **R165** | the conversion between two formats | **Measured** with a real RGB565 surface under X11 and back: the picture is right, 5 of 5, where Wine 11.23 loses it. If there is no device context it is lost with an ERR, as in Wine 11.23 | no change, [layered-format](../wine-repro/win32u-layered-format/README.md). It showed [a new fault](../wine-repro/win32u-layered-format/README.md#cut-off-after-the-change) |
| **R166** | win32u is called with the lock of the driver held | **Measured the other way round:** in four programs nobody who held the lock of the displays took one of the windows, of the surfaces or of the driver. So there is an order, and no circle was found | closed as far as tests can say it, [lock-audit](../../patches/debug/winewayland-lock-audit/README.md#version-2-both-directions) |
| **R167** | the test of the toolbar doesn't look at the results of its steps | Done. 0 failures in Wine, and on Windows 10 and 11 | [comctl32-toolbar-wrap-width-v2](../../patches/candidates/comctl32-toolbar-wrap-width-v2/README.md) |
| **R168** | a header says that a patch is never for a build that is used | **Agreed, it was wrong.** The same code with a right header and the reason for this version | [win32u-swapchain-orphans-v6-on-pr14](../../patches/candidates/win32u-swapchain-orphans-v6-on-pr14/README.md) |

## R164, which of them can fail

- **The message that ends a swapchain** is refused if the server has no memory. Measured with cycles.c and fault.c, `destroy`, x86_64 and i686: the host keeps the old images, 9 handles more, as long as the other process draws into that window. When it ends, all are back. So it costs memory for a while, and nothing stays.
- **NtGdiDdDDISignalSynchronizationObjectFromCpu()** fails only if the server doesn't find the object, and **NtGdiDdDDIReleaseKeyedMutex2()** only for a bad handle, an abandoned mutex, one that we don't have, or data of another size. Neither request allocates memory. Here the handles belong to the swapchain, the mutex was just taken by the same call, and the size is a constant. So no way to such a failure was found. **That is read in the source of Wine's server, not measured,** and nothing was added for it.

## Accepted by the maintainer

**A wrong "button up" in two rare cases is accepted,** 2027-01-01. The server has no memory and a process stands still at the same time, or a process is stopped for more than half a second exactly while it holds the shared lock. Then the release of one click can be sent a second time. If the button is free, a program hears "button up" again. If it was pressed again meanwhile, that press is let go too early, in the model of KWin 98 and 110 times in 20 000 orders with both troubles. Nothing stays pressed. The other way would be that the mouse waits for a process that doesn't go on. Accepted on 2026-12-31 was something else: in labwc the button is let go too early.

## step31

**step31** is step30 with the four corrections and the header, 167 patches, series 03cf6b7df9f9, run 53175614511, both architectures (L0). Compared after both series, five files differ: dce.c, window.c and opengl.c of win32u, wayland_pointer.c, and the test of the toolbar.

Here, before the build, without a graphics card: the reproducers of R158, R162, R163 and R165 as above; dialog-owner 12 of 13 and one that isn't valid in KWin, on-screen 9 of 9, edge-drag 8 of 8, drag-release 4 of 4, splitter 8 of 8, owner-circle 5 of 5, cursor-clip 8 of 8, present-two 16 of 16 (KWin), owner-stress, lock-stress and all-stress to their end; layered-parts, popup-place and ulw-failed line by line the same as step30.

### L4 of step31

The maintainer, 2027-01-01, KDE, kwin 6.8.4, radv, Mesa 26.3.2: **Inventor 2027 with DirectX 12 and with DirectX 11, and AutoCAD 2027 twice, all right.** Work with drawings, and a file saved, closed and opened again, in both programs. AutoCAD offers no recovery of drawings.

| | Inventor, DirectX 12 | Inventor, DirectX 11 | AutoCAD | AutoCAD again |
| --- | --- | --- | --- | --- |
| seconds | 360 | 116 | 200 | 40 |
| exit | 0 | 0 | 96, [known](review-step26.md#l4-of-step30) | 96 |
| images queued, released by the host | 1291, 1290 | 565, 565 | 482, 482 | 346, 346 |
| warnings of the remote GL, unhandled exceptions | 0, 0 | 0, 0 | 0, 0 | 0, 0 |

There is no kind of error line that the builds before didn't have. The d3d12_command_allocator_Release lines of vkd3d-proton in AutoCAD are 2146 and 313, before they were between 0 and 1475: open, as before.

### L2 of step31, X11

Run 53175614506, 2027-01-01, both architectures, [test-consolidated-x11.yml](../../.github/workflows/test-consolidated-x11.yml): whole user32, win32u, comctl32 and dxgi under Xvfb, without a GPU. "Released" is patches/series with two corrections that it needs to come to its end, for the mouse and version 1 of the scaled surface. The tests are those of step31 on both sides. 118 units: 4 with new failures, 12 with fixed ones. The run is marked as failed because there are differences. **None of them is a fault:**

| New, the same in both architectures | |
| --- | --- |
| user32 msg, ten lines | "Test succeeded inside todo block": Wine does now what Windows does, see [the first run](review-step26.md#l2-the-tests-of-wine) |
| user32 sysparams, line 843 | known, R90: the test gives up by itself if a frame has padding, as on Windows |

| Fixed, the same in both architectures | released | step31 |
| --- | --- | --- |
| user32 cursoricon | 18 | 0 |
| user32 sysparams | 128 | 9 |
| user32 palette | 2 | 0 |
| comctl32 toolbar. Its two lines 1550 and 1552 of the run before are right too | 28 | 0 |
| comctl32 edit | 8 | 0 |
| win32u d3dkmt | 17 | 0, but see below |

user32 win has the same 2 failures on both sides, dxgi the same 62.

**Still not comparable to its end:** d3dkmt ends with exit code 3 on both sides with this Mesa, as [before](review-step26.md#the-second-run-wayland-only). What comes after that isn't tested there. **[?]** comctl32 monthcal has 6 checks less and tab one, without a failure. Why wasn't looked at.

The pictures of layered windows with really different formats were compared here and not in that run, see [layered-format](../wine-repro/win32u-layered-format/README.md).

## What the review asks for next

1. ~~The targeted comparison under X11~~, [done with step31](#l2-of-step31-x11). Once more only if the final series differs from it.
2. Hyprland, NVIDIA with the 10-bit formats, scales of 125 and 150 %, two monitors with different scales. Two seats are **unverified and not supported**.
3. [A table of the window's states](review-request-step30.md), one for patches 95, 96, 98, 138, 159 and 160, before sway is decided.
4. A test of get_toplevel_at(): two independent main windows, a hidden owner, a popup over both, another order, a destroyed owner.
5. ~~Save, close and open again with the last build~~, done with step31. A week of use (L5).
6. The final order by topic, with the same source tree as the last build that was tested, and krokosik's patches under his name.
