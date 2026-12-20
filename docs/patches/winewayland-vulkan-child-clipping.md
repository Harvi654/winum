# Partial Vulkan child clipping on Wayland

<!-- winum-test: l3-only: Wayland viewport state is private to the driver. Compare the visible margins of vk-clip with native Windows. -->

The [Windows and KDE measurements](../wine-repro/winewayland-vulkan-child-clipping/README.md)
cover two local swapchains. In AutoCAD the active drawing stopped at 1007
while an inactive Vulkan drawing reached 1034. A separate resize case
has a root client larger than the visible window. This trial targets only
the first case.

Use the GL ancestor intersection in one-to-one coordinates. Update the
viewport source and destination on parent geometry changes, including
without a present. Query ancestors before locking driver data. The optional
[extent callback](win32u-vulkan-swapchain-extent.md) records the current
host extent and the componentwise minimum over the client lifetime.
A smaller replacement clears an incompatible pending source before use.
The lifetime bound is conservative. After a small swapchain a larger crop
may be skipped until the client surface is recreated. Full exclusion,
scaling and arbitrary regions remain outside v1. Review viewport commits
concurrent with WSI presentation, client reuse and teardown.

## Validation, 2026-12-20

* L0 local application of the package, control and candidate series on
  Wine 11.23 succeeded with zero fuzz. CI builds and paired L2 pending.
* L3 Windows x86_64 and i686 bundle 50626976648 passed. Handoff d13a6ba
  on KDE requested excess geometry on both. Candidate pending. Check all
  five phases visually, especially both shrink phases. Reject protocol
  errors, stretched contents or lost frames. Repeat stack and drag controls.
* L4 pending on KDE at 100%. Test first and second blank drawings, switch
  back, visit Start and switch again. Check the Model/Layout and status
  strip. Verify Start Open/Cancel and resize separately. Independent
  review required before promotion.
