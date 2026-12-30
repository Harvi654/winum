# Review request: step11 to step15

**Answered:** [Review of step15](review-step15.md).

[Guide](README.md) · [The review of step10 and its answers](review-step10.md) · [One build from both sides](consolidation.md)

For an independent reviewer who did not write the patches. Read only, nothing is approved for patches/series. Findings continue at R114.

Commits: `e9dad77..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step15**, run 52809237505, commit 63c7575. step10, reviewed at e9dad77, is the reference.
Thirteen patches are new. win32u-narrow-shape was approved as a candidate for further validation in the last review, the other twelve have been read by nobody else.

**Measured** = a test shows it. **With help** = a wait or a failure was built into the test build. **Source** = read, not made to happen. **Hypothesis** = neither.

## What the maintainer saw

KDE Plasma, Wayland, AMD RX 9060 XT. NVIDIA, Hyprland and scales other than 100 % were not run. All images of the GL process were given back in each run below. On step14 and step15 the core gave no warning.

| Build | Program | Result |
| --- | --- | --- |
| step11 | Inventor 2027, DirectX 11 and 12 | the edge of the model tree can be taken along its whole length, but it follows slowly |
| step14 | Inventor 2027, DirectX 12 | that edge stays with the mouse, nothing new found |
| step14 | AutoCAD 2027 | the menus of the status bar are at their place, the command line can be made larger. Exit code 96, not explained **[?]** |
| step14 | Inventor with Nastran, DirectX 12 | mesh, solution and results are drawn. The fields above the scale were black with X11 |
| step14 | Inventor with the Vault client, DirectX 12 | works, signs in to a server. GPU ray tracing is gray in the options |
| step15 | Inventor on a copy of the same prefix, DirectX 12, two runs | GPU ray tracing works |

**Not covered:** AutoCAD on step15, DirectX 11 since step11, and saving, opening again and restarting, which no answer names. So no build has its full L4.

**Open, not part of this request:** with ray tracing on, working with the window is worse. The first click for the first document, the white flash, N3 and R98 are as before. The whole list is in [review-step10.md](review-step10.md#not-forgotten-new).

## The patches, in their order in the series

| Step | Patch | For | What to look at |
| --- | --- | --- | --- |
| 11 | [win32u-narrow-shape](../../patches/candidates/win32u-narrow-shape/README.md) | R104 | for all drivers. Windows 11 agrees, Windows 10 only for 1 and 2 wide |
| 12 | [winewayland-ime-lock-order](../../patches/candidates/winewayland-ime-lock-order/README.md) | R93 | the rectangle can be old when it is sent, if the window moves in between |
| 12 | [win32u-layered-source-dc](../../patches/candidates/win32u-layered-source-dc/README.md) | R94, R102 | the copy if the source is the DC of a window: mapping, alpha, a copy that fails. Drawing and attributes with one lock |
| 12 | [winewayland-relative-motion-surface](../../patches/candidates/winewayland-relative-motion-surface/README.md) | R95 | seen with help only |
| 12 | [winewayland-cursor-request-order](../../patches/candidates/winewayland-cursor-request-order/README.md) | R96 | the number of a request without a window's data, or for a window that has lost the pointer |
| 12 | [win32u-failed-present](../../patches/candidates/win32u-failed-present/README.md) | R97 | seen with help only. Several swapchains in one call |
| 12 | [winewayland-held-buttons](../../patches/candidates/winewayland-held-buttons/README.md) | R101 | a release that never comes. **winewayland-drag-outside depends on it now** |
| 12 | [winewayland-long-owner-chain](../../patches/candidates/winewayland-long-owner-chain/README.md) | R99 | the limit is gone. Is it true that the links that exist never make a circle? |
| 13 | [winewayland-hidden-owner](../../patches/candidates/winewayland-hidden-owner/README.md) | R103 | the largest one, see below |
| 13 | [server-keep-last-mouse-message](../../patches/candidates/server-keep-last-mouse-message/README.md) | new | two lines in the server, for every program and driver |
| 14 | [winewayland-drag-outside](../../patches/candidates/winewayland-drag-outside/README.md) | new | positions outside of the window while any button is held |
| 15 | [opengl32-window-format-10-bit](../../patches/candidates/opengl32-window-format-10-bit/README.md) | new | adds to a patch of the series, for every program |
| 15 | [win32u-deep-formats-last](../../patches/candidates/win32u-deep-formats-last/README.md) | new | the order of the formats with EGL, on X11 too |

[review-step10.md](review-step10.md) says for each of R93 to R113 what was measured, and where we differ from the review: R99, R100.

## Where we are least sure

1. **winewayland-hidden-owner asks for the window at a point** from WindowPosChanged. **Source:** NtUserWindowFromPoint() sends WM_NCHITTEST to windows of the same thread, so the program's code runs there. apply_window_pos() makes the same call just before, for a window without an owner, so it isn't new in kind. No fault is known.
2. **The same patch keeps a window with the one below it** until one is hidden. A part is always above that window, on Windows it could go behind.
3. **server-keep-last-mouse-message:** Windows 11 never lost the last move (1000 of 1000), but it lost turns of the wheel too, 2 and 17 of 1000. Windows 10 is open. One message more is queued for a program that looks without taking (PM_NOREMOVE).
4. **winewayland-drag-outside:** KWin 5.27.11 can send an enter in the middle of a drag. Then the held button is forgotten and the old limit holds again.
5. **The pixel formats:** what Windows says of a 10-bit window format without alpha isn't measured **[?]**, the driver there has none. That one of the two patches is what Inventor needed follows from step14 and step15. The calls that Inventor made weren't traced.

## Tests

- New: [lock-stress](../wine-repro/winewayland-lock-stress/README.md), [layered-parts](../wine-repro/winewayland-layered-parts/README.md), [last-move](../wine-repro/server-last-mousemove/README.md), [drag-out](../wine-repro/winewayland-drag-outside/README.md), more of [popup-place](../wine-repro/winewayland-popup-place/README.md) and [splitter](../wine-repro/winewayland-splitter/README.md), and [measure.c](../wine-repro/opengl32-pixel-format-alpha/README.md) run on Weston.
- **Not run: Wine's own tests** of user32, win32u, server and opengl32 (L2 as AGENTS.md has it). They are needed before patches/series.
- **Not written:** tests for Wine's test suite for narrow-shape, layered-source-dc and keep-last-mouse-message.

## Questions

1. Is there still a circle of locks, or a call into win32u with a lock of the driver held, in the whole series? That matters most to us again.
2. winewayland-hidden-owner: is the rule general enough, and are points 1 and 2 above acceptable for 11.23?
3. server-keep-last-mouse-message: into the 11.23 candidate, or apart until Wine's tests and Windows 10 are there?
4. The two patches for the pixel format: is it right to change the order for every program, or should only the description change?
5. Are R93 to R113 answered well enough? Which of them stay open for you?
6. What has to be done before the last 11.23 build? **Our proposal:** corrections from this review, Wine's own tests of the touched DLLs, then the full L4 of both programs on one and the same build, with DirectX 11 and 12 for Inventor. That build becomes the reference for 11.23.
7. After it we plan: krokosik with NVIDIA and Hyprland, tidying up (versions of patches put together, who owns which responsibility), Wine 12.0. Would you tidy up before or after 12.0, and which patches would you put together?
