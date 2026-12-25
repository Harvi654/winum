# Keyed mutex that belongs to a handle, v2

Status: reviewed, **changes requested**
([R08, R10 to R12](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v3.md)).
Frozen for comparison and replaced by
[v3](../server-keyed-mutex-handle-owner-v3/README.md). Not in patches/series. It replaces the frozen
[v1](../server-keyed-mutex-handle-owner/README.md).

In plain words: programs queue for a shared lock. Before, Wine rang one bell
for the whole queue, and the first program had to pass the message on. If it
died, the others never heard it. Now everyone in the queue has their own
bell, and Wine writes down the answer for each of them at once.

## What changed since v1

| Finding | Change |
| --- | --- |
| R01 | Closing a handle ends the waits through it with STATUS_ABANDONED, as on Windows. The client collects the result by its wait handle and never uses the mutex handle again |
| R02 | No relay. The server decides the result of each waiter when the mutex is released, abandoned or closed |
| R06 | Stronger Wine test: pending waits, unique event names, quoted path, no endless waits, release from another thread, close during a wait |
| Runtime data | A failed request no longer writes it, as on Windows |

A released mutex now goes straight to the first waiter for its key, even if
that thread does not run yet. A waiter whose thread has ended is skipped.
Until the waiter runs, the mutex is only reserved: nobody can release it
through that handle, and closing the handle abandons it. All of this is
measured
([handoff.c](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/handoff.c)).
The patch header still calls the case of a killed thread assumed. It was
measured afterwards and confirmed. The header stays as it is, so that the
file is the one the KDE run tested. Correct it with the next change.

## Validation, 2026-12-25

| Level | State |
| --- | --- |
| L0 | applies without fuzz after the K1 trial stack. Local build of wineserver, ntdll.so and win32u without warnings. Package build in CI |
| L1 | [measurements](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v2.md) done on Windows 10 and 11. The Wine test passed there, both architectures: 1239 tests, 0 failures, 2 skipped |
| L2 | win32u d3dkmt test, container, both architectures: 0 failures with the patch. Without it 25 and 24, all in the new functions (before the handover test was added). Neighbouring suites open |
| L3 | measure.c, handle.c, close.c and handoff.c print exactly the Windows output, data included. relay.c: no missed wake in 280 rounds per architecture |
| L4, L5 | open |

The container has no GPU and no /dev/ntsync.

## For the reviewer

1. mutex_wait_end() leaves the list and sets the status in one place. Can a
   wait be in the list twice, or be destroyed while linked?
2. mutex->granted and wait->mutex point at each other until the waiter
   collects. Is there a path that clears only one? A thread that is killed
   before that leaves the mutex locked by its handle (measured).
3. The client holds d3dkmt_lock during a server request that never blocks.
   Is there a lock order problem?
4. The wait object keeps its thread, not its process. The process pointer is
   only compared while the wait is linked, and closing the process's handles
   ends the wait first.
5. d3dkmt_mutex_destroy() asserts that nobody waits. Every wait ends when
   its handle is closed. Is there a way around that?
