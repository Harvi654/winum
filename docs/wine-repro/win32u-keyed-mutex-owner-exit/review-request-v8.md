# Sixth review: the remote GL core after R24 to R31

For an independent, read-only review. Nothing is in patches/series. The answers
to the last review, with what was measured and what was not, are in
[review-v6.md](review-v6.md).

| Patch, in this order | SHA-256, first 16 digits | State |
| --- | --- | --- |
| [server-keyed-mutex-handle-owner-v4](../../../patches/candidates/server-keyed-mutex-handle-owner-v4/README.md) | c453de070d9b5b04 | approved, unchanged |
| [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md) | 208ef9b7688b3b37 | approved, unchanged |
| [server-d3dkmt-fence-waiters](../../../patches/candidates/server-d3dkmt-fence-waiters/README.md) | 8bbe00e55d5fa0cb | **new, please review** |
| [win32u-swapchain-host-exit-v5](../../../patches/candidates/win32u-swapchain-host-exit-v5/README.md) | d103369f4778374a | **please review.** Compare with the frozen v4 |
| [win32u-swapchain-orphans-v3](../../../patches/candidates/win32u-swapchain-orphans-v3/README.md) | fdbf9ce9cc5593bd | **please review.** Compare with the frozen v1 and v2 |
| [win32u-remote-gl-hidden-swap](../../../patches/candidates/win32u-remote-gl-hidden-swap/README.md) | 2e4bb7ac84fa64fb | **new, please review** |

The base is the stack of
[test-k1-host-exit-v8.yml](../../../.github/workflows/test-k1-host-exit-v8.yml).

## Questions

1. host-exit-v5: can `NtUserGetWindowThread( target ) == tid` be true for a
   presenter that is gone, or false for one that lives? Both the window handle
   and the thread id would have to come back together.
2. host-exit-v5: after 100 ms the producer asks again. Can it miss a release or
   take the mutex twice between two waits?
3. orphans-v3: the cancellation is now a sent message, forwarded by the host's
   main thread like the creations. Is the order kept in every case, also when
   the presenter handles sent messages inside of a creation?
4. orphans-v2 and v3: is a SYNCHRONIZE handle to the producer process enough against a
   reused process id? The process is opened inside the creation, while the
   producer usually still waits for it.
5. hidden-swap: is interval 0 right for every case in which the remote frame
   could not be given to the host?
6. cycles.py: can `judge()` still accept a run that proves nothing?
7. fence-waiters: the event is set until a waiter comes back too early. Can a
   waiter miss a signal through that reset, or spin?
8. Is the core now ready for the CAD programs (L4) and for the comparison with
   PR 14?

## Open

- KDE with orphans-v3 passed in one run, but only one creation was late there
  ([results](review-v6.md#second-run-with-orphans-v3-2026-12-26)).
- i686 Wine tests, CAD programs, X11.
