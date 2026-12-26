# Answers to the fifth review

Codex reviewed commit 44cddc4. The two server candidates stay approved and
were not changed. Each finding was first tested against the reviewed build
([host-exit-v4](../../../patches/candidates/win32u-swapchain-host-exit-v4/README.md)
and [orphans v1](../../../patches/candidates/win32u-swapchain-orphans/README.md),
both frozen now). Only then were new versions written. Nothing is in
patches/series.

All measurements here were made in a container with software rendering on
2026-12-25, unless a line says something else.

## Measured defects

| Finding | Test | Reviewed build | New candidates |
| --- | --- | --- | --- |
| R24, presenter ends while its process holds the mutex | n4.c, lock-presenter | the draw did not return within 8 s, x86_64 and i686. The control lock-resume passed | returns, both |
| R26, old messages for a reused global handle | cycles.c, reuse | an old PRESENT gave back an image the new producer was drawing to, an old DESTROY destroyed the new swapchain | ignored |
| R27, the window belongs to the host | cycles.c, foreign | one swapchain and 6 handles stayed for each killed producer | none stayed |
| R27, creation after the timeout | cycles.c, late | 2 swapchains stayed after 16 cycles | none stayed |
| R28, several waiters for one fence value | [fence.c](fence.c) | one of 2 and one of 4 returned, each of 50 times. A later signal freed the others | **not fixed** |
| R29, incomplete evidence accepted | test-cycles.py | runs with 191 of 192 images were called ok | judged for each image |
| R30, new: a producer behind a busy presenter | cycles.c, busy | never returned, also without any of our candidates | loses six frames, goes on |

- R26: the test makes the global handle come back on purpose. The damage is
  measured, how often it happens is not. The index table has 1024 entries at
  first, so it should be rare.
- R28: the same with and without ntsync (Linux 6.17 in a virtual machine),
  x86_64 and i686. Waiters for different values all returned. What Windows
  does was measured the next day, see the end of this page. In our swapchain only one
  producer waits for a value, so the core does not run into it.
- R29: the missing image was the first one of a producer whose creation took
  longer than 100 ms. The producer goes on without a picture in that case. This
  is now allowed once per producer, and only with such a late creation.

## Confirmed in the source only

- **R25**: if the thread could not be opened, v4 waited without a watch. The
  test `denied` hung there, but so did its control `allowed`, because of R30.
  So the run does not prove R25. The new version opens nothing, and both pass.
- **Presenter identity**: v4 looked the presenter up again after the creation
  and could have found another one. No run showed that. The presenter now
  writes its window and thread into the swapchain itself.
- **R28, cause**: equal fence values share one event that resets itself after
  the first waiter (`d3dkmt_sync_signal` in the server).

## Looked at, nothing found

- R27, a live producer whose window is destroyed between acquire and queue
  (`vanish`): 16 of 16 returned, nothing stayed, with the old build too.
- `is_window()` under the user lock: agreed, safe in 11.23.

## Not confirmed

- **Failed CPU fence signal**: by source it fails only if the global object is
  not open, and the presenter holds a handle to it. No way to trigger it was
  found, so it was not measured.
- **Why the producer of R30 does not return**: it sits in a poll without a
  timeout. That this is the wait for a frame callback of a hidden surface is
  concluded from the source and from the effect of the patch.
- Plain Wine without A01, A09 and A19 was not measured for R30, nor X11.

## The new candidates

| Patch | Replaces | SHA-256, first 16 digits |
| --- | --- | --- |
| [win32u-swapchain-host-exit-v5](../../../patches/candidates/win32u-swapchain-host-exit-v5/README.md) | v4 | d103369f4778374a |
| [win32u-swapchain-orphans-v2](../../../patches/candidates/win32u-swapchain-orphans-v2/README.md) | v1 | b67c96621b990997 |
| [win32u-remote-gl-hidden-swap](../../../patches/candidates/win32u-remote-gl-hidden-swap/README.md) | new | 2e4bb7ac84fa64fb |

With them: K1-N4 20 of 20 (ten scenarios, two architectures, with repeated
starts because of the known two-chain setup problem) and 22 of 22 producer
cycles. The Wine tests user32 win and msg and win32u win32u fail in exactly the
same lines as without our candidates. user32 class and dce
have no failures. win32u d3dkmt, with our new tests, has 42 without our
candidates and none with them. opengl32 opengl does not end within 280 s in
either build, with the same 15 failures until then. All on Wayland, one run
each, x86_64.

Known limits:

- A cancellation now takes up to 100 ms. v4 took less than 1 ms.
- If the presenter thread ends alone, no new one starts. The producer goes on
  without a picture and its last swapchain stays until the window is closed.
- A producer thread that ends inside the mutex while its process lives on
  blocks the presenter. By source, not measured.

## Corrected claims

- "112 of 112 images shown" was wrong. The observer sees that the presenter
  began with an image and gave it back. It does not see the screen. The older
  pages now say "handed back".
- "win32u d3dkmt 17 failures, then 0" came from an X server on which the test
  could not create windows, so it ended early in both builds (exit code 5). The
  complete run on Wayland is the one above.
- run-heap.sh compared with host-exit-v5. It now uses the build with the
  candidates above. The run on KDE is still to do.

## Afterwards: KDE and Windows, 2026-12-26

**KDE, AMD RADV**, the candidates above,
[build 51867036781](https://github.com/Harvi654/winum/actions/runs/51867036781),
launcher 5f2f00a: K1-N4 20 of 20 in a single run. The heap comparison: 200 of
200 runs finished, no heap error in the control or in the candidates.
Producer cycles: 19 of 22. The other three:

| Run | What it was |
| --- | --- |
| late, x86_64 | **a defect of orphans-v2.** Two images of new swapchains were not given back |
| reuse, x86_64 and i686 | the test missed its race. All images were given back before the second creation came |

- **late (R31)**: after a timeout the producer posted the cancellation. Its next
  creation is a sent message and overtook it, and the cancellation then freed
  the new swapchain too. Question 3 of the review request asked about this for
  another thread, but one thread is enough. The reason was read from container
  traces of the same build, in which the producer could not even open the new
  swapchain. The judge had let those runs pass. It now reports `lost`.
  Fixed in [orphans-v3](../../../patches/candidates/win32u-swapchain-orphans-v3/README.md).
- **reuse**: with a GPU driver the second producer needed longer than the 30 ms
  the test gave it. It now has 80 ms, and a run that missed the race is reported
  as `missed` and repeated, up to five runs. So R26 is measured in the
  container only so far.
- The judge also allows one missing frame in `slow` now, only together with a
  creation that timed out. That was seen once in the container.

**Windows 10 and 11** (R28, fence.c, x86_64 and i686): one signal released all
waiters, 100 of 100 for two and 200 of 200 for four. Wine released one. Fixed
in [server-d3dkmt-fence-waiters](../../../patches/candidates/server-d3dkmt-fence-waiters/README.md),
with a Wine test that still has to pass on Windows.

**Container, with both new patches:** K1-N4 20 of 20 with repeated starts,
producer cycles 22 of 22, `late` six more times and `reuse` three more. fence.c
is like Windows, also with ntsync in a virtual machine. Wine tests, x86_64:
win32u d3dkmt, user32 class and dce have no failures, user32 msg has the same as
the control. win32u win32u and user32 win differ from run to run in both builds.
The one line that was new at first (win.c:1791) also came in the control.

## Second run, with orphans-v3, 2026-12-26

**KDE, AMD RADV**, [build 51887040191](https://github.com/Harvi654/winum/actions/runs/51887040191),
launcher ecf5ae6, one run: K1-N4 20 of 20, producer cycles 22 of 22, no `missed`.

- **reuse (R26)** met its race on both architectures: the two images of the
  first producer were not taken for the second one. So R26 is measured on KDE
  too.
- **late (R31)**: a late creation happened once, on i686, and nothing was lost.
  On x86_64 none happened. So KDE exercised the fix of v3 only once; the rest of
  the evidence for it is from the container.

**Windows 10 and 11**, x86_64 and i686: the win32u d3dkmt test with
test_fence_waiters ran 1241 tests with 0 failures in all four runs. Two parts
were skipped because the machines have a software renderer. So the patch for R28
has reached L1. handoff.c gave the same 13 results as before.

Still open: the next review, i686 Wine tests, CAD programs, X11.
