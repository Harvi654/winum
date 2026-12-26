# Several waiters for one fence value

Status: candidate, waits for review and for the Wine test on Windows (L1). Not
in patches/series. Applies after
[server-keyed-mutex-handle-owner-v4](../server-keyed-mutex-handle-owner-v4/README.md)
and [server-keyed-mutex-64bit-key](../server-keyed-mutex-64bit-key/README.md).

In plain words: a fence is a counter that programs wait for. If two threads
waited for the same number, Wine woke only one of them.

## Measured

[fence.c](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/fence.c), 50
rounds, x86_64 and i686 alike:

| Waiters for the same value | Windows 10 and 11 | Wine 11.23 | With the patch |
| --- | --- | --- | --- |
| 2 | 100 of 100 returned | 50, the others at the next signal | 100 |
| 4 | 200 of 200 returned | 50, the others one for each later signal | 200 |

Wine was the same with and without ntsync, the patch was only run without.
Waiters for different values were right before too.

The Wine test test_fence_waiters fails twice without the patch and passes with
it (container, x86_64).

## Limits

If the value is lowered after the signal and before a released waiter ran, that
waiter goes on waiting. Wine did that before too. What Windows does there was
not measured.

The GL swapchain does not need this patch: there one producer waits for a value.
It is finding R28 of the
[fifth review](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v6.md).
