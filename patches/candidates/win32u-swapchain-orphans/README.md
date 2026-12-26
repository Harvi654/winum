# Remote swapchains of programs that were killed

Status: reviewed, frozen, replaced by
[v2](../win32u-swapchain-orphans-v2/README.md) because of R26 and R27 of the
[fifth review](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v6.md).
Not in patches/series. Applies after
win32u-presenter (A19).

In plain words: a program that draws into another one's window asks it to
clean up at the end. If it is killed, it cannot ask, and the other program
kept three pictures and six handles for each time, until it ended itself.

## Measured

[cycles.c](../../../docs/wine-repro/wayland-k1/cycles.c): one host, 16
producers after each other, container, 2026-12-25. Handles in the host after
the 1st, 2nd and 16th producer, and after its window was closed:

| Producer | without this patch | with it |
| --- | --- | --- |
| ends normally | 32, 32, 32, closed 32 | not affected |
| killed | 44, 50, 134, closed **134** | 44, 38, 38, closed 32 |
| killed while it holds the mutex | 44, 50, 134, closed **134** | 44, 38, 38, closed 32 |

16 swapchains stayed. The stack without any of our candidates does the same
(38 to 128), so it comes with the presenter thread, not with them: the
swapchains are in the list of its hidden window, which is not destroyed with
the visible one.

On KDE with AMD RADV (2026-12-25, build 51856057158) all eight sets of cycles
passed. Killed producers left nothing: 40 handles after each of the 16, 34
after the window was closed (x86_64; i686 42 and 36).

## The change

The presenter frees swapchains whose window no longer exists, whenever one is
created or invalidated. When a toplevel window is destroyed, it is told to
look. The last swapchain of a killed program stays until one of these events.

PR 14 (B12) has the same list, so it probably needs this too. That was not
tested.
