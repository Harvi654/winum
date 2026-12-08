# Cross-review of the offscreen Vulkan present wait, v4

Date: 2026-12-08. Reviewer: Codex. Author: Claude. Reviewed topic
`c2de019` and the matching patch in test-run `4fd383c` (SHA-256
`fba9acc0f16b334141c42c1b95b7b6b0c0fcff712cbec3a4d41ced74405ea572`).

**Verdict: hold out of the series.** Moving the wait off the submitter
is a plausible way to recover responsiveness. The worker can enter a
Windows callback without a Windows thread context, and its repeat can
use a stale X destination or clip. CI also has an unresolved v3
regression. A successful application trial alone cannot close those
gaps.

Read in full: all v4 patch hunks and header, candidate README, v2
review, the vkd3d-proton patch and its README entry. Traced the relevant
Wine 11.23 Vulkan lifetime, X11/GDI, error-handler and ntdll paths,
and the matching paired workflow and filtered results. Checked the
Vulkan rules and relevant functions in public Mesa 26.3.1. Compared
selected DXVK, vkd3d-proton and Mesa portions for similarity. No
vendor binaries were inspected. Patch line numbers below refer to
the v4 patch file unless indicated otherwise.

## P1 — A host Vulkan wait can dispatch a Windows callback

Lines 589–624. The pthread operations are native and a plain loader/
ICD wait needs no Wine TEB. The call graph does not stop at the ICD:
Wine forwards debug utils/report callbacks to the host, and a host
message invoking either thunk goes through `KeUserDispatchCallback`
(`dlls/winevulkan/vulkan.c:68–171,178–220`, `include/ntuser.h:114–119`).
`KeUserModeCallback` obtains the current Wine thread data and syscall
frame (`dlls/ntdll/unix/signal_x86_64.c:1740–1755`, with the corresponding
i386 path). `pthread_create` does not install that state. The callback
trampoline has no guard for the foreign thread. A conforming host with
a registered callback need only report a diagnostic during this call.
The risk is a crash or invalid callback dispatch. This is a source
finding, not an observed driver crash.

The X11 path has a separate logging issue. `X11DRV_expect_error` and
`X11DRV_check_error` themselves use pthread and Xlib. At `XSync` the
error handler can call Wine `TRACE` for both expected and ignored errors,
and other diagnostics for unexpected ones
(`dlls/winex11.drv/x11drv_main.c:238–293`). Wine 11.23's Unix debug
header looks up thread data with `pthread_getspecific`, and the no-data
branch avoids TEB access for these simple messages. It uses shared
`initial_info` buffers without per-thread ownership
(`dlls/ntdll/unix/debug.c:48–70,300–351`,
`dlls/ntdll/unix/unix_private.h:134–139`). Thus logging is reachable
and cannot serve as a general thread-safety guarantee. The expected
error scope covers only serials at or after its first request.
`XSync` also processes older errors through Wine's usual paths.

Use a Wine-attached thread with a valid callback context or redesign
the worker boundary so both Vulkan and X11 paths are safe on a foreign
thread. Validate enabled Vulkan diagnostics and X11 trace/error
paths explicitly.

## P2 — The last-present check and replay are not one operation

Lines 616–650 and 744–761. The worker calculates `latest` and unlocks
before invoking the callback. A newer present can submit and record
a different snapshot, or retirement can pass its handshake, before
the old worker takes `again_lock`. The old completion can then copy
using the new snapshot without having waited for the new present.
Also, a new present is counted only after its host submit and
immediate copy, leaving a gap where it has happened but the old
count still matches. Swapchain-local sequence numbers do not
identify a copy snapshot on a client surface shared by old and new
chains. The retire handshake correctly excludes host waits after
retirement, but it does not drain an already authorized replay.

Pass a surface generation with the wait request, publish changes in
submission order, and check that generation at the point where the
copy is committed. A usable latest ID may safely replace an older
pending ID if completion and geometry are tied to the same snapshot.
V4 cancels even a useful pending replay when a newer successful
present has no usable ID, and schedules no replacement. The last
frame can therefore stay stale until another event. An ID wait that
times out is dropped as well. A no-ID frame needs a real correlated
completion source to close this case. Keep it documented as outside
ID-only coverage.

## P2 — The X replay needs invalidation and a supported blit contract

Lines 789–925. `again_lock` protects the copied clip data and metadata,
but no detach, move/resize, reparent or offscreen-to-onscreen path
invalidates that snapshot. Wine detaches the client even while the
Vulkan surface object still owns it
(`dlls/win32u/window.c:296–330`,
`dlls/winex11.drv/init.c:274–378`). The source XID is assigned at
creation and is stable for the live surface object. The recorded
destination can still be valid after the drawable no longer belongs
there. Swallowing errors cannot prevent a successful copy to a stale
location or through an obsolete clip. Require synchronized invalidation
and a generation check, or dispatch the repeat through the normal
surface path with live geometry.

On the ordinary 1:1 path, the region is in monitor-scaled DC-relative
coordinates, and the destination origin and `IncludeInferiors` agree
with the core X11 path. However, the repeat saves the requested clip,
not the final effective device clip and visible source/destination
rectangle. It also narrows RECT values directly to X protocol fields
instead of using Wine's clipping conversion. Equal dimensions alone
do not establish equal depth/pixel format. Wine's
`X11DRV_StretchBlt` checks `same_format`, handles clipped visible
coordinates and can use a conversion fallback. A raw `XCopyArea`
may fail with BadMatch on unequal depth or copy the wrong pixel
interpretation for different visuals. Restrict replay to the
supported core fast path and save its effective parameters. Skipping
scaled copies is consistent with the stated scope. Sources:
`dlls/win32u/clipping.c:452–486`,
`dlls/winex11.drv/graphics.c:206–259`,
`dlls/winex11.drv/bitblt.c:695–701,809–878`.

The worker holds the shared `gdi_display` lock and global error mutex
across a synchronous server round trip. It releases `again_lock`
first, so I found no direct inversion with `record_present`, but
other GDI/X11 threads can still block behind `XSync`. Recording
also allocates and queries a region on each offscreen copy, including
the GL path, with no pending-worker check. Measure input-to-copy
and submit latency before claiming the performance problem is gone.

## P2 — The feature probe is misnested

Lines 470–483. The outer `if (p_vkGetPhysicalDeviceFeatures2KHR)`
survived from v2. The `else` binds to the inner core check. A core-only
host never probes its features. KHR-only and both-present cases
still work. Remove the outer conditional and test each pointer
combination. This is inherited from v3. It does not by itself explain
the i386 failure. The code also advertises its internal features to
the host even when the user driver has no replay hook. Gate optional
injection on a backend where it can be used.

## Vulkan ownership and the driver interface

- Vulkan permits concurrent present-ID waits with acquire and
  present on the same live swapchain. The request, count, busy flag
  and stop flag are serialized by the swapchain mutex. The monotonic
  injected ID counter relies on Vulkan's external synchronization
  for the swapchain, including across queues. Retirement clears the
  request and drains `worker_busy` before host creation, so no host
  wait remains in flight at that call. Retirement is currently set
  before capability queries and allocation, when Wine can still
  fail without calling the host. This may conservatively disable
  replay even if the native chain was never retired. Prefer the
  host-call boundary. Destruction stops and joins the worker before
  destroying the chain. The Vulkan device's destroy rule requires
  child swapchains to be destroyed first, and a surface must outlive
  its swapchains. On legal use the Vulkan surface's owned client
  reference therefore survives the worker. Window detachment and
  snapshot invalidation are the separate issue above. A client
  violating the destroy rule has no defensive device-level worker
  drain in this patch. [Vulkan WSI][wsi] · [Device lifetime][devices]
- Lazy `pthread_create` failure leaves the ordinary copy in place
  and retries on a later eligible present. It can leave an idle last
  frame stale. Initialization errors for the mutex/condition are
  ignored. Report degraded operation on a Windows-context path and
  define cleanup for partly initialized state.
- The appended `present_again` slot and designated initializers
  leave Wayland, macOS, Android and null drivers with a null hook
  in a consistent build. The name is understandable. Specify that
  it replays a copy, the synchronization contract and callback
  restrictions. The change touches two runtime DLLs and a
  driver-facing struct. Confirm the repository's one-DLL rule
  exception or split the boundary before series admission. Check
  driver ABI versioning if mixing out-of-tree drivers is supported.

## L2 and the Mesa explanation

Run [48066195479][v3] used Arch `vulkan-swrast` 26.3.1 and llvmpipe.
Both builds completed. The compare job found one added i386
`vulkan-1` failure: child colour index 3 expected red and observed the
previous blue. Baseline had zero failures in that unit. The test
proves an observable regression in that run. It does not report
whether a wait ran, whether it returned success or timeout, or
which Mesa X11 branch ran.

Mesa 26.3.1 runs the software GPU fence wait before handing the
image to the X11 backend (`wsi_common.c:2889–2900`). X11 queues the
presentation separately. The DRI3/SHM path sends the X Present
request, and the wait first checks the GPU timeline and then
checks ID progress from the matching X Present completion
(`wsi_common_x11.c:1424–1448,1680–1705,1771–1866,3055–3091`).
The fallback for software **without** MIT-SHM uses
`xcb_put_image` and flushes it, then returns the image to the acquire
queue without advancing that ID progress
(`wsi_common_x11.c:1871–1954,2095–2115`). Public code does not
support the claim that the software path generally reports ID
success before the drawable update. It supports queued presentation
and, for the no-SHM path if waits are actually enabled there, an ID
wait that may time out. There is also no source evidence that merely
enabling the two extensions switches X11 from synchronous to
asynchronous presentation. The precise failing path is unresolved.
[Mesa common WSI][mesa-common] · [Mesa X11 WSI][mesa-x11]

V4 preserves immediate copying and can repair a frame later if the
wait succeeds and a valid replay survives. It does not fix a host
timeout or a replay with obsolete parameters. A useful CI follow-up
would capture the host wait return and duration, selected WSI path
and whether a repeat ran, then repeat both variants. A baseline
pass means this run does not establish a regression test that
reliably distinguishes the fix. The v4 test hunks are byte-identical
to v3. The four-colour test still omits worker retirement and
teardown, a no-ID tail, and geometry transitions. Some setup
failures still proceed or bypass cleanup (lines 172–180, 224–230,
364–377 and 395–417). Gate the handle use and release partially
created targets. Recheck the changed v3/v4 test on Windows before
reusing the v1/v2 L1 result.

## P3 and validation

- Disable GraphicsExpose events for the one-off GC, handle a null
  `XCreateGC` result and free the allocated region buffer when the
  second `NtGdiGetRegionData` call fails (lines 832–852, 897–906).
- The vkd3d-proton change keeps `use_present_id` tied to pacing;
  uncapped presents can still carry monotonic IDs without changing
  the frame-latency handle path. “Every present” is conditional on
  enabled wait and `!present_id_valid`. Extra host ID work is
  observable in Mesa's additional timeline and completion bookkeeping.
  Avoid claiming it is free. Update the older synchronous wording
  in the candidate and companion READMEs. [vkd3d-proton presenter][vkd3d]
- The worker/replay arrangement and lock protocol differ from the
  presenter/pacing paths I compared. I found no distinctive copied
  implementation in the public DXVK, vkd3d-proton and Mesa sections
  reviewed. This is a limited similarity assessment. [DXVK][dxvk]
- **Verified locally:** applied the full winum series to the
  SHA-256-verified Wine 11.23 source in the earlier checkout and
  dry-ran all seven v4 file changes with zero fuzz. Compared the
  v3/v4 test hunks and v4 topic/CI patches byte for byte.
- **Open:** v4 paired run [48081689565][v4] was in progress when
  checked. No new runtime or Windows measurement was performed in
  this review. L4 for v4 remains open.

[wsi]: https://github.com/KhronosGroup/Vulkan-Docs/blob/ec77e84a2a1d5c56f4fead970a1db9150ec39d1b/chapters/VK_KHR_surface/wsi.adoc
[devices]: https://github.com/KhronosGroup/Vulkan-Docs/blob/ec77e84a2a1d5c56f4fead970a1db9150ec39d1b/chapters/devsandqueues.adoc#L3569
[mesa-common]: https://gitlab.freedesktop.org/mesa/mesa/-/blob/mesa-26.3.1/src/vulkan/wsi/wsi_common.c#L2889
[mesa-x11]: https://gitlab.freedesktop.org/mesa/mesa/-/blob/mesa-26.3.1/src/vulkan/wsi/wsi_common_x11.c
[vkd3d]: https://github.com/HansKristian-Work/vkd3d-proton/blob/v3.0.1/libs/vkd3d/swapchain.c#L3104
[dxvk]: https://github.com/doitsujin/dxvk/blob/v2.7.1/src/dxvk/dxvk_presenter.cpp#L1254
[v3]: https://github.com/Harvi654/winum/actions/runs/48066195479
[v4]: https://github.com/Harvi654/winum/actions/runs/48081689565
