# Keyed mutex that belongs to a handle, v2

Status: candidate, waits for a second review and the Windows run of its Wine
test. Not in patches/series. It replaces the frozen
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
Windows fits this (a first waiter killed right after the release left the
mutex abandoned in all 160 rounds) but does not prove it.
[handoff.c](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/handoff.c)
decides it.

## Validation, 2026-12-25

| Level | State |
| --- | --- |
| L0 | applies without fuzz after the K1 trial stack. Local build of wineserver, ntdll.so and win32u without warnings. Package build in CI |
| L1 | [measurements](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v2.md) done on Windows 10 and 11, except handoff.c. The Wine test has not run on Windows |
| L2 | win32u d3dkmt test, container, both architectures: 0 failures with the patch. Without it 25 and 24, all in the new functions. Neighbouring suites open |
| L3 | measure.c, handle.c and close.c print exactly the Windows output, data included. relay.c: no missed wake in 280 rounds per architecture |
| L4, L5 | open |

The container has no GPU and no /dev/ntsync.

## For the reviewer

1. mutex_wait_end() leaves the list and sets the status in one place. Can a
   wait be in the list twice, or be destroyed while linked?
2. A thread that is killed after it was given the mutex leaves it locked by
   its handle, as when an owning thread ends.
3. The client holds d3dkmt_lock during a server request that never blocks.
   Is there a lock order problem?
4. The wait object keeps its thread, not its process. The process pointer is
   only compared while the wait is linked, and closing the process's handles
   ends the wait first.
5. d3dkmt_mutex_destroy() asserts that nobody waits. Every wait ends when
   its handle is closed. Is there a way around that?
