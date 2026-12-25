# D3DKMT keyed mutex after its owner exits

Status: measured on Wine only. The Windows run is open, so this page
records no expected values yet.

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
start run-measure.bat. It takes about three minutes and shows no window of
its own. Return the two result files and exitcodes.txt. Do not use a
result whose last line is not measurement=COMPLETE.

```sh
bash scripts/build-measure-bundle.sh OUT docs/wine-repro/win32u-keyed-mutex-owner-exit/measure.list
```

## Why it matters

The remote GL swapchain guards its image list with such a mutex. See
[H1 in the K1-N4 page](../wayland-k1/n4.md#h1-host-exit-with-the-chain-mutex-held).
