# OpenGL in a window of another process loses its frame, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-6 instead of
[v1](../win32u-gl-foreign-window/README.md), which was approved for experiments and stays as it is. The cause and the measurements are there.

In plain words: v1 kept its notes about a window that was gone until it needed a new sheet. Now it clears them away after each picture.

## What v1 did, in Inventor

pr14-core-5, DirectX 12, KDE Plasma on Wayland, AMD, two runs with ten changes between a part and the Home page each: **no scrambled, black or cut page any
more** (reported by the maintainer). With pr14-core-4 it was wrong at times in both runs. pr14-core-5 has only this patch and
[own images](../win32u-swapchain-own-images-v2/README.md) more, so one of them, or both, are what helped. Which one is not known.

Windows 10 and 11 give the frame of the last draw in all nine cases, as v1 and v2 do.
[Provisional](../../../docs/wine-repro/windows-measure-gl-2026-12-26/README.md), the program did not check all of its own steps.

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
(v1: 22, and 86 to 95, while the machine was more loaded). Own window: 0.3. A real graphics card is not measured yet,
[run-gpu.sh](../../../docs/wine-repro/win32u-gl-foreign-window/README.md) is for that.

<!-- winum-test: pending: the stricter foreign.c has to run on Windows first -->
