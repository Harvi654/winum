# Answers to the eighth review

Codex reviewed 6520e88. The consolidation plan, orphans-v5 and post-failure are approved for experimental builds on 11.23. Nothing is approved for
patches/series. All tests here are from 2026-12-26, in a container without a GPU, unless something else is said.

## Found here: a defect of our own patch

The run of pr14-core-3 in Inventor showed the Home page scrambled once and black once, with five errors in the log. The cause is most likely
win32u-gl-resize-keeps-frame: it attached the image of the other process with the size of our own buffer. Measured: 76 of 770 images in
`resize.exe race`. [v2](../../../patches/candidates/win32u-gl-resize-keeps-frame-v2/README.md) corrects it. That it is the cause in Inventor is a
conclusion until pr14-core-4 runs there.

## Measured defects

| Finding | Test | Before | Now |
| --- | --- | --- | --- |
| R39, a failed wait counts as the end of a producer | cycles.c `waitfail` with [fault.c](../wayland-k1/fault.c) | more than 1000 waits in one run | [orphans-v6](../../../patches/candidates/win32u-swapchain-orphans-v6/README.md): twice a second |
| R40, a new surface of the same owner | [owners.c](../winewayland-owned-shadows/README.md) `chain` | the popup stays on a destroyed surface and is not shown | [nearest-visible-owner-v3](../../../patches/candidates/winewayland-nearest-visible-owner-v3/README.md) |
| R45, last frame and another window | `other` (creation), `change` (invalidation) | the frame is lost in both | orphans-v6 |
| R49, the image can't be taken back either | `both` | the producer hangs | [post-failure-v2](../../../patches/candidates/win32u-swapchain-post-failure-v2/README.md) |
| R43, a destruction can't be posted | `destroy` | 7 more handles until the producer ends | **open** |

"Before" was run with x86_64, "now" with both architectures. The failures of R39 and R49 are made by the test, no program was seen with them. For R45 only the
number of images given back is checked. What is in them can't be verified in the container.

From the source, not measured (R49): the return values of the signal and the unlock in d3dkmt_swapchain_release_image(), see the README of post-failure-v2.

## The judge

Each finding has a synthetic trace that passed before and is refused now, in [test-cycles.py](../wayland-k1/test-cycles.py):

- R37: `pair` counts for each thread. The first one has to lose the first frame and queue 11, the other one 12. cycles.c counts the calls of SwapBuffers() that succeed, for each thread.
- R38: at the time of the idle mark all swapchains have to be destroyed, for `idle`, `open`, `destroy` and `waitfail`. The host is compared with its state after a second producer that only warms up.
- R46: fault.c writes the process and the thread. A fault has to hit the call that this thread is in. The image is then either taken back by the same thread or lost together
  with its swapchain, and it doesn't count as given back by the host.
- R47: a second try for the mutex is right if at least 90 ms have passed, for the host and for the producers. The limit is 100 ms.
- R48: the host writes for which request it works (process and number). A swapchain has to belong to a request that was made before, a
  producer may open only the one for its own request, and one that nobody opened needs the cancellation of that request.

With orphans-v6 `reuse` can no longer make a global handle come back while old messages wait. The judge accepts that only if both old images were shown after the second creation.

## The others

- R50: right. l4.sh now counts `handled` by the process that made the swapchains and `returned` by the others.
- R51: right. The four places only show that the frame is not at the top. `resize.exe edges` has another color and width on each side. The [Windows results](../windows-measure-2026-12-26/README.md)
  no longer say "left".
- R52: right. The results no longer say that the presented buffers were right, only that no difference was reported. An instrumented copy of Neutron's test is not written yet, the original stays as it is.
