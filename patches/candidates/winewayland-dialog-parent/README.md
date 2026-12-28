# A dialog stays above its owner

Status: **trial**, reviewed (R79 to R92). **Replaced by [v2](../winewayland-dialog-parent-v2/README.md) in step6, after the review.** Not in patches/series. In step5. After winewayland-release-after-drag. Step 5 of the [plan](../../../docs/compatibility/consolidation.md).

In plain words: a dialog with a caption is a window of its own for the desktop. Nobody told the desktop that it belongs to Inventor's window, so it went behind it at the first click there. Now it is told.

Reported by the maintainer in Inventor (the dialog of the assembly constraints, Animate Results).

[dialog-owner](../../../docs/wine-repro/winewayland-dialog-owner/README.md), how much of the dialog is seen after a click on the main window, Weston:

| Case | before | with the patch, x86_64 and i686 | Windows |
| --- | --- | --- | --- |
| owned by the main window | 6% | **100%** | 100% |
| hidden and shown | 65% | **100%** | 100% |
| the owner is taken away, then given again | 65% | **100%** | 100% |
| owned by a panel of the main window | 0% | **100%** | 100% |
| owned by a hidden window that the main window owns | 0% | **100%** | 100% |
| the main window is disabled | 0% | **100%** | 100% |
| no owner | 17% | 17% | 0%, goes behind |

owner-stress.exe changes the owners of eight windows at random for 20 seconds. owner-stress.py checks the log of the protocol: four runs, 448 to 581 parents, chains of up to 5, **no** broken rule. Without the part that takes away the old link: 6 circles.
Weston went on with them, the protocol allows a compositor to end the program.

hit-paths, child-order, frame-switch, ancestor-clip and edge-drag as before. L1: the driver has no counterpart on Windows. What Windows shows in the same cases [was measured](../../../docs/wine-repro/windows-measure-order-2026-12-27/README.md).

**Inventor with step5, KDE, 2026-12-28, DirectX 11 and 12: the dialogs stay in front.** AutoCAD: all right too.

## Open

- **Hyprland.** KWin may put a dialog with a parent in the middle of it, and leave it out of the task bar.
- An owner in another process is passed over. xdg-foreign could name it.
- A click raises a window on the screen, but not in the order that Wine knows (the row "no owner").
- The desktop isn't told that a dialog is modal.
