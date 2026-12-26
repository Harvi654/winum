# Pull request 14 with our core, for comparison only

Status: a measuring aid. Not a proposal, not for review as a patch, never in
patches/series.

In plain words: [pull request 14](https://github.com/Harvi654/winum/pull/14) by
@krokosik and our core solve the same problem, how a picture drawn by another
process gets to the screen, in two ways. To compare them fairly, everything
else has to be the same. This is the pull request with only that one part
exchanged.

## The builds

[test-pr14-comparison.yml](../../../.github/workflows/test-pr14-comparison.yml)
makes two, both on winum-11.23-2:

| Build | Remote pictures come from | Everything else |
| --- | --- | --- |
| `pr14` | win32u-swapchain-presenter-thread of the pull request | the pull request |
| `pr14-core` | our core | the pull request |

The patches of the pull request are taken unchanged from its commit eac71115 and
checked by their SHA-256. In both builds:

- winewayland-client-subsurface-zorder is left out of our series. The pull request
  changes the same functions in its own way.
- winewayland-foreign-cursor is left out of the pull request. Its author calls it
  superseded by win32u-cursor-foreign-process, which is in 11.23-2.
- [win32u-rgb10-framebuffer](../win32u-rgb10-framebuffer/README.md) is added,
  because our probes cannot draw without it.

A third build, [test-k1-host-exit-v8.yml](../../../.github/workflows/test-k1-host-exit-v8.yml),
has the core without the Wayland patches of the pull request.

## The patches here

Two patches of the core do not apply on top of the pull request. They are
adapted here. The other five are the candidates themselves, see [series](series).

- win32u-presenter-on-pr14: the presenter thread without the parts for our
  stacking order and frame handoff. After an invalidation it updates the client
  surfaces of the window, as the pull request does, because
  winewayland-current-client-surface relies on that.
- win32u-swapchain-orphans-on-pr14: orphans-v3 with other context lines.

win32u-remote-swapchain-finish of the pull request stays in both builds.
