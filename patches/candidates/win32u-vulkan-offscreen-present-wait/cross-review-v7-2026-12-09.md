# Cross review of offscreen Vulkan present wait v7

**2026-12-09 · Verdict: keep v7 outside `patches/series` and close this
three-round design.** The four guarded Vulkan destroys no longer enter
the blocked v6 teardown path. Process detach can still hang on an X11 lock
left by the worker, and the shared surface mutex can resume with
inconsistent state after owner death. All three software Vulkan L2 pairs
are clean.

Reviewed `1bfc7a9` and `a31352f`. I read the candidate patch, README v7
section, status update, v6 findings, and the worker reproducers and debug
patch. I traced the affected paths in Wine 11.23 with the full winum series
and checked the per-unit results of all three CI pairs. Line numbers for
candidate code refer to [the patch at `a31352f`][patch]. Wine source
references use the full-series source before the candidate is applied.

## P1 · Blockers

### The worker can strand an X11 lock needed by window teardown

The four PE entry points `vkDestroySwapchainKHR`, `vkDestroySurfaceKHR`,
`vkDestroyDevice`, and `vkDestroyInstance` now return before their Unix
calls during process detach. Wine's `RtlExitUserProcess` terminates the
other threads before `LdrShutdownProcess` sets the shutdown flag. The PE
loader therefore does not stop or drain the worker from process detach.
Outside process shutdown the entry points still perform the normal
explicit destroys, including if called during a real unload. Winevulkan's
own `DllMain` does no teardown in either case. [Loader guards][destroy]

That closes the specific v6 call chain from `vkDestroySurfaceKHR` to
`surfaces_lock`. A remaining call chain uses an ordinary window destroy.
With no application present in flight, the worker can still be copying.
During the copy, X11's `X11DRV_client_surface_present` calls
`X11DRV_get_whole_window`, which takes the non-robust `win_data_mutex`
through `get_win_data` (`dlls/winex11.drv/init.c:381`,
`dlls/winex11.drv/window.c:2891,3104,3893`). If `ExitProcess` kills the
worker there, the exit thread can recover `surfaces_lock` and then block
on `win_data_mutex` in the X11 detach callback. `DestroyWindow` reaches
that callback via `detach_client_surfaces`
(`dlls/win32u/window.c:5566`, `dlls/winex11.drv/init.c:274`). The worker
also reaches shared display locks during the blit. Wine already takes
these locks on the normal present path, but the worker extends the
exposure beyond the return of the application's present call.

The reported shutdown repro deliberately stops the worker at
`is_present_request_current`, before `NtUserGetDCEx` and the X11 present
callback. It proves outer-lock recovery for the injected checkpoint. It
does not execute the failure window above. The best remaining hypothesis
is that replay needs a lifetime tied to an existing application or window
thread, or must leave shared driver and GDI state unreachable from a
worker that process exit can terminate. This is a source-derived blocker.
No shutdown hang at that X11 checkpoint was measured. [Repeat copy][copy]
[Debug checkpoint][debug]

### `surfaces_lock` owner-death recovery can expose inconsistent state to vanilla callers

`lock_surfaces()` calls `pthread_mutex_consistent()` on `EOWNERDEAD` and
then lets every caller operate on the existing state. The mutex is shared
by normal window, OpenGL and Vulkan surface paths even when replay is off.
With ordinary acquisition, the same critical sections remain serialized.
After owner death, obtaining the mutex gives no guarantee that the old
owner completed a surface list, reference count or driver update.

For example, `use_window_client_surface(..., FALSE)` moves a surface into
`unused_surfaces` and adjusts its reference count. If the owner dies during
`list_add_head`, the old head's backward link can already point to the
inserted node while the list head's forward link still points to the old
head. A later `client_surface_release_locked()` can unlink and free the
old head via the new backward link, leaving the list head pointing to
freed memory. Vanilla Wine would still block on the abandoned lock. This
change permits callers to continue on potentially inconsistent state,
including processes that never create the worker. Compare
`dlls/win32u/window.c:292–330,488–509` and `include/wine/list.h:68–101`.
The debug repro kills the worker during a sleep in a stable list state.
It does not establish recovery from an interrupted list mutation.
Preserve the shared-state invariant or fail closed before using it after
owner death. [Shared lock and callers][surface-lock]

## P2 · Remaining correctness and scope gaps

### Preserving the last application's exit status is still best effort

The reported `ExitThread(42)` case now succeeds when the worker is idle
with a device alive. The recording path still has a race even with normal
`ExitThread` and no `TerminateThread`. If the worker returns from the Unix
entry and decrements `present_worker_threads` to zero, the application
thread can then call `ExitThread(42)` while the worker is still alive.
Its `DLL_THREAD_DETACH` sees zero and records nothing. The worker can
subsequently see itself as last and use a stale handle or exit with 0.
Further, `DLL_THREAD_DETACH` runs before actual thread termination, so the
order of recordings need not be the order of final exits. The explicit
`STILL_ACTIVE` test also maps a terminated thread's status 259 to 0.
Wine's `RtlExitUserThread` and `LdrShutdownThread` are the relevant
ordering points (`dlls/ntdll/thread.c:238`, `dlls/ntdll/loader.c:3948`).
The normal worker stop and restart are implemented. The general exit code
claim needs a termination-order source, or narrower wording that names
these limits. [PE worker and recording][exit-code]

### Robust worker-lock errors are logged without preserving exclusion

On owner death, v7 disables replay and resets the queue head without
walking a potentially interrupted list. It keeps an active pointer when
the worker is alive, allowing normal teardown to drain it. These changes
address the v6 recovery design. The exit test holding this mutex confirms
that process detach bypasses it. There was no recovery attempt in that
case, so it is not evidence that the worker mutex recovery path ran.

If `pthread_mutex_lock()` fails to acquire the worker mutex, the wrapper
ignores its return and the caller proceeds with shared state. Similarly,
a failed `pthread_mutex_consistent()` is logged, but a later unlock can
make the mutex unrecoverable and later callers will still proceed.
`lock_surfaces()` also logs lock errors and returns to a caller that assumes
it owns the lock. Both initialization paths ignore the result of
`pthread_mutexattr_init()` and the fallback mutex initializer. These are
failure-path findings, not failures observed in L0 or L2. Do not enter a
critical section without a lock, and require successful initialization
before using it. [Worker mutex][worker-lock] [Surface mutex][surface-lock]

### The global process-exit policy covers four Vulkan entry points

The shutdown guard is unconditional, including on CPU devices and other
backends. That changes Wine 11.23's behavior during process detach even
where there is no replay. It is also narrower than the commit's claim that
winevulkan destroys no Vulkan object at exit. For example,
`vkDestroyCommandPool` and generated `vkDestroyFence` still dispatch to the
host during process detach. The new guard covers the four paths identified
in the v6 finding. Describe that scope explicitly and do not infer general
Vulkan or driver shutdown safety from it. [Loader guards][destroy]

## P3 · Test evidence and wording

- `leaked_device` fixes the v6 invalid `vkDestroyInstance` on the busy
  fence path. The containing iteration skips destruction for that one
  instance and resets the marker after its device loop. The CPU-only
  `flaky_wine_if` covers only the child pixel assertion. It leaves setup,
  submission and cleanup assertions intact and preserves the strict
  Windows and eligible GPU checks. `leaked_device` and `flaky_wine` do not
  depend on the production worker. [Test changes][test]
- The current `ExitProcess` repro exercises swapchain and device destruction
  and a Win32 `DestroyWindow`, with injected pauses for the two named
  locks. It does not call `vkDestroySurfaceKHR` or `vkDestroyInstance` in
  detach, exercise real `FreeLibrary` with live debug reporting, or hold a
  nested X11 lock at the termination checkpoint. The four guarded entry
  points and both debug conversions were verified by inspection. The
  legacy debug-report and debug-utils conversions return before forwarding
  a callback on the recorded worker, for both native and WoW64 dispatch.
  The specific loader-lock cycle via a synchronous Vulkan debug message
  from the worker is closed. [Repro DLL][repro] [Debug callbacks][callbacks]
- The worker still uses a 2 ms host timeout, round-robin retry and a 100 ms
  budget from enqueue. The render path samples live geometry, while the
  serial remains per swapchain. The header now accurately limits the copy
  guarantee to stable geometry and drawable identity. [Worker loop][loop]

## Verification

| Check | Result |
| --- | --- |
| Local source checks | The patch applied in a `--fuzz=0` dry run against official Wine 11.23 with the full series. Regenerated `loader_thunks.c`, `loader_thunks.h` and `vulkan_thunks.c` with Vulkan registry `v1.4.369`. All three matched byte for byte. The paired and trial revisions carry the same patch by SHA-256. |
| L0 | [Trial 48168446276](https://github.com/Harvi654/winum/actions/runs/48168446276) and [topic 48168371754](https://github.com/Harvi654/winum/actions/runs/48168371754) succeeded. |
| Paired L2 | [48168443128](https://github.com/Harvi654/winum/actions/runs/48168443128/job/147886228275) covered five units on both architectures in each of three pairs. No unit was worse in any pair. `vulkan-1` had no failures and one i386 baseline flaky result in pair 1. The CI path bypasses replay, so it provides no GPU-worker coverage. |
| L1 and L4 | [48168371520](https://github.com/Harvi654/winum/actions/runs/48168371520) built both L1 executables. Windows execution and the v7 maintainer GPU trial remain open in the reviewed record. |
| L3 | The [author's debug runs][l3] report the `ExitThread(42)` case, 22 successful injected shutdown runs and three 1,500-cycle swapchain sequences. I did not repeat the runtime tests. The v6 destroy/timeout fix is retained in v7. |

[patch]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch
[destroy]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1563-L1581
[copy]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1479-L1500
[surface-lock]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1389-L1553
[exit-code]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1586-L1622
[worker-lock]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L756-L859
[test]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L602-L654
[debug]: ../../debug/win32u-vulkan-present-worker-fake-wait.patch
[callbacks]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L1813-L1892
[repro]: ../../../docs/wine-repro/win32u-vulkan-present-worker/present-worker-detach.c
[loop]: https://github.com/Harvi654/winum/blob/a31352f/patches/candidates/win32u-vulkan-offscreen-present-wait/win32u-vulkan-offscreen-present-wait.patch#L935-L989
[l3]: ../../../docs/wine-repro/win32u-vulkan-present-worker/README.md#results-2026-12-08-v7--debug-patch-same-setup-as-below
