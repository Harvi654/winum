# A window whose owner is never shown, version 2

**In the consolidated build this is a part of [winewayland-hidden-owner-v3](../winewayland-hidden-owner-v3/README.md)**, with the same code.

Status: **trial**, waits for review and for L4. Not in patches/series. In step16. Replaces [winewayland-hidden-owner](../winewayland-hidden-owner/README.md), answers R118, R119 and R120. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: AutoCAD's small menu windows are at their place, as before. Now the program isn't asked anything while Wine looks for the place, and windows with a title aren't touched.

## The problem

Found by Codex in the source. **Measured** here on step15 with the new cases of [popup-place](../../../docs/wine-repro/winewayland-popup-place/README.md):

- v: the program hid the small window when Wine asked it about the point. The window wasn't on the screen, and the program got a message that Windows doesn't send there.
- u: a window with a caption was placed as a part of the window below.
- z: the window below went with its thread, and the small one was gone from the screen too. Not in the review, found with the test.

w, the window below becomes a part of another one, was right on step15 too. So R120 is a correction of the source, not of something seen.

## The fix

The windows of this process are looked through from the top, and only their rectangles are compared. A window with WS_EX_TRANSPARENT is passed over. A window of another process is passed over too: it can't be a parent on Wayland, and nobody tells whether it is really above. The chain of windows below is followed with the data of all windows locked, and each link is checked.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L3 | popup-place, the eleven cases p to z: right in KWin 5.27.11 (x86_64) and Weston (i686). step15: u, v and z wrong. a to m are as before |
| L4 | not run |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- A window with holes (region, transparent picture) counts with its whole rectangle.
- A window of another process between the two, see above. win32u itself would find nothing then.
- Case t is as before: the window below is hidden and shown again, and the small one is behind it.
- L4: the menus of the status bar and the tools of AutoCAD.
