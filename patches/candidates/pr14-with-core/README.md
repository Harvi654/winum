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

Built on 2026-12-26,
[run 51937895820](https://github.com/Harvi654/winum/actions/runs/51937895820).

## The patches here

Two patches of the core do not apply on top of the pull request. They are
adapted here. The other five are the candidates themselves, see [series](series).

- win32u-presenter-on-pr14: the presenter thread without the parts for our
  stacking order and frame handoff. After an invalidation it updates the client
  surfaces of the window, as the pull request does, because
  winewayland-current-client-surface relies on that.
- win32u-swapchain-orphans-on-pr14: orphans-v3 with other context lines. Up to pr14-core-2.
- win32u-swapchain-orphans-v4-on-pr14: the same for [v4](../win32u-swapchain-orphans-v4/README.md). From pr14-core-3, now in series.
- win32u-swapchain-orphans-v5-on-pr14: the same for [v5](../win32u-swapchain-orphans-v5/README.md). In no build.
- win32u-swapchain-orphans-v6-on-pr14: the same for [v6](../win32u-swapchain-orphans-v6/README.md). From pr14-core-4, now in series.

win32u-remote-swapchain-finish of the pull request stays in both builds.

## Producer cycles in the container, 2026-12-26

[cycles.c](../../../docs/wine-repro/wayland-k1/cycles.c) and its judge, x86_64 and
i686, one run each. Both variants were built locally from the same patches.
The container has no GPU, so the images themselves are placeholders. The runs
show the messages, locks and lifetimes, not pictures.

| | pr14 | pr14-core |
| --- | --- | --- |
| Result ok | 2 of 22 | 22 of 22 |
| Producer killed 16 times (kill, locked, foreign) | 17 swapchains created, none freed, 6 more handles in the host each time | all 17 freed, no growth |
| Presenter paused or gone (busy, allowed, denied) | the producer hung longer than 8 s | it went on |
| reuse | the test could not aim, so it says nothing | ok |
| quit, slow, vanish | frames as with the core, one swapchain left at the end in 4 of 6 runs | ok |
| late | 2 of 18 swapchains left | ok |

The isolated K1-N4 scenarios, same builds and architectures. A run counts only if
the observer caught the moment it needs:

| | pr14 | pr14-core |
| --- | --- | --- |
| A pause that ends: present-resume, lock-resume, present-reparent | caught in 3 of 6, all 3 went on | caught in 6 of 6, all went on |
| Host or presenter gone, or the mutex abandoned: the other 7 | caught in 10 of 14, in all 10 the producer still waited when the test ended after 5 to 8 s | caught in 13 of 14, all as expected |

Each scenario was started up to 12 times. Five i686 ones of pr14-core needed
more, up to 40, because the window got a new swapchain before the moment came.
lock-presenter was not caught there. The missing ones of pr14 were not repeated further.

To be fair to the pull request:

- The scenarios were made while we looked for faults in our own core. Its first
  version, the presenter thread without the later candidates, has the same
  faults: run again for kill, busy and allowed, x86_64, it gave the same picture.
- They are rare events: a browser process that crashes, a presenter that stops.
  When programs end normally, both hand every frame back.
- The author reports good results in Inventor on Hyprland. How the two compare
  in Inventor is not measured yet. See the
  [smoke test](../../../docs/wine-repro/winewayland-inventor/README.md#trial-builds-2026-12-26).

## Inventor, 2026-12-26

The first five runs had no picture between two processes (`created=0`), because Inventor had no
OpenGL ([win32u-egl-required-driver](../win32u-egl-required-driver/README.md)). With that solved, Inventor 2027.2 shows its Home page with both:

| | frames queued / handled by the presenter | after a scrambled picture |
| --- | --- | --- |
| pr14 | 1646 / 1646 | sometimes stays until the mouse touches it |
| pr14-core | 3037 / 3037, 708 / 708 | always recovered |

One session each and one repetition, reported by eye. Details:
[winewayland-inventor](../../../docs/wine-repro/winewayland-inventor/README.md).

The build pr14-core-2 adds four candidates: win32u-egl-required-driver, win32u-swapchain-acquire-context,
win32u-gl-resize-keeps-frame and winewayland-nearest-visible-owner.

pr14-core-3 is pr14-core-2 with [win32u-swapchain-orphans-v4](../win32u-swapchain-orphans-v4/README.md) and
[winewayland-nearest-visible-owner-v2](../winewayland-nearest-visible-owner-v2/README.md) in the place of the versions before, after
the [sixth review](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v7.md).

pr14-core-4 is pr14-core-3 with [win32u-swapchain-orphans-v6](../win32u-swapchain-orphans-v6/README.md),
[win32u-gl-resize-keeps-frame-v2](../win32u-gl-resize-keeps-frame-v2/README.md) and
[winewayland-nearest-visible-owner-v3](../winewayland-nearest-visible-owner-v3/README.md) in the place of the versions before, and with
[win32u-swapchain-post-failure-v2](../win32u-swapchain-post-failure-v2/README.md), after the
[eighth review](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v9.md).

pr14-core-5 is pr14-core-4 with [win32u-gl-foreign-window](../win32u-gl-foreign-window/README.md) and
[win32u-swapchain-own-images](../win32u-swapchain-own-images/README.md).
