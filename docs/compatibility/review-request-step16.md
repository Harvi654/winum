# Review request: step16 as the reference for Wine 11.23

**Answered:** [Review of step16](review-step16.md).

[Guide](README.md) · [R114 to R123, answers](review-step15.md) · [One build from both sides](consolidation.md)

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, and this doesn't ask for it. Findings continue at R124.

Commits: `8706e3f3..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step16**, run 52842760377, commit 69db2fa0. step15 is run 52809237505.

**The question:** can step16 stay as it is, as the reference of 11.23 that NVIDIA, Hyprland, the consolidation and Wine 12.0 are compared with?

## What the maintainer saw

KDE Plasma, Wayland, AMD RX 9060 XT, 2026-12-31, all on this build:

| Program | Result |
| --- | --- |
| Inventor 2027, copy with Vault and ray tracing | three runs, 410, 214 and 42 s, DirectX 12 and 11, exit code 0. All right but the pointer, below. In one run 456 of 457 images came back and 86 of 87 were opened, no warning. The last one may just have been cut off by the end of the program **[?]** |
| Inventor 2027 with Nastran | 786 s, exit code 0, all right, 149 of 149 images back |
| AutoCAD 2027 | two runs, 288 and 89 s, all right, 1076 of 1076 and 732 of 732 images back. Exit code 0, then **96**, not explained. Closing looked normal **[?]** |

Not named by the maintainer: whether a file was saved, closed and opened again.

## To read

| Patch | Why |
| --- | --- |
| [winewayland-hidden-owner-v2](../../patches/candidates/winewayland-hidden-owner-v2/README.md) | the largest change, and a heuristic: a hidden owner gets the window below it as its place. R118 to R120 |
| [winewayland-owner-root-circle](../../patches/candidates/winewayland-owner-root-circle/README.md) | new, and read by nobody else. A circle of owners hung the program since step10. Do all users of get_next_owner() end? |
| [win32u-failed-present-v2](../../patches/candidates/win32u-failed-present-v2/README.md) | R115, one result for each swapchain |
| [win32u-layered-source-dc-v2](../../patches/candidates/win32u-layered-source-dc-v2/README.md), [win32u-layered-copy-dc](../../patches/candidates/win32u-layered-copy-dc/README.md) | R116 and R117. The order of the locks, and what is given back after each error |
| [win32u-surface-list-order](../../patches/candidates/win32u-surface-list-order/README.md) | new: a fault of Wine 11.23 itself |
| [winewayland-held-buttons-v2](../../patches/candidates/winewayland-held-buttons-v2/README.md), [winewayland-cursor-request-order-v2](../../patches/candidates/winewayland-cursor-request-order-v2/README.md) | R121, which isn't reproduced, and numbers compared without an overflow |
| [win32u-deep-formats-last-v2](../../patches/candidates/win32u-deep-formats-last-v2/README.md), [win32u-swapchain-no-format](../../patches/candidates/win32u-swapchain-no-format/README.md) | R122, and what was found beside it |

[server-keep-last-mouse-message-v2](../../patches/candidates/server-keep-last-mouse-message-v2/README.md) is **not** in step16. It can be read for later.

## New since the answers to R114 to R123

- **R100, the last state after a storm.** After three threads have changed a window for a second, its last state is always told to the compositor in what was read. Weston shows it each time. **In KWin 5.27.11 the window is missing in about one of twenty cases, with Wine 11.23 too:** 56 of 60, step16 91 of 95 ([after-storm](../wine-repro/winewayland-lock-stress/README.md#after-stormexe-r100)). **Measured,** the cause is open. Do you see something in the requests that would explain it?
- **The pointer is sometimes not seen in Inventor.** A destroyed cursor hides it, in Wine 11.23 too, **measured** ([cursor-lost](../wine-repro/winewayland-cursor-lost/README.md)). The logs of Inventor have the message for the same two cursors four times each. That fits, and it isn't proven. Windows has to be measured, so nothing was changed.
- **Num Lock** isn't given to Wine by winewayland. Source, Wine 11.23 too. Put off by the maintainer.
- **DirectX 11 and ray tracing** in Inventor: black. Not a matter of Wayland, DirectX 12 is the way.

## Proposed

1. step16 is frozen. The pointer, Num Lock and the mouse queue are patches of their own afterwards, each compared with it.
2. [NVIDIA and Hyprland](testing-nvidia-hyprland.md) with krokosik.
3. Tidying up on 11.23: patches that belong together become one, the source stays the same file by file, and every author stays named.
4. Wine 12.0, all tests again. Then SOLIDWORKS.

Is anything that is open in [the list](review-step15.md#open) a reason not to do it in this order?
