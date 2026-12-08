# Offscreen Vulkan present wait v5 handoff

Start from v4 on `topic/winex11-vulkan-offscreen-present` in
`Harvi654/winum`. The current patch is
[win32u-vulkan-offscreen-present-wait.patch](win32u-vulkan-offscreen-present-wait.patch).
Read [the v4 trial and L2 notes](README.md#v4-the-wait-moves-to-a-worker-2026-12-08-the-maintainers-decision)
and the [v4 review](cross-review-v4-2026-12-08.md) first. Claude Code
authors v5. Codex will cross-review it.

## Problem

In AutoCAD 2027.1.1, a mouse-wheel zoom can leave the drawing on its old
frame until the next mouse move or another event triggers rendering. The
maintainer saw it with DXVK in DirectX 11 and vkd3d-proton in DirectX 12.
With Wine's wined3d OpenGL path, the zoom updates normally.

Wine 11.23 renders Vulkan child windows into a redirected X drawable.
`win32u_vkQueuePresentKHR` calls `client_surface_present` immediately
after the asynchronous host present returns. The copy can pick up the
previous frame, with the new one reaching the top-level window on a
later present. On Windows 10 19045.6466 with the AMD Radeon RX 9060 XT
driver, both `present-lag` (D3D11) and `present-lag-vk` (Vulkan FIFO)
showed the new child frame by the first screen read for all 30 presents
without another input event. The read itself contributes to the measured
time. The Vulkan top-level control also reached the screen on all 30
presents, with the first read showing the new frame 29 times.
[Reproducers and measured results][repro]

## Versions and measured results

| Version | Design | Maintainer result | Review or CI result |
| --- | --- | --- | --- |
| v1 | Wait for a present ID on the presenting thread, then copy. Inject IDs for clients that do not enable them. | Plain Vulkan and AutoCAD DX11/DXVK improved. DX12 still lagged because the drawing swapchain's last present had no ID. | The v2 review covers the underlying ID path, including retired swapchains and per-entry wait selection. |
| v2 | Fall back to a maintenance1 present fence for no-ID presents. | AutoCAD DX12 zoom and orbit worked on RADV. Fence waits were usually reported as 0 ms while ID waits took one refresh. | The [v2 review](cross-review-2026-12-08.md) found that a fence does not order X drawable updates, plus retired-swapchain, fence lifetime and test issues. |
| v3 | Drop fences. Keep synchronous ID waits and use the companion vkd3d-proton patch for uncapped presents. | AutoCAD DX12 zoom, orbit and scroll worked. Inventor felt slower in DX11 and DX12, with waits of about one refresh. | The v4 review confirmed a misnested features probe inherited from v3. Paired L2 added one i386 child-colour failure. |
| v4 | Keep the immediate copy and repeat it after a per-swapchain worker waits for the latest ID. | On RX 9060 XT, Plasma 6 Wayland and XWayland, AutoCAD DX12 zoom completed without another event and Inventor DX11/DX12 felt responsive again. This is the target to preserve. | The [v4 review](cross-review-v4-2026-12-08.md) found a foreign-thread callback hazard, stale replay and blit issues. Paired L2 added one child-colour failure on each architecture. |

[Trial details and version history](README.md#v4-trial-on-the-maintainers-machine-2026-12-08)

## What v5 must do

1. **P1: valid thread context.** Keep presentation waits off the
   submitter. Give the worker a valid Wine thread context, for example
   via a PE-side Wine thread that enters Unix code, or demonstrate that
   the design excludes Windows callbacks and unsafe Wine logging on
   foreign threads. A direct host Vulkan call can reach winevulkan's
   debug-utils/report thunks and then `KeUserDispatchCallback`. The
   X11 error handler can also call Wine's tracing. For a PE worker,
   account for WoW64 when passing request data and joining it.
2. **P2: generation checked where the copy commits.** Publish a
   surface generation in submission order, pass it with the wait
   request and recheck it in the synchronization domain that commits
   the copy. Invalidate the snapshot on detach, move/resize, reparent
   and transitions to onscreen. A swapchain-local check before
   unlocking does not protect the replay. A newer no-ID present
   must retain vanilla's immediate copy and must not be overwritten
   by a replay from an older generation.
3. **P2: match the blit contract.** Either replay only the supported
   plain X11 copy using Wine's format check, effective clip, visible
   rectangles and region conversion, or use the normal surface path
   with live geometry from a valid Wine thread context. Skip
   unsupported raw replays. Preserve responsiveness, including when
   other threads use the X display. A synchronous round trip while
   holding the shared display lock can still stall them.
4. **P2: fix the feature probe and scope.** Handle core-only,
   KHR-only, both and neither for `vkGetPhysicalDeviceFeatures2`.
   Gate Wine's automatic host ID/wait enablement on an available
   replay backend. Leave client-requested features intact.
5. **Software Vulkan must be at least as good as vanilla.** The
   lavapipe/Xvfb baseline passed the child-colour test. v3 added one
   failure on i386, and v4 added one on i386 and one on x86-64.
   Mesa 26.3.1's X Present path advances ID progress on completion.
   Its software path without MIT-SHM does not advance it in the same
   way. The logs do not establish which path ran or what the waits
   returned. Use public Mesa sources and paired evidence, or route
   CPU devices through vanilla behavior without Wine-added ID/wait
   or replay. L2 must show no new failure. [v3 CI][v3-ci] · [v4 CI][v4-ci]
6. **Keep the v3 fixes.** Keep the present-fence path removed. Never
   wait on a retired swapchain, drain an in-flight wait before
   handing an old swapchain to the host, and stop/join the worker
   before host destruction. Choose a usable nonzero ID per
   swapchain, inject only for offscreen entries where Wine owns the ID
   sequence, and keep per-swapchain results even without client
   `pResults`. Keep the v3/v4 test unless measured evidence requires
   changing it. Report any test change for a fresh L1.

## Where to start in Wine 11.23

- `dlls/win32u/vulkan.c` has `convert_device_create_info`,
  `win32u_vkCreateSwapchainKHR`, `win32u_vkDestroySwapchainKHR`
  and `win32u_vkQueuePresentKHR`. The v4 patch adds
  `present_worker` and `queue_present_again` here. Check surface
  detach, update and present under `surfaces_lock` in
  `dlls/win32u/window.c`.
- `dlls/winex11.drv/init.c` has `X11DRV_client_surface_present`
  and the v4 replay. `x11drv.h` holds the v4 snapshot, and
  `include/wine/gdi_driver.h` declares `client_surface_funcs`.
  Check the existing clipping in `graphics.c`, the plain path
  in `bitblt.c` and the X error scope in `x11drv_main.c`.
- For a PE thread, read `dlls/winevulkan/loader.c` (initialization
  and callbacks), the Unix side in `vulkan.c`, and the Unix call
  declarations/tables and generator `make_vulkan`. Verify both
  native and WoW64 entry paths.
- The test is `test_win32_surface_child_present` in
  `dlls/vulkan-1/tests/vulkan.c`. It calibrates readback on a top-level
  window, then checks four child colours without dispatching
  messages. Use [the two reproducers][repro] for the interactive
  symptom. Keep [swapchain-present-id-uncapped.patch][vkd3d] as the
  AutoCAD DX12 companion. It supplies IDs for uncapped presents
  without making vkd3d-proton pace on them.

## Build and validate

1. Verify the official Wine 11.23 tarball against `wine/version.env`.
   Apply the full winum series and candidate with `--fuzz=0`. Keep
   the topic's candidate files and update its README with the v5
   evidence and open checks.
2. Update `test-run/winum-11.23-2-vkwait-trial`. Its series is
   11.23-1 plus `d3dcompiler-blob-part-root-signature`,
   `win32u-blank-separator-chars` and this candidate. Dispatch
   **Build Wine** on that branch with the tag input empty.
3. Update `test-run/win32u-vulkan-offscreen-present-wait`. Its
   paired lavapipe/Xvfb workflow compares candidate against the
   same full series plus the identical test-only baseline, for
   `vulkan-1`, `win32u`, `dxgi` and `d3d12` on both architectures.
   Record the build and compare conclusions and any skipped coverage.
4. If the test changes, use **Build win32u Vulkan present wait L1**
   on the topic branch and send the two executables for the
   maintainer's Windows 10 dual boot. That exception was decided
   on 2026-12-08 because the offline VM has no Vulkan driver.
   Record the Windows/driver versions and filtered results.
5. On the maintainer's XWayland stack, compare AutoCAD DX12
   (with the companion vkd3d-proton patch) and DX11 (DXVK) for
   wheel zoom reaching the final frame without input. Check Inventor
   DX11 and DX12 responsiveness during sketch dimensions and dragging,
   and run `present-lag` and `present-lag-vk` child and top controls.
   Record graphics settings and build IDs, and keep pending checks
   marked pending. In commands for the maintainer put variables on
   separate `export` lines and request filtered text only.

## Repository rules and scope

Follow [AGENTS.md][agents]. Write original Wine-style code and preserve
`/*** name (DLL.@) */` headers. The patch header needs
`From: Harvi654 <202698022+Harvi654@users.noreply.github.com>`, a Wine-style
subject, “AI-assisted (Claude), original code; LGPL-2.1-or-later.
Not submitted upstream.”, the measured Windows behavior, Wine's
behavior, the scope and a dated v5 paragraph. Explain why the thread
and replay boundary requires changes in more than one DLL. Commit in
English under the Harvi654 noreply author with a plain English subject,
a body saying why and one Claude `Co-Authored-By` line as the sole
trailer. Use `topic/` and `test-run/` branches. Leave `patches/series`
on main alone. Tags and releases are the maintainer's work. Keep
the candidate out of the production series until validation and the
independent review are complete. If three attempts fail to move the
result closer, stop and record the state and best hypothesis.

Out of scope: Inventor #59 (DirectX 12 bolts), AutoCAD exit code 96
and the other patches in the 11.23-2 trial series.

[repro]: ../../../docs/wine-repro/winex11-vulkan-offscreen-present/README.md#results
[vkd3d]: ../../../gpu/vkd3d-proton/swapchain-present-id-uncapped.patch
[agents]: ../../../AGENTS.md
[v3-ci]: https://github.com/Harvi654/winum/actions/runs/48066195479
[v4-ci]: https://github.com/Harvi654/winum/actions/runs/48081689565
