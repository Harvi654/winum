# Second review: three candidates

For an independent, read-only review. Base: the K1 trial stack of
[test-k1-host-exit-v3.yml](../../../.github/workflows/test-k1-host-exit-v3.yml).
Nothing here is in patches/series.

Answered on 2026-12-25, see [review-v3.md](review-v3.md).

| Patch, in this order | SHA-256, first 16 digits |
| --- | --- |
| [server-keyed-mutex-handle-owner-v2](../../../patches/candidates/server-keyed-mutex-handle-owner-v2/README.md) | 2d035f92b32cf930 |
| [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md) | 208ef9b7688b3b37 |
| [win32u-swapchain-host-exit-v3](../../../patches/candidates/win32u-swapchain-host-exit-v3/README.md) | 81110ee84a91ff1a |

The two frozen patches of the first review are unchanged, for comparison.
Findings, observations and hypotheses are in [review-v2.md](review-v2.md).

## What was done with each finding

| Finding | Result | Evidence |
| --- | --- | --- |
| R01 | fixed | close.c equals Windows |
| R02 | fixed, no relay any more | relay.c, no missed wake. ntsync not tested |
| R03 | fixed, negative tests added | test-n4.py, KDE run repeated |
| R04 | **open**, read only | none, needs a Vulkan reproducer |
| R05 | reproduced and fixed | lock-owned: stranded with v2 (container), recovered with v3 (container and KDE) |
| R06 | done | Windows 10 and 11: 1239 tests, 0 failures |
| R07 | fixed in its own patch | key.c equals Windows |

## Questions

1. Server: the wait object, its list and the pair mutex->granted and
   wait->mutex. Is there a path that leaves one of them behind, for example
   when the process exits between the grant and the second request?
2. Server: a release is refused while a grant is not collected, unless the
   chosen thread has ended. Is that test safe for a thread that is ending?
3. Client: d3dkmt_lock is held during the first server request. Can that
   request block, or can another path take the locks in the reverse order?
4. Teardown in v3: after a failed lock it writes the runtime state through
   the release and signals the highest fence value. Can a producer of an
   intact chain see that value? Is it a problem that the fence can never
   rise again?
5. Teardown in v3: it now releases before it signals in the normal case too.
   Is there a waiter that this order can miss?
6. n4.py: can reparent_result() accept a run in which the live producer was
   not freed by the teardown?
7. Are the protocol numbers 991 and 992 and the generated files consistent?

## Known limits

- lock-owned takes the mutex through the swapchain's own local handle. It
  stands for a dead host thread. No real program is known to have hit it.
- If the release in the teardown fails too, a live producer stays blocked.
  Wine prints an error. There is no test for it.
- The header of the first patch still calls one measured case assumed.
- A thread killed inside ntdll can hang its process, with and without the
  patches. This is separate.
- Open: M2, M3, the producer exiting while it holds the mutex, a slow live
  presenter, repeated cycles with handle counts, two hosts, ntsync,
  neighbouring test suites (L2), CAD programs (L4).
