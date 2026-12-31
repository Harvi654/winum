# Keyed mutex that belongs to a handle, v4

Status: approved as a candidate in the fourth review, frozen
([answers](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v5.md)).
The Windows and KDE runs passed. Not in patches/series.
It replaces the frozen
[v3](../server-keyed-mutex-handle-owner-v3/README.md). The design is explained
on the page of [v2](../server-keyed-mutex-handle-owner-v2/README.md). The two
other candidates apply on top of it unchanged.

In plain words: v3 made the server tidy up after a killed program part. The
third review found three ways in which the tidying itself could do harm. All
three were real, and v4 removes them.

## What changed since v3

| Finding | Shown with v3 | Change |
| --- | --- | --- |
| R13 | With ntsync, a new event that got the handle value of a killed waiter was already signaled, or could not be set | The wait uses a server-side sync. ntdll cannot cache it, so nothing is left in the client |
| R14 | An unrelated event was closed | Handles are compared without their low two bits, which the server ignores everywhere else |
| R15 | wineserver used freed memory | The wait is kept while its thread is woken. Loops that end several waits start again after each one |
| R17 | not a defect of the patch | The Wine test prints each attempt, and says that it proves nothing about the order. [registered.c](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/registered.c) checks the order without a second attempt |

A wait that blocks now always goes through the server, also with ntsync. An
acquire of a free mutex never waited and does not change.

## Validation, 2026-12-25

| Level | State |
| --- | --- |
| L0 | applies without fuzz, local build without warnings. Package build in CI: see the workflow runs |
| L1 | the Wine test passes on Windows 10 and 11, x86_64 and i686, 0 failures |
| L2 | win32u d3dkmt test, container: 0 failures, both architectures. Neighbouring suites open |
| L3 | reuse.c, nested.sh (wineserver with AddressSanitizer) and registered.c: no wrong event, no error, nobody overtaken. key.c, close.c, handle.c, measure.c, handoff.c and timeout.c print the same as with v3 and Windows. K1-N4: see [review-v4.md](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v4.md) |
| L3 with ntsync | in a virtual machine with Linux 6.17: reuse.c shows no wrong event, both architectures. The new part of the Wine test fails with v3 and passes with v4, x86_64 |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |
| L5 | open |

## For the reviewer

1. mutex_wait_end() keeps the wait, and so its sync. Can the mutex or the
   process go away in a nested termination while a caller still uses it?
2. Is there another handle of the process that the server closes while ntdll
   may have it cached?
3. The handle table only changes a slot through close_handle(), which calls
   the callback. Is there another way to reuse the slot of a live wait?
