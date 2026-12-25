# server keyed mutex owned by a handle (v1)

**Reviewed 2026-12-25, not approved.** The patch is frozen for comparison and replaced by
[v2](../server-keyed-mutex-handle-owner-v2/README.md).
A handle closed during a wait can lock another mutex (R01), and a wake can
be missed (R02). See the
[findings](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v2.md).

Status: ready for independent review, outside the release series. The patch
file is frozen for the review. Its text still calls handle.c unmeasured. The
Windows run has since confirmed the model.

In plain words: two programs share a lock. When the program that holds it
dies, Windows tells the other one that the lock is lost. Wine told it
nothing, and the other program waited forever.

[Windows measurement](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/README.md),
public D3DKMT calls only. The patch text describes the change.

## Validation, 2026-12-25

| Level | State |
| --- | --- |
| L0 | applies without fuzz after the K1 trial stack. Local build of wineserver, ntdll.so and win32u. Full package build in CI |
| L1 | owner exit and handle values measured on Windows 10 and 11 with measure.c and handle.c. The Wine test itself has not run on Windows |
| L2 | win32u d3dkmt test, container, both architectures: 5 failures without the patch, all in the new test. 0 with it. No other line changed. Neighbouring suites open |
| L3 | measure.c: status, fence and promptness equal Windows in all 20 cases. handle.c: the same in all 14 cases. The runtime data still differs |
| L4, L5 | open |

The container has no GPU and no /dev/ntsync. Repeat L2 where ntsync is
active, because the shared wait event is then a different object.

## For the reviewer

Compare with wine-11.23 server/d3dkmt.c, server/handle.c, server/process.c
and dlls/win32u/d3dkmt.c. Please check:

1. close_process_handles() runs the callback before the process is signaled.
2. The owner holds no extra reference. The owning handle keeps the mutex
   alive, and the callback clears the owner before the handle is gone.
3. Handles are inheritable. The process is compared as well as the value.
4. Waiting threads for one key share an auto-reset event. Each abandoned
   waiter wakes the next. Can a wake be lost when one of them times out?
5. The global handle in both requests became a process handle. That needs
   the regenerated protocol files and a version change.
6. Vulkan (VK_KHR_win32_keyed_mutex) uses the same calls. An acquire and a
   release on different threads now succeed, as on Windows (handle.c).

Not covered: runtime data written on failure, NT-shared mutexes in a test,
DuplicateHandle of the internal handle.
