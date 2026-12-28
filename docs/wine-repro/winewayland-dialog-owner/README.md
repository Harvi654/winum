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
