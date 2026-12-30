# The picture of a layered window from the DC of a window, version 2

Status: **trial**, waits for review and for L4. Not in patches/series. In step16. Replaces [win32u-layered-source-dc](../win32u-layered-source-dc/README.md), answers R116. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: if a program gives a picture that can't be used, the window keeps the old one. Before, it was moved and became invisible.

## The problem

Found by Codex in the source, **measured** here on step15: with a DC that was deleted, a handle that isn't a DC, or the DC of a window that is gone, UpdateLayeredWindow() returned FALSE, and the window was at the new place, had the new size and showed nothing.

## The fix

The source is tried first: its mapping, the copy if it is the DC of a window, and whether the surface can be drawn to. If one fails, the call returns FALSE and nothing was changed.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L3 | [ulw-failed](../../../docs/wine-repro/win32u-ulw-failed/README.md): the three cases above are right, the other 15 as step15, x86_64 and i686. lock-stress source: no hang |
| L4 | not run |

<!-- winum-test: l3-only: until the measurement on Windows, then a test in user32 -->

## Open

- **Windows wasn't measured yet**, ulw-failed.exe is in the next package. That the window keeps its picture is our assumption.
- A source that exists but is too small, or a place outside of it, and a mirrored one: the call fails when it draws, and the window is at the new place without a picture, as in Wine 11.23. Not changed before Windows was measured.
- If the source is the DC of a window and only a part of it is outside, version 1 and 2 may differ from a bitmap.
