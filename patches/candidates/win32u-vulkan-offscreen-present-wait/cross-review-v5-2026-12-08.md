# Cross review of offscreen Vulkan present wait v5

**2026-12-08 · Verdict: hold outside `patches/series`.** The AMD trial shows
that v5 can preserve v4's responsiveness and finish the idle zoom. Fix the
swapchain teardown race and define a worker shutdown path before promotion.

Reviewed `99824d2` and `b3b14fc`. I read the full candidate patch, including
the test and generated hunks, and the v5 README and status update. I used the
handoff and v2/v4 reviews for context. I traced the affected paths in Wine
11.23 with the full winum series. I inspected the relevant X11 and Wayland
surface callbacks, the Vulkan WSI rules, and the present-wait code in public
Mesa, DXVK, and vkd3d-proton sources. The trial and paired workflows were
checked for the patch revision and reported results.

Line numbers below refer to [the v5 patch](win32u-vulkan-offscreen-present-wait.patch)
unless a Wine source path is given.

## P1 · Blockers

### Swapchain destruction can leave a retry queued for freed memory

`dlls/win32u/vulkan.c`, `drain_present_requests`, `win32u_present_worker`, and
`win32u_vkDestroySwapchainKHR` ([574–601](win32u-vulkan-offscreen-present-wait.patch#L574),
[647–669](win32u-vulkan-offscreen-present-wait.patch#L647),
[798–807](win32u-vulkan-offscreen-present-wait.patch#L798)).

1. The worker is waiting for swapchain A and B is queued. Destroying A scans
   the queue, finds no A, and releases the mutex while waiting for active A.
2. The wait for A returns `VK_TIMEOUT` with time remaining. A is still eligible
   for retry, so the worker queues A behind B, clears the active pointer and
   signals the condition. It takes B before releasing the mutex.
3. The destroyer sees B active and frees A. A's list entry remains queued.
   The worker can dereference freed memory and wait on the destroyed host
   swapchain when it next takes A.

This follows from the lock and queue transitions on an otherwise valid
application destroy path. The retirement path already marks `retired` under
this mutex immediately before host `vkCreateSwapchainKHR`, so it prevents that
retry and waits for both the current native wait and any replay to finish.
Apply the same cancellation invariant to destruction. Publish cancellation
before the scan, then establish that no active or queued work can retain A
before host destruction. A two-swapchain test with one timed-out wait and a
concurrent destroy would exercise the failing transition. Under valid Vulkan
usage, the client destroys swapchains before their device, so the device-level
drain cannot substitute for correct swapchain teardown.

### The permanent PE thread changes process lifetime and can strand teardown locks

`dlls/winevulkan/loader.c`, `start_present_worker` and `present_worker_thread`,
and `dlls/win32u/vulkan.c`, `win32u_present_worker` and `drain_present_requests`
([973–1014](win32u-vulkan-offscreen-present-wait.patch#L973),
[574–669](win32u-vulkan-offscreen-present-wait.patch#L574),
[762–767](win32u-vulkan-offscreen-present-wait.patch#L762)).

`CreateThread` gives the worker a Wine thread context for host Vulkan debug
callbacks, Wine tracing and the GDI copy. The native and WoW64 dispatch paths
agree. The loader's module reference covers the worker's entry point. After
successful startup the Unix entry loops indefinitely, including after the last
eligible device is gone. It never reaches `FreeLibraryAndExitThread`. A client
that destroys its Vulkan objects, unloads its copy of winevulkan, and finishes
its last application thread with `ExitThread` can leave a process running
indefinitely. Wine's `RtlExitUserThread` exits the process only for the last
thread (`dlls/ntdll/thread.c:238`).

Explicit `ExitProcess` has a separate hazard. Wine terminates the other threads
before process detach (`dlls/ntdll/loader.c:3931`, `server/process.c:1461`). A
terminated worker can leave `present_worker_lock` or `surfaces_lock` held. If
process-detach cleanup enters a Vulkan destroy path that needs the former
mutex, it can block before the timed liveness check is reached. The timeout
only helps a caller that can acquire the mutex. This is a source-derived
shutdown risk, with no observed hang in the trial. Give the worker its own
stop and restart protocol, including the module reference and tracked handle,
and account explicitly for process termination before cleanup can wait on it.
Also account for teardown entered under the loader lock. Avoiding a thread
join in `vkDestroyDevice` still leaves the active-request drain there.

## P2 · Fix before promotion

### Replay eligibility is broader than the backend and feature contract

`convert_device_create_info`, `get_present_wait`, and `win32u_vkQueuePresentKHR`
([704–751](win32u-vulkan-offscreen-present-wait.patch#L704),
[819–839](win32u-vulkan-offscreen-present-wait.patch#L819),
[860–917](win32u-vulkan-offscreen-present-wait.patch#L860)). The probe now tries
an enabled KHR entry point first, falls back to the core pointer when the
physical API version is at least 1.1, and leaves the features clear when neither
is callable. Thus KHR-only, core-only, both and neither all have reachable
paths subject to those gates. The copied feature structures are augmented in
place or appended from the temporary device-create pool. Host v1 enablement
requires both advertised extensions and both probed feature bits.

`present_replay` itself requires only a swapchain extension and a non-CPU
physical device. That can request a worker for a backend with no offscreen
replay contract or a device with no usable wait path. It can also enable host
present ID/wait features before discovering that PE worker creation failed.
Gate host enablement and the worker on an explicit backend capability and a
usable wait path. The wait2 path also deserves an explicit check for the
client-enabled `presentWait2` feature, in addition to the function pointer and
swapchain flag that it currently records.

CPU devices skip Wine's feature injection, its IDs and the worker. They still
get private `pResults` when the caller supplied none and extra allocations for
more than 16 swapchains. This can change the result used for a particular
swapchain in a mixed-result call, or add an allocation failure, even with
replay disabled. Keep the disabled path's original result handling and
allocation requirements if it is intended to match vanilla Wine.

### Replay checks become stale before the copy commits

`win32u_present_worker`, `queue_present_request`, and `win32u_vkQueuePresentKHR`
([639–685](win32u-vulkan-offscreen-present-wait.patch#L639),
[919–929](win32u-vulkan-offscreen-present-wait.patch#L919)). Reusing
`client_surface_present` fixes v4's cached X geometry and raw blit. Wine checks
the attached window and offscreen state under `surfaces_lock` and uses the
normal driver copy, including its clipping and scaling. On X11 a null HDC
leaves no redirected copy. I found no direct synchronous call to the window
owner in that normal X11 copy path. The backend gate still matters because
driver callbacks can perform work even with a null HDC.

The worker checks for a newer request under `present_worker_lock`, releases
it, then obtains the surface lock inside `client_surface_present`. A newer
present can publish work in between, and the hidden/minimized check runs
before the host wait. The replay samples live pixels, so this does not restore
an old rectangle or an old saved image. It also cannot establish that the
surface generation at the copy is the one the completed wait applied to.
Couple surface and submission validity to the final copy, including visibility
and transitions through detach or reparent. Avoid taking the worker mutex
across the GDI call without a lock-order and reentrancy analysis.

Keeping an older pending request across a successful no-ID present preserves
its normal immediate copy and gives it another chance to be seen. If the older
request completes before that new present reaches the drawable, no further
copy is scheduled for the newest frame. This limitation also exists in vanilla
Wine. The current code provides no evidence that the extra copy by itself
regresses that case on the measured backend, and no completion guarantee for
the no-ID frame. A wait on one swapchain also cannot serve as completion proof
for a second swapchain reaching the same window.

### The child test reuses potentially in-flight objects after a timeout

`dlls/vulkan-1/tests/vulkan.c`, `present_clear_colour` and
`test_win32_surface_child_present`
([310–354](win32u-vulkan-offscreen-present-wait.patch#L310),
[453–493](win32u-vulkan-offscreen-present-wait.patch#L453)). The setup changes
stop on window, command-pool, buffer, fence, DC or target creation failures and
release the resources already created. The distinct top-level calibration
and the four child colours still test whether Windows shows successive
presents without dispatching messages to that child.

After a successful image acquisition or queue submission, a fence wait can
time out while the operation still owns the fence and, for the submission,
the command buffer. The helper returns `FALSE` but the child loop continues
with the same objects. This can introduce invalid Vulkan calls after the
original failure. Stop the sequence on that failure and account for outstanding
acquire and submit work before freeing resources. Check the reset calls, and
separate a failed calibration present from a successful present whose pixels
cannot be read. The latter is a valid environmental skip.

## P3 · Clarify timing and status

- Idle workers sleep on the condition variable. A timed-out request moves to
  the tail, so other queued swapchains get a turn. Two milliseconds is the
  timeout passed to each host wait. The 100 ms deadline is consulted only on
  timeout, so an expired request can start another wait and a late success can
  still replay. Neither number bounds queue delay, host scheduling, or time
  spent in the synchronous copy. Document these as a per-call timeout and a
  retry budget, or enforce expiry before waiting and before replaying. See
  [603–669](win32u-vulkan-offscreen-present-wait.patch#L603).
- The [patch page](../../../docs/patches/win32u-vulkan-offscreen-present-wait.md)
  already explains that the v5 L1 run is pending. Its machine-readable `l1`
  marker currently appears unconditional. Restore the marker when the changed
  test passes on both Windows architectures.

## Verification

| Check | Evidence |
| --- | --- |
| Patch application | Verified locally with `--fuzz=0` against the official Wine 11.23 source with the full winum series. |
| Generated code and ABI | Regenerated `loader_thunks.h` and `vulkan_thunks.c` with Vulkan registry `v1.4.369`. Both match byte for byte. The manual Unix call order and native/WoW64 table entries agree. The driver version increase from 48 to 49 accounts for the changed `vulkan_funcs` interface. |
| Trial build | [Run 48116755443](https://github.com/Harvi654/winum/actions/runs/48116755443) succeeded and used the reviewed patch. |
| Paired L2 | [Run 48116748935](https://github.com/Harvi654/winum/actions/runs/48116748935) used the reviewed patch. Verified no new failures across the paired `vulkan-1`, `win32u`, `dxgi` and `d3d12` units on both architectures. `vulkan-1` failures were 1 → 0 on x86-64 and 0 → 0 on i386. The CPU exclusion leaves worker and replay behavior outside this run's coverage. |
| L1 | [Run 48116731393](https://github.com/Harvi654/winum/actions/runs/48116731393) built both executables. Execution of the v5 test on Windows is pending. |
| Maintainer's AMD trial | Reported zoom completion in AutoCAD DX11 and DX12, responsive Inventor DX11 and DX12, and immediate child and top-level colours in both reproducers. The v5 AutoCAD DX12 trace reported 2 worker starts, 151 replays, 286 superseded requests, zero timeouts and zero wait failures. This is maintainer evidence. I did not repeat the hardware run. |

The present-ID wait model keeps the v3 decisions to drop present fences, use
per-swapchain IDs and results, inject nonzero IDs only for offscreen surfaces,
and drain old swapchains before host retirement. The Vulkan WSI rules permit
a wait alongside present/acquire but forbid waits on a retired swapchain and
require valid object lifetime through the wait. The PE thread, normal Wine
blit and CPU exclusion are improvements with distinct coverage in the trial
and CI. [Vulkan WSI rules](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html)

The patch header credits Claude, states the measured Windows behavior and
explains why `win32u` and `winevulkan` both change. The worker loop and ID use
share ordinary present-wait patterns with the public implementations I
checked. I found no distinctive matching block or indication of copied code
in that limited comparison. This review used public source and the reported
measurements.
