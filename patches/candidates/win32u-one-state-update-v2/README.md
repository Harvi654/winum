# A program isn't stopped by our own messages, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) in place of [version 1](../win32u-one-state-update/README.md), which stays as it is in step26. Not in patches/series. The problem and the fix are described there.

In plain words: several threads may rely on one note that a window has to be updated. If that note got lost, the others were never told. Now it is written again for them.

## What was wrong with version 1

R157 of the [review of step26](../../../docs/compatibility/review-step26.md). Thread A marks the window and posts the message. Thread B changes the window too, sees the mark, and returns with success. Then the server refuses the message of A. The mark was taken away, and nobody told the window of B's change.

**Measured** with [owner-refused](../../../docs/wine-repro/winewayland-lock-stress/README.md): the last owner was wrong in 6 of 6 rounds. Now in 0 of 6.

## The fix

A second mark, WIN_STATE_UPDATE_AGAIN: another thread has relied on the message. If the message fails and the mark is there, it is posted again. Without the mark the failure is returned to the caller, as before. Both marks are taken away when the message is handled, before the state is read.

The thread tries again only if somebody relied on the message meanwhile, so it doesn't loop by itself.

**The limit,** R159 of the [review of step30](../../../docs/compatibility/review-step30.md). This page said that the last one gets the failure if the server refuses for good. That isn't generally so. If the second try is refused too, the thread that tried gets the failure, and the other one, which has relied on it, was told that all is well. **Measured:** with two refusals in a row the last owner is wrong in 6 of 6 rounds, until the window is changed again. Left as it is: the server refuses a message only if it has no memory, and in Wine 11.23 each refused message loses its update.

**The loop ends,** R160. It goes on only while the server refuses and other threads keep changing the window. With three such threads and 3 s of refusals the longest call took 0.88 s, and no thread hung, see [owner-refused](../../../docs/wine-repro/winewayland-lock-stress/README.md#more-than-one-refusal-2027-01-01).

## Validation

| Level | |
| --- | --- |
| L0 | applies with --fuzz=0, the changed DLL builds here without a warning. The full build is step27 |
| L1 | nothing to measure, the message is Wine's own |
| L2 | not yet with this version. Run 53070043084 compares the series of step26, which has version 1 |
| L3 | owner-refused 0 of 6 wrong (KWin x86_64 and i686, Weston i686), with the test patch. owner-last: the last owner is right in 60 of 60 rounds (KWin, Weston), no message missing, the longest PeekMessage() 10 ms. dialog-owner 13 of 13, owner-stress (Weston), all-stress (KWin), x86_64 |
| L4 | **right in Inventor (DirectX 12, then 11) and AutoCAD with step28,** KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l3-only: WM_WINE_UPDATEWINDOWSTATE is an internal message of Wine -->

## Open

- A refusal only happens if the server has no memory, or the thread of the window is ending.
- Threads of another process that change something without a pause aren't held back.
