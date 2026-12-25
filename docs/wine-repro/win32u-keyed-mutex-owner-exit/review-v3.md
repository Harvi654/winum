# Second review: findings R08 to R12

Codex reviewed the three candidates at d739ad2 on 2026-12-25. The earlier
findings are in [review-v2.md](review-v2.md).

| Patch | Verdict |
| --- | --- |
| server-keyed-mutex-handle-owner-v2 | changes requested |
| server-keyed-mutex-64bit-key | approved as a candidate |
| win32u-swapchain-host-exit-v3 | conditional approval, for further validation |

All three stay frozen for comparison. The fixes are in
[server-keyed-mutex-handle-owner-v3](../../../patches/candidates/server-keyed-mutex-handle-owner-v3/README.md).

| Finding | State |
| --- | --- |
| R08 killed waiters leave objects behind | reproduced, measured on Windows, fixed in v3 |
| R09 observer accepts a chain without proof | reproduced and fixed. The KDE logs passed again |
| R10 allocation failure after the mutex changed hands | first path reproduced, both fixed in v3 |
| R11 Wine test lifetime and pending evidence | rewritten in v3, passed on Windows 10 and 11 |
| R12 timeout before the release | measured. Windows and Wine are the same, no change |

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

**Windows 10 and 11, 2026-12-25:** nothing stays behind. All killed cases are
0 / 0 on both architectures, and the control is 40 / 40, so the count works.
A control reads -1 and -2 in Wine after the mutex handles are closed, because
D3DKMT handles are process handles there. On Windows they are not.

Fixed in v3: the end of a thread ends its waits. The server unlinks them and
closes their handles. A mutex that was already given to the thread stays
locked by its handle, as measured in handoff.c, and is not abandoned.
leak.c now gives 0 / 0 in Wine too.

From the source, not measured: d3dkmt_sync_wait leaves the wait handle to the
client in the same way, so a thread killed there probably loses it too. That
is existing Wine code and not changed here.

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
scenarios with v3, and still judges a stored v2 log as stranded. The
maintainer judged the KDE logs of 2026-12-25 again with c8ada27: four of four
recovered. In both lock-owned runs the producer drew on the second chain and
the host showed it.

## R10: failure after the mutex changed hands

From the source. In d3dkmt_mutex_acquire the server makes the caller the
owner and then calls set_reply_data(), which can fail with no memory. The
client sees an error, but its handle owns the mutex. The collected grant has
the same order.

Reproduced with [alloc.sh](alloc.sh), which makes one allocation size fail in
wineserver. With v2 the failed acquire of a free mutex left it locked, and
everything after that failed. That hides the second path, so for a collected
grant v2 is only read, not shown. With v3 the mutex stays free, and a waiter
gets its data although allocation fails at that moment.

## R11: the Wine test

From the source, agreed. A failed second wait is ignored, so a running thread
could use parameters that are gone. The event "started" comes before the
acquire, so it does not prove a registered wait. Suspending a thread may also
catch it before the wait, or with a client lock held. The next version must
change this, and be repeated under CPU load.

Done in v3. No public call shows that a thread waits, so the handover test
looks at the result: if a newcomer gets the released mutex, the waiter was
not waiting yet, and the test starts again with a longer delay. leak.c with a
debugger is the stronger evidence. Six runs with eight busy processes on four
cores had no failure and needed no second attempt. test_keyed_mutex_close
still relies on a delay of 200 ms.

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
The hypothesis was that Windows ends the wait at its deadline even if the
thread does not run. **It was wrong.** Windows 10 and 11 print the same text
as Wine in every case, on both architectures, with 0 lost and 0 owned twice
in 800 rounds. Nothing changes.

## Windows run

Done on 2026-12-25 with the artifact win32u-keyed-mutex-waits from
[waits.list](waits.list). The changed Wine test ran on the same
day on both systems and architectures: 0 failures, and no second attempt in
the handover test.

The next review starts at [review-request-v4.md](review-request-v4.md).

## Still open

R04 (Vulkan), M2, M3, ntsync, the producer exiting while it holds the mutex,
a slow live presenter, repeated cycles with handle counts, two hosts,
several fence waiters and a failed signal, the 32-bit fence_value of
d3dkmt_sync_wait, neighbouring test suites (L2), and CAD programs (L4).
