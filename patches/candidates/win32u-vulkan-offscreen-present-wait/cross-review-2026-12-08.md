# Cross-review of the offscreen Vulkan present wait, v2

Date: 2026-12-08. Reviewer: Codex. Candidate author: Claude. Reviewed
`topic/winex11-vulkan-offscreen-present` at `b6cf426`, candidate SHA-256
`57ce1b7d7854b86f7405fab4b656a76a0ecacf6e6b9baf1bb98fbb3a0873805c`.

**Verdict: hold out of the series.** The AutoCAD and Inventor trials are
useful evidence on the tested stack. Present-fence success is insufficient
to order the X drawable copy. A valid client present on a retired swapchain
can also reach an invalid host wait. Resolve those issues before counting
the candidate as a general fix.

Read in full: the candidate patch (header, test and implementation), both
READMEs, and the specified Wine 11.23 device-create, queue-present, X11
surface and GL swap functions. Traced the relevant generated thunks,
swapchain create/destroy, client-surface locking, Vulkan specification and
Mesa WSI paths. Skimmed the two reproducers and related code in DXVK and
vkd3d-proton. Sources were public. No vendor binaries were inspected.
Patch line numbers below refer to the patch file at the reviewed revision.

## P1 — Host present waits can target a retired swapchain

Patch lines 426–438, 450–466 and 588–598. A client can present an already
acquired image from an old swapchain after passing it as `oldSwapchain`
to `vkCreateSwapchainKHR`, including when the replacement creation fails.
Wine forwards `oldSwapchain` at `dlls/win32u/vulkan.c:1908,1937`. A
successful per-swapchain present does not establish that the swapchain is
still live for the purpose of a wait. The candidate then calls
`vkWaitForPresentKHR` in violation of VUID 04997. The wait2 entry point
also describes its swapchain as non-retired. This can turn a legal client
call into invalid host API use during resize or recreation. Track host
retirement when making the replacement call, including failure, and
exclude retired chains from both ID-wait paths. Exercise presenting a
previously acquired image after retirement. [Vulkan WSI specification][wsi]

## P2 — The fence does not order the X drawable copy

Patch lines 470–479 and 588–598. A maintenance1 fence covers the queue-side
operations and the presentation engine taking the necessary resource
references. It permits reuse or destruction of relevant resources at the
specified points. It can signal before the presentation engine finishes
processing the image. It provides no guarantee that the host present has
updated the redirected X drawable before Wine issues `NtGdiStretchBlt`
on it. `vkQueueWaitIdle` or an X round trip after merely queueing the
present would not supply that missing dependency. Vulkan present waits
are closer to what is needed, with platform-dependent timing, replacement
and out-of-date cases. Wait2 is tied to the presentation engine beginning
the request, rather than actual display scanout. [Vulkan WSI specification][wsi]

Mesa 25.3.0 makes the distinction concrete. `wsi_common_queue_present`
in `wsi_common.c:1573–1590,1705–1775` attaches the application fence to
GPU work and then hands the image to the backend. In
`wsi_common_x11.c:1841–1879,1991–2061`, the X11 backend pushes work to a
separate present thread. That thread submits the X Present request, which
can be scheduled for a later MSC. `xcb_flush` at lines 1504–1506 sends
the request. ID completion is separately advanced when the X Present
complete event arrives at lines 1176–1187 and 1349–1362. The X11 present
wait uses that progress at lines 2513–2549. This source shows why the
fence can be substantially faster and why even Mesa does not establish a
fence-to-drawable-copy ordering. The observed DX12 success is consistent
with GPU readiness, CPU scheduling and the host present mode on that
setup. The traces do not distinguish those explanations, or identify
the point where that drawable was updated. The reviewed public Mesa tag
is a reference implementation, with the exact installed Mesa revision
unspecified in the trial. [Mesa common WSI][mesa-common] · [Mesa X11 WSI][mesa-x11]

The smallest safe scope is to retain supported, valid ID waits and keep
legacy behavior for presentations without a verified completion point.
That would leave the reported DX12 no-ID case open. For that specific
stack, a cooperative producer supplying monotonic IDs for every affected
presentation is a smaller experiment than transparently remapping the
client's shared ID namespace in Wine. A general X11 fallback must
schedule the copy after a native completion signal correlated with the
specific redirected drawable and presentation, with dropped and
superseded frames handled. X Present completion can provide that
signal if the WSI request can be correlated with Wine's copy. Joining
only the submit fence, adding a fixed sleep or changing present mode
does not establish this correlation. Wine's GL path uses swap-count
completion when available before the same copy
(`dlls/winex11.drv/opengl.c:1442–1462`,
`dlls/winex11.drv/init.c:381–406`).
[DXVK presenter][dxvk] · [vkd3d-proton swapchain][vkd3d]

## P2 — The private fence needs a complete lifecycle

Patch lines 434–441, 472–500 and 585–598. Successful wait allows
subsequent reset. Timeout avoids resetting an in-use fence via the
status check. However, the destruction path destroys the fence even
when `fence_pending` is set and there is no recorded proof its
submission completed. Destroying the host swapchain is not a
general completion primitive for an associated fence
(`vkDestroyFence` VUID 01120). The client has no handle for the injected
fence and cannot enforce its lifetime itself. Also, a present returning
out-of-host/device-memory can leave resource state unchanged, with the
fence never submitted. Setting `fence_pending` on that failure can
permanently disable the fence fallback for the chain. Dropping the
private-fence fallback resolves both issues. If a separate use needs
it, distinguish submitted, rejected and completed fences and defer
destruction until submitted fence use has finished. Avoid waiting
indefinitely on a fence that was never submitted. Borrowed client
fences are correctly left untouched by resets and destruction.
[Vulkan WSI specification][wsi] · [Vulkan fence valid usage][sync]

## P2 — Choose a supported wait path per swapchain

Patch lines 350–389, 398–420, 426–430 and 538–598. The device create
chain is copied by the thunks before conversion. Reusing an existing
feature structure or allocating a single missing one in the mempool
preserves the rest of the chain. The pool spans the host create call.
The v1 feature pair is only forced after checking both host extensions
and both features, and the client's flag is captured before forcing
`presentId`. On the ordinary EXT path, the existing Wine scaling setup
can add the host extension and v2 enables the corresponding feature
after probing it. KHR-only support is used if already enabled by the
client. It is not automatically added via the existing EXT-only scaling
path. A host exposing only the Vulkan 1.1 core features2 entry point
can miss the optimization because both probes use the KHR spelling.

The code confuses an ID with a usable wait. A valid ID2 may be supplied
without opting into present-wait2 at device or swapchain creation.
The helper can return immediately, but the ID already suppressed fence
selection. Track the enabled wait2 feature and the effective host
swapchain flag explicitly. Select a nonzero usable ID per entry and
carry its flavor with it. The ID extensions share a namespace, and the
presence of an ID2 structure for the batch does not identify which
entry supplied the ID. In particular a zero ID2 entry masks a
nonzero v1 entry if both structures are present. A client fence
structure also suppresses injection for every slot, even a null
fence slot. If supporting mixed cases later, preserve all client
slots and substitute only into a copied array for slots requiring
a valid internal mechanism. The autogenerated Wine 11.23
`convert_VkFence_array_win{32,64}_to_host` already assumes each
array element is nonnull, although the specification allows null
entries. That is a pre-existing thunk limitation and belongs in the
validation scope if the revision claims mixed client-fence support.
[Present ID and wait requirements][wsi]

## Present data, results and concurrency

- The host-call structures and scratch arrays outlive the host call and
  post-call wait loop. The Wine thunks copy the present pNext nodes,
  borrow the ID arrays read-only for the duration of the call and unwrap
  the client fences before this code reads them
  (`dlls/winevulkan/vulkan_thunks.c:49092–49194,49234–49244,
  49353–49367,49493–49503,70637–70672`). No client fence needs a
  second conversion. The original host-facing `pNext` is preserved
  beneath the injected nodes. A count above 16 allocates a swapchain,
  ID and fence array. A failed allocation frees prior heap allocations
  before returning. Normal exit frees all three. No lifetime or
  partial-allocation leak was found in that path.
- `VK_SUCCESS` and `VK_SUBOPTIMAL_KHR` may be waited on if the operation
  and selected wait are valid. Use per-swapchain results for mixed
  outcomes. With no client `pResults`, a negative aggregate can mask a
  successful sibling. The baseline copy still runs for every entry,
  including timeout/error cases, so the stale-frame symptom remains
  possible. A private host result array would allow the internal logic
  to distinguish siblings without changing the outward aggregate.
  One hundred milliseconds is a timeout per wait, not a bound for an
  entire batch, and implementation timeout granularity can extend it.
  The patch also adds IDs for top-level swaps even though it never
  waits for them. Limit injection to the entries that need it.
  Patch lines 519–609. [Vulkan WSI specification][wsi]
- Vulkan externally synchronizes queue access where required, and host
  access to each presented swapchain and nonnull client present fence.
  That serializes the affected swapchain state even for valid presents
  from different queues. Separate swapchains have separate counters and
  fence state. Swapchain destruction requires external synchronization
  too. Offscreen state can still change while the present call waits:
  `client_surface_present` refreshes and tests it under the surface lock
  after the earlier atomic snapshots. A transition can make the final
  copy take the path for which no wait was prepared. This is a timing
  limitation of the current guard, separate from a C data race in the
  new fields. See `dlls/win32u/window.c:428–448`.
  [Vulkan registry synchronization annotations][vkxml]

## P2 — The test needs a reliable discriminator and failure handling

Patch lines 76–135 and 203–316. The useful Windows assertion is eventual
visibility of a single frame on the child without pumping messages. It
does not rely on exact immediate-return timing and matches the
maintainer's Windows 10 AMD measurements. The two initial identical
presents allow a one-present-late baseline to show the calibration
colour. They can still hide a total child-display failure as an
unreadable-screen skip. A top-level calibration with the same format
and visible location should establish readable screen support
independently. The capability skips are appropriate in principle.
Check the full requested usage, format/color-space pair, current or
permitted extent and transform/alpha capabilities. Gate use of
handles and image indices on setup/acquire success, accept applicable
suboptimal results, and bound fence/acquire waits. For example, an
acquire error currently leads to a fence wait and can leave
`images[image_index]` invalid. A fixed eight-image buffer also assumes
the driver returns at most eight images. Probe or allocate the actual
count. Ensure the baseline fails on the target Wine backend and the
patched job reports a non-skipped pass. The known Wine reproducer race
means a single unpatched run can also happen to pass. The test only
enables swapchain and cannot establish v2's client-fence branch when
host ID injection takes precedence.

## P3 and validation

- Reconcile the candidate README's “not waited for” note with the v2
  fence branch and distinguish GPU readiness from drawable completion
  in both the note and the helper comment at patch lines 470–471.
  Keep the Windows dual-boot exception and precise driver version in
  the eventual patch status page.
- The reviewed code uses common Vulkan idioms. DXVK attaches IDs and
  paces its presenter with a separate wait. vkd3d-proton uses a fence
  ring and conditionally attaches an ID. Mesa signals its own queue and
  WSI completion paths. I found no distinctive copied implementation
  in the compared public sections. This is a limited similarity check.
  [DXVK presenter][dxvk] · [vkd3d-proton swapchain][vkd3d] · [Mesa common WSI][mesa-common]
- **Verified locally:** applied the topic's full series to the
  SHA-256-verified Wine 11.23 source with zero fuzz, then dry-ran the
  four candidate file changes with zero fuzz. This checks applicability.
- **Recorded evidence:** L1 candidate test passed on both architectures
  under the maintainer's dual-boot exception. Read the stored summaries:
  the 15 failures per architecture and one skip belong to other units
  or cases. The maintainer's debug trial confirms the observed result
  in AutoCAD and Inventor on the tested stack.
  [L1 build][l1] · [Debug trial][trial]
- **Open:** clean paired Wine run showing a baseline failure and a
  candidate pass, full L0/L2 and recorded L4 for the final revision.
  No local runtime test or new measurement was performed in this review.

[wsi]: https://github.com/KhronosGroup/Vulkan-Docs/blob/ec77e84a2a1d5c56f4fead970a1db9150ec39d1b/chapters/VK_KHR_surface/wsi.adoc
[vkxml]: https://github.com/KhronosGroup/Vulkan-Docs/blob/ec77e84a2a1d5c56f4fead970a1db9150ec39d1b/xml/vk.xml
[sync]: https://github.com/KhronosGroup/Vulkan-Docs/blob/ec77e84a2a1d5c56f4fead970a1db9150ec39d1b/chapters/synchronization.adoc#L2682
[mesa-common]: https://gitlab.freedesktop.org/mesa/mesa/-/blob/mesa-25.3.0/src/vulkan/wsi/wsi_common.c#L1573
[mesa-x11]: https://gitlab.freedesktop.org/mesa/mesa/-/blob/mesa-25.3.0/src/vulkan/wsi/wsi_common_x11.c#L1841
[dxvk]: https://github.com/doitsujin/dxvk/blob/v2.7.1/src/dxvk/dxvk_presenter.cpp#L173
[vkd3d]: https://github.com/HansKristian-Work/vkd3d-proton/blob/v3.0.1/libs/vkd3d/swapchain.c#L3078
[l1]: https://github.com/Harvi654/winum/actions/runs/48040347259
[trial]: https://github.com/Harvi654/winum/actions/runs/48042000063
