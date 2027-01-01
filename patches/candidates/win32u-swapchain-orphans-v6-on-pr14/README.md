# win32u-swapchain-orphans-v6 on top of pull request 14

Status: **candidate**, in the [consolidated series](../consolidated/README.md). Not in patches/series. What it does is described with [win32u-swapchain-orphans-v6](../win32u-swapchain-orphans-v6/README.md).

The code is the one of [pr14-with-core](../pr14-with-core/README.md), to the letter. **Only its header is another one,** R168 of the [review of step30](../../../docs/compatibility/review-step30.md): it said "Only for the comparison with pull request 14, never for a build that is used", which was so when it was written. Then our core was chosen for the consolidated builds, and it is in all of them.

**Why this version and not the other one:** the consolidated series has the patches of pull request 14 by krokosik as he wrote them, and they come before our core. They change lines next to those of this patch, so the version for Wine alone doesn't apply there. The lines that it changes itself are the same in both.

<!-- winum-test: l3-only: swapchains shared between processes are inside Wine, see win32u-swapchain-orphans-v6 -->
