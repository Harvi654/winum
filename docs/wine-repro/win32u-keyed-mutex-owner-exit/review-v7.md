# Answers to the sixth review

Codex reviewed commit f7c0e7c. It agrees with [the consolidation](../../compatibility/consolidation.md) on 11.23 and then
Wine 12.0. It did not review all 36 patches or the workflows in full, and nothing is approved for patches/series.
Each finding was first tested against the reviewed version, all on 2026-12-26 in a container with software
rendering and without a GPU for the core. The approved server patches were not changed.

## Measured defects

| Finding | Test | Reviewed version | Now |
| --- | --- | --- | --- |
| R32, a cancellation hits another creation | cycles.c, pair | the other thread of the producer lost its new swapchain and a frame, x86_64 and i686 | [orphans-v4](../../../patches/candidates/win32u-swapchain-orphans-v4/README.md): each creation has a number |
| R33, a producer is killed and the host is idle | cycles.c, idle | swapchain and 7 handles stayed until something else happened, x86_64 and i686 | orphans-v4: the presenter waits for its producers too |
| R35, incomplete evidence accepted | lines of real logs taken away or repeated | several kinds passed, see below | the judge follows them, but see R41 in [review-v8.md](review-v8.md) |
| R36, an owner is hidden later | owners.c | the windows on it vanished, or came back empty | [nearest-visible-owner-v2](../../../patches/candidates/winewayland-nearest-visible-owner-v2/README.md) |

- R32: the test stops the presenter for 125 ms, so that the first creation is over its limit of 100 ms and the second one,
  50 ms later, is not. No program was seen doing this. A second way, one thread whose target changes
  meanwhile, is concluded from the source only, and the number covers it too.
- R33: the leak was bounded by the next creation or the end of a window of the host.
- R35: these passed before and are found now: a mutex release that belongs to nothing, a missing begin of an
  acquire, a swapchain opened twice, a run of `late` in which nothing was late, a missing frame in `allowed` and `denied`,
  a missing or second result that the presenter is gone, two lines in one. test-cycles.py now takes away and repeats each kind of line that
  the judge uses, for all ends. Still accepted, because a real run can look the same: a second request
  for a mutex (it may time out), and in `vanish` the end of the last image. The earlier logs from KDE were not judged again.
- R36: v1 made one case worse than pull request 14 alone. Another one is in the pull request too.

## Tested, nothing found

- R34, more formats: 16 of 16 that can be drawn keep their colors and alpha, among them sRGB, 10 bits and four samples
  ([table](../../../patches/candidates/win32u-gl-resize-keeps-frame/README.md)). Floating point and stereo were not offered.
  **Windows is not measured**, so the patch stays pending.
- A disabled owner, activation and a moved owner, with owners.c. The probes of the AutoCAD patches come with the combined build.

## Consolidation

Codex's remarks are in [the plan](../../compatibility/consolidation.md).

## Neutron: dirty rectangles

[dxgi-dirty-rects](https://github.com/Nico-LaFoucate/neutron-wine/tree/v11.10-273/build/tests/dxgi-dirty-rects), a test of Neutron (LGPL-2.1-or-later),
built unchanged and run on winum-11.23 for Wayland with software rendering. A program draws only a part of a frame and
presents it with Present1. The test expects that DXGI fills in the rest from the frame before.

| | Wine's own Direct3D | DXVK 2.7.1, as the Inventor project installs it |
| --- | --- | --- |
| window, 2 and 3 buffers; bitblt; minimized | 4 of 4 fail | 4 of 4 fail |
| the 7 cases with DirectComposition | skipped, such a swapchain can't be made | the same |

(Corrected after the next review: this said 8 cases.) Windows 10 and 11, measured since then, pass these 4, see
[the results](../windows-measure-2026-12-26/README.md). So this is a measured defect of both. Whether a program we support is affected is
not known. Our Home page problem has another cause, it is drawn with OpenGL. Neutron's fix is in DXVK and not in Wine.
