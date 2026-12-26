# Remote swapchains nobody uses, v6

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-4. It replaces
[v5](../win32u-swapchain-orphans-v5/README.md), which stays as it was reviewed, and applies after
[win32u-swapchain-host-exit-v5](../win32u-swapchain-host-exit-v5/README.md). For pull request 14 there are
[other context lines](../pr14-with-core/win32u-swapchain-orphans-v6-on-pr14.patch).

In plain words: when a program ends, its last picture may still wait in our letter box. v5 looked into the box first,
but not if another window needed something at that moment. Now the clean-up itself is a letter, and it
is put into the box after all the others.

## Measured, 2026-12-26

[cycles.c](../../../docs/wine-repro/wayland-k1/cycles.c), container without a GPU, on the tree of pull request 14:

| | v5 | v6 |
| --- | --- | --- |
| other (R45): the last frame waits, then a producer in another window gets a swapchain; x86_64 | the frame is lost | it is shown |
| change (R45): the last frame waits behind a change of another window; x86_64 | lost | shown |
| waitfail (R39): each wait for the processes fails; x86_64 | more than 1000 waits in one run | a look every half second, the killed producer is still cleaned up |
| the three with i686 | not run | as x86_64 |

All ends of cycles.c, x86_64 and i686, one run each, together with [post-failure-v2](../win32u-swapchain-post-failure-v2/README.md): ok, except
`destroy`, which is open. `other` and `change` count images given back. The container has no GPU, so what is in the images is not checked.

## Limits

- `reuse` no longer makes a global handle come back while old messages wait, because the old swapchain now stays until they are handled. The serial
  number is not changed since v5, where it was tested.
- If the message can't be posted, the swapchains are freed at once, as in v5.
- The failure of the wait is made by [fault.c](../../../docs/wine-repro/wayland-k1/fault.c). No program was seen with it.
- KDE with a real GPU: not run. The patch without pull request 14 was applied and its syntax checked, not run.

<!-- winum-test: l3-only: messages between Wine processes, no Windows counterpart -->
