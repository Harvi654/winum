# Two threads change the same window, and the program hangs

Status: **trial**, waits for review. Not in patches/series. In step16, new. Found with the test for R117, not in the review. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: if two threads of a program change the size of the same transparent window at the same moment, the whole program could hang. Wine without our patches does it too.

## The problem

**Measured** with [ulw-threads](../../../docs/wine-repro/win32u-ulw-failed/README.md), three threads: Wine 11.23 without patches, step10 and step15 hang after some seconds. hang-report.py: a thread waits for the lock of the list of surfaces that it has itself. The trace has a crash in register_window_surface() before that.

## The fix

Each surface knows how often it was added and removed. So the order doesn't matter. No lock is held longer, and there is no new order of locks.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L3 | ulw-threads: 14002 calls (x86_64) and 15803 (i686) in 10 s without a crash or a hang |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: a race between two threads inside of Wine -->

## Open

- Not known from a CAD program.
- It adds a field to struct window_surface, so all graphics drivers have to be built with it. They are, in a normal build.
- A bug report for Wine can be written, ulw-threads.c is a public test.
