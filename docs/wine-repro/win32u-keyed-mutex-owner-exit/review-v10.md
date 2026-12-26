# Answers to the ninth review

Codex reviewed 0a03e1e and 8e0f2e1, and approved the four candidates for the experimental build pr14-core-4. Nothing is approved for patches/series.

## pr14-core-4 did not fix the Home page

In Inventor (DirectX 12, KDE, AMD) it was still scrambled, black or cut at the right side at times. The five errors from
present_framebuffer_surface() are gone, so the wrong size of the image was a real defect, but not the main cause. That it was "most likely" the cause, in
[review-v9](review-v9.md), was wrong. Two more defects are measured now, both also in vanilla Wine 11.23:

- [win32u-gl-foreign-window](../../../patches/candidates/win32u-gl-foreign-window/README.md): a process that draws into a window of another one loses its frame
  when the context goes elsewhere, and learns a new size one frame too late. Repeated with real Chromium.
- [win32u-swapchain-own-images](../../../patches/candidates/win32u-swapchain-own-images/README.md): the three images of a swapchain are one.

**Why our tests did not notice:** in the container images were not shared, and new memory was always black. The test build now shares them, and gives memory
that nobody has drawn a color of its own.

## The judge

Each finding has a trace that the judge of 0a03e1e passes and the new one refuses, in [test-cycles.py](../wayland-k1/test-cycles.py).

| Finding | Now |
| --- | --- |
| R53 | a thread may only queue images of the swapchain that it opened itself, for all ends |
| R54 | after an image is lost, the next step of that thread has to be the end of that swapchain. No swapchain loses two images |
| R55 | the idle mark has to be before the end of the producer, with `open` before its next request, with `destroy` after its second one. cycles.c also checks that the process is alive |
| R56 | a cancellation needs a request that was made before, and that got no answer |
| R57 | the failures have to be in the thread that made the swapchains. fault.c writes each failed wait, and in the quiet second there may be at most four. Measured: none. The presenter looks once, half a second after the last frame, and is done |
| R58 | the mark has to come after the swapchain with the last frame was made. cycles.c checks the result and the new size of SetWindowPos() |
| R59 | a log that is empty or ends anywhere is refused, for all ends |
| R60 | l4.sh says `host_release_calls` and `producer_release_calls`, and its comment has the limits |

R56, not changed: Wine writes the trace line before it takes the number of the request. Two threads of one producer could do both in a different order. Only `pair` has two, and its
second thread waits 50 ms. Another trace would change a reviewed patch.

## DESTROY that can't be sent: less than it looked like

Until now `destroy` let the context of the producer go while the window stayed. With win32u-gl-foreign-window the drawable, and with it the swapchain, stays
as long as the window, as it always was for own windows. So nothing is sent there any more, and the fault never happened. A first repair let the producer
destroy its own window. That passed, but only because the host then cleans up for another reason, so it hid the defect and was dropped.

Now the window gets another size, and the DESTROY of the old swapchain fails. **Nothing is left behind**, with pr14-core-4 (x86_64) and with the new patches (both
architectures): the host frees the old swapchain itself when the size changes, before the producer finds out. During the quiet second there is one
swapchain, the new one. The old case, a producer that gives up its swapchain while the window and the process live, was measured with pr14-core-4 (one
swapchain, seven handles, until the process ends). In the source a changed pixel format or a failure can still lead there. **Open, but rare and
bounded.**

## What ran

Container, the new patches on top of pr14-core-4, without the colors:

- cycles.c: 21 ends, x86_64 and i686, all fine. `late` on i686 did not hit its moment in the first run ("missed"), the second did. `destroy`, `open`, `waitfail`, `change`
  and `idle` (x86_64) ran with the changed programs, the others with those of 0a03e1e.
- resize.c on both architectures: no case worse than before. `race`: 0 of 736 and 0 of 734 frames bad.
- owners.c: 8 cases, the program sees the same as with pr14-core-4.
- **`resize.exe local` fails**, a window in the same process: "larger" loses the frame in 5 of 5 runs, "smaller" in 1 of 5. pr14-core-4: 5 and 1, the build before it: 5 and 3. The released
  winum-11.23-2 loses both, one run. Not new and not looked at. Windows keeps the frame (measured with GDI Generic).

## Source observations

- **The marker for orphans calls update_client_surfaces().** Right, NtUserGetAncestor(HWND_MESSAGE) is no window, so the loop does nothing useful. From the source, not
  measured. To be left out in the next version of the pull request 14 adaptation, not worth a new version alone.
- **One mechanism for surface numbers.** Right. nearest-visible-owner-v3 takes that of the released winewayland-client-subsurface-zorder. In the combined build it must exist once.
- **Windows package:** [prepared](../windows-measure-gl-2026-12-26/README.md) with `edges`, `chain` and the new foreign.c. Not run yet.
- New, from the source: present_opengl_swapchain() reads the size of its window before it asks for a new one. If only the scale of the monitor
  changed, the first frame would have the old size. Not measured, not changed.

pr14-core-3 and pr14-core-4 stay as references of the past. The reference for the consolidation is chosen after pr14-core-5 ran.
