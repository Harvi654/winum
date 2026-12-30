# A mouse message that a thread has already, version 2

Status: **trial, in no build**. Waits for the numbers of Windows 10, for the tests of Wine and for review. Replaces [server-keep-last-mouse-message](../server-keep-last-mouse-message/README.md), answers R114. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: the last place of the mouse isn't lost, and the queue doesn't grow. Version 1 let it grow, and it was in step13, step14 and step15.

## The problem

Version 1 didn't merge into a message that has a number, and it got one as soon as a thread had looked at it, also if the thread didn't want it. Found by Codex in the source. **Measured** with [filter-queue](../../../docs/wine-repro/server-last-mousemove/README.md), a program that reads with a filter while the mouse moves:

| | waiting after 100 moves | after 1000 | time for 1000 |
| --- | --- | --- | --- |
| step10, without the patch | 1 | 1 | 0.12 s |
| **step15, version 1** | **100** | **1000** | **34.3 s** |
| version 2 | 1 | 1 | as step10 |

## The fix

The server counts for each message how often it was given to a thread and not refused.

## Validation

| Level | |
| --- | --- |
| L0 | builds here on step16 |
| L1 | missing. Windows 11: last-move lost 2 and 17 of 1000 turns of the wheel, no moves. Windows 10 didn't end, because of the test |
| L2 | not run |
| L3 | filter-queue: 7 ways to read, 1, 100 and 1000 moves, all right, x86_64 and i686. last-move: 0 of 2000 moves and 0 of 2000 turns lost |
| L4 | not run |

<!-- winum-test: l3-only: until Windows 10 was measured, then a test in user32 -->

## Open

- A thread that takes a message in a hook and never comes back keeps it from being merged. Then there is one message more.
- merge_unique_message() has the same pattern for other messages. Not looked at.
