# Remote swapchain when its host ends, v5

Status: candidate, waits for review. Not in patches/series. It replaces
[v4](../win32u-swapchain-host-exit-v4/README.md), which stays frozen, and
applies after
[server-keyed-mutex-handle-owner-v4](../server-keyed-mutex-handle-owner-v4/README.md),
which is unchanged.

In plain words: the producer waits for a thread of another program to hand back
a picture. v4 held on to that thread from outside. v5 just asks every 100 ms
whether the thread is still there, in both places where the producer can wait.

## What changed since v4

| | Measured with v4 | v5 |
| --- | --- | --- |
| R24, `lock-presenter`: the presenter ends alone while its process holds the mutex | the draw never returned, x86_64 and i686 | returns within 100 ms |
| R25, `denied`: the producer may not open the thread or the process | not separable, see below | returns, no right needed |
| Which thread is watched | looked up again after the creation | written into the swapchain by the thread that created it |

R25 is confirmed in the source: v4 went on without a watch. The measurement
does not isolate it, because the control with all rights hung in v4 too, for
another reason ([hidden swap](../win32u-remote-gl-hidden-swap/README.md)).

The price: a cancellation takes up to 100 ms, v4 needed less than 1 ms. While a
producer waits, it asks the server ten times per second.

## Limits

- After the presenter ended alone, the host does not start a new one. The
  producer goes on without a picture, and its last swapchain stays in the host.
- The other direction is not covered: if a thread of the producer ends inside
  the mutex and its process lives on, the presenter waits for it. That needs a
  TerminateThread, or an ExitProcess in just that moment, and then lasts until
  the process has ended.
