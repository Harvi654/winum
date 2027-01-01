# Review request: step30, and the whole series

**Answered on 2027-01-01,** see the [review of step30](review-step30.md).

[Guide](README.md) · [The review of step26 and its answers](review-step26.md) · [One build from both sides](consolidation.md)

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, nothing is asked to be. Findings continue at R158.

Commits: `6effe815..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step30,** run 53160074321, commit 188ecbac, 166 patches, series 81bbbe46cdb7. **step26,** commit 6effe815, stays the frozen reference.

**Measured** = a test shows it. **Source** = read, not made to happen. **[?]** = neither.

## Part 1: what is new since step26

| Patch | For | What to look at |
| --- | --- | --- |
| [winewayland-lost-release-v6](../../patches/candidates/winewayland-lost-release-v6/README.md), was v5 | R150 to R153 | what stays wrong if the server has no memory and a process stands still |
| [win32u-one-state-update-v2](../../patches/candidates/win32u-one-state-update-v2/README.md), was v1 | R157 | the change of another thread between a failed message and the next one |
| [win32u-layered-copy-memory-v2](../../patches/candidates/win32u-layered-copy-memory-v2/README.md), was v1 | R156 | the comparison of the whole format before the copy, and the way back to GDI for another one |
| [win32u-foreign-cursor-names-v6](../../patches/candidates/win32u-foreign-cursor-names-v6/README.md), was v4 | R154 | its test passed on Windows 10 and 11 |
| [winewayland-warp-no-pointer](../../patches/candidates/winewayland-warp-no-pointer/README.md) | found by L2 | a fault of Wine 11.23 without a mouse |
| [win32u-scaled-surface-target](../../patches/candidates/win32u-scaled-surface-target/README.md) | found by L2 | a fault of Wine 11.23, a use after free. **The order of the locks:** the target is released after the surface is unlocked. L3 only, [why](../../patches/candidates/win32u-scaled-surface-target/README.md) |
| [comctl32-toolbar-wrap-width](../../patches/candidates/comctl32-toolbar-wrap-width/README.md) | found by L2 | a fault of Wine 11.23. Measured and tested on Windows 10 and 11. **Vertical toolbars are left out on purpose** |

## What was measured

| | Result |
| --- | --- |
| [L2, paired, Wayland](review-step26.md#the-third-run-wayland-only) | 68 units with the series of step29. 5 with new failures, each explained. 6 can't be compared: dxgi and opengl32 end only with the series, d3dkmt on neither side |
| L2, paired, X11 | only for the series of step26. Not repeated |
| L2 of comctl32-toolbar-wrap-width | here only, Weston, [four units](../../patches/candidates/comctl32-toolbar-wrap-width/README.md#validation). It came after the last paired run |
| [L4 of step30](review-step26.md#l4-of-step30) | Inventor 2027 with DirectX 12 and 11, AutoCAD 2027 twice, all right. KDE, kwin 6.8.4, radv |
| Save, close, start again, open again | confirmed in words, with step28 |
| [Exit code 96 of AutoCAD](../wine-repro/program-exit-code/README.md) | **the whole code is 0xF060,** the value of SC_CLOSE, given to ExitProcess() by the program itself. No crash, no recovery is offered |

**Not done:** NVIDIA, Hyprland, scales of 1.25 and 1.5, two seats, a week of use (L5).

## Part 2: the whole series

89 of the 166 patches are the released ones. The other 77, numbers 90 to 166 in [LIST.tsv](../../patches/candidates/consolidated/LIST.tsv), 11 of them from pull request 14, in seven areas. Each can be read by itself:

| Area | Patches | Numbers |
| --- | --- | --- |
| 1. Pictures between processes, keyed mutex, fences | 19 | 90, 99, 101 to 112, 114 to 116, 147, 153 |
| 2. Place, order and clipping of GPU areas | 8 | 91, 92, 117 to 119, 128, 131, 137 |
| 3. State, frame and size of windows | 12 | 94 to 96, 98, 100, 129, 130, 134, 138, 159, 160, 163 |
| 4. Owners, popups, dialogs | 7 | 93, 113, 133, 145, 148, 150, 161 |
| 5. Mouse, cursor, keyboard | 14 | 121, 122, 132, 135, 139, 141 to 144, 149, 156 to 158, 164 |
| 6. Layered and scaled windows | 8 | 97, 136, 140, 146, 151, 152, 162, 165 |
| 7. The others | 9 | 120, 123 to 127, 154, 155, 166 |

Asked for each area: does the sum of the patches do one thing in one place, or do two of them correct each other? Is a lock taken in another order than elsewhere? Does anything depend on one program or one compositor? Which patches should be one before they go into patches/series?

## Where we are least sure

1. **Areas 3 and 5 have the most corrections of corrections.** [winewayland-lost-release](../../patches/candidates/winewayland-lost-release-v6/README.md) is at its sixth version.
2. **get_driver_window_surface()** gives the target of a scaled surface without a lock. **[?]** Source only, no fault was seen.
3. **sway:** it refuses the maximized state, and Wine keeps the size of a maximized window. [Two ways](../wine-repro/winewayland-max-place/README.md#two-ways-to-correct-it) are written down, none is chosen. Hyprland is to be measured first.

## Asked

1. Findings for part 1. Can step30 take the place of step26 as the reference?
2. Is the exit code 96 settled for a release? We say yes. Whether AutoCAD's helpers end by themselves isn't measured, the project's launcher ends them.
3. Part 2, area by area, in any order. We propose to begin with 1, 3 and 5.
4. Is another paired X11 run needed before an approval? X11 isn't tested in the programs any more.
