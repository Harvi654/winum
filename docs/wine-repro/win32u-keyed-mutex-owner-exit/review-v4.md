# Answers to the third review

Codex reviewed commit bbc3ec8 and asked for changes in
server-keyed-mutex-handle-owner-v3. Each finding was checked first and fixed
afterwards. v3 stays unchanged for comparison. The new patch is
[v4](../../../patches/candidates/server-keyed-mutex-handle-owner-v4/README.md).

| Finding | Verdict | What was done |
| --- | --- | --- |
| R13 | defect, seen at run time | fixed, regression with and without ntsync |
| R14 | defect, seen at run time, but only with a program that guesses an internal Wine handle | fixed |
| R15 | defect, seen with AddressSanitizer | fixed, regression added |
| R16 | defect of the observer | negative tests first, then fixed |
| R17 | limitation of the test, not of the patch | attempts are printed, separate test added |

R12 stays as measured.

## R13: ntsync and a reused handle

With ntsync, ntdll keeps a descriptor for each handle that it waited for. It
drops it when the client closes the handle. v3 closed the wait handle in the
server, so ntdll kept the descriptor of the ended wait. The next object with
the same handle value was then waited for through the old descriptor.

[reuse.c](reuse.c) kills a waiter and then creates 64 events that are not
signaled. A count of server handles cannot see this problem, as the review
said.

| Wine, in a virtual machine with Linux 6.17 and /dev/ntsync | wrong events: waiter killed while pending | after it got the mutex |
| --- | --- | --- |
| v3, x86_64 | 2 | 1 |
| v4, x86_64 and i686 | 0 | 0 |

v3 without ntsync has none. The new part of the Wine test fails in the same
machine with v3 (2 failures) and passes with v4 (302 tests, x86_64). The i686
Wine test did not finish there in the time given; the machine is emulated.

v4 gives the wait a sync that lives in the server. ntdll cannot get a
descriptor for it and waits through the server.

## R14: the same handle with other low bits

The server ignores the two low bits of a handle. v3 compared the full value.
If a program closes the wait handle through such an alias, v3 kept the old
value and later closed whatever object had it by then. reuse.c shows a closed
unrelated event with v3 on both architectures, and none with v4.

The program has to guess the handle, because no call returns it. The case has
no counterpart on Windows, so it is a test for Wine only.

## R15: waking a thread that is being killed

wake_up() can find that the woken thread cannot be reached, and then ends it
at once. That ends its waits too, and one of them is the wait that is being
signaled. [nested.sh](nested.sh) stops the waiters and kills them while the
mutex is released or closed. A wineserver built with AddressSanitizer
reported for v3 a use after free: signal_sync() for a wait that kill_thread()
had freed. With v4 it reports nothing, for one, two and three waiters.

v4 holds a reference to the wait, and each loop that ends several waits
starts again from the head of the list.

This happens without ntsync. The change for R13 makes the same path common
with ntsync, so the two changes belong together.

## R16: an image in the wrong order

test-n4.py first got traces in which the host released an image that the
producer had not queued, or released it too early. The old observer called
both "recovered". Now it follows each image of each chain through acquired,
queued and released. One wrong step makes the run "incomplete". Four stored
logs of the container still replay as recovered. So do the four stored KDE
logs of the server patch v3 (2026-12-25).

## R17: is the waiter really waiting?

The portable test keeps its second attempt and prints it.
[registered.c](registered.c) has no second attempt. It lets the newcomer in
only after it saw the waiter wait: in Wine by the new handle, on Windows by
the state of the thread. 200 rounds each with a running and with a suspended
waiter, v3 and v4, both architectures: never overtaken, never lost. Published
winum lets the newcomer overtake a suspended waiter, so the test can see the
fault. Windows 10 and 11, both
architectures: the control of the method works (control=1), and in 800 rounds
per system nobody was overtaken or lost. The program was made stricter later, see
[R20](review-v5.md#r20-registeredc).

## Other checks of v4

key.c, close.c, handle.c, measure.c, handoff.c, timeout.c, leak.c and alloc.sh
print the same as v3 on both architectures. relay.c gives every waiter
STATUS_ABANDONED; only its known last case hangs, in which a thread is killed
inside ntdll. In the container some K1-N4 starts create two chains and never
reach the test, as with v2 and v3. No run that reached the test has failed
because of the mutex. Repeated until it got there, each of the 14 cases passed
at least once. On KDE with AMD RADV all 14 passed in a single run
([n4.md](../wayland-k1/n4.md#server-patch-v4)).

## New: the host sometimes aborts at its exit

In two container runs the host finished its test, printed "K1N4 done", and
then ended with `malloc_consolidate(): unaligned fastbin chunk detected`. One
run had server v4, an older one server v2. Both had the swapchain patch. It is
not known whether Wine without the patches does it too. Three attempts to
catch the write with a checking allocator found nothing, because it changed
the timing. The cause is **unknown**, and this stays open.
The stored logs of the KDE batches (k1-v*) contain no message of this kind.

## R04

Measured separately, without a change of a production patch:
[win32u-vk-keyed-mutex-submit](../win32u-vk-keyed-mutex-submit/README.md).

The next review starts at [review-request-v5.md](review-request-v5.md).

## Windows run

Done on 2026-12-25 in the offline machines, Windows 10 and 11, x86_64 and
i686. The changed Wine test: 0 failures, no second attempt in the handover
test, and the known 2 skips on a software renderer. handoff.c prints the same
as before. reuse.c shows no wrong event in any case that exists on Windows.

## Still open

Heap corruption at the exit of the host. R04 and the three defects before
it. M2, M3, the producer exiting while it holds the mutex, a slow live
presenter, repeated cycles with handle counts, two hosts, several fence
waiters and a failed signal, the 32-bit fence_value of d3dkmt_sync_wait,
neighbouring test suites (L2), and CAD programs (L4).
