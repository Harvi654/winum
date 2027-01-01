# Review of step31

[Guide](README.md) · [What was asked](review-request-step31.md) · [Review of step30](review-step30.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step31, 2027-01-01. Its decision: **step31 takes the place of step30 as the main reference for tests** and isn't changed. step30 is the stable one before it, step26 stays as the old build for comparison. R158 to R168 are closed or documented as limits. New corrections go into the next builds. **Nothing is approved for patches/series.**

"Measured" means that the fault was seen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R169** | an image that the server refuses to take is lost, and the program that draws waits for it | **Measured,** with a server that refuses three times: 6 of 12 pictures, then the program waits for ever. Now all are drawn, also if everything is refused, x86_64 and i686 | corrected, [win32u-swapchain-lost-image](../../patches/candidates/win32u-swapchain-lost-image/README.md). Open: the end of a swapchain with a refused lock doesn't wake a waiter (source) |
| **R170** | the image can't be opened **and** can't be given back | **Measured:** each time a new swapchain, 9 in all, and the window shows the wrong picture or none. Now it keeps its picture and makes a new one only after several failures, 3 in all | corrected, [win32u-swapchain-import-failed-v2](../../patches/candidates/win32u-swapchain-import-failed-v2/README.md) |
| **R171** | the mutex of the mouse is set up in two steps | **Measured** with the process stopped between them: 5 of 6 right before, 6 of 6 now. 8 kinds of trouble with 20 000 orders each: 0 wrong | corrected, [winewayland-lost-release-v8](../../patches/candidates/winewayland-lost-release-v8/README.md) |
| **R172** | the page says more about that model than it can show | agreed, the page is corrected | documented |
| **R173** | which image had failed | **Measured:** all 8 failures were image 0. It was taken 24 times, queued 16, taken back 8 and returned 16, so nothing is missing. The page had it wrong | documented |
| **R174** | the numbers of a CAD run don't say what became of each image | [images-report.py](../wine-repro/winewayland-inventor/images-report.py) accounts for each one, also in the logs that are there already. [l4.sh](../wine-repro/winewayland-inventor/l4.sh) prints it | done, waits for the next run |

The review also asks to say about R159 and R160 that the 0.88 s are the result of that experiment and no guarantee of a maximum. [Done](review-step30.md#the-findings).

## Found on the way

| | | |
| --- | --- | --- |
| A layered window is cut off after a change of the mode | a candidate of its own, as the review wants. 5 of 5 in KWin, Weston and X11 | [win32u-layered-flush-order](../../patches/candidates/win32u-layered-flush-order/README.md), since step32 |
| Two monitors are reported at the same place | **a fault of Wine 11.23,** found as the test for the second monitor couldn't run | [win32u-one-mode-position](../../patches/candidates/win32u-one-mode-position/README.md), since step33 |

## The two tests

- **[The states of a window](window-state-machine.md),** for patches 95, 96, 98, 138, 159 and 160, in KWin, Weston, labwc and two kinds of sway. Five faults, **all of them also in Wine 11.23.** Three were seen in the maintainer's Plasma too, and Windows has none. These three are corrected in step34, the other two are open.
- **[Small windows with a hidden owner](../wine-repro/winewayland-popup-target/README.md),** T1 to T10. Right in Weston in 18 of 18, in KWin and labwc in 15 of 18, and the three are a limit of Wayland. Wine 11.23 shows such a window never.

[Both were run on Windows 10 and 11](../wine-repro/windows-measure-windows-2027-01-02/README.md#results). In the first each step ends as the program wanted, in the second 17 of 18 as expected, and the 18th was a fault of the test.

## step32 to step34

| | | Patches, series | Run |
| --- | --- | --- | --- |
| step32 | R169, R170, R171, the layered window | 169, d2300a109aef | 53188858040, commit 20a6e777 |
| step33 | and the place of the second monitor | 170, 98a03e49bc83 | 53192233612, commit 9589290f |
| step34 | and the three faults of the states | 173, ae468c410979 | see [consolidation](consolidation.md#what-the-test-builds-are) |

**X11 (L2) for step32,** run 53188858019: nothing new but the two that are [known](review-step30.md#l2-of-step31-x11). step33 runs. step34 changes only winewayland, so it needs no run of its own.

Here, without a graphics card, step33 against step32: user32 monitor with one monitor the same, sysparams 9 failures less, d3dkmt without a failure, win with no new one. [Two monitors](../../patches/candidates/win32u-one-mode-position/README.md#validation) are another matter, that page has it.

Use **step34** for the test in the programs. If something is different with windows that are maximized or minimized, compare with step33, that is the same without these three patches.

## What comes next

1. Both programs with step34, and the second version of the Windows package.
2. X11 on GitHub for step33, by itself. Under Wayland the whole paired run **once, with the final series**.
3. NVIDIA and Hyprland, 125 and 150 %, two monitors. Then the two open faults of the [table](window-state-machine.md#what-isnt-right-and-why) can be decided.
4. The final order by topic with the same source tree, L5, the last release on 11.23, Wine 12.0, SOLIDWORKS.
