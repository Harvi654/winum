# OpenGL in a window of another process loses its frame, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-6 instead of
[v1](../win32u-gl-foreign-window/README.md), which was approved for experiments and stays as it is. The cause and the measurements are there.

In plain words: v1 kept its notes about a window that was gone until it needed a new sheet. Now it clears them away after each picture.

## What v1 did, in Inventor

pr14-core-5, DirectX 12, KDE Plasma on Wayland, AMD, two runs with ten changes between a part and the Home page each: **no scrambled, black or cut page any
more** (reported by the maintainer). With pr14-core-4 it was wrong at times in both runs. pr14-core-5 has only this patch and
[own images](../win32u-swapchain-own-images-v2/README.md) more, so one of them, or both, are what helped. Which one is not known.

Windows 10 and 11 give the frame of the last draw in all nine cases, as v1 and v2 do.
[Measured](../../../docs/wine-repro/windows-measure-foreign-2026-12-26/README.md) with the foreign.c that checks its own steps, GDI Generic, x86_64 and i686.

## What is new (R61)

v1 looked for windows that are gone only when it needed another drawable. [batch.c](../../../docs/wine-repro/win32u-gl-foreign-window/batch.c) draws into 32 windows of
another process, which are then destroyed. NT handles of the process that draws, in the container:

| | pr14-core-4 | v1 | v2 |
| --- | --- | --- | --- |
| all 32 drawn | 0 | 192 | 192 |
| windows destroyed, one second later | -6 | 192 | 192 |
| after the next frame in any window | 0 | **192** | **0** |

So they are 6 handles and the buffers for each window. Now they go after each swap and each wglMakeCurrent(). A process that never does either again keeps them
until it ends. The driver has no moment of its own in such a process, and a thread only for this is not worth it.

**Cost:** the check goes through the windows of other processes that this process draws into, under the lock for window drawables, and reads shared memory for
each. No request to the server. Inventor's browser has one or two.
One frame with four such windows: 0.62 ms (v1: 0.75), so no difference that can be measured there, with a software renderer.

glViewport() in such a window, one request to the server: 14 microseconds with one thread, 57 to 62 with four threads that do nothing else at the same time
(v1: 22, and 86 to 95, while the machine was more loaded). Own window: 0.3.

**On a real graphics card**, AMD RX 9060 XT, RADV, KDE Wayland, 2026-12-27, one run of
[run-gpu.sh](../../../docs/wine-repro/win32u-gl-foreign-window/README.md):

| | pr14-core-4 | v1 (pr14-core-5) | v2 (pr14-core-6) |
| --- | --- | --- | --- |
| handles: drawn / windows destroyed / after one more frame | 0 / -6 / 0 | 192 / 192 / **192** | 192 / 192 / **0** |
| to another of 32 windows, microseconds | 166 | 17 | 20 |
| one thread: glViewport(), frame, microseconds | 0.2, 341 | 8.9, 326 | 9.5, 309 |
| four threads: glViewport(), microseconds | 0.6 to 0.9 | 18 to 36 | 14 to 37 |
| four threads: frame, microseconds | 679 to 702 | 688 to 2207 | 632 to 2522 |
| own window: glViewport(), microseconds | 0.2 | 0.2 | 0.2 |

The handles are as in the container, so R61 holds there too. v2 costs no more than v1. With four threads that only draw, some take up to three times as long for a frame as with
pr14-core-4. That is one run, and pr14-core-4 did not draw every one of these cases right. Open, not a problem that was seen in a program.

<!-- winum-test: l1 -->
