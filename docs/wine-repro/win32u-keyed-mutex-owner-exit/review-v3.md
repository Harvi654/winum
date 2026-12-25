# Second review: findings R08 to R12

Codex reviewed the three candidates at d739ad2 on 2026-12-25. The earlier
findings are in [review-v2.md](review-v2.md).

| Patch | Verdict |
| --- | --- |
| server-keyed-mutex-handle-owner-v2 | changes requested |
| server-keyed-mutex-64bit-key | approved as a candidate |
| win32u-swapchain-host-exit-v3 | conditional approval, for further validation |

All three stay frozen for comparison. Fixes go into a later version.

| Finding | State |
| --- | --- |
| R08 killed waiters leave objects behind | reproduced in Wine. Windows run open. Not fixed |
| R09 observer accepts a chain without proof | reproduced and fixed. KDE logs to be judged again |
| R10 allocation failure after the mutex changed hands | read, agreed. Not reproduced, not fixed |
| R11 Wine test lifetime and pending evidence | read, agreed. Not fixed |
| R12 timeout before the release | Wine behaviour observed. Windows run open |

## R08: what a killed waiter leaves behind

[leak.c](leak.c) kills 40 waiting threads, one after the other, in a process
that lives on. It counts the handles of the process, and how many of the
ended threads can still be opened by their id.

Observed in the container, x86_64 and i686 with the same output. The values
are handles / threads.

| Case | winum-11.23-2 | Candidates |
| --- | --- | --- |
| control_probe: the program keeps the thread handles | 40 / 40 | 40 / 40 |
| other controls: killed in an event wait, timed out | 0 / 0 | 0 / 0 |
| control_acquired: a normal acquire | setup fails, see below | 0 / 0 |
| killed_pending, before the mutex was released | 40 / 0 | **40 / 40** |
| killed_pending_own_handle, handle closed after the kill | 40 / 0 | **40 / 40** |
| killed_granted, killed before it collected the mutex | 39 / 0, not comparable | **40 / 40** |
| killed_granted_closed, the mutex is closed too | 40 / 0, not comparable | **40 / 40** |

- Everything stays until the process ends, also after all mutex handles are
  closed.
- The lost handle is not new. winum-11.23-2 loses one per killed waiter too,
  because only the waiting client closes the wait handle.
- The kept thread is new in handle-owner-v2. The wait object refers to it.
- The older release ends the mutex with its thread, so the program cannot
  pass it back there, and three cases do not compare.

A debugger attached to wineserver counted the list entries at that point:
41 after killed_pending (40 rounds and one uncounted one), none after
killed_granted or control_timed_out. So dead waits stay in the list until the
handle is closed. This also proves that every wait was registered. Each keeps
a private copy of the runtime data of the mutex, from the source.

The mutex itself worked in every case: released and acquired again.

GetProcessHandleCount() did not change in Wine even in the control, so
leak.c tries the handle values instead. On Windows it also prints the pool
quota (lines info=). Those lines vary and are not compared.

**Open question for Windows:** do handles or threads stay behind there? The
number of handles in the control may differ, because D3DKMT handles are not
process handles on Windows.

Design for the fix, not started: the end of a thread must end its waits. The
server would unlink the wait, close its handle in the process and drop the
thread reference. A mutex that was already given to the thread stays locked
by its handle, as measured in handoff.c. It must not be abandoned.

## R09: the observer did not know the chains

Observed. Three sequences gave recovered and progress_check=1: an image taken
before the teardown, no image at all, and two teardowns. They are now
negative tests.

The observer now follows each swapchain by its handles and process. For
lock-owned it needs, in this order: the old chain is destroyed, the producer
is told that its content is lost, the host creates a second chain, the
producer opens it, gets an image from it and queues it, and only then the
draw returns. The host must also show an image of the second chain. All draws
must come from the thread that drew first. present-reparent stays a separate
control with its own rule.

The logs of earlier runs contain all of this, so they can be judged again:

```sh
python3 -B "$K1_DIR/n4.py" --replay TRIAL_DIRECTORY
```

In the container the new observer accepted 12 of 12 live runs of the two
scenarios with v3, and still judges a stored v2 log as stranded. The KDE logs of
2026-12-25 are not judged again yet.

## R10: failure after the mutex changed hands

From the source. In d3dkmt_mutex_acquire the server makes the caller the
owner and then calls set_reply_data(), which can fail with no memory. The
client sees an error, but its handle owns the mutex. The collected grant has
the same order. The next version must prepare the reply first, and can hand
over the buffer that the wait already allocated. It needs a test with a
forced allocation failure.

## R11: the Wine test

From the source, agreed. A failed second wait is ignored, so a running thread
could use parameters that are gone. The event "started" comes before the
acquire, so it does not prove a registered wait. Suspending a thread may also
catch it before the wait, or with a client lock held. The next version must
change this, and be repeated under CPU load.

## R12: a timeout that passed before the release

[timeout.c](timeout.c) suspends a waiter until its timeout is over, and
releases the mutex only then.

Observed with the candidates, both architectures:

| Case | Wine |
| --- | --- |
| released after the timeout, then resumed | the waiter **gets the mutex**, a newcomer times out |
| a second waiter for the same key | it waits, although the first one's time is over |
| handle closed, or owner gone, after the timeout | the waiter gets STATUS_ABANDONED |
| timeout zero: held, wrong key, behind another waiter | times out at once |
| timeout zero: free | acquired |
| 200 releases at about the end of the timeout | 0 lost, 0 owned twice |

The server does not know the timeout, so it cannot skip such a waiter.
**Hypothesis:** Windows ends the wait at its deadline even if the thread does
not run, so the waiter times out and the next one gets the mutex. Nothing is
changed before Windows has answered.

## Windows run

The workflow build-win32u-keyed-mutex-measure builds the artifact
win32u-keyed-mutex-waits from [waits.list](waits.list). It takes about two
minutes.

## Still open

R04 (Vulkan), M2, M3, ntsync, the producer exiting while it holds the mutex,
a slow live presenter, repeated cycles with handle counts, two hosts,
several fence waiters and a failed signal, the 32-bit fence_value of
d3dkmt_sync_wait, neighbouring test suites (L2), and CAD programs (L4).
