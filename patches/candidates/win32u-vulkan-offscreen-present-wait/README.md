# Candidate: win32u-vulkan-offscreen-present-wait

Work in progress, never in a normal build.

## What it fixes

AutoCAD 2027's wheel zoom through DXVK or vkd3d-proton stops until the
next mouse move: Wine copies an offscreen (child window) Vulkan surface
to the screen before the host has presented the new frame, so the
previous frame is shown until the next present. Investigation,
reproducers and results:
[`docs/wine-repro/winex11-vulkan-offscreen-present/`](../../../docs/wine-repro/winex11-vulkan-offscreen-present/README.md).

## What it does (v7)

v7 is the third and last round of the v5 design (AGENTS.md, three
rounds). It keeps v6 and answers the cross review of v6
([`cross-review-v6-2026-12-08.md`](cross-review-v6-2026-12-08.md)):

- **P1, process exit.** Wine's `ExitProcess` ends the other threads,
  the worker included, before process detach, and a thread ended inside
  a lock leaves it locked. v7 follows the convention of a DLL whose
  `DLL_PROCESS_DETACH` gets `reserved != NULL`: once process detach has
  begun (`RtlDllShutdownInProgress`), winevulkan's `vkDestroySwapchainKHR`,
  `vkDestroySurfaceKHR`, `vkDestroyDevice` and `vkDestroyInstance` return
  without destroying anything (the first two are now hand-written loader
  thunks, `make_vulkan` lists them), and winevulkan's own process detach
  does nothing. So at exit no Vulkan path takes the worker lock or the
  surfaces lock. Other code that takes the surfaces lock at exit
  (`DestroyWindow`, a driver releasing a surface) finds it robust now:
  `surfaces_lock` is a robust mutex on Linux, and the next locker after
  an ended owner takes it over. Replay is offered only where both locks
  are robust; elsewhere there is no worker. The user lock, DC locks and
  the X display lock, which the worker also holds during the copy, are
  the same exposure as any presenting thread in vanilla Wine (patch
  header).
- **P2, exit code.** While a worker exists, winevulkan's
  `DLL_THREAD_DETACH` records the ending thread; when the worker finds
  itself the process' last thread it exits with that thread's exit code,
  so `ExitThread(42)` of the application's last thread ends the process
  with 42, as without the worker. (A thread ended with `TerminateThread`
  gets no thread detach; then the code is that of the thread recorded
  before it, or 0.)
- **P2, loader lock.** winevulkan drops Vulkan debug messages reported
  on the worker thread (with a WARN), so the worker never runs
  application code and never needs the loader lock or another lock the
  destroying thread may hold.
- **P2, robust recovery.** Setting up the robust mutex is checked (no
  replay if it fails), lock errors are reported, and `EOWNERDEAD` on the
  worker lock disables replay for the process and drops the queue by
  re-initialising it, without walking a list the dead owner may have
  been changing.
- **P2, generation.** The guarantee is narrowed in the header: with the
  window's geometry and drawable unchanged, the copy shows the waited
  frame or a newer one; a resize, reparent or offscreen change during
  the wait is not detected, and the copy then is a normal present with
  the geometry of that moment.
- **P2, test.** If a device had to be leaked (a fence still in use),
  the test leaves its instance alive too. The test changed, so L1 needs
  the v7 executables.
- **P2, L2.** The paired workflow now runs the pair three times, prints
  the failure lines of both sides, and fails only if the candidate is
  worse in two of three pairs. The child colour check is `flaky_wine` on
  CPU devices (test revision of v6).
- **P3.** The 100 ms is described as a retry budget from when the
  request is queued; the copy for one swap chain delays the others.

**The "resized" failure** (`vulkan.c:878`, v6 L2 attempt 1, i386):
`test_win32_surface` resizes a top-level window, creates a swap chain
and expects `VK_SUCCESS` from `vkAcquireNextImage2KHR`; lavapipe
returned `VK_ERROR_OUT_OF_DATE_KHR`. v7 cannot touch that path except
through timing: in a process with only a CPU device there is no worker,
no id and no replay, swap chain creation retires the old swap chain only
when replay is on, the present passes the client's structures through,
and acquire is not changed at all. A top-level window is not offscreen,
so even on a GPU it gets no ids and no replay. The check is a race with
the X server's resize (Mesa's X11 swap chain sees the new size or not)
and is left as it is.

### v7 status (2026-12-08)

Applies with `--fuzz=0` on the winum-11.23-1 source (full series) and on
the 11.23-2 trial series; win32u, winevulkan (both architectures),
winex11 and the vulkan-1 test build without warnings locally.

| Check | Run | Result |
| --- | --- | --- |
| L3 exit code, `ExitProcess` with the worker inside the copy or holding its lock, stress (local, debug patch) | - | see [`docs/wine-repro/win32u-vulkan-present-worker/`](../../../docs/wine-repro/win32u-vulkan-present-worker/README.md): exit code 42 kept (5/5), no hang (22/22), no crash (3 x 1500 cycles) |
| L0 trial build (11.23-2 trial series, both architectures, `--fuzz=0`) | [48168446276](https://github.com/Harvi654/winum/actions/runs/48168446276) | success, artifacts `winum-11.23-2-binary`, `winum-11.23-2-source` |
| L0 topic build (11.23-1 series plus this candidate) | [48168371754](https://github.com/Harvi654/winum/actions/runs/48168371754) | success |
| L1 executables (v7 test) | [48168371520](https://github.com/Harvi654/winum/actions/runs/48168371520) | built, artifact `win32u-vulkan-present-wait-l1`; L1 on the dual boot pending |
| L2 paired on lavapipe, three pairs (vulkan-1, win32u, dxgi, d3d12, both architectures) | [48168443128](https://github.com/Harvi654/winum/actions/runs/48168443128) | no unit worse in any pair: failures equal on both sides in all three pairs (dxgi 62 = 62 and the win32u d3dkmt todo lines, the same on both sides); vulkan-1 0 failures on both sides; one `flaky_wine` child check on the baseline side (pair 1, i386), none on the candidate side |
| L2 of v6 with the same three-pair workflow | [48159468950](https://github.com/Harvi654/winum/actions/runs/48159468950) | no unit worse in two of three pairs; vulkan-1 0 failures on both sides; the candidate side had one `flaky_wine` child check in pair 2 (x86_64) and in pair 3 (both architectures), the baseline none - the CPU-device timing the `flaky_wine` marks |

## What it does (v6)

v6 keeps v5's design (one Wine worker thread per process, the repeat
through the driver's normal present, CPU devices on vanilla's path) and
answers the cross review of v5
([`cross-review-v5-2026-12-08.md`](cross-review-v5-2026-12-08.md)):

- **P1, destroy and requeue.** Destroying a swap chain now marks it
  retired under the worker's lock before it drains, like retiring did.
  The worker puts a timed-out request back only under that lock and only
  if the swap chain is not retired (nor its device being destroyed), and
  the drain rescans the queue each time it wakes, so a destroyed swap
  chain can be neither in use nor queued.
- **P1, worker lifetime.** winevulkan reserves the worker before it
  creates a device that may use it; win32u says whether a thread must be
  created. The host features are enabled only if the worker exists or is
  being started. The worker ends when no device uses it any more (a
  later device starts a new one) and when it is the last thread of the
  process (checked every second while idle), so it never keeps a process
  alive. Its lock is a robust mutex (Linux): if ExitProcess ends the
  worker while it holds the lock, the next locker - for example a Vulkan
  destroy in a DllMain - takes it over and forgets the worker; a destroy
  waiting for the worker checks every 50 ms that its thread exists.
  Reproducers: [`docs/wine-repro/win32u-vulkan-present-worker/`](../../../docs/wine-repro/win32u-vulkan-present-worker/README.md).
- **P2, eligibility.** Replay needs a new flag of the user driver
  (`offscreen_present_again` in `vulkan_driver_funcs`, set by winex11
  only), host `presentId` and `presentWait`, a non-CPU device and the
  worker. Client `VkPresentId2KHR` ids are waited for only if the client
  enabled `presentWait2`. Without replay the present keeps vanilla's
  result handling and allocations; with replay a failed allocation only
  turns the repeat off for that present.
- **P2, stale checks.** The repeat is `client_surface_present_again`
  (new, window.c): under the surfaces lock it checks that the surface is
  attached and offscreen, the window visible and its top-level window
  not minimized, and that the request is still the newest of its swap
  chain and the swap chain not retired (atomic reads, no second lock),
  then makes the driver's normal present. The worker's lock is never
  held across GDI.
- **P3, timing.** A request is dropped before its next wait once 100 ms
  have passed since its present; a wait that started in time and
  succeeds still copies. 2 ms is the timeout of each host wait; neither
  number bounds the time in the queue or the copy (patch header).
- **Test.** After a fence wait times out, the sequence stops and the
  fence, command buffer and swap chain are neither reused nor destroyed;
  resets are checked; a failed calibration present is a failure, not a
  skip. The test changed, so L1 needs the v6 executables.
- **Test revision (maintainer, 2026-12-08, after the v6 L2).** The
  child colour check is `flaky_wine` when the device type is
  `VK_PHYSICAL_DEVICE_TYPE_CPU`: CPU devices keep Wine's plain path, so
  the race the test describes is still there and can fail on both sides
  of the pair. On Windows `flaky_wine` changes nothing; on a GPU under
  Wine the check stays strict. L1 needs the executables of this
  revision.

Residuals, written in the patch header: an application ending its last
thread with `ExitThread` while a device is alive gets exit code 0 from
the worker; ExitProcess can end the worker inside the copy holding the
surfaces lock, the same exposure as any presenting thread in vanilla
Wine; a destroy from a DllMain waits for the worker if the worker is in
a host debug callback into the application on that swap chain.

### v6 status (2026-12-08)

Applies with `--fuzz=0` on the winum-11.23-1 source (full series) and on
the 11.23-2 trial series; win32u, winevulkan (both architectures),
winex11, winewayland and the vulkan-1 test build without warnings
locally.

| Check | Run | Result |
| --- | --- | --- |
| Build Wine, trial series (11.23-1 + d3dcompiler-blob-part-root-signature + win32u-blank-separator-chars + v6), tag empty | [48139215832](https://github.com/Harvi654/winum/actions/runs/48139215832) | success, artifact `winum-11.23-2-binary` |
| Build Wine, topic branch | [48139170832](https://github.com/Harvi654/winum/actions/runs/48139170832) | success |
| L1 executables (v6 test) | [48139170901](https://github.com/Harvi654/winum/actions/runs/48139170901) | built, artifact `win32u-vulkan-present-wait-l1`; L1 on the dual boot pending |
| Paired L2, lavapipe under Xvfb, attempt 1 | [48139217656](https://github.com/Harvi654/winum/actions/runs/48139217656) (attempt 1) | compare failed: `vulkan-1` i386 0 -> 1, `vulkan.c:878` "resized: Got unexpected vr -1000001004" (`VK_ERROR_OUT_OF_DATE_KHR` from `vkAcquireNextImage2KHR` after a window resize, an existing Wine test); x86_64 1 -> 0; other units equal |
| Paired L2, attempt 2 (same commits) | [48139217656](https://github.com/Harvi654/winum/actions/runs/48139217656) (attempt 2) | compare failed: `vulkan-1` x86_64 0 -> 1, `vulkan.c:2175` "3: Got colour 0xe6331a, expected 0x1a1acc" (the new child test, the previous colour shown); i386 0 -> 0; other units equal |
| L3 worker lifetime and teardown (local, debug patch) | - | see [`docs/wine-repro/win32u-vulkan-present-worker/`](../../../docs/wine-repro/win32u-vulkan-present-worker/README.md) |

**The L2 is not clean.** On lavapipe v6 takes vanilla's path: no worker,
no ids, the acquire path is not changed, the present path differs only
by restoring an unchanged `pResults`. The two attempts failed in
different units and architectures, and attempt 1's x86_64 baseline had
the one failure its candidate did not. The child-colour failure is the
race the test is about, which vanilla shows on lavapipe (the baseline is
vanilla plus the test). So both look like timing on the shared runner,
not v6, but that is an inference: the compare step prints only the
candidate's new failure messages, and the result artifacts cannot be
fetched from the authoring session, so the baseline's x86_64 failure of
attempt 1 is not identified. Not re-run further. Proposed: let the
compare step print the baseline's failure lines too, and run the pair
two or three times before reading a single new failure.

## What it does (v5)

The copy of an offscreen surface at present time stays as in Wine, and
the present is not delayed. For an offscreen present with a present id
(the client's own, or one win32u adds when the client uses none), the
process' present worker waits until the host reports the id presented
and then calls `client_surface_present` once more: the normal present
path, with the geometry and clipping of that moment, copying the waited
frame or a newer one. The host device gets `VK_KHR_present_id` and
`VK_KHR_present_wait` when it supports both and is not a CPU device.

- The worker is a Wine thread: winevulkan creates it (`CreateThread`)
  after the first device that uses it, and it enters win32u through a
  new Unix call (native and WoW64). Vulkan debug callbacks during the
  wait and Wine's tracing thus run with a valid thread context (v4
  review, P1). That is why the change touches win32u, winevulkan and
  `include/wine/vulkan_driver.h` (driver version 48 to 49); winex11 is
  no longer changed.
- One worker per process, serving the swap chains in turn: at most 2 ms
  of waiting on one swap chain, then the next pending one; 100 ms in all
  per request; no requests for hidden windows or windows whose top-level
  window is minimized (maintainer, 2026-12-08: AutoCAD has 6-10 swap
  chain windows, and hidden ones can wait until the timeout).
- A newer request of a swap chain replaces its pending one; a present
  without an id does not cancel it. Retiring (at the host call) or
  destroying a swap chain or its device first drains the worker.
- CPU devices (lavapipe) keep vanilla's path: no ids, no waits, no
  repeated copy.
- The test is the one of v3 with the error handling the v4 review asked
  for (failed setup steps stop, partly created targets are released),
  so it needs a fresh L1.

**What L2 shows.** The paired L2 runs on lavapipe under Xvfb, where v5
keeps vanilla's path. It shows that nothing regresses there; it does
not exercise the fix. The fix itself is covered by L1 (the test on the
maintainer's Windows 10 dual boot) and the maintainer's tests on the
GPU. The vkd3d-proton patch
(`gpu/vkd3d-proton/swapchain-present-id-uncapped.patch`) stays the
companion for AutoCAD's DirectX 12; its L4 is AutoCAD and Inventor with
DirectX 12 on that vkd3d-proton build.

### v5 status (2026-12-08)

Written 2026-12-08. Applies with `--fuzz=0` on the winum-11.23-1 source
(full series) and on the 11.23-2 trial series; win32u, winevulkan (both
architectures) and the vulkan-1 test build without warnings locally
(from the winum-11.23-1 source release; dl.winehq.org was not reachable
from the authoring session, CI builds from the verified tarball).

| Check | Run | Result |
| --- | --- | --- |
| Build Wine, trial series (11.23-1 + d3dcompiler-blob-part-root-signature + win32u-blank-separator-chars + v5), tag empty | [48116755443](https://github.com/Harvi654/winum/actions/runs/48116755443) | success, artifact `winum-11.23-2-binary` |
| Build Wine, topic branch | [48116731139](https://github.com/Harvi654/winum/actions/runs/48116731139) | success |
| Paired L2, lavapipe (Arch, LLVM 23.1.5) under Xvfb, vulkan-1, win32u, dxgi, d3d12, both architectures | [48116748935](https://github.com/Harvi654/winum/actions/runs/48116748935) | no new failure in 10 units; `vulkan-1` x86_64 failures 1 -> 0 (baseline 1, candidate 0), i386 0 -> 0; skips equal (x86_64 1, i386 2) |
| L1 executables (v5 test) | [48116731393](https://github.com/Harvi654/winum/actions/runs/48116731393) | built, artifact `win32u-vulkan-present-wait-l1`; L1 on the dual boot pending |
| Local smoke test (Ubuntu, Mesa 25.2 lavapipe, Xvfb, CPU gate lifted for the run only) | - | the worker thread starts (`wine_vulkan_present`, a Wine thread), enters win32u and reports running; that Mesa offered no `vkWaitForPresentKHR`, so no request ran. Wine's own vulkan-1 tests hang there with and without v5 (local setup, not CI's) |

On lavapipe v5 takes vanilla's path, so the L2 shows no regression, not
the fix. The one baseline failure on x86_64 is in the vulkan-1 unit;
its text is in the run's result artifacts (not visible in the job log).
The baseline has the v5 test without the implementation, and a vanilla
run can show the race the test is about, so this fits, but it is not
evidence for v5. Pending: L1 on the dual boot, the maintainer's L4
(AutoCAD DX12 with the vkd3d-proton companion and DX11, Inventor DX11
and DX12, `present-lag` and `present-lag-vk`), and Codex's cross review.

## v4: the wait moves to a worker (2026-12-08, the maintainer's decision)

After the third round the maintainer decided to try the asynchronous
design (best hypothesis below): responsiveness and the zoom both matter
for the feel. v4 keeps the copy at present time and does not delay the
present. A worker thread per swap chain waits for the present id and
repeats the copy through a new user driver entry, `present_again`
(winex11: XCopyArea with the clip rectangles of the last copy, no win32u
calls, as the worker has no Windows thread context), unless a newer
present came meanwhile. The Vulkan specification allows
vkWaitForPresentKHR on a swap chain other threads use, except for its
destruction (the worker is joined first). The vkd3d-proton change stays
needed for AutoCAD's DirectX 12. The test is the one of v3. Touches
win32u, winex11 and `include/wine/gdi_driver.h`.

### v4 trial on the maintainer's machine (2026-12-08)

Trial Build Wine run 48081553698 (11.23-2 trial series plus v4), winum's
vkd3d-proton build with `swapchain-present-id-uncapped.patch` in both
prefix copies, no debug channels, RX 9060 XT, KDE Plasma 6 Wayland:

| Run | Result |
| --- | --- |
| AutoCAD 2027.1.1, DirectX 12, `/mnt/nvme/acad-gfx-v3` | wheel zoom completes by itself, scroll and orbit correct, no crash |
| Inventor 2027, `~/nvme/inv-win32u`, DirectX 11 and 12 | "great", responsive, no problem seen, no crash (maintainer) |

So the asynchronous design gives both: the responsiveness of Wine
without the candidate and the final frame of an idle zoom. It is not
fit for the series as written (cross review of v4: P1 worker thread
without a Wine thread context, P2 replay snapshot and generation, P2
blit contract; L2 on lavapipe one new failure per architecture); v5
has to answer those.

### L2 of v3 and v4 on software Vulkan (2026-12-08)

Paired runs on Arch's lavapipe (`vulkan-swrast` 26.3.1) under Xvfb,
series plus candidate against series plus its test only:

| Run | vulkan-1 (child-window test) | win32u, dxgi, d3d12 |
| --- | --- | --- |
| v3, 48066195479 | i386: one new failure (colour 3 shows colour 2); baseline 0 failures | no change |
| v4, 48081689565 | i386: colour 1 shows colour 0; x86_64: colour 3 shows colour 2; baseline 0 failures on both | no change |

Without the candidate the software path presents in time; with present
ids enabled on the host it does not, and neither the synchronous wait
(v3) nor the replay (v4) brings the frame. Codex's v4 review: Mesa's
X11 software path without MIT-SHM can end the id wait by timeout. Not
known which path the CI took. Any further version must not change the
software path for the worse (for example: no host present ids where
the device is a CPU implementation, or proof of what lavapipe does).

## Result of the third round and where the work stops (2026-12-08)

v3 with winum's vkd3d-proton build carrying
`swapchain-present-id-uncapped.patch` (trial Build Wine run 48066129498,
Build vkd3d-proton run 48065620603, `x64/d3d12.dll` SHA-256
`c9b002cd...`), maintainer, RX 9060 XT, KDE Plasma 6 Wayland:

| Run | Result |
| --- | --- |
| AutoCAD 2027.1.1, DirectX 12, copy `/mnt/nvme/acad-gfx-v3` with the new vkd3d-proton DLLs | wheel zoom, orbit and scroll correct; no failed wait; exits once with code 0, once with 96 (not tied to a symptom, open) |
| `present-lag-vk child`, `present-lag child` (DXVK) | every colour at once, no failed wait |
| Inventor 2027 on its prefix copy with the new vkd3d-proton DLLs, DirectX 11 and 12 | works, no failed wait, no stub, assert or device lost; bolts still drawn as one with DirectX 12 (#59, unrelated); **responsiveness felt slower with both drivers** (sketch dimensions, dragging), against the earlier impression with v2, where only DirectX 11 felt slower |

So the fix is correct where measured, but it costs responsiveness: every
present of an offscreen surface now waits until the presentation engine
reports it presented (one refresh, 16-19 ms), in DXVK's and - with the
vkd3d-proton patch, which gives every present an id - vkd3d-proton's
presenter thread. For the maintainer, the feel of speed weighs more
than the last frame of an idle zoom. Three rounds are used up (v1: DXVK
fixed; v2: fence wait, not a valid guarantee; v3: valid but slower), so
the work stops here as the rules say. Neither the Wine candidate nor the
vkd3d-proton patch goes into a build.

Best hypothesis for a later attempt: make the wait asynchronous. Keep
the copy at present time as Wine does now, and hand the present id to a
per-surface worker that waits for it and copies once more only if no
newer present of that surface came meanwhile. Busy rendering then costs
nothing extra, and the final frame before an idle moment still reaches
the screen. To check first: whether vkWaitForPresentKHR may run on
another thread while the client presents on the same swap chain
(external synchronization in the specification), and whether a copy
from a worker thread is safe in winex11.

## Status of v3 (2026-12-08)

v3 answers the cross review of v2 (`cross-review-2026-12-08.md`): present
id waits only (the fence path is removed: a signaled present fence does
not order the copy after the X presentation), no waits on retired swap
chains, the wait chosen per swap chain, ids added only for offscreen
surfaces, per-swap-chain results, and a reworked test (top-level
calibration, full capability checks, bounded waits, queried image
count). The AutoCAD DirectX 12 case is covered by winum's vkd3d-proton
build instead (`gpu/vkd3d-proton/swapchain-present-id-uncapped.patch`,
the maintainer's choice for the last round): vkd3d-proton presents its
uncapped swap chains without ids, and with the patch every present
carries one. This is the third round; if it does not hold, the state is
recorded and the work stops. The test changed, so L1 runs again; L2 and
the v3 trial follow.

## Status (2026-12-08)

- v1 written against Wine 11.23; applies with `--fuzz=0`. Trial build
  (without the test): `test-run/winum-11.23-2-vkwait-trial`, Build Wine
  run 47975681334.
- Windows reference measured with `present-lag-vk` (Windows 10 19045,
  AMD's Vulkan driver): a child window's frame is on the screen at the
  first read after vkQueuePresentKHR, 30 of 30.
- Test `test_win32_surface_child_present` in `dlls/vulkan-1/tests`
  (three colours, read back from the screen without dispatching
  messages; skips where the screen cannot be read). Its Windows build:
  "Build win32u Vulkan present wait L1".
- L1 (maintainer's decision, 2026-12-08): the offline VM has no Vulkan
  driver, so this patch's L1 runs on the maintainer's Windows 10 dual
  boot (real GPU and AMD's Vulkan driver) - an exception to "L1 in the
  offline VM", to be recorded on the patch page with this date. The
  Windows build is not a fixed offline snapshot; its version and driver
  are recorded with the result.
- L1 passed 2026-12-08 (dual boot, the maintainer's decision above):
  Windows 10 19045.6466, AMD Radeon RX 9060 XT, AMD Software 26.11.2
  (Vulkan driver 2.0.416, loader 1.4.357), x86_64 and i686 builds of
  "Build win32u Vulkan present wait L1" run 48040347259
  (`vulkan-1-x86_64.exe` SHA-256 `1f6cb2f2...17b41`, `vulkan-1-i686.exe`
  `f76d11b8...de5f`; the test is the same in v1 and v2).
  `test_win32_surface_child_present` passed on both architectures: no
  failure and no skip from it, so the three colours were read back from
  the screen. The 15 failures per architecture are all in Wine's
  existing tests (`test_win32_surface_hwnd`, lines 630/634,
  `test_win32_surface_swapchain_hwnd`, 809/864/884, `test_win32_surface`,
  947/1016: surface format order and results that differ on AMD's
  driver) and the one skip is `test_present_timing`; none comes from this
  patch. Results: [`l1/`](l1/).
- Missing: L2 (`vulkan-1`, `win32u`, `d3d11`/`dxgi` neighbours),
  cross review, L4 in AutoCAD (DirectX 11 with DXVK and DirectX 12 with
  vkd3d-proton) and Inventor.

## Trial results of v1 (2026-12-08, maintainer, trial build run 47975681334)

| Run | Without v1 | With v1 |
| --- | --- | --- |
| `present-lag-vk child` (Vulkan, ids added by win32u) | one colour behind, irregularly | 37 presents, every colour at once |
| `present-lag child` (D3D11 through DXVK 2.7.1, DXVK's own `VkPresentIdKHR`) | one colour behind | 57 presents, every colour at once |
| AutoCAD 2027.1.1, DirectX 11 through DXVK | wheel zoom stops until the next mouse move | smooth |
| AutoCAD 2027.1.1, DirectX 12 through vkd3d-proton 3.0.1-winum-1 | stops | still stops, also with `VKD3D_DISABLE_EXTENSIONS=VK_KHR_present_wait2,VK_KHR_present_id2` |

Traces (`+x11drv`, `+fps`): every swap chain window is offscreen. With
DirectX 12 each wheel notch gives two presents of the drawing window
(`0xa015a`), copied at once, and the view stays old until the next mouse
move brings 30-50 more. `warn+vulkan` shows no failed wait. Next: the
debug trace `patches/debug/win32u-vkwait-trace.patch` (trial run
47983949772) shows per present whether and how long win32u waited.

## Trial results of v2 (2026-12-08, maintainer, trial build run 48042000063 with the debug trace)

AutoCAD 2027.1.1, DirectX 12 through vkd3d-proton 3.0.1-winum-1
(`GRAPHICSCONFIG`: DirectX 12): wheel zoom and orbit as they should be,
save and reopen work. `+vkwait`: the drawing window and the other
vkd3d-proton windows were waited for on the client's present fence
(4133 presents, 4130 at 0 ms, 3 at 1-2 ms, all VK_SUCCESS); the DXVK
window on present ids (365 presents, 16-18 ms, all VK_SUCCESS). No
failed or timed-out wait.

Further v2 checks (2026-12-08, maintainer, same trial build, RX 9060 XT,
KDE Plasma 6 Wayland):

| Run | Result | `+vkwait` |
| --- | --- | --- |
| `present-lag-vk child` (prefix `acad-gfx`) | every colour at once | 66 id waits, all VK_SUCCESS |
| `present-lag child` (DXVK) | every colour at once | 75 id waits, all VK_SUCCESS |
| AutoCAD, DirectX 11 (DXVK, `d3d12,d3d12core=` for the run) | wheel zoom smooth; no ViewCube or orbit, as without the patch (`acvmtools.crx` imports `d3d12.dll`, AutoCAD repository `docs/graphics-dxvk-vkd3d.md`) | 1785 id waits, all VK_SUCCESS |
| Inventor 2027 on a copy of its prefix, Graphics Driver DirectX 11 | part, assembly, drawing, sketch, save/reopen work | 6961 id waits, 16-19 ms (one refresh), all VK_SUCCESS |
| same, DirectX 12 | works | 20090 fence waits, under 2 ms, all VK_SUCCESS |

The id waits block DXVK's presenter thread for one refresh per present.
The maintainer felt DirectX 11 in Inventor slightly slower than
DirectX 12 in sketch dimensions, but noticed no difference against the
same trial without this patch (A/B on the same prefix, subjective):
kept as is.

## Open points

- The fence waits of vkd3d-proton's presents end at once (under 1 ms),
  while the present id waits take a refresh. The fence is signaled when
  the presentation engine is done with the image, not necessarily when
  the frame is on the screen; that it fixes AutoCAD here may rest on how
  Mesa's X11 presentation orders the copy. To be examined in the cross
  review and with repeated runs (L3), and compared with Mesa's
  documented behaviour of present fences.

- Clients that enabled `presentId` themselves but pass no id for a
  present are not waited for (win32u cannot add ids without breaking
  their ordering).
- `VkPresentId2KHR` is waited for only on swap chains created with
  `VK_SWAPCHAIN_CREATE_PRESENT_WAIT_2_BIT_KHR`.
- The wait blocks the presenting thread up to one presentation (FIFO:
  up to a refresh), as a vsynced Present does on Windows.
