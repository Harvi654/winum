# A program isn't stopped by our own messages

Status: **candidate**, waits for review. In step26, then replaced by [version 2](../win32u-one-state-update-v2/README.md), not in patches/series, not in step24 and step25. For the regression that the [review of step16](../../../docs/compatibility/review-step16.md) led to (R128).

In plain words: when a window gets another owner, Wine sends itself a note to update it. If another part of the program changed the owner all the time, the notes came faster than they were read, and the program did nothing else. Now there is one note at a time.

## The problem

Measured with [owner-storm](../../../docs/wine-repro/winewayland-lock-stress/README.md), 8 s without a pause between the changes, x86_64 in Weston, i686 in KWin. The number of times that the first thread got to move its window:

| Threads that change | Wine 11.23 | step25's code | with the patch |
| --- | --- | --- | --- |
| 1, x86_64 | 13601 | **0** | 9815 |
| 3, x86_64 | 8044 | **0** | 1317 |
| 3, i686 | not run | not run | 662 |

Vanilla posts nothing when the owner changes. The message there is ours, and is needed: the window has to get its place above the new owner. update_window_state() of vanilla posts the same message from other threads, and is covered too.

## The fix

A mark at the window, set when the message is posted and taken away when it is handled, before the state is read. It is in NtUserPostMessage(), the one place that the messages of win32u and of the driver come through.

## Validation

| Level | |
| --- | --- |
| L0 | applies with --fuzz=0, the changed DLL builds here without a warning. The full build is step26 |
| L1 | nothing to measure, the message is Wine's own |
| L2 | user32 win: the same failures. msg: the same in two rounds of three. In one the clipboard was held by its manager for a moment, 10 failures more (msg.c:18891 to 18915) |
| L3 | the table. **[owner-last](../../../docs/wine-repro/winewayland-lock-stress/README.md): the last owner is the one that the compositor knows in 108 of 108 rounds** (KWin, Weston), and no message of the program is missing or out of order. The longest PeekMessage() 10 ms, before 36. dialog-owner 13 of 13 (Weston), owner-circle 5 of 5, owner-stress with windows that are destroyed, all-stress (KWin) |
| L4 | **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01. Nothing was tried for this fault alone |

<!-- winum-test: l3-only: WM_WINE_UPDATEWINDOWSTATE is an internal message of Wine -->

## Open

- A post that fails lost the change of another thread: **measured on 2027-01-01,** corrected in version 2.
- Threads of **another process** that change something without a pause aren't held back. Only the process of a window can change its owner here.
- No program is known that did this.
