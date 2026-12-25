# Remote swapchain when its host ends, v3

Status: candidate, conditionally approved for further validation. Not in patches/series.
It replaces the frozen [v2](../win32u-swapchain-host-exit-v2/README.md) and
applies after
[server-keyed-mutex-handle-owner-v2](../server-keyed-mutex-handle-owner-v2/README.md).

In plain words: one program draws, another one shows the pictures. When the
second one throws its picture queue away, it must tell the first one. v2
stayed silent if it could not lock the queue. The first program then waited
forever, although the other one was still running.

## What changed since v2 (R05)

Only d3dkmt_swapchain_destroy():

- STATUS_ABANDONED: the producer is gone, nothing to do.
- Any other failure: a thread of this process may have ended while it held
  the mutex. The handle still owns it, so the teardown can mark the chain as
  invalid and release it. The last fence value is unknown, so it uses the
  highest one, which wakes every waiter.
- It now releases before it signals, and signals only after a successful
  release. A producer that wakes without seeing the invalid state would
  retry without pause.

If the release fails too, a live producer stays blocked and Wine prints an
error. That needs a handle that does not own the mutex and cannot lock it,
such as a server out of memory. There is no test for it.

## Evidence, container, 2026-12-25, x86_64 and i686

| Scenario | v2 | v3 |
| --- | --- | --- |
| lock-owned: the host's own handle keeps the mutex, then the host moves the view to another window | **producer stranded**, host hangs in SetParent | recovered, new chain, both exit 0 |
| present-reparent: the same without the lock | the producer lives on | the same |
| the five older scenarios | pass | pass |

lock-owned takes the mutex through the swapchain's own local handle. That
stands for a host thread that ended between acquire and release. No program
is known to have hit it.

The maintainer ran all seven scenarios on KDE Wayland with an AMD GPU on
2026-12-25, both architectures: fourteen of fourteen passed, exit 0
([build 51805720889](https://github.com/Harvi654/winum/actions/runs/51805720889)).

Open: M2, M3, the producer exiting while it holds the mutex, a slow
live presenter, repeated cycles with handle counts, two hosts, ntsync.
