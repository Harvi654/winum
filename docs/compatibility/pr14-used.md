# What of pull request 14 is in the combined build

[Guide](README.md) · [Every patch and what happens to it](consolidation.md) · [step24 on NVIDIA and Hyprland](testing-nvidia-hyprland.md)

[Pull request 14](https://github.com/Harvi654/winum/pull/14) by krokosik at eac71115, compared with **step24**, 2026-12-31. step24 is a trial build. Nothing of it is in patches/series yet, neither his nor ours.

**11 of his 13 patches are in it byte for byte.** The build checks their SHA-256. One was taken over as an idea, and one does something that winum 11.23-2 already did in another way.

| Patch by krokosik | In step24 | His lines, and how many are still as he wrote them |
| --- | --- | --- |
| winewayland-maximized-work-area | as it is. **It took the place of three of our AutoCAD patches** (A12 to A14) | 195 of 195 |
| winewayland-initial-toplevel-scale | as it is | 32 of 32 |
| winewayland-gl-other-process | as it is. Ours (A17) was the same file | 12 of 12 |
| win32u-remote-swapchain-finish | as it is. Ours (A18) was the same file | 2 of 2 |
| winewayland-scale-event-deadlock | as it is | 5 of 5 |
| winewayland-keep-compositor-fullscreen | as it is | 5 of 5 |
| winewayland-captioned-not-fullscreen | as it is | 5 of 5 |
| win32u-ulw-keep-layered-surface | as it is, a later patch changes the copy of the picture | 34 of 38 |
| winewayland-unmanaged-owned-popup-v2 | as it is, the base of every menu and panel. **It took the place of four of ours** (A05 to A08). Later patches change which window a menu is put on | 19 of 30 |
| winewayland-current-client-surface | as it is. Its rule, only the picture that is shown last counts, stays. The list behind it is a new one | 22 of 35 |
| winewayland-hide-obscured-client | as it is. Its rule, what is fully covered is hidden, stays. A partly covered one is cut now, for that most of the code was written again | 9 of 29 |
| win32u-swapchain-presenter-thread | **the idea, not the code.** The core has a presenter thread because of this one. It was written again after tests in which programs were ended in the middle | - |
| winewayland-foreign-cursor | not used. win32u-cursor-foreign-process in winum 11.23-2 corrects the cause, as he wrote himself | - |
| tools/wayland-harness | read, and [what it needs first](harness.md) is written down. **Not used for a result yet** | - |

Together 388 lines, 340 of them unchanged. Our released winewayland-client-subsurface-zorder was taken out for the two patches about the order of pictures.

Counted with git blame after all 160 patches, without empty lines and lines with only a brace. A patch in the build is not the same as a proven one: his were run by us in Inventor and AutoCAD on KDE and AMD at 100 % only.

## What is ours in step24

| Patches | What |
| --- | --- |
| 1 to 89 | winum 11.23-2 as released, without winewayland-client-subsurface-zorder |
| 90 to 100 | **the eleven by krokosik** |
| 101 to 119 | the core: OpenGL pictures that go from one process to another, the presenter thread, programs that end in the middle, the order of the pictures |
| 120 to 127 | AutoCAD: palette, Delete key, text in edit boxes, the taskbar, composition |
| 128 to 160 | found afterwards in both programs: edges of windows, menus of the right button, layered windows, dialogs that stay above their owner, dragging out of a window, ray tracing, cursors, a lost release of the button |

60 patches after his eleven, about 3500 lines, tests included.

## Authorship

His patches are added to patches/series by a commit of their own with him as the author, when they are ready for it. The presenter thread is ours, its idea is his: [win32u-swapchain-presenter-v2](../../patches/candidates/win32u-swapchain-presenter-v2/README.md) credits him by his handle since the consolidation.
