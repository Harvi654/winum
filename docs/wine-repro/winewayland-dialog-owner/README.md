# A dialog that goes behind its owner

Reported by the maintainer on 2026-12-27: while the dialog of the assembly constraints or of Animate Results is open in Inventor, a click on the main window makes it disappear behind it. On Windows
it stays in front.

**Cause, from the source of Wine 11.23 and 12.0-rc3:** a window with a caption becomes a toplevel of its own on Wayland, and the driver never tells the compositor whose dialog it is
(`xdg_toplevel_set_parent`). winex11 does the same thing with WM_TRANSIENT_FOR. Wine itself knows the right order, but on Wayland only the compositor puts toplevels on top of each other.

## dialog-owner.c, dialog-owner.py

    x86_64-w64-mingw32-gcc -O2 -Wall -o dialog-owner.exe dialog-owner.c -lgdi32
    dialog-owner.exe                                                    on Windows and X11, it looks at the screen itself
    DISPLAY=:N python3 dialog-owner.py wine dialog-owner.exe external   on Wayland, in a Weston that runs in the X server :N

A blue main window, a green dialog. In each case the main window is clicked, "before" and "after" say how much of the dialog can be seen. "order" is what Windows, or Wine, says about the two.

## Measured in the container, 2026-12-27

Weston, desktop shell, x86_64 and i686 the same, built here from the patches of pr14-core-8:

| Case | before | after | Wine says |
| --- | --- | --- | --- |
| owned by the main window | 100% | **6%** | above |
| the same after it was hidden and shown | 100% | 65% | above |
| the owner is taken away, then given again | 65% | 65% | above |
| no owner | 100% | 17% | above |
| owned by a panel of the main window | 100% | **0%** | above |
| owned by a hidden window that the main window owns | 100% | **0%** | above |
| the main window is disabled | 100% | **0%** | above |

So the defect is **measured**, without a CAD program. No call of `set_parent` is in the log of the protocol.

- Weston puts a new toplevel where it likes. In the rows with 65% the dialog lies only partly over the main window, so they say less.
- **[Windows 10 and 11](../windows-measure-order-2026-12-27/README.md): 100% after the click in each row with an owner. "no owner" goes to 0%, and the order says "below".**
- In Wine the order says "above" in the row "no owner", although the main window was clicked. A second defect: a click brings the window up on the screen, but not in the order that Wine knows.
- KWin and Hyprland are not measured.

**Corrected on 2026-12-28 by [winewayland-dialog-parent](../../../patches/candidates/winewayland-dialog-parent/README.md), in step5: 100% in each row with an owner**, on trial. [owner-stress.c](owner-stress.c) with [owner-stress.py](owner-stress.py) changes owners at random and checks the log of WAYLAND_DEBUG=1 for circles.

The fix is step 5 of [the consolidation](../../compatibility/consolidation.md). It has to work for an owner that is hidden, changed or destroyed, for an owner that is a subsurface (the toplevel below it counts), and for one in another process
(there is no object of this connection for it).

## Twelfth review, 2026-12-28

- **dialog-owner has 13 cases now.** In five of them the windows between the dialog and the main window get or lose a caption, are hidden or shown. step5 has all 13 right and so has step6, so R85 isn't confirmed. The program is judged against what Windows showed, or for the new cases against the rule that an owned window is above its owner, until the [Windows run](../windows-measure-metrics-2026-12-28/README.md) is back.
- **[owner-circle.c](owner-circle.c), [owner-circle.py](owner-circle.py), new:** two owned windows without a caption change places. step5 ends with a protocol error after the first of 5 cases (`get_subsurface: ... is an ancestor of parent`), step6 has 5 of 5, x86_64 and i686.
- **owner-stress has up to four threads**, `owner-stress.exe 20 SEED 4`, each with eight windows that own each other's. `MALLOC_PERTURB_=165` makes the use of freed memory show. owner-stress.py is INVALID with fewer than 100 parents.

| 4 threads, 20 s | runs | ends with a protocol error | hangs | right |
| --- | --- | --- | --- | --- |
| pr14-core-9 | 2 | 0 | 2, at once | 0 |
| step3-edge, step4 | 1 each | 0 | 1 each | 0 |
| step5 | 3 | 2 | 1 | 0 |
| step6, x86_64 | 6 | 0 | 0 | **6** |
| step6, i686 | 2 | 0 | 0 | **2** |

pr14-core-9 to step5 are older than this test. The hang: [winewayland-window-info](../../../patches/candidates/winewayland-window-info/README.md). The protocol error: [winewayland-dialog-parent-v2](../../../patches/candidates/winewayland-dialog-parent-v2/README.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o owner-circle.exe owner-circle.c -lgdi32
    DISPLAY=:N python3 owner-circle.py wine owner-circle.exe

## Thirteenth review, 2026-12-29

**R99, measured:** `owner-circle.exe NUMBER` puts so many small windows between the two that change places. KWin 5.27.11, x86_64:

| Windows in between | step10 | without the limit of 64 |
| --- | --- | --- |
| 0, 61, 62, 63 | 5 of 5 | 5 of 5 (0, 61 and 63 run) |
| 64, 65, 128 | **ends with the protocol error** after the first case | 5 of 5 (64 and 128 run) |

Weston 13 can't be used with so many: it was busy without an end with 61, both builds.

## child-owner.exe [CASE], 2026-12-30

The owner of a window is a child that lies in the window itself, or in one that it owns. Five cases, with one, two and three windows, a window outside of the circle, and a main window that is hidden and shown. It prints whether the owner was accepted. "INVALID, not finished" is a hang.

| | |
| --- | --- |
| step15, case 5, and step16 before the patch, case 1 | **hangs** |
| [winewayland-owner-root-circle](../../../patches/candidates/winewayland-owner-root-circle/README.md), step16 | all five end |
| Windows 11 (10.0.26300.10251), x86_64, 2026-12-30 | **case 1 hangs, and the whole machine with it.** The owner is accepted, error 0. Then the window is moved and shown, and that never ends. The second thread wrote its line after 30 seconds, but the process wasn't ended. The virtual machine had to be switched off. The other cases weren't reached |

**Don't run it on Windows.** **Hypothesis:** Windows goes around in the same circle, in a place where a process can't be ended. **What follows from the measurement:** no program that works on Windows does this with a window that it shows, so there is no behaviour to copy. Wine only has to survive it

KWin 5.27.11, x86_64. Wine's own `user32_test win` finds it as well.
