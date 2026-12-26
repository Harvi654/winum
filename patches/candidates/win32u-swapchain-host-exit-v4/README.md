# Remote swapchain when its host ends, v4

Status: reviewed, frozen, replaced by
[v5](../win32u-swapchain-host-exit-v5/README.md) because of R24 and R25 of the
[fifth review](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v6.md).
Not in patches/series. It replaces
[v3](../win32u-swapchain-host-exit-v3/README.md), which stays frozen, and
applies after
[server-keyed-mutex-handle-owner-v4](../server-keyed-mutex-handle-owner-v4/README.md).

In plain words: one program draws, a thread of another program shows the
pictures and hands them back. v3 watched the other program. But that thread
can be gone while its program still exists, and then nobody hands a picture
back. v4 watches the thread itself.

## What changed since v3

| | Measured with v3 | v4 |
| --- | --- | --- |
| M2, `exit-slow`: the host calls ExitProcess, and something in it takes 5 s to detach | the draw waited the whole 5 s | returns at once |
| M3, `presenter-loss`: only the presenter thread ends, the host lives on | the draw never returned | returns at once |

ExitProcess ends the other threads before anything detaches, so M2 is the
normal way out for each program with a slow library. M3 needs a crash or a
TerminateThread and is only a safeguard.

The thread is known after the first swapchain was created. It is opened then,
and its window is asked again, in case the thread id was reused in between.
The end of the process still counts, because it ends the thread too.

## Limits

- After M3 the host does not start a new presenter. The producer goes on
  without a picture.
- If the thread cannot be opened, the wait is not watched, as in v3 (WARN).

## Evidence

Container, software renderer, 2026-12-25: all nine isolated K1-N4 scenarios on
x86_64 and i686 passed, 18 of 18, some after repeated starts because of the
known two-chain setup problem. The numbers above are from these runs. On KDE
with AMD RADV all 18 passed in a single run (2026-12-25, build 51856057158).
The review is still to do.
