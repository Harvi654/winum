# Review of step15, answers, and step16

[Guide](README.md) · [What was asked](review-request-step15.md) · [Review of step10](review-step10.md) · [One build from both sides](consolidation.md)

The fourteenth independent review (Codex, read only, 8706e3f3) has ten findings, R114 to R123. It takes step15 as the build to go on with, not as the last one for 11.23, and approves nothing for patches/series. Its order: correct, then one build to stabilize, then the whole L4 of both programs on exactly that build.

**Measured** = a test shows it. **Source** = read, not made to happen. "Here" is KWin 5.27.11 or Weston in Xvfb without a graphics card, 2026-12-30.

## Findings

| | Finding | Answer | Correction |
| --- | --- | --- | --- |
| **R114** | a refused mouse message isn't merged anymore | **Measured, and worse than described.** 1000 moves while a program reads another window: 1000 messages wait and it takes 34 s, 0.12 s on step10. This is **our own mistake, in step13, step14 and step15** | taken out of step16. [Version 2](../../patches/candidates/server-keep-last-mouse-message-v2/README.md) is right in the same test, it stays apart |
| **R115** | two swapchains in one call share one result | **Measured:** 3 of 16 cases, the good image isn't shown. step10 had them right | [win32u-failed-present-v2](../../patches/candidates/win32u-failed-present-v2/README.md) |
| **R116** | a layered window with a source that can't be used | **Measured:** the call fails, and the window is moved and shows nothing | [win32u-layered-source-dc-v2](../../patches/candidates/win32u-layered-source-dc-v2/README.md) |
| **R117** | the bitmap is still selected after the unlock | **Measured with help,** a wait of 2 ms at the place: 14 of 5673 calls failed | [win32u-layered-copy-dc](../../patches/candidates/win32u-layered-copy-dc/README.md), its own patch |
| **R118** | the hit test runs code of the program | **Measured:** the program hid the window in it, and it wasn't on the screen | [winewayland-hidden-owner-v2](../../patches/candidates/winewayland-hidden-owner-v2/README.md) |
| **R119** | windows with a caption are taken too | **Measured** | the same |
| **R120** | the window below is a toplevel no more | **Source.** The case that was tried was right on step15 too | the same |
| **R121** | the button stays held after a resize | **Source, not reproduced:** both compositors let the pointer enter again, and that clears it | [winewayland-held-buttons-v2](../../patches/candidates/winewayland-held-buttons-v2/README.md) |
| **R122** | which of the two patches for the pixel formats is needed | **Measured: both.** Each one alone fails lines of the opengl32 test that say what Windows 10 gave, 7 and 4. No run of Inventor is needed for it | both stay, the order as [version 2](../../patches/candidates/win32u-deep-formats-last-v2/README.md) without memory from the heap |
| **R123** | the tools count points, and lose calls | **Agreed,** both ways were shown with made-up logs | [marker.py](../wine-repro/common/README.md), layer-report.py, place-report.py, 10 tests |

Also done: the numbers of the cursors are compared without a signed overflow, [winewayland-cursor-request-order-v2](../../patches/candidates/winewayland-cursor-request-order-v2/README.md).

## Found on the way

- **The program hangs with one processor busy if a window is owned by its own child.** **Measured** with Wine's own test of user32, which never ends on step10 and step15 and does on Wine 11.23. It came with our winewayland-nearest-visible-owner. [winewayland-owner-root-circle](../../patches/candidates/winewayland-owner-root-circle/README.md), in step16. Windows 11 hangs with it too, **measured,** so no program can depend on it. This is what Wine's own tests are for, and we had put them off since step1.
- **The program hangs if two threads change the surface of one layered window.** **Measured,** and in Wine 11.23 without our patches as well: a crash with the lock of the list of surfaces held. [win32u-surface-list-order](../../patches/candidates/win32u-surface-list-order/README.md), in step16. No CAD program is known to do it.
- **The window below goes with its thread, and the small one on it is gone too.** Measured, in winewayland-hidden-owner-v2.
- **No 24-bit format for a swapchain:** the number after the last one was used. Source, [win32u-swapchain-no-format](../../patches/candidates/win32u-swapchain-no-format/README.md).
- **The package for Windows 10 didn't end** because our test counted calls of Sleep(1) as milliseconds. [The new one](../wine-repro/windows-measure-quick-2026-12-30/README.md) looks at the clock. Don't use its first version, run 52842760438: child-owner in it hangs Windows 11 as a whole.
- dialog-owner.py called its first case wrong if the pointer covered some points of the dialog. The same on step15 and step16, corrected in the test.

## step16

step15 with version 2 of six patches and four new ones, and **without** server-keep-last-mouse-message.

**What step16 loses:** the last move of the mouse, or a turn of the wheel, can get lost again when a program is just taking the one before, as in Wine 11.23. No problem of a CAD program is known to come from it.

## Tests of step16

After winewayland-owner-root-circle these were run again: dialog-owner, on-screen, owner-circle, owner-stress, splitter, edge-drag, popup-place, all-stress. The others are from the build here just before it.

The changed DLLs and the server built here from the same sources as the build. The assembled series was compared with them, file by file.

| | |
| --- | --- |
| present-two | 16 of 16, x86_64 and i686 |
| ulw-failed, ulw-threads | see above, x86_64 and i686 |
| popup-place | p to z right in KWin (x86_64) and Weston (i686), a to m as before |
| layered-parts | 54 of 54 measured |
| dialog-owner | 13 of 13 in Weston, x86_64 and i686. In KWin one case can't be judged, on step15 as well: the main window is already above |
| on-screen, owner-circle | 9 of 9, 5 of 5 (x86_64 and i686) |
| child-owner | 5 of 5, KWin (x86_64) and Weston (i686) |
| edge-drag, drag-release, drag-out, splitter | 8 of 8 (x86_64 and i686), 4 of 4, right, 8 of 8 |
| cursor-clip | 24 of 24 |
| owner-stress, lock-stress | no error of the protocol with 1 and 4 threads, no hang and no failed call |
| [all-stress](../wine-repro/winewayland-lock-stress/README.md), new | seven threads for 25 s, no hang, no crash, x86_64 and i686 |

present-failed and present-race need a build with a test patch and weren't run. all-stress has no Vulkan.

### Wine's own tests

x86_64, Wayland driver, KWin 5.27.11, llvmpipe, step16 against Wine 11.23 without patches, the same test programs. Failures:

| | step16 | Wine 11.23 |
| --- | --- | --- |
| user32: class, clipboard, cursoricon, dce, dialog, menu, monitor, scroll, uitools, winstation | 0 | 0 |
| user32 win | 15, **no end before winewayland-owner-root-circle** | 17 |
| user32 msg | 47 | 47, the same lines but one: the last message of a sequence that is too long |
| user32 input, three runs | 87, 100, 92 | 99, 120, 117 |
| user32 mousemove | 8 | 8 |
| user32 sysparams | 10 | 129, most are our own test for the padded border |
| win32u win32u | 8 | 8, the same |
| win32u d3dkmt | 0 | 44, our own tests for fences and mutexes |
| opengl32 opengl | 2 | 13 |

2026-12-30, one run each, except input. Its failures change from run to run on both, and lines 4612 and 4616 fail only on step16, in all three runs. There a small popup is shown while the test moves the mouse by itself to 50,50. The right window gets the click, but at 24,34, where the pointer of the compositor is. Wine 11.23 has the same 24,34 in many other lines of this test. So it looks like the compositor telling where the pointer is when a window appears below it, not like another window being hit **[?]**. Not traced. The numbers for input are the exit codes, which count the parts in other processes too. No other unit has a line that fails only on step16, apart from the one of msg. The server has no tests of its own, these go through it.

## Open

- **Wine's own tests:** the units that aren't in the table, i686, and a second look at what differs.
- **Windows,** 2026-12-30, 10 and 11: R116 is confirmed, a window keeps its place and picture if the source can't be used. R104 is confirmed on Windows 10 too. The last move of the mouse is never lost. For R114 filter-queue has to run again, it read too early. [Results](../wine-repro/windows-measure-quick-2026-12-30/README.md#results-2026-12-30).
- UpdateLayeredWindow() with a source that is too small, mirrored or has a place outside: Windows keeps the old picture or draws, Wine 11.23 and step16 show nothing. [Table](../wine-repro/win32u-ulw-failed/README.md#windows-10-and-11-2026-12-30), after the stable 11.23.
- A window is sometimes missing after a storm of changes, in KWin 5.27.11, with Wine 11.23 too. [R130](review-step16.md#r130-what-the-test-says-and-what-it-doesnt).
- A list of the calls into win32u with a lock of the driver held.
- AutoCAD's exit code 96: which process gives it.
- With ray tracing on, working with the window in Inventor is worse. Only written down.
- Everything under [Not forgotten](review-step10.md#not-forgotten-new).

## step16 at the maintainer's, 2026-12-31

KDE Plasma, Wayland, AMD RX 9060 XT, build run 52842760377. [Both programs are right](baseline.md), nothing is worse than on step15. New, or said for the first time:

| | What is known | |
| --- | --- | --- |
| Inventor: the pointer is sometimes not seen after the first document has loaded, a click brings it back | A destroyed cursor hides the pointer in Wine 11.23 too, **measured.** That it is the same thing in Inventor is a **hypothesis** | [cursor-lost](../wine-repro/winewayland-cursor-lost/README.md). Windows has to be measured first |
| Inventor with **DirectX 11**: GPU ray tracing can be started, the panel says GPU, and the view stays black | Seen in the video. The Inventor project found for Inventor 2026 that ray tracing with a DirectX 11 view draws with Direct3D 12 and hands the picture to Direct3D 11, which needs textures shared from 12 to 11. Our DXVK and vkd3d-proton don't have that. That 2027 does the same with DirectX 11 is a **hypothesis** | use DirectX 12. Not a matter of Wayland |
| Num Lock has to be pressed before numbers can be typed on the keypad, since the first builds with Wayland | **Source:** winewayland gets the state of Num Lock from the compositor and doesn't give it to Wine, there is a FIXME for it in keyboard_handle_modifiers(). winex11 does it. The server takes the keypad for arrows then | put off by the maintainer. Wine's own gap, not from our patches |

A second start of AutoCAD and Nastran are right too.

Saving, closing and opening again is right in both.

**Next:** [review of step16](review-step16.md), [NVIDIA and Hyprland](testing-nvidia-hyprland.md).

## The whole L4, on one build

step16 has nothing in it for measuring. On exactly this build, with the graphics path, the versions of DXVK and VKD3D, the card, the compositor and the scale written down:

1. Inventor with DirectX 12, then DirectX 11: start, new part, sketch, extrude, save, close, open, end, start again.
2. GPU ray tracing on, drawn to the end, and back.
3. AutoCAD: Home, drawing, menus of the status bar, DIM, Delete, save, open, end, start again.
4. Nastran and Vault, short.

Then it is the reference for 11.23: krokosik with NVIDIA and Hyprland, tidying up on 11.23, Wine 12.0, SOLIDWORKS.
