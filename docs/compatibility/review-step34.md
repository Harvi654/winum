# Review of step34

[Guide](README.md) · [What was asked](review-request-step34.md) · [Review of step31](review-step31.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step34, 2027-01-01. Its decision: **step34 may take the place of step31 as the main reference for tests,** and isn't changed. **The series isn't closed yet,** R175 and R176 had to be corrected first. Kept for comparison: step26 (the older combined build), step31 (before the new corrections), step33 (step34 without the three changes of the states). **Nothing is approved for patches/series.**

"Measured" means that the fault was seen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R175** | the answer to wl_display.sync may be handled before it has a listener | **Measured** with a pause in that moment: 7 of 17 checks wrong, 0 now with the same pause | corrected, [winewayland-quick-state-changes-v2](../../patches/candidates/winewayland-quick-state-changes-v2/README.md) |
| **R176** | a config that waits when the window is minimized is dropped, and none has to follow | **Measured:** it was never acknowledged. Two marks now, one for the state and one for bringing the window back | corrected, [winewayland-minimized-stays-v2](../../patches/candidates/winewayland-minimized-stays-v2/README.md) |
| **R177** | the order tells only what is surely old, and the commit for a fixed size is on the wrong side of the mark | **Measured:** maximized, normal, maximized. The commit comes first now. The rest is a limit of the protocol, [case 4 and the gap](../wine-repro/winewayland-config-order/README.md#a-gap-that-stays) | corrected, [winewayland-fixed-size-maximized-v2](../../patches/candidates/winewayland-fixed-size-maximized-v2/README.md), and a limit |
| **R178** | a config is marked before it is sure that the request can be | agreed, source | corrected with R175 |
| **R179** | a new swapchain can come before all three images are lost | agreed, [the page is corrected](../../patches/candidates/win32u-swapchain-import-failed-v2/README.md#what-is-different). The code stays | documented |
| **R180** | a swapchain that ends with a refused lock can't tell the other process, a hypothesis | **Measured.** Not in the way of the example, but if the window gets another size and its old one back, [the program that draws waits for ever](../wine-repro/wayland-k1/lost-image.md#the-swapchain-ends-and-nobody-is-told-r180) | corrected, [win32u-swapchain-destroy-refused](../../patches/candidates/win32u-swapchain-destroy-refused/README.md) |
| **R181** | the position is copied also if there is none | the callers were read, nothing changes for them. It is conditional now | corrected, [win32u-one-mode-position-v2](../../patches/candidates/win32u-one-mode-position-v2/README.md) |

R175 to R177 were measured with [a small compositor that does what it is told](../wine-repro/winewayland-config-order/README.md).

## Commands for a minimized window

The review wanted Windows measured before the decision. [It is](../wine-repro/win32u-minimized-commands/README.md#windows): Windows 10 and 11, both architectures, the same in all 168 cases. The rule is clear and the change is narrow, so it is corrected before the series of 11.23 is closed, in win32u, as [win32u-minimized-commands](../../patches/candidates/win32u-minimized-commands/README.md). Its test passes on Windows 10 and 11.

## Found on the way

[winewayland-restored-config](../../patches/candidates/winewayland-restored-config/README.md): a window that is maximized by the user while it is minimized came back with the small size for its program. In Wine 11.23 too.

## step35

step34 with the four new versions and the three new patches, 176 patches, series e59507bee494.

## Tests of step35

Here, x86_64, without a graphics card, with the same code in a local build. Compared with step34.

| | |
| --- | --- |
| [The states of a window](../wine-repro/winewayland-window-states/README.md) | KWin 5.27, labwc, Weston, KWin with two monitors, i686 in KWin: 0 wrong. sway 11, sway with tiles 7, as before |
| the same with the task bar | KWin and labwc: 9 of 9 steps |
| quick changes, 60 rounds | KWin and Weston 0 wrong. labwc 6, the refusal that is known |
| [The order of requests and answers](../wine-repro/winewayland-config-order/README.md) | 17 of 17 without a pause and with 100 ms. With 20 ms one check is wrong in two of four runs, [a gap that stays](../wine-repro/winewayland-config-order/README.md#a-gap-that-stays) |
| user32 win (KWin), msg (Weston) | no new failure. The new test 239 of 239 |
| Dialogs, windows on the screen, edges | 12 of 13 (the other one can't be judged in KWin), 9 of 9, 8 of 8, as before |
| Moving, releases, splitters, a circle of owners, the limits of the mouse | 4 of 4, 8 of 8, 5 of 5, 24 of 24. Small windows with a hidden owner: Weston 18 of 18, KWin and labwc 15, the same lines as step34 |
| Other programs' windows | sixteen cases of [cycles.c](../wine-repro/wayland-k1/cycles.c), with and without faults: all end, no handle is left |
| X11 (L2), run 53213337084, both architectures | 118 units. 4 with new failures, the same ten lines of msg and line 843 of sysparams as [with step31](review-step30.md#l2-of-step31-x11), **none of them a fault**. 14 with fixed ones, now also the new test of the minimized window in user32 win. The run is marked as failed because there are differences |
| L1 | [Windows 10 and 11](../wine-repro/windows-l1-minimized-2027-01-02/README.md#result), x86_64 and i686: 239 tests, 0 failures |
| L4 | waits for the maintainer |

## Not done

- **The test that puts a change of the region, the transparency and the size together,** for win32u-layered-flush-order, [is written](../wine-repro/win32u-layered-format/README.md#three-changes-at-once). Region and size are right in all six orders, and Wine sends the transparency right. No fault found. The picture with the transparency wasn't seen yet, the compositors here lack the protocol for it.
- Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors: wait for a tester with such a computer.
- **Fault d** after Hyprland. **Fault e** is only recorded, Windows has to be measured first.
- The whole paired run under Wayland, when the series is closed.
