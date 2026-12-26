# Fifth review: closing the remote GL core

For an independent, read-only review. Nothing is in patches/series. The
answers to the last review are in [review-v5.md](review-v5.md). This review is
done, see [review-v6.md](review-v6.md).

| Patch, in this order | SHA-256, first 16 digits | State |
| --- | --- | --- |
| [server-keyed-mutex-handle-owner-v4](../../../patches/candidates/server-keyed-mutex-handle-owner-v4/README.md) | c453de070d9b5b04 | approved as a candidate, frozen |
| [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md) | 208ef9b7688b3b37 | approved as a candidate |
| [win32u-swapchain-host-exit-v4](../../../patches/candidates/win32u-swapchain-host-exit-v4/README.md) | d29818a5e58f5bfa | **new, please review.** Compare with the frozen v3 |
| [win32u-swapchain-orphans](../../../patches/candidates/win32u-swapchain-orphans/README.md) | da1b426233386ce2 | **new, please review** |

The base is the stack of
[test-k1-host-exit-v6.yml](../../../.github/workflows/test-k1-host-exit-v6.yml).

## The list of open points, and where each one stands

| Point | State | Evidence |
| --- | --- | --- |
| M2: slow end of the host | defect of v3 measured, fixed in v4 | exit-slow |
| M3: only the presenter ends | defect of v3 measured, fixed in v4 | presenter-loss |
| The producer is killed while it holds the mutex | the host and the next producers go on | cycles.c, locked |
| Repeated cycles with handle counts | leak found, fixed in orphans | cycles.c, kill |
| Slow live presenter | 112 of 112 images handed back, no cancel | cycles.c, slow |
| Two hosts at the same time | no swapchain or handle left | cycles.c, quit, x86_64 only |
| Heap corruption at the exit | not seen in 200 runs on KDE, cause of the container cases unknown | review-v5.md |
| Neighbouring test suites (L2) | no new failure, see below | paired |
| ntsync | virtual machine only, i686 Wine test not finished | review-v4.md |
| Several fence waiters, failed signal | **not tested** | |
| 32-bit fence value in d3dkmt_sync_wait | defect of unpatched Wine by source, **no patch**. The swapchain adds one per image, so it does not get there | |
| R04, R23 and the three Vulkan defects | separate work, does not touch the GL path | [page](../win32u-vk-keyed-mutex-submit/README.md) |
| CAD programs (L4) | **not done** | |

## Evidence, KDE with AMD RADV, 2026-12-25

Build 51856057158, both architectures, one run without repeats: K1-N4 18 of 18,
producer cycles 8 of 8 ([details](../wayland-k1/n4.md#thread-watch-and-orphans)).
Two hosts at the same time were run in the container only.

## Evidence, container, 2026-12-25

K1-N4 with both new patches: 18 of 18 (nine scenarios, both architectures),
after repeated starts because of the known two-chain setup problem.

Wine tests, x86_64, the stack without our candidates against the stack with all
four:

| Test | without | with |
| --- | --- | --- |
| win32u d3dkmt, with our new tests, incomplete (no windows, see [review-v6.md](review-v6.md)) | 17 failures | 0 |
| win32u win32u, Wayland | 6 failures | 4 |
| user32 win, Wayland | 50 failures | 49, no new one |
| user32 msg, Wayland | 20 failures | the same 20 |
| user32 class and dce, Wayland; ntdll sync; kernel32 sync and thread | 0 | 0 |
| opengl32 opengl, Wayland | does not end within 280 s, 15 failures | the same |

One run each. The single differences in win32u and user32 are taken as chance.
i686 was not run.

A program's TLS callbacks are not called at process detach in Wine 11.23
(seen while writing exit-slow, which uses an FLS callback instead). Not
followed up.

## Questions

1. host-exit-v4: the thread is opened after the swapchain was created. Is the
   second look at the window enough against a reused thread id? Can the
   producer now miss an end of the host that v3 saw?
2. orphans: can a swapchain be freed while a living producer uses it? Is
   is_window() safe there with the user lock held?
3. orphans: a DESTROY message that comes after the swapchain was freed finds
   nothing. Can its global handle belong to a newer swapchain by then?
4. Is the core, with this list, ready for the CAD programs and for the
   comparison with PR 14, or is a point missing?
