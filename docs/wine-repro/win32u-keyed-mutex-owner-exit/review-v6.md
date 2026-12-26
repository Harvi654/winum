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
  does is not measured yet, so there is no patch. In our swapchain only one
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
