# Review of the v2 patches: findings R01 to R07

Codex reviewed both patches of 88fab6e on 2026-12-25. The ownership model
(process and handle) and the split between the generic mutex and the
swapchain stay. Neither patch is approved for the series. The patches are
frozen for comparison, so every fix below belongs to a later version.

| Finding | State |
| --- | --- |
| R01 handle closed during a wait | reproduced, measured on Windows, fixed in the next version |
| R02 relay between abandoned waiters | reproduced, measured on Windows, fixed in the next version. ntsync open |
| R03 observer accepts a wrong order | reproduced and fixed. KDE run repeated |
| R04 Vulkan partial submission | confirmed by reading only. No reproducer |
| R05 swapchain teardown | reproduced, fixed in the next version |
| R06 Wine test | rewritten and extended, passed on Windows 10 and 11 |
| R07 64-bit key | reproduced, measured on Windows, separate patch |

The programs [close.c](close.c), [relay.c](relay.c) and [key.c](key.c) use
public gdi32 calls only. Wine ran them on 2026-12-25 in a container without
/dev/ntsync, x86_64 and i686, as winum-11.23-2 and with the frozen candidate
(files named candidate-v1 in [results](results)).

## Windows answer and the next version

The maintainer ran the three programs in the Windows 10 and 11 VMs on
2026-12-25. All runs are complete. close and key are identical in all four.

| | Windows 10 and 11 |
| --- | --- |
| R01: close the handle a thread waits through | the wait ends **at once** with STATUS_ABANDONED. The mutex and other waiters are not affected |
| R02: relay.c, all rounds up to the last case | **no waiter timed out** |
| R02: first waiter killed right after a release | abandoned in all 160 rounds, so it already owned the mutex |
| R07 | all 64 bits are compared, also for the key given at creation |

relay.c on Windows also had rounds counted as "other" in the last case, where
the first waiter's thread is killed. The program does not print that status,
so nothing is concluded from it.

Two new candidates follow. The frozen ones stay unchanged.

- [server-keyed-mutex-handle-owner-v2](../../../patches/candidates/server-keyed-mutex-handle-owner-v2/README.md)
- [server-keyed-mutex-64bit-key](../../../patches/candidates/server-keyed-mutex-64bit-key/README.md)

With both, close.c, key.c, handle.c and measure.c print exactly the Windows
output on both architectures (files named candidate-v2). relay.c missed no
wake, and its last case still hangs, see below.

With the new server patches and the frozen swapchain patch v2, all
five isolated scenarios passed in the container on both architectures. Many
starts there create two swapchains and never reach the action. That is not
new: in twelve alternating runs it hit the old server patch seven times and
the new one five times.

[handoff.c](handoff.c) asks what is left: who owns the mutex between a
release and the moment the waiter runs. Three of its ten cases tell a direct
handover from a race: release_to_suspended, result_after_second_release and
granted_then_closed.

Windows 10 and 11 ran it on 2026-12-25, both architectures, with identical
output. A released mutex does go straight to the first waiter. The first
draft of the patch was wrong in two details, now corrected:

| Before the chosen waiter has run | Windows | First draft |
| --- | --- | --- |
| Release through its handle by another thread | invalid parameter, the mutex stays with the waiter | success |
| Close its handle | the waiter gets STATUS_ABANDONED, the mutex is abandoned | the waiter got success |

All ten cases now print the Windows output. Three cases were added for a
second request through the handle and for a chosen thread that is killed.
The patch followed an assumption there. A second Windows run on 2026-12-25
confirmed it: all thirteen cases are identical on both systems and
architectures, and Wine prints the same text.

The Wine test ran in both bundles. The final version, with
test_keyed_mutex_handover(), has 1239 tests, 0 failures and 2 skipped on
Windows 10 and 11, x86_64 and i686.

The second review starts at [review-request-v3.md](review-request-v3.md).

The sections below describe the state before this.

## R01: a handle closed while a thread waits through it

Observed. H1 holds the mutex, a thread waits through H2, and another thread
destroys H2:

| | winum-11.23-2 | Candidate |
| --- | --- | --- |
| Destroy H2 | success, the wait goes on | the same |
| H1 releases or is destroyed | waiter gets invalid parameter | waiter gets **invalid handle** |
| New handles were opened to *another* mutex meanwhile | invalid parameter | waiter gets **success and the other mutex is locked** |
| New handles were opened to the *same* mutex | invalid parameter | success, one of the new handles is the owner |
| A second waiter, same key, through its own handle H3 | **misses the wake**, times out | the same |

The third row is a regression of the candidate. The next request for the
other mutex timed out, and one of the handles opened during the wait could
release it.

Cause, from the source. NtGdiDdDDIAcquireKeyedMutex2 keeps a pointer to the
local object across the wait and reads mutex->obj.handle again afterwards.
d3dkmt_object_free may have freed it, which is a use after free with and
without the candidate. The candidate sends that process handle in the second
request, and the server may have given the same value to a new object.
Without the candidate the request names the global object, which a new handle
does not take over. In both versions the second request can fail before
keyed_wait_release(), so the waiter count and the next wake are lost.

In winum-11.23-2 the calling thread owns the mutex. It can release through
any handle, so stray_owner=1 there does not show a wrong lock. The field
other= does.

## R02: the relay depends on the first waiter

Waiters for one key share an auto-reset event. The first one to wake sends a
second request, and only that request wakes the next one.

Observed with the candidate, counts of waits that timed out:

| First waiter, at the moment the owner lets go | x86_64 | i686 |
| --- | --- | --- |
| nothing happens to it (control) | 0 of 40 | 0 of 40 |
| its process is killed | **8 of 27** | **9 of 20** |
| the same, second waiter uses another key | 0 of 40 | 0 of 40 |
| its thread is suspended just after | **3 of 40** | **5 of 40** |
| its thread is suspended before | 0 of 40 | 0 of 40 |
| its own timeout ends at about that time | 0 of 40 | 0 of 40 |
| the mutex is released, not abandoned, and it is killed | **9 of 21** | **8 of 26** |

The second waiter had a timeout of 600 ms. Its wake was missed, so a wait
without a timeout has nothing left to end it. That is a conclusion. A
permanent wait was not run.

winum-11.23-2 misses the wake in every control round, because it does not
relay at all. The candidate is better there but not complete. The rounds
with "release" and a kill include first waiters that took the mutex before
they died. In winum-11.23-2 those keep it locked for good, so the two
versions cannot be compared in that row.

Not measured: ntsync, where the event is a different object, and more than
two waiters. A wait with a timeout and a valid handle relayed correctly in
all 80 rounds of the race.

### Separate: a killed thread can hang its process

TerminateThread on the first waiter hung the test process in three of four
runs, with and without the candidate. In one hung process a thread waited
for a lock that symbols place at fd_cache_mutex in ntdll. Hypothesis: the
killed thread held that lock. This is not a keyed mutex problem, so the case
runs last and reports hung=1.

## R03: the observer accepted a wrong order

Observed. Both sequences of the review gave returned_after_action and
progress_check=1 before the change. They are now fixtures in
[test-n4.py](../wayland-k1/test-n4.py), next to every missing, doubled,
swapped or extra event.

- lock-after needs exactly locked, signal, mutex_enter, mutex_wait before
  the host exits, then mutex_wake and lock_lost.
- mutex_wait is new. The trial also traces NtWaitForSingleObject. Inside the
  acquire call the client reaches it only with a wait handle that the server
  returned for a pending request, so it shows a registered wait.
- The producer is the thread that acquired the first image. The same events
  from another thread, or without a thread, fail the case.
- A mandatory case with progress_check=0 now fails the observer and the
  batch. Only the v1 result of H1 is still reported without failing, and is
  marked known_gap=H1.

With the new observer, v2 passed all five scenarios on both architectures in
the container, and v1 still stalled in lock-after. The
[KDE run of v2](../wayland-k1/n4.md#v2-result-on-kde) was judged by the old
observer. Its printed order was right, but it has no record of the pending
wait. The maintainer repeated it on 2026-12-25 with the new observer: ten of
ten cases passed, exit 0, and both lock-after cases show mutex_wait before
the host exits.

## R04: a Vulkan submit can publish a fence that nobody signals

From the source, dlls/win32u/vulkan.c. Not observed.

release_keyed_mutexes() releases the mutexes of a submit one by one. Each
release publishes semaphore_value + 1, and the submit that follows signals
that value. If a later release fails, the function returns an error. Both
callers, win32u_vkQueueSubmit and queue_submit, then skip the host submit.
The mutexes released before are free with a value that is never signaled, and
the mutexes after the failure stay locked. An error later in the same loop,
such as a failed allocation, has the same effect.

This exists without the candidate. The candidate adds one more way for a
release to fail: STATUS_ABANDONED, or invalid parameter if the handle is not
the owner. It is a separate Vulkan issue and needs its own reproducer with a
device: two keyed mutexes, the second one not releasable.

## R05: teardown treats every lock failure alike

Reproduced with the scenario lock-owned of
[n4.c](../wayland-k1/n4.c): the producer stayed blocked while its host lived,
and the host hung in SetParent, which waits for the producer. Fixed in
[win32u-swapchain-host-exit-v3](../../../patches/candidates/win32u-swapchain-host-exit-v3/README.md).
The text below describes v2.

d3dkmt_swapchain_destroy() in v2 frees the chain without invalidating it when
it cannot lock the mutex, whatever the reason.

- STATUS_ABANDONED: the producer ended or destroyed its handle while it held
  the mutex. Nothing is left to wake.
- Any other failure, such as an invalid handle or no memory: a live producer
  may wait for an image. v2 cancels that wait only when the host process
  exits. If the host stays alive, the producer can wait forever.

The next version must tell the two apart. Signaling the old way is no
answer: after a failed lock neither the fence value nor the state is known,
and the server stores a signaled value even if it is lower. A fault injection
patch in patches/debug can test this.

## R06: the Wine test

To do in the next version of the server patch: evidence that the wait is
pending, event names with the process id, a quoted child path, safe handling
of a child that does not start or a wait that times out, and a successful
release through the same handle on another thread. The built test must then
run on Windows (L1).

## R07: the key is cut to 32 bits

Observed, with and without the candidate. D3DKMT keys have 64 bits. A mutex
released with key 0x100000005 was acquired with key 5, and the reverse. A
waiter for 5 also woke for 0x100000005. In server/protocol.def the key_value
of both mutex requests is an unsigned int. The fence_value of
d3dkmt_sync_wait is too, although the other fence values have 64 bits. That
one was only read, not measured. Windows not measured. A fix would be a
separate patch.

The Windows run then showed that the key given at creation is cut too, in
the client helpers.

## Windows run

Done for followup.list and for the artifact win32u-keyed-mutex-l1 of
build-win32u-keyed-mutex-l1, with handoff.c and the Wine test.

The first workflow builds the artifact win32u-keyed-mutex-followup. Copy it into
the offline VM and start run-measure.bat. It takes about three minutes. The
relay counts vary, so compare which columns are zero, not the numbers.

```sh
bash scripts/build-measure-bundle.sh OUT docs/wine-repro/win32u-keyed-mutex-owner-exit/followup.list
```

## Still open

M2, M3, the producer exiting while it holds the mutex, a slow live
presenter, repeated cycles with handle counts, and two hosts.
