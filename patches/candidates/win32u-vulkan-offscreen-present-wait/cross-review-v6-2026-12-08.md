# Cross review of offscreen Vulkan present wait v6

**2026-12-08 · Verdict: hold outside `patches/series`.** The v5
swapchain destroy/requeue race is closed. The worker now has a normal end
and can restart, but it can still strand a lock needed during process exit.
The paired L2 also remains unresolved.

Reviewed `e3d71e9` and `9755044`. I read the full v6 patch, its README and
status page, the v5 review, the worker lifetime reproducers and their debug
patch. I traced the affected paths in Wine 11.23 with the full winum series
and checked both paired CI attempts. Line ranges below refer to the
[v6 patch](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch) unless a Wine source
file is named.

## P1 · Blocker

### `ExitProcess` can still leave `surfaces_lock` owned by the terminated worker

`dlls/win32u/window.c`, `client_surface_present_again`
([1283–1304](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1283)), and
`dlls/win32u/vulkan.c`, `present_worker_run` and `drain_present_requests`
([779–796](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L779),
[877–894](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L877)). This is the
second v5 blocker, partly resolved.

Wine's `RtlExitUserProcess` terminates the other threads before process
detach (`dlls/ntdll/loader.c:3931`, `server/process.c:875`). A worker killed
inside `client_surface_present_again` can leave the ordinary
`surfaces_lock` locked. During detach, `vkDestroySwapchainKHR` can detect
the dead worker and finish draining, then `vkDestroySurfaceKHR` can block
indefinitely in `use_window_client_surface` or `client_surface_release`
(`dlls/win32u/vulkan.c:1589`, `dlls/win32u/window.c:421,488`). This can occur
after the application has stopped calling `vkQueuePresentKHR`, since the
replay outlives that call. The same lock can be stranded by an ordinary
presenting thread in Wine 11.23, but v6 adds a new interval in which the
application cannot quiesce the replay thread by joining its own renderer.

The Linux robust mutex only covers `present_worker_lock`. The reported
forced-lock test kills the worker during a deliberate sleep under that
mutex. The detach DLL destroys the swapchain and device only. It never
runs surface cleanup with the worker killed under `surfaces_lock`.
Treat that shutdown case as open. Establish a protocol that prevents
teardown from waiting on locks that forced worker termination may abandon.
A diagnostic checkpoint inside the replay's `surfaces_lock` and a detach
case that also destroys the surface would cover the missing path.

## P2 · Fix before promotion

### Normal worker shutdown is defined, but the exit status and loader-lock cases remain

`present_worker_run`, `win32u_present_worker`, and the PE loader entry
([825–850](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L825),
[897–918](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L897),
[970–1001](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L970),
[1318–1381](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1318)).

The reservation and per-device references prevent a normal idle stop while
creation is in flight. Failed creation balances its references. The worker
closes its tracked handle when it stops, drops the module reference via
`FreeLibraryAndExitThread`, and a later reservation can start a new one.
When idle with a live device, the worker checks once a second whether it is
the last thread. The author's debug run supports the normal stop, restart
and eventual process exit paths.

- **Exit code.** If the application would have ended with `ExitThread(n)`,
  the helper can become the last thread and exit with 0 instead. That is
  observable by a launcher. It can also happen after the application has
  destroyed the final device if the worker has been signaled but has yet to
  exit. The sequence test establishes exit, but its final application
  thread returns 0. Verify the last-application-thread case with a nonzero
  exit status and decide how to preserve it. Wine 11.23 uses the last
  thread's status (`dlls/ntdll/thread.c:238`, `server/process.c:982`).
- **Loader lock.** The 2 ms host timeout does not bound application code
  invoked by a Vulkan debug callback. During live DLL unload, detach can
  drain a swapchain while holding the loader lock, while an in-flight
  worker callback on that swapchain tries to acquire it, for instance by
  calling `LoadLibrary`. The drain sees a live worker and keeps waiting.
  This is distinct from forced termination during `ExitProcess`. Avoid a
  synchronous dependency on a callback that can need a lock held by the
  destroyer, or define and enforce a replay eligibility restriction that
  prevents the cycle. See [779–796](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L779)
  and [869–875](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L869).
- **Robust recovery scope.** The Linux owner-death case helps the tested
  wait and teardown path. `EOWNERDEAD` does not identify which thread died
  or certify the state of the intrusive list. `present_worker_lost()`
  assumes it can traverse that list immediately. The repro only covers a
  stable list state. The code also ignores mutex initialization and lock
  acquisition errors and uses a non-robust mutex outside Linux, although
  X11 opts in there too. Handle initialization and recovery failure and
  gate replay where its shutdown contract is unavailable. See
  [678–757](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L678) and
  [1520–1525](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1520).

### Replay checks are closer to the copy, but generation is still per swapchain

`client_surface_present_again`, `is_present_request_current`, and
`queue_present_request`
([799–812](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L799),
[920–935](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L920),
[1283–1304](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1283)). The new
helper checks attachment, refreshes the geometry and verifies offscreen
state, visibility and root minimization under `surfaces_lock`. A failed
DC lookup prevents the blit. The driver uses its normal DC, clip region,
scaling and copy. The worker releases its own mutex before entering GDI.

The serial validates the latest **queued ID for this swapchain**. It is not
a generation for the underlying window or drawable. Reparenting, resizing
and offscreen transitions can change the live destination or source during
the host wait without invalidating the serial. Also, the producer publishes
the next serial under a different mutex, so the existing check does not
make publication and the actual copy atomic. Retaining an older request
across a no-ID present preserves the immediate vanilla copy and may help,
but if the older replay runs before the no-ID frame reaches the drawable,
there is no further copy scheduled for it. The live blit never reuses a saved
image, yet the claim that it can only copy the waited frame or a newer one
is stronger than these checks establish. Invalidate outdated drawable
requests at the copy boundary, or narrow the guarantee to the verified X11
case with stable geometry and source identity.

### The test can still destroy a Vulkan instance with live objects

`dlls/vulkan-1/tests/vulkan.c`, `present_clear_colour`, the `leak` path,
and `for_each_device_instance`
([300–390](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L300),
[482–580](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L482)). The child loop
now stops on a failed present, checks both resets and skips calibration
only when the successfully submitted colour cannot be read. The four
child colours still express the measured Windows behavior.

If the second fence wait also fails, `leak:` leaves the busy swapchain,
surface and device alive, then returns to `for_each_device_instance`. That
helper unconditionally calls `vkDestroyInstance`. The surface must have
been destroyed first. This still invokes invalid Vulkan teardown in the
very case that the change tries to contain. Propagate the busy result to
the owner of the instance or isolate the hang-prone test in a subprocess,
so the test can report its original failure without tearing down live
Vulkan objects. A failed reset or a completed failed calibration does not
hit this path. [Vulkan instance lifetime rule](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroyInstance.html)

### Paired software L2 still fails the no-new-failures requirement

[Attempt 1](https://github.com/Harvi654/winum/actions/runs/48139217656/attempts/1)
and [attempt 2](https://github.com/Harvi654/winum/actions/runs/48139217656/attempts/2)
of `48139217656` both ran all five declared units on both architectures.
Both new failures were in the `vulkan-1` Vulkan unit, at different
assertions and on different architectures.

| Attempt | Candidate delta |
| --- | --- |
| 1 | i386 `vulkan.c:878`, 0 → 1, existing resize test received `VK_ERROR_OUT_OF_DATE_KHR` from acquire. x86-64 went 1 → 0. |
| 2 | x86-64 `vulkan.c:2175`, 0 → 1, the last child colour was one frame behind. i386 stayed 0 → 0. |

The paired baseline carries the same test hunks. The CPU path leaves the
original acquire path, present arguments and result handling in place and
never starts the worker. Timing variability on Xvfb/lavapipe is plausible.
The first attempt's x86-64 baseline failure was not identified in its compare
output, and the artifact download returned HTTP 404. The evidence does not
establish that the runner caused either failure. Capture the filtered
assertions from both sides in repeated pairs, including failures present
only in the baseline. This run cannot validate replay on the AMD hardware.

While this review was being prepared, the topic gained a test-only revision
that marks the child colour assertion `flaky_wine` on CPU devices. That
revision leaves the worker and test cleanup unchanged. It does not explain
the resize failure or identify the earlier baseline assertion.
[Follow-up commit `8ca330e`](https://github.com/Harvi654/winum/commit/8ca330e)

## P3 · Scheduling wording

`present_worker_run` and `queue_present_request`
([839–894](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L839),
[925–933](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L925)). The worker
sleeps on the condition variable when idle, with a one-second thread
lifetime check. Each host wait receives a 2 ms timeout. A timed-out
request goes to the tail if still eligible, and is dropped before another
wait once its deadline has passed. A wait begun before the deadline can
still succeed and replay afterwards, as the header says. The deadline is
set when the request is queued after the normal copy. Describe it as a
100 ms retry budget from enqueue. The synchronous copy can still delay service of other requests.

## Closed since v5 and verification

- **Destroy vs. timeout requeue is closed.** Destroy and old-swapchain
  retirement publish `retired` under the same mutex used to requeue. The
  drain removes matching entries on every wake and waits for active work
  before the host call. The worker clears its active pointer only after
  the copy completes. Device teardown disables its requeue path before
  draining. The author's fake-wait sequence tests exercise the original
  two-swapchain transition without claiming coverage of the real host wait.
  See [779–796](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L779),
  [887–894](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L887), and
  [1061–1119](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1061).
- **Backend gate and disabled path.** Only winex11 sets
  `offscreen_present_again`. The gate requires both v1 extensions and
  features plus a non-CPU device. The enabled KHR probe takes priority
  over the core 1.1 entry point and absent usable entries leave replay off.
  Wait2 checks the client feature, swapchain flag and host function.
  Without a running worker there are no extra present allocations, IDs
  or replacement results. See [945–967](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L945),
  [1012–1048](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1012),
  [1133–1150](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1133), and
  [1194–1225](https://github.com/Harvi654/winum/blob/9755044/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1194).
- **Independently checked.** Zero-fuzz dry run on the official Wine 11.23
  source plus the full series. Regenerated `loader_thunks.h` and
  `vulkan_thunks.c` with Vulkan registry `v1.4.369` and matched both files
  byte for byte. The native and WoW64 dispatch order agrees, and driver
  version 49 covers the changed driver table layouts. The topic patch
  matches the patch in the paired build and trial build by SHA-256.
- **Build and runtime status.** [Trial 48139215832](https://github.com/Harvi654/winum/actions/runs/48139215832)
  and [topic build 48139170832](https://github.com/Harvi654/winum/actions/runs/48139170832)
  succeeded. [L1 build 48139170901](https://github.com/Harvi654/winum/actions/runs/48139170901)
  built the executables. Windows execution of the changed test and the
  v6 AMD trial remain pending in the reviewed record. I did not repeat the
  author's debug-patch L3 runs or run Wine or Windows tests in this review.
