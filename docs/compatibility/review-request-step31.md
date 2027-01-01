# Review request: step31

[Guide](README.md) · [Answers to the review of step30](review-step30.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

**Answered,** see [Review of step31](review-step31.md).

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, nothing is asked to be. Findings continue at R169.

Commits: `56308b2b..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step31,** run 53175614511, commit cf2e0fe7, 167 patches, series 03cf6b7df9f9. **step30** is the main reference for tests and isn't changed, step26 the frozen build for comparison.

**Measured** = a test shows it. **Source** = read, not made to happen. **[?]** = neither.

## What is new

| | For | Where to look |
| --- | --- | --- |
| [win32u-scaled-surface-target-v2](../../patches/candidates/win32u-scaled-surface-target-v2/README.md) | R158 | does every user of get_driver_window_surface() release its reference, and is the lock never held while the driver is called? |
| [win32u-swapchain-import-failed](../../patches/candidates/win32u-swapchain-import-failed/README.md) | R163 | the image that is given back: its place in the order of the semaphores and the mutex, and the path if that fails too |
| [winewayland-lost-release-v7](../../patches/candidates/winewayland-lost-release-v7/README.md) | R162 | two threads that create the mutex at the same time |
| [comctl32-toolbar-wrap-width-v2](../../patches/candidates/comctl32-toolbar-wrap-width-v2/README.md) | R167 | only the test is changed |
| [win32u-swapchain-orphans-v6-on-pr14](../../patches/candidates/win32u-swapchain-orphans-v6-on-pr14/README.md) | R168 | only the header is changed |

No code was changed for R159, R160, R161, R164, R165 and R166. Are the [reasons](review-step30.md#the-findings) good enough? Two of them are source in part: in R164 the signal and the release of the mutex, and in R166 a test can't show that no other order exists.

## Results

| | |
| --- | --- |
| [L1](../wine-repro/windows-l1-toolbar-2027-01-02/README.md#results) | the toolbar: 16907 tests, 0 failures, Windows 10 and 11, both architectures |
| [L2, X11](review-step30.md#l2-of-step31-x11) | 118 units, no new fault, 12 units with fixed failures. d3dkmt ends early on both sides |
| L3 | the reproducers of R158, R162, R163 and R165. **Without a graphics card,** so R163 wasn't seen with a real driver |
| [L4](review-step30.md#l4-of-step31) | Inventor 2027 with DirectX 12 and 11, AutoCAD 2027 twice, all right. Saved, closed and opened again in both |

There was no paired run of the Wine tests under Wayland with step31. The last one is [step29's](review-step26.md#the-third-run-wayland-only).

## Decided by the maintainer

[A wrong "button up" in two rare cases](review-step30.md#accepted-by-the-maintainer) is accepted, 2027-01-01.

## New and open

- [A layered window is cut off](../wine-repro/win32u-layered-format/README.md#cut-off-after-the-change) after a change of the mode until it is drawn again, Wayland only. Measured, also in step30. Wine 11.23 shows nothing at all there. Not corrected.
- The list of the [review of step30](review-step30.md#what-the-review-asks-for-next): Hyprland, NVIDIA, 125 and 150 %, two monitors with different scales, the table of the window's states, the test of get_toplevel_at(), L5.

## Questions

1. Findings for the three changed patches, from R169.
2. Can step31 take the place of step30 as the main reference?
3. Should the layered window that is cut off be corrected before Wine 12.0, or only stay recorded?
4. Is a paired Wayland run with step31 wanted now, or once with the final series?
5. Can the table of the states and the test of get_toplevel_at() begin now, while Hyprland and NVIDIA wait?
