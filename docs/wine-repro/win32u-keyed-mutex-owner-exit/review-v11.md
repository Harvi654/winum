# Answers to the tenth review

Codex reviewed 2205486 and 8b13234 and approved win32u-gl-foreign-window and win32u-swapchain-own-images for experiments in pr14-core-5. Nothing is approved for
patches/series. Both stay as they are; what follows is in new versions, in the build pr14-core-6.

[pr14-core-5 fixed the Home page in Inventor](../winewayland-inventor/README.md#pr14-core-5-2026-12-26). The first Windows results of foreign.c agree with it, but
they came from the version with the defects of R65.

| Finding | Kind | Now |
| --- | --- | --- |
| R61, drawables stay | **measured**: 192 handles for 32 windows, also after the next frame | [v2](../../../patches/candidates/win32u-gl-foreign-window-v2/README.md): 0 after the next swap or change of the window |
| R62, an image can't be exported | **measured, worse than expected**: the producer hangs | [own images v2](../../../patches/candidates/win32u-swapchain-own-images-v2/README.md) and a new patch, [failed-create](../../../patches/candidates/win32u-d3dkmt-failed-create/README.md) |
| R63, the judge and `destroy` | right, both traces passed | the chain that is left when all is quiet has to be the new one, and it has shown its frame |
| R64, cancelled and opened | right | refused for all ends |
| R65, foreign.c does not check itself | right | each step is checked, INVALID and exit code 2. The Windows build starts on a change of the sources too. Repeated on 2026-12-27: [9 cases, 4 of 4, on Windows 10 and 11](../windows-measure-foreign-2026-12-26/README.md) |
| R66, cost of the size check | measured | [batch.c](../win32u-gl-foreign-window/README.md): several windows and four contexts at once. On a [real graphics card](../../../patches/candidates/win32u-gl-foreign-window-v2/README.md): 9.5 microseconds with one thread, 14 to 37 with four |
| R67, `destroy` and the size of the window | right | cycles.c checks 160x90, or it ends with 24 |

## R62: the failure never arrived

The new end `export` lets the server refuse the first, the second and the third image, twice each. With pr14-core-5 the producer hung after the second one. The cause is in vanilla Wine:
four functions that return a handle return the number of the error for some failures. The caller took it for an image and made a swapchain without it. So the path that
R62 is about could not even be reached that way. Corrected together. Other ends of the same path, for example no lock for the swapchain, are read and not tested.

## R64: what the trace means

The producer gives a request up after 100 ms, or when it could not open the swapchain, and then sends the cancellation. The **host** writes `cancel_opengl_swapchains` when the message arrives, first in the thread of the
window and then again in the presenter, before it looks for a swapchain. So it is an attempt: often there is none yet, or it is one that was made in the meantime, which is then destroyed.
But as the producer has given the request up before, it can never open its swapchain, however the two messages meet. That is the rule now.

## R66: what is known

- Container, software renderer. glViewport() in a window of another process: 14 microseconds alone, 57 to 62 with four threads that do nothing else. The own window: 0.3. The requests wait
  for each other in wineserver, so the cost grows with the number of threads that ask at the same time.
- With the 25 calls that Chromium makes in a frame that is 0.4 ms, or 1.5 ms in the worst case of four such threads. If a real graphics card shows it, the size can be
  asked for once a frame. Not done without a measurement.
- A change of the scale without a change of the size in the program: from the source, the framebuffer has the size that the program sees, and that did not change. The size on the
  monitor is only read when the picture is presented. So nothing should be missed. **Hypothesis**, two monitors with different scale are not tested.

## Not changed

- `resize.exe local`, DESTROY that can't be sent while window and process live, DPI and the work area: open, as before. That `destroy` passes does not
  say anything about other ways in which DESTROY can fail.
- A process that never swaps or changes its window again keeps the drawables of windows that are gone until it ends.

## What ran

Container, the three patches in place of the two of pr14-core-5:

- cycles.c: 22 ends, x86_64 and i686, all fine. `reuse` was first refused on both ("setup"). On the busy machine the first request had given up after 100 ms, and
  the judge took its unused swapchain for one of the two. It looks only at the swapchains that were opened now, with a negative test. That was a defect of the judge, not of Wine.
- The runs with pr14-core-5 pass the new judge too, only `export` does not: the hang above.
- foreign.c, the strict one: 9 cases, 4 of 4 in each, x86_64 and i686, own window and that of another process.
- Chromium, window changed 30 times: 0 of 52 frames with something undrawn, 0 of 97 when it is also hidden, 0 of 92 with two windows.
- resize.c: the same as with pr14-core-5, `race` 0 of 439 and 0 of 435 frames bad. owners.c: `chain` and `hidden` the same. `resize.exe local` still loses frames.
