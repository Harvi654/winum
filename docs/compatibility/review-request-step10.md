# Review request: step6 to step10

[Guide](README.md) · [The review of step5 and its answers](review-step5.md) · [One build from both sides](consolidation.md)

For an independent reviewer who did not write the patches. Read only, nothing is approved for patches/series. Findings continue at R93. No correction of the two new problems below goes into a build before the review. For N2 there is a proposal.

Commits: `de64877..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step10**, run 52420818542, commit 0c0e89e. step5 stays the reference.

## What the maintainer saw with step10, 2026-12-29

KDE Plasma, Wayland, AMD. NVIDIA and Hyprland were not run.

| | Seconds | Exit code | Images of the GL process: created, queued, given back | Unhandled exceptions |
| --- | --- | --- | --- | --- |
| Inventor 2027, run 1 | 1685 | 0 | 19, 679, 679 | 0 |
| Inventor 2027, run 2 | 633 | 0 | 71, 1512, 1506 | 0 |
| Inventor 2027, run 3 | 100 | 0 | 5, 206, 206 | 0 |
| AutoCAD 2027 | 414 | 0 | 18, 840, 840 | 0 |

Inventor was run with DirectX 11 and 12, which run had which wasn't written down **[?]**.

- **Right:** no hang with fast clicking of the right mouse button, the lines at that menu are gone, a longer session with a part and a static analysis.
- **Wrong, new to us:** N1 and N2 below.
- **Still open:** a white window flashes now and then in Inventor, and the first document of a session needs one click before the panels react.
- Not reported either way for AutoCAD: dragging the edges, dialogs, dimensions, saving.

## The two new problems

### N1. Menus of AutoCAD's status bar open in the middle of the screen

- **Measured in a test program:** a small window without an owner that is activated becomes a window of its own, the compositor puts it in the middle, and the menu that it owns goes along. [popup-place](../wine-repro/winewayland-popup-place/README.md), case b. step5 does the same, so it isn't from step6 to step10.
- **Measured, found on the way:** a popup of an owner that was never shown isn't on the screen at all (case d), and one that begins above the screen becomes a window of its own (case h).
- **Source:** is_window_managed(), "activated windows are managed", in Wine 11.23 without our patches. That was read, not run.
- **Measured in AutoCAD, 2026-12-29:** it makes a window of 1x1 at the button and puts the menu on it, at the right places. The compositor puts the 1x1 window in the middle. Its style is 0x16080000, not a popup, and it may not be activated. Why is_window_managed() says yes for it isn't shown yet **[?]**.

### N2. The edge of Inventor's model tree can't be taken with the mouse

- **Seen by the maintainer,** DirectX 11 and 12: step10 nowhere, step5, step7 and step8 only in the upper 128 points, Windows along all of it. The 128 were measured in the pictures.
- **Traced in Inventor, 2026-12-29:** a layered window 5 points wide. It gets a picture of 5x3, is made 872 high, and gets a picture of 5x872.
- **Cause, in Wine 11.23 without our patches:** set_surface_shape_rect() uses `l_mask & r_mask` where it needs `l_mask & ~r_mask`. In a strip of up to 8 points, points that weren't visible before stay invisible. Measured: 5 and 8 wide fail, 9 and 12 work, a WPF program that does the same steps fails in the same way (128 points on step8, none on step10). [layered-size](../wine-repro/winewayland-layered-size/README.md)
- **Our first explanation was wrong** (case 8, sized while hidden). Case 8 gives the same on Windows as on step10. The 128 points were the white of a new surface, which win32u-layered-first-picture-v2 takes away rightly.
- **Proposal, in no build:** [win32u-narrow-shape](../../patches/candidates/win32u-narrow-shape/README.md), one character. Right in both test programs, not run in Inventor.

### N3. Layered windows that are hidden or sized lose their picture

- **Measured on Windows 10 and 11, four equal runs:** the picture has a size of its own and survives hiding and sizing. In Wine it is a part of the window's surface. The worst: hidden and shown again, the window is empty. step5 has that too. [The table](../wine-repro/winewayland-layered-size/README.md)
- It isn't the reason for N2. That a program needs it isn't known. No patch is proposed.

## New patches since step5, in their order in the series

| Step | Patch | What to look at |
| --- | --- | --- |
| 6 | [winewayland-window-on-screen-v2](../../patches/candidates/winewayland-window-on-screen-v2/README.md) | R82. The message has no point any more. Can it still move a window that should stay? |
| 6 | [winewayland-client-clip-v2](../../patches/candidates/winewayland-client-clip-v2/README.md) | R79, R80, R84. Counting the images on their way, and changes during one |
| 6 | [winewayland-release-after-drag-v2](../../patches/candidates/winewayland-release-after-drag-v2/README.md) | the code is that of v1. R87 is accepted |
| 6 | [winewayland-dialog-parent-v2](../../patches/candidates/winewayland-dialog-parent-v2/README.md) | R85, R86. The search for the owner at each change, the circle |
| 6 | [winewayland-window-info](../../patches/candidates/winewayland-window-info/README.md) | win32u is asked before the win_data is locked, again if something changed. Can that loop go on for long, or use old values? |
| 7 | [win32u-padded-border-v2](../../patches/candidates/win32u-padded-border-v2/README.md) | R81. Changes the frame of every window. Expected values from Windows 10 and 11 |
| 8 | [winewayland-cursor-clip](../../patches/candidates/winewayland-cursor-clip/README.md) | the pointer isn't held if the window doesn't take the mouse in the whole rectangle. **A flush now takes pointer.mutex** |
| 9 | [winewayland-buffer-edge](../../patches/candidates/winewayland-buffer-edge/README.md) | the row next to the window in the buffer |
| 9 | [winewayland-ack-order](../../patches/candidates/winewayland-ack-order/README.md) | no older config is acknowledged after a newer one |
| 10 | [win32u-layered-first-picture-v2](../../patches/candidates/win32u-layered-first-picture-v2/README.md) | for all drivers. The bounds of the surface are taken away while the window changes and put back afterwards. Can a flush get lost? winex11 wasn't run |
| 10 | [winewayland-cursor-lock](../../patches/candidates/winewayland-cursor-lock/README.md) | the cursor is loaded before pointer.mutex is locked. Can an old cursor win over a newer one? |

[win32u-layered-first-picture](../../patches/candidates/win32u-layered-first-picture/README.md) (v1) was only in step9 and is replaced.

## A mistake of ours to learn from

step9 could hang Inventor: the flush of a layered window came with the user lock held and wanted pointer.mutex, the thread of the events held that one and wanted the user lock. Two of our own patches met there, and the tests of step8 and step9 didn't find it. menu-stress.exe finds it after 0 to 4 rounds.
**Please read the order of all locks in the whole series again, and not only in the patch in front of you:** user lock, surfaces_lock, the lock of a window surface, win_data, pointer.mutex, seat.mutex, frame_mutex. That is the part of this review that matters most to us.

## Tests

As for step5, and new: [cases.py](../wine-repro/common/README.md) (an incomplete run is INVALID), [cursor-clip](../wine-repro/winewayland-cursor-clip/README.md), [layered-white](../wine-repro/winewayland-layered-white/README.md), [menu-stress](../wine-repro/winewayland-cursor-lock/README.md), popup-place and splitter.
Measured on Windows 10 and 11 since step5: metrics, short, padded, clip, layered. All other tests ran in Weston and KWin 5.27 with software rendering.

## Questions

1. Is there another circle of locks in the series, or a call into win32u with a lock of the driver held?
2. N1: how should a window without an owner and a caption that is activated be placed? As a part of the window that was active before, as an xdg_popup, or something else? What would that break: splash screens, message boxes, floating tool windows, menus of a program without a main window? Which cases should be measured on Windows first?
3. N1, cases d and h: the same patch, or their own?
4. N2: is win32u-narrow-shape right and complete? N3: where should the contents of a layered window be kept when its size changes or it is hidden: in win32u-ulw-keep-layered-surface (B09, by krokosik), which already does a part of it, or elsewhere? Which cases are missing in the measurement?
5. The white flash: every surface of win32u that isn't layered starts white too. Is it time to measure that on Windows, or does it wait for Wine 12.0?
6. What has to be corrected before the last stable build on 11.23, and what can wait? Our proposal: N1, N2 and any circle of locks before it. N3, the flash and the first click after it.
