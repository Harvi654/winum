# Fourth review: the server patch v4, and the measurement of R04

For an independent, read-only review. Nothing is in patches/series. The
answers to the last review are in [review-v4.md](review-v4.md).

| Patch, in this order | SHA-256, first 16 digits | State |
| --- | --- | --- |
| [server-keyed-mutex-handle-owner-v4](../../../patches/candidates/server-keyed-mutex-handle-owner-v4/README.md) | c453de070d9b5b04 | **new, please review** |
| [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md) | 208ef9b7688b3b37 | unchanged, approved as a candidate |
| [win32u-swapchain-host-exit-v3](../../../patches/candidates/win32u-swapchain-host-exit-v3/README.md) | 81110ee84a91ff1a | unchanged, conditionally approved |

The base is the stack of
[test-k1-host-exit-v5.yml](../../../.github/workflows/test-k1-host-exit-v5.yml),
build 51835333128. Compare v4 with the frozen
[v3](../../../patches/candidates/server-keyed-mutex-handle-owner-v3/README.md).

## State of the evidence, 2026-12-25

| Check | Result |
| --- | --- |
| Wine test, Windows 10 and 11, both architectures | 0 failures |
| reuse.c and registered.c on Windows | no wrong event, nobody overtaken |
| K1-N4 on KDE, AMD RADV | 14 of 14 |
| Stored KDE logs with the stricter observer | 4 of 4 recovered |
| ntsync | virtual machine only. The i686 Wine test did not finish there |
| R04 | confirmed on AMD RADV with a valid call, both submission paths, both architectures |

## Questions

1. The three questions on the page of v4.
2. n4.py: can the per-image rules still accept a run without a recovery, or
   reject a correct one?
3. registered.c: is the thread state on Windows enough to say that the
   waiter is in the queue?
4. R04: is submit.c valid Vulkan where it says so? In particular, may a
   program expect that a queue submission that returns VK_TIMEOUT leaves the
   mutex of an earlier batch as it was?
5. How should a later fix of R04 behave? A release that waits until the driver
   took the work, or one that is undone? Windows was not measured.
6. Are the three patches in patches/debug/vulkan-keyed-mutex neutral, so that
   they only let the measurement reach R04?

The open points are at the end of review-v4.md.
