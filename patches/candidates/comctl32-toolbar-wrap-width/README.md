# A toolbar begins a new row too early

Status: **candidate**, its test passed on Windows 10 and 11. In the [consolidated series](../consolidated/README.md) since step30, not in patches/series.

**Since step31 [comctl32-toolbar-wrap-width-v2](../comctl32-toolbar-wrap-width-v2/README.md) takes its place.** This version stays as it is.

In plain words: a toolbar with more buttons than fit into one row puts the rest into the next one. Windows looks at how wide the whole window is, with its frame. Wine looked only at the inside, which is narrower, so sometimes a button went to the next row although Windows keeps it.

## The problem

Found by the [paired tests of Wine](../../../docs/compatibility/review-step26.md#l2-the-tests-of-wine): comctl32 toolbar, lines 1550 and 1552, failed since [win32u-padded-border-v2](../win32u-padded-border-v2/README.md) gives a window the frame of Windows. With the thin frame before, the inside of the window happened to be wide enough. Wine 11.23 has the fault too.

**[?]** That a user sees it: a toolbar directly in a window with a frame, without a rebar, that is full to within a frame's width. Nobody has reported it.

## What Windows does

[Measured](../../../docs/wine-repro/comctl32-toolbar-wrap-width/README.md) on Windows 10 and 11, common controls 5 and 6, x86_64 and i686, all eight the same:

| The toolbar | wraps by |
| --- | --- |
| takes its width from the parent | the width of the parent's **window,** whatever its frame, scroll bar or margins are |
| has CCS_NORESIZE or CCS_NOPARENTALIGN | its own width |

The toolbar itself is as wide as the client area, so the last button of a row can be cut off by the frame's width. That is what Windows does.

## The fix

TOOLBAR_WrapToolbar() takes the width of GetWindowRect() of the parent for the first kind. The second kind stays as it was. Vertical toolbars stay as they were too, see below.

## Validation

| Level | |
| --- | --- |
| L0 | applies to the consolidated series and to the released one, --fuzz=0. The full build, both architectures: step30, run 53160074321 |
| L1 | **passed,** 11907 tests, 0 failures, Windows 10 and 11, x86_64 and i686, 2027-01-01, [windows-l1-toolbar](../../../docs/wine-repro/windows-l1-toolbar-2027-01-01/README.md#results) |
| L2 | Weston: toolbar 11907 tests, 0 failures, x86_64 and i686, without the patch 37 failures. rebar, propsheet and misc as before, x86_64 |
| L3 | wrap-parent in Wine against Windows: of the horizontal toolbars, 300 lines of 5 kinds are the same. wrap-width as before |
| L4 | step30, 2027-01-01, the maintainer: Inventor 2027 with DirectX 12 and 11 and AutoCAD 2027 all right. Nobody saw the fault itself in a program |

<!-- winum-test: l1 -->

## Open

Differences of Wine 11.23 that were measured and aren't corrected here:

- CCS_NOPARENTALIGN without CCS_NORESIZE: on Windows the toolbar keeps its own width, in Wine it gets the one of the parent. It wraps by its own width in both.
- CCS_VERT without separators: Windows gives it a width of its own (48, 26 and 64 in the measurement) and wraps by the window of the parent. In Wine it is as wide as the client area and wraps by that. Changing only the wrapping would not make it right, and Inventor's palette is a vertical toolbar that works now.
- [Three more](../../../docs/wine-repro/comctl32-toolbar-wrap-width/README.md#other-differences-that-wrap-widthc-showed).
