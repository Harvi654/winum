# win32u-vulkan-offscreen-present-wait.patch

<!-- The l1 marker is restored when the v6 test has passed L1 on both architectures (v5 cross review, P3). -->

*Status page. Levels as in winum's AGENTS.md. "Not recorded" means no result was written down, not that the check failed.*
*Candidate, not in `patches/series`: work in progress in
[`patches/candidates/win32u-vulkan-offscreen-present-wait/`](../../patches/candidates/win32u-vulkan-offscreen-present-wait/README.md).
The `l1` marker is withheld until the L1 of the v6 test (below) has passed on both architectures.*

- **DLLs:** `win32u`, `winevulkan` (and the `vulkan_funcs` table between them in `include/wine/vulkan_driver.h`), one flag in `winex11.drv`
- **Origin:** AutoCAD 2027 (Autodesk-AutoCAD-on-Linux) and Inventor 2027
- **Companion:** `gpu/vkd3d-proton/swapchain-present-id-uncapped.patch` (winum's vkd3d-proton build) for AutoCAD with DirectX 12

## Problem as the user saw it

In AutoCAD 2027.1.1 a mouse-wheel zoom left the drawing on its old frame
until the next mouse move, with DXVK (DirectX 11) and vkd3d-proton
(DirectX 12). With wined3d's OpenGL path the zoom updated normally.

## Cause and fix

Wine renders Vulkan into child windows off screen and
`win32u_vkQueuePresentKHR` copies the offscreen X window to the visible
one (`client_surface_present`) right after the host's asynchronous
`vkQueuePresentKHR` returns, so the copy can take the previous frame.
On Windows 10 (AMD's Vulkan driver) the child's frame is on the screen
at the first read after the present, without any message.

The fix keeps that copy and does not delay the present. For an
offscreen surface whose present carries a present id (the client's, or
one win32u adds), a present worker waits until the host reports the id
presented and then calls `client_surface_present` once more - the normal
present path with the geometry and clipping of that moment, so it copies
the waited frame or a newer one; under the same lock it checks that the
window is shown and the request still the newest. The worker is a Wine
thread that winevulkan creates (debug callbacks and tracing need a
thread context), one per process, started before the first device that
uses it and ended with the last one or when it is the process' last
thread. Each host wait has a 2 ms timeout, after which the worker turns
to the next pending swap chain; a request is dropped before its next
wait 100 ms after its present; hidden or minimized windows are skipped,
so one window cannot delay the others (maintainer, 2026-12-08). Only
winex11 offers the repeat; CPU Vulkan devices (lavapipe) keep vanilla's
behaviour. Details: the patch header.

## Wine test

`test_win32_surface_child_present` in `dlls/vulkan-1/tests/vulkan.c`:
calibrates on a top-level window (skips if the screen cannot be read,
fails if the present fails), then presents four colours to a child
window's FIFO swap chain and checks each on the screen without
dispatching messages. It stops at the first failed present and leaves
objects alone that a timed-out fence wait may still use (v6). On CPU
devices the child colour check is `flaky_wine` (maintainer, 2026-12-08):
they keep Wine's plain path, where the race the test describes remains.

## Validation

L1 exception (maintainer, 2026-12-08): the offline VM has no Vulkan
driver, so L1 runs on the maintainer's Windows 10 dual boot with the
real GPU and AMD's driver. That Windows is not a fixed offline snapshot;
its build and driver versions are recorded with each result.

**What each level covers here.** The paired L2 runs on Mesa's software
Vulkan (lavapipe) under Xvfb. CPU devices stay on vanilla's path since v5
(no ids, no waits, no repeated copy, no worker), so L2 shows only that nothing
regresses; it does not exercise the fix. The fix itself is covered by
L1 (the test on Windows) and by the maintainer's tests on the GPU
(`present-lag`, `present-lag-vk`, AutoCAD, Inventor).

| Level | Result | Date |
| --- | --- | --- |
| L0 | v6 on the 11.23-2 trial series, both architectures, `--fuzz=0` ([run 48139215832](https://github.com/Harvi654/winum/actions/runs/48139215832)); v5 on the 11.23-2 trial series, both architectures, `--fuzz=0` ([run 48116755443](https://github.com/Harvi654/winum/actions/runs/48116755443)) | 2026-12-08 |
| L1 | test of v1/v2 passed (run 48040347259, Windows 10 19045.6466, RX 9060 XT, AMD Software 26.11.2); the test changed in v3 and v5; the test changed again in v6; L1 of the v6 test pending (executables: [run 48139170901](https://github.com/Harvi654/winum/actions/runs/48139170901)) | 2026-12-08 |
| L2 | v6 paired on lavapipe ([run 48139217656](https://github.com/Harvi654/winum/actions/runs/48139217656), two attempts): not clean - attempt 1 one new failure in an existing Wine test (i386, `resized`, OUT_OF_DATE after a resize), attempt 2 one new child-colour failure (x86_64); CPU devices are on vanilla's path, both are read as runner timing, not established (candidate README, "v6 status"). v5 paired on lavapipe ([run 48116748935](https://github.com/Harvi654/winum/actions/runs/48116748935)): no new failure in vulkan-1, win32u, dxgi, d3d12, both architectures (CPU devices on vanilla's path: no regression shown, the fix not exercised). v3 and v4 had each added a child-colour failure | 2026-12-08 |
| L3 | reproducers `present-lag`, `present-lag-vk` ([docs/wine-repro/winex11-vulkan-offscreen-present](../wine-repro/winex11-vulkan-offscreen-present/README.md)); v6 worker lifetime and teardown on lavapipe with a fake wait ([docs/wine-repro/win32u-vulkan-present-worker](../wine-repro/win32u-vulkan-present-worker/README.md)): no use after free in 3 x 1500 destroy cycles with the v5 P1 transition hit 355-385 times per run, worker ends with its last device and as the last thread, ExitProcess with a destroy in DllMain ends with code 7 also when the worker held its lock | 2026-12-08 |
| L4 | pending (v6); v5 trial: AutoCAD DX11/DX12 zoom completes, Inventor DX11/DX12 responsive (maintainer); v4 trial: AutoCAD DX12 zoom completes, Inventor DX11/DX12 responsive | |
| L5 | not started | |
| Cross review | v2, v4 and v5 by Codex (v5: two P1, answered in v6); v6 pending | 2026-12-08 |

L4 of the vkd3d-proton companion: AutoCAD and Inventor with DirectX 12
on winum's vkd3d-proton build that carries it.

## Open points

- Presents without a usable id (clients that enable present ids but
  leave some presents without one) keep vanilla's single copy.
- The worker serves the whole process; a request waits behind the
  other pending swap chains' 2 ms turns.
- No verified cause for the lavapipe late frame with present ids
  enabled (v3/v4 L2); v5 avoids the path instead of explaining it.
- If the application's last thread ends with `ExitThread` while a
  device is alive, the worker ends the process within a second, with
  exit code 0.
- ExitProcess can end the worker during its copy, holding the surfaces
  lock, as it can any thread that presents in vanilla Wine.
- A destroy in a DllMain waits for the worker if the worker is, at that
  moment, in a host debug callback into the application for that swap
  chain.
- The robust lock is used on Linux only; elsewhere a worker ended
  holding the lock is not recovered.

## Notes for a Wine bug report

The application side only: a Vulkan swap chain on a child window,
presented once in FIFO mode, appears on screen at once on Windows, and
in Wine only with the next present. `present-lag-vk` reproduces it.

## History

v1-v4 and their reviews: the candidate README. v5: 2026-12-08. v6:
2026-12-08, after the cross review of v5.
