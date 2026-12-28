# Review request: steps 4 to 6 of the consolidation

For an independent reviewer who did not write the patches. Read only, nothing is approved for patches/series yet. Findings continue at R79.

Commits: `54b5317..` up to the commit of this file, on `topic/compatibility-guide`. Build: step5, run 52306244522, commit 7b359dc.

## What the maintainer saw

step5 on KDE Plasma, Wayland, AMD: AutoCAD 2027 and Inventor 2027 (DirectX 11 and 12) all right. See [the results](baseline.md). NVIDIA and Hyprland were not run.

## New patches, in their order in the series

| Patch | Files | What to look at |
| --- | --- | --- |
| [explorer-taskbar-not-hidden](../../patches/candidates/explorer-taskbar-not-hidden/README.md) | explorer | 0 for ABM_GETSTATE, as measured. No Wine test yet |
| [uxtheme-composition-active](../../patches/candidates/uxtheme-composition-active/README.md) | uxtheme | TRUE for IsCompositionActive(): which program could be harmed? No Wine test yet |
| [winewayland-crop-moves-clients](../../patches/candidates/winewayland-crop-moves-clients/README.md) | winewayland | order of locks, owned subsurfaces |
| [win32u-padded-border](../../patches/candidates/win32u-padded-border/README.md) | win32u and others | **changes the frame of every window.** 6 new failures in user32/tests/sysparams.c, where the test has to change by what Windows returned. Limit at subsystem 6.0 |
| [winewayland-window-on-screen](../../patches/candidates/winewayland-window-on-screen/README.md) | winewayland | the driver moves a window by itself. Can it do that when it shouldn't: several monitors, a program that puts its window outside on purpose, a loop with a program that moves it back? |
| [winewayland-client-clip](../../patches/candidates/winewayland-client-clip/README.md) | win32u, winewayland, gdi_driver.h | the size of the buffer and the source of the viewport at each commit. A mistake ends the program. begin_present and end_present when the host fails, when the window is destroyed in between, with two threads. EGL on NVIDIA: is the attached size valid after eglSwapBuffers()? |
| [winewayland-release-after-drag](../../patches/candidates/winewayland-release-after-drag/README.md) | winewayland | races between enter, button and WM_SYSCOMMAND. Three differences from Windows are left, listed there. Is the extra WM_LBUTTONUP acceptable? |
| [winewayland-dialog-parent](../../patches/candidates/winewayland-dialog-parent/README.md) | win32u, winewayland | the tracked parents against the rules of the protocol: circles, unmapping, a role that changes. The posted update after SetWindowLongPtr( GWLP_HWNDPARENT ), also for the other drivers |

Still without an answer from the request at 54b5317: winewayland-client-surface-order, winewayland-gl-hidden-swap and the six patches of step 1. They are below these in the series.

## Tests

[ancestor-clip](../wine-repro/winewayland-ancestor-clip/README.md), [edge-drag and frame-switch](../wine-repro/winewayland-window-edges/README.md), [drag-release](../wine-repro/winewayland-drag-release/README.md), [dialog-owner and owner-stress](../wine-repro/winewayland-dialog-owner/README.md). All of them in Weston with software rendering.
Measured on Windows 10 and 11: frame, border, order, drag. Not on Windows: owner-stress, and ancestor-clip itself (its rule was measured with client-clip and vk-clip at 9b6b87c).

## Known and put off

- One rectangle for the clip: 3 of 80 points of child-order.
- White areas while a window is resized, one click in the first document of a session, a slow border of the model tree: [Inventor's list](../wine-repro/winewayland-inventor/README.md).
- While a window is moved by the compositor, a program gets no WM_ENTERSIZEMOVE.

## Questions

1. Which of the findings have to be corrected before the series is moved to Wine 12.0, and which can wait?
2. Is one more patch needed to leave winewayland-release-after-drag without the extra message, or is winex11 precedent enough?
3. The surface of win32u that starts white: keep the old contents instead? That would be for all drivers. What should be measured on Windows first?
4. Should the patches of one file be merged into one per responsibility before Wine 12.0, or after?
