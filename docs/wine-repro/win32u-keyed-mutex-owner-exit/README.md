# D3DKMT keyed mutex after its owner exits

Status: owner exit and handle ownership measured on Windows 10 and 11 on
2026-12-25. Both runs are complete.

[measure.c](measure.c) uses public gdi32 exports (D3DKMTCreateKeyedMutex2,
Open, Acquire, Release, Destroy). It needs no adapter, device or window.
An owner publishes fence 7 and known runtime data, takes the mutex again
and ends without releasing it. A survivor holds its own reference. It asks
for the mutex either before the owner ends (wait=before) or afterwards
(wait=after), with a three second timeout.

| Dimension | Values |
| --- | --- |
| How the owner ends | release (control), thread return, TerminateThread, ExitProcess, TerminateProcess |
| Who created the mutex | the survivor, or the owner |
| When the survivor asks | before, after |

Each line gives the status, fence and data of that request, whether it was
prompt or timed out, then a second request. With wait=after the survivor
also tries to release first.

## Windows result

The maintainer ran both programs in the Windows 10 and Windows 11 VMs. All
four result files are identical and complete.

| Owner ends by | Request while waiting | Request afterwards | Release by the survivor |
| --- | --- | --- | --- |
| release | success, fence 8, prompt | success, fence 8 | success |
| thread return or TerminateThread | timeout, fence 0 | timeout, fence 0 | invalid parameter |
| ExitProcess or TerminateProcess | **abandoned**, fence 0, prompt | abandoned, fence 0 | abandoned |

- Who created the mutex made no difference.
- An abandoned mutex stayed abandoned. The next request returned the same.
- **The end of a thread does not abandon it.** Calling
  abandon_d3dkmt_mutexes() from kill_thread(), as the source suggests and
  the review first proposed, would be wrong.
- In the release cases with wait=before, the waiter thread took the mutex
  and ended. The next request came through the same handle from another
  thread. Windows returned invalid parameter at once and left the fence
  alone. This suggests that the handle is the owner, not the thread.
- No failed request changed the runtime data buffer. Wine writes the
  current data there. That is a separate difference.

[handle.c](handle.c) tests that model: which thread and handle may release or
acquire again, and what destroying the owning handle does.

### The owner is the handle

Windows 10 and 11, both architectures, printed the same 14 cases. The
repeated owner exit run also equals the first one.

| While handle H1 holds the mutex | Windows | Wine 11.23-2 |
| --- | --- | --- |
| Acquire through H1, same or other thread, any key | invalid parameter at once, fence not written | timeout |
| Acquire through H2, even by the acquiring thread | timeout | timeout |
| Release through H1 by another thread, even after the first one ended | success | invalid parameter |
| Release through H2 by the acquiring thread | invalid parameter | success |
| Destroy H1 from any thread | abandoned, every waiter wakes, for any key | only when the acquiring thread destroys it |
| Destroy H2 | nothing changes | nothing changes |
| Destroy H1 after a release | not abandoned | not abandoned |

The candidate below was written before this run. It equals Windows in the
status, fence, size and promptness of all 14 cases. Only the runtime data
after a failed acquire differs: Windows leaves the buffer alone.

The review of the candidate found cases it does not cover. See
[findings R01 to R07](review-v2.md) and [R08 to R12](review-v3.md).

## Wine result

winum-11.23-2 (sha256 21a7a57e...), 2026-12-25, in a container without
/dev/ntsync. x86_64 and i686 printed the same lines
([results](results)).

- The four control cases passed. The survivor got the mutex, fence 8 and
  the new data.
- In all 16 other cases the mutex stayed locked. Both requests returned
  STATUS_TIMEOUT. A request without a timeout has nothing to wake it.

- The objects also leak. At shutdown wineserver listed 36 keyed mutexes
  that still had one reference, after both architectures ran in one prefix.
  That is 18 each: the 16 cases above and the two wait=before controls,
  whose survivor thread also ended while it owned the mutex.

server/d3dkmt.c defines abandon_d3dkmt_mutexes(), and object.h declares it.
Nothing calls it in Wine 11.23 or 12.0-rc3. kill_thread() calls
abandon_mutexes(), which covers NT mutexes only. The 11.23-2 series does
not change this.

Wine's own test (dlls/win32u/tests/d3dkmt.c, test_D3DKMTAcquireKeyedMutex)
expects STATUS_ABANDONED when the owner destroys its handle while a second
one waits. That is a different event. Do not assume the same result for
an exit.

## Run on Windows

Build with the list, or take the artifact of
build-win32u-keyed-mutex-measure. Copy the folder into the offline VM and
start run-measure.bat. It takes about four minutes and shows no window of
its own. Return the four result files and exitcodes.txt. Do not use a
result whose last line is not measurement=COMPLETE.

```sh
bash scripts/build-measure-bundle.sh OUT docs/wine-repro/win32u-keyed-mutex-owner-exit/measure.list
```

## Why it matters

The remote GL swapchain guards its image list with such a mutex. See
[H1 in the K1-N4 page](../wayland-k1/n4.md#h1-host-exit-with-the-chain-mutex-held).
The candidate [server-keyed-mutex-handle-owner](../../../patches/candidates/server-keyed-mutex-handle-owner/README.md)
implements the handle model.
