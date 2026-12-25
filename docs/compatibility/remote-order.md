# K1 — distinguish wrong order from an old frame

[Inventory and pinned patches](inventory.md) · [Integration risks](integration-risks.md) · [Capture requirements](harness.md)

Claude reviewed the inventory at 11b35a4 against A01, A03, A09, A19,
v3 and PR 14 at eac7111. This page records the review and source
cross-checks. The [first measurements](../wine-repro/wayland-k1/README.md)
revise the overlap prediction. Remote Wayland attribution remains open.

## What is established

The [Home trace](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/docs/patches/winewayland-remote-child-zorder.md#L12-L14)
found the foreign HWND in 34 applied painter lists and local data in
zero. It cannot say whether Home was hidden or covered. In
[v3](../../patches/winewayland-client-subsurface-zorder.patch#L513-L543)
a missing local record skips placement. The remaining clients and owned
windows are ordered relative to known surfaces. A new subsurface starts
on top and [placement takes effect on parent commit](https://wayland.freedesktop.org/docs/html/apa.html#protocol-spec-wl_subsurface).
The resulting pixels for a particular scene still need measurement.

[A01](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch#L358-L373) looks up a remote client when the local record
is absent. It also detaches [cached](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch#L122-L123) and
[replaced](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch#L334) remote clients. A better screenshot with A01
alone cannot tell us which change mattered. Keep B03's same-HWND
replacement case separate, including two local clients.

## First experiment on release R

Use an isolated prefix with released 11.23-2. Use the [K1 MEASURE bundle](../wine-repro/wayland-k1/README.md) for the new scene. Follow [ci-visible.sh](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/docs/wine-repro/winewayland-remote-child-zorder/ci-visible.sh#L30-L37)
for helper-only EmulateModeset=y and a separately named order-helper.exe.
Verify actual remote transport. The [old scene](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/docs/wine-repro/winewayland-remote-child-zorder/visible-child.c#L83-L125)
resizes and hides before testing full coverage. Keep it as a separate
control. Start at 96 DPI, scale 1, with an unobscured stationary host.

1. Use a black 400 × 240 client. Create a local red GL sibling first
   at (160,40), size 200 × 160. Create a foreign GL child once at
   (40,40), size 240 × 160, above red. Use WS_CLIPSIBLINGS on both.
   Draw green. Require green at overlap (220,120), green at exposed
   strip (100,120) and red at red-only control (320,120).
2. Raise red with HWND_TOP, SWP_NOMOVE, SWP_NOSIZE and SWP_NOACTIVATE.
   Verify actual sibling order and record the quiet frame. Keep the
   root, both children and their sizes fixed. No hide, menu or reparent.
3. Signal the foreign producer to draw blue once. Require successful
   swap, host processing and a fresh compositor capture after the
   relevant parent commit. Capture while both processes are alive.
   Map client points to the capture. Retain the red-only check.
4. In the first Windows 10 and 11 runs all eight local and remote
   scenes retained green at the overlap despite red being topmost.
   The exposed strip turned blue. This contradicts the initial red/blue
   prediction. Both remote Wayland sequences were incomplete.
5. In the follow-up, explicitly swap red again, then swap cyan below.
   Both Windows versions (generic GL, both architectures, both process
   arrangements) showed red over blue and then over cyan. The local
   Wayland observation agreed after repaint. Remote Wayland stopped
   before its first swap. Keep the generic Windows baseline separate
   from accelerated GL and the quiet raise separate from repaint.
6. With the [RGB10 trial](../wine-repro/wayland-k1/README.md#rgb10-trial)
   both architectures completed the remote sequence with both requests.
   Each log recorded one external swapchain creation, three queue calls
   and three release calls. GetPixel was unavailable. The trial unblocks
   the order experiment on this hardware. Visible remote order and the
   lifetime of the host-side surface still need independent checks.

Require **one** foreign host-side client surface and one swapchain
generation from creation through capture. Correlate create, present,
placement, parent commit and teardown with HWND, process and generation.
Check that tracing covers the interval. A handle reused after destruction
counts as a replacement. Missing evidence, an invalid control, stale
capture, timeout or extra generation means **INCOMPLETE** for attribution.
A successful SwapBuffers call alone cannot certify delivery.

| Overlap / strip | Interpretation at blue with red-only control |
| --- | --- |
| Blue / blue | Live blue covers red. Check for the missing foreign placement in a completed restack and verify the parent commit before attributing K1. |
| Red / blue | Consistent with the top HWND but different from the first native quiet-raise measurement. Compare after explicit repaint. |
| Green / green | No visible blue update. Investigate delivery and capture timing. |
| Green / blue | Observed natively before repaint. Insufficient evidence of mixed generations. |
| Other | Preserve as unexplained. No pass. |

On systems requiring RGB10, keep that mapping in both [trial variants](../wine-repro/wayland-k1/README.md#paired-order-comparison).
Repeat with R+B01 and R+A01+B01 using the same routing settings within
each comparison. Test B01's default routing separately with emulation
off. Then isolate quiet hide, same-HWND replacement, menu, Vulkan
sibling and parent recreation in separate runs. Add B11 only after
the ordering controls. Compare A19 and B12 in their own dependency sets.

## Paired K1 observation

The [paired results](../wine-repro/wayland-k1/README.md#paired-results-on-the-tested-wayland-system)
show a repeatable remote overlap difference across both architectures.
B01 ends with cyan covering the overlap after red repaints. Adding A01
restores the red overlap while leaving the exposed cyan strip visible.
Local controls were unchanged. Keep A01 for further integration testing.
The manual observations support the ordering hypothesis. The early quiet
raise still differs from both tested Windows GL paths. The [parent commit check](../wine-repro/wayland-k1/README.md#parent-commit-check)
found matching client requests in both variants. The [default routing control](../wine-repro/wayland-k1/README.md#default-routing-results)
reproduced the difference without the helper override. The [quiet visibility experiment](../wine-repro/wayland-k1/README.md#k1-n2-quiet-visibility)
tests a separate transition.

## Quiet visibility result

The [K1-N2 measurements](../wine-repro/wayland-k1/README.md#k1-n2-observations)
show two distinct comparisons. A01 + B01 reproduced local Wayland hide
and show behavior in the remote scene with one external chain creation.
The [attachment trace](../wine-repro/wayland-k1/README.md#k1-n2-attachment-evidence)
shows an empty wrapper commit and remap with A01. In the
[sibling repaint control](../wine-repro/wayland-k1/README.md#k1-n2-sibling-repaint-results)
yellow replaced green at the hidden overlap on generic Windows and
with A01 + B01 on Wayland. The right edge changed to yellow in the B01
remote report, but the observer saw no yellow overlap. Keep A01 for
integration review. Its quiet show restores green like local Wayland,
whereas the Windows VMs and the [Windows 10 dual-boot run](../wine-repro/wayland-k1/README.md#windows-10-dual-boot-reference)
retained yellow until blue. All 56 dual-boot samples matched both VMs
with a non-generic pixel format. Track this shared Wayland difference
separately from remote ordering. The [automatic observations](../wine-repro/wayland-k1/README.md#automatic-k1-observations)
confirm local and remote agreement in all 28 phase pairs with A01 + B01.
The [automatic B01 control](../wine-repro/wayland-k1/README.md#automatic-b01-control)
found 14 differences in 28 phase pairs. The hidden repaint gave GGY
remotely and KYY locally on both architectures. After show both gave GGY.
Keep the hidden checkpoint in regression tests.

## Follow-up register

K1-N numbers refer only to this audit. Each row is a proposed failure
test. A source path alone cannot establish a hang, stale pixel or race.

| ID | Source lead | Test and evidence |
| --- | --- | --- |
| K1-N1 | [Root filtering](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L377-L393) and [invalidation](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L4005-L4020) can miss a vanished child. | Stop only the disposable producer abruptly. Resize host, start a different HWND and track old pixels, attachment and release. |
| K1-N2 | [Unused list](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L498-L511) and A01 cache detach differ. | Hide without another present on R+B01. Check attachment and pixels before showing again. |
| K1-N3 | [A01 invalidation](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch#L141-L144), A09 hold and [A19 size check](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/wayland-presenter-clean/win32u-presenter.patch#L306-L313) interact. | [Measured on KDE](../wine-repro/wayland-k1/README.md#k1-n3-results) on both architectures. Without A19 the A09 timer detached before the first sample and the remote image was missing at both quiet samples. A09 + A19 matched local after both changes. Keep A19 for review and test actual resizing separately. |
| K1-N4a | [Acquire waits and unchecked post](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2280-L2303) versus [explicit destroy signal](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2383-L2392). | Stop the host abruptly after confirming the producer is waiting for an image. Compare with orderly root destruction. Record synchronization signals, image ownership and producer progress. A19 and B12 retain this risk. |
| K1-N4b | [Synchronous SetWindowPos](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L4296-L4302) can wait on the child thread blocked in image acquisition. The [reply loop](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/message.c#L3780-L3811) handles sent messages while PRESENT is posted. | Compare synchronous and asynchronous positioning, normal message pumping and ancestor invalidation. Verify both waits and recovery. Confirm actual presenter routing for A19 and B12. |
| K1-N5 | [A01 hidden frame release](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch#L44-L60) need not retain the last image. | Draw a different color while hidden, show without drawing and compare Windows before any redraw. |
| K1-N6 | [A09 timer](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/win32u-remote-frame-handoff/win32u-remote-frame-handoff.patch#L119-L133) targets the root. | Delay root message processing. Measure actual expiry and detach. The 500 ms interval gives no upper bound on delivery. |
| K1-N7 | Cached clients leave the active update list. | Shrink the parent during a held frame. Compare A03/A09 with and without A19 at 100% and 125%. Record source, crop and exposed pixels. |
| K1-N8 | A19 and B12 share presenter work across views. | Stall one view, measure another, destroy a root with queued images, then end the presenter and check restart and release. |
| K1-N9 | B11/A18 waits on the producer side. [Host release](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L3979-L3983) needs its own check. | Track image reuse against host GPU completion under load. A consumer-side overwrite remains hypothetical. |

Trace lock acquisition across surface, driver and display locks, including
teardown. This review did not establish the complete lock graph. The
[IME inversion](integration-risks.md) remains independent.

## K1-N4 progress and host loss

The [K1-N4 probe](../wine-repro/wayland-k1/n4.md) exercises the following controls.
The [first paired run](../wine-repro/wayland-k1/n4.md#first-paired-run)
reached the observation limit for synchronous positioning and root
destruction without A19. The initial A19 controls were incomplete.
The [paired repeat](../wine-repro/wayland-k1/n4.md#paired-repeat-with-liveness-checks)
recorded all 24 scenarios. Without A19, synchronous positioning, destruction
and host loss left draw four active at the four-second check on both
architectures. With A19 all four draws returned before every action.
This supports progress during a UI pause.

The [N4a presenter pause](../wine-repro/wayland-k1/n4.md#a19-host-loss-results)
kept the UI pumping. A19 resumed on both architectures when the presenter
was released. With the same full queue and an abrupt host exit, the helper
confirmed host loss and a live fourth draw at both checks. No return was
observed within the five-second observation window. Keep host-loss recovery
open for integration. The [host exit candidate](../wine-repro/wayland-k1/n4.md#paired-m1-result)
later ended that wait on both architectures. A host that exits while
holding the chain mutex [still blocked the producer](../wine-repro/wayland-k1/n4.md#h1-host-exit-with-the-chain-mutex-held).
Trial [v2](../wine-repro/wayland-k1/n4.md#v2-result-on-kde) returned there too. Its [review](../wine-repro/win32u-keyed-mutex-owner-exit/review-v2.md) found open cases. This does not establish a permanent wait, a B12
result or a cause of AutoCAD or Inventor freezes.

The [CPU wait](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L1964-L1995)
waits on one handle without a timeout. The [server](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/server/d3dkmt.c#L798-L831)
tracks the requested fence value. Image release and explicit swapchain
destruction advance that fence. The wait does not directly observe host
process exit. Checking a failed PRESENT post alone cannot wake a producer
already waiting after three earlier posts. Evaluate cancellation for this
remote swapchain generation, preserving server wait cleanup and normal
backpressure while the host lives. Avoid a timeout on unrelated GPU waits.

Use a disposable host, a producer that owns its child and calls
SwapBuffers on that same thread, and an external watchdog. Warm up
with eight swaps while the host pumps messages. Drain outstanding
presents and verify all three slots are free. Pause host dispatch.
Record entry and return for four swaps and correlate the fourth with
the actual wait, swapchain generation and outstanding images.

- N4a requires a live wait **before** host loss. The
  [window check](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2261-L2267)
  precedes the acquisition loop. An early exit tests a different path.
  An active presenter can drain all slots while the UI is paused.
  Without a confirmed wait, report this branch as incomplete.
- For N4b keep both processes alive. Move only the foreign child in
  sibling order on the host UI thread. Compare with SWP_ASYNCWINDOWPOS
  followed by resumed dispatch. Separately test a change to a local
  ancestor from its owning thread. Trace invalidation and wakeup.
  A19 and B12 can break this cycle when a live presenter actually
  handles PRESENT independently of the waiting UI thread.

A watchdog timeout bounds the experiment. Require a trace of both sides
before diagnosing a circular wait. Keep forced exits confined to the
test's own processes. Measure native behavior before assigning expectations.
