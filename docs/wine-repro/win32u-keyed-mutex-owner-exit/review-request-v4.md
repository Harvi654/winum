# Third review: the server patch v3

For an independent, read-only review. Only one patch changed since the
second review ([review-v3.md](review-v3.md)). Nothing is in patches/series.

| Patch, in this order | SHA-256, first 16 digits | State |
| --- | --- | --- |
| [server-keyed-mutex-handle-owner-v3](../../../patches/candidates/server-keyed-mutex-handle-owner-v3/README.md) | f19e335b3e838da3 | **new, please review** |
| [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md) | 208ef9b7688b3b37 | unchanged, approved as a candidate |
| [win32u-swapchain-host-exit-v3](../../../patches/candidates/win32u-swapchain-host-exit-v3/README.md) | 81110ee84a91ff1a | unchanged, conditionally approved |

Compare it with the frozen
[v2](../../../patches/candidates/server-keyed-mutex-handle-owner-v2/README.md).
The base is the stack of
[test-k1-host-exit-v4.yml](../../../.github/workflows/test-k1-host-exit-v4.yml),
build 51820788787.

## What was done with each finding

| Finding | Result | Evidence |
| --- | --- | --- |
| R08 | fixed. A thread that ends ends its waits | Windows keeps 0 handles and 0 threads. Wine kept 40 and 40 with v2, now none. leak.c |
| R09 | fixed, negative tests first | the stored KDE logs passed again (4 of 4), and so did a new run (14 of 14) |
| R10 | fixed in both paths | alloc.sh: v2 leaves a free mutex locked, v3 does not. For the collected path v2 was only read |
| R11 | rewritten | Windows 10 and 11: 0 failures. Six runs under CPU load in the container: 0 failures |
| R12 | no change | Windows gives an expired waiter the mutex too. All cases of timeout.c are equal |

## Questions

1. end_d3dkmt_mutex_waits() runs in kill_thread(). Can a wait be created for
   a thread after that, or a thread end without it?
2. The wait forgets its handle value in the close_handle callback. Can the
   server still close a handle that was reused, or that another process
   duplicated?
3. Is it safe that the wait keeps a plain process pointer after its thread
   ended, when a duplicated handle keeps the wait alive?
4. After the change nothing checks for a terminated thread. Is there an
   order of thread end, release and close in which that was needed?
5. The handover test tries again if a newcomer gets the mutex. Can this hide
   a real failure?
6. n4.py: can the chain rules still accept a run without a real recovery?

## Known limits

- R04 (Vulkan) is open and separate. It has no reproducer yet.
- test_keyed_mutex_close relies on a delay of 200 ms before a wait counts as
  pending.
- d3dkmt_sync_wait leaves its wait handle to the client. A thread killed
  there probably loses it. This is existing code, read only.
- A thread killed inside ntdll can hang its process, with and without the
  patches.
- In the container some starts create two chains and never reach the test.
  This happened with v2 and v3 of the server patch alike.
- Open: M2, M3, ntsync, the producer exiting while it holds the mutex, a
  slow live presenter, repeated cycles, two hosts, several fence waiters,
  the 32-bit fence_value of d3dkmt_sync_wait, neighbouring test suites (L2),
  CAD programs (L4).
