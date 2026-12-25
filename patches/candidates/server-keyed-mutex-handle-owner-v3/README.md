# Keyed mutex that belongs to a handle, v3

Status: candidate, waits for review. Not in patches/series. It replaces the frozen
[v2](../server-keyed-mutex-handle-owner-v2/README.md), whose page explains
the design. The two other candidates apply on top of it unchanged.

In plain words: programs queue for a shared lock. If one of them was killed
in the queue, Wine kept its place, its bell and its name until the whole
program ended. Now it clears them at once, as Windows does.

## What changed since v2

| Finding | Change |
| --- | --- |
| R08 | Each thread has a list of its waits. When it ends, the server ends them and closes their handles. A mutex that was already given to it stays locked by its handle and is **not** abandoned |
| R10 | The reply is prepared before the mutex changes hands. A collected wait hands over the buffer it already has, which cannot fail |
| R11 | Wine test: parameters live as long as their thread, a stuck thread is reported and left alone, the suspended threads are in their own process, and a waiter that was suspended too early is tried again |
| R12 | nothing. Windows behaves as Wine already did |

The wait no longer refers to its thread, and no code asks whether a thread
has ended.

## Validation, 2026-12-25

| Level | State |
| --- | --- |
| L0 | applies without fuzz, local build without warnings. Package build in CI passed |
| L1 | all values [measured](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v3.md) on Windows 10 and 11. The Wine test passed there, both architectures: 1216 tests and 46 in the handover process, 0 failures, 2 skipped (software renderer) |
| L2 | win32u d3dkmt test, container: 0 failures, both architectures, also three times each with eight busy processes on four cores. Neighbouring suites open |
| L3 | measure.c, handle.c, close.c, key.c, handoff.c and timeout.c print the Windows output. leak.c: nothing stays behind. relay.c: no missed wake. alloc.c: a failed request leaves the mutex free. K1-N4: all seven scenarios pass in the container, and on KDE Wayland with an AMD GPU (fourteen of fourteen) |
| L4, L5 | open |

The container has no GPU and no /dev/ntsync.

## For the reviewer

1. end_d3dkmt_mutex_waits() runs in kill_thread() after the thread's own
   waits ended, and before the process closes its handles. Is there a path
   that ends a thread without it?
2. The wait stores its own handle value and forgets it in the close_handle
   callback. Can the server still close a handle that was reused?
3. A mutex whose reply could not be allocated stays free, but waiters behind
   it are not served by that. They were not before either. Is that right?
