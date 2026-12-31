# A menu over a window that was never drawn

**In the consolidated build this is a part of [winewayland-hidden-owner-v3](../winewayland-hidden-owner-v3/README.md)**, with the same code.

Status: **trial**, waits for review and for L4. Not in patches/series, in step21. Applies after [winewayland-hidden-owner-v2](../winewayland-hidden-owner-v2/README.md). Answers R125 of the [review of step16](../../../docs/compatibility/review-step16.md).

In plain words: some menus don't say on which window they lie, so the driver looks for the one below them. If a window of which nothing can be seen was in between, it stopped there, and the menu wasn't shown at all.

## The problem

Found by Codex in the source, **measured** here with [popup-place](../../../docs/wine-repro/winewayland-popup-place/README.md#a-window-between-2026-12-31) case A on step20, in KWin and Weston: a layered window that was made and shown, but never drawn, covers the corner of a small window with a hidden owner. Neither the small window nor the menu on it is on the screen. Vanilla Wine 11.23 shows none of the four new cases.

Such a window has a surface, but no role, so it can't be a parent. The search ended at the first window that covers the point all the same.

## The fix

A window without a role is passed over, as one of another process already was. Everything else that covers the point still ends the search.

Not changed on purpose: a window that has a role but no toplevel below it, which is on the way to be made or to go away. That one must not be passed over, or the menu would be put on a window further below.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step20 with --fuzz=0, the driver builds here. The build is step21 |
| L1 | nothing to measure: a window needs no parent on Windows |
| L2 | the driver has no tests |
| L3 | popup-place A to D: all right in Weston (x86_64) and KWin 5.27.11 (i686), A was missing before. a to z: the same as step20, line for line (Weston, x86_64). dialog-owner 13 of 13 (x86_64), owner-circle 5 of 5 (i686), Weston. below-storm: right in 39 of 39, see [there](../../../docs/wine-repro/winewayland-popup-place/README.md#the-window-below-changes-all-the-time-2026-12-31) |
| L4 | not run. No CAD program is known to do this |

<!-- winum-test: l3-only: which surface is the parent of another one has no counterpart on Windows -->

## Open

Nothing known.
