# The consolidated build on Wine 11.23

One series for AutoCAD and Inventor, for the review of the whole. Nothing of it is approved for patches/series.

[series](series) is the list: 89 released patches (one of 90 is left out), 11 of pull request 14 by krokosik as he wrote them, and the candidates. The [guide](../../../docs/compatibility/README.md) leads to everything else.

    bash docs/compatibility/consolidated.sh ~/winum-consolidated

writes a winum tree with this series, for the workflow and for Nix. Until step24 the list was a chain of conditions in a workflow, that stays as it is, so the older builds can be made again.

[LIST.tsv](LIST.tsv) has each of the 179 patches with its origin, the author line, the area, the earlier patches it is built on, and its SHA-256, to freeze them for the review of the whole. It is written by [series-list.py](../../../docs/compatibility/series-list.py), and is of step40.

## What has changed since step24

The first commit changes **no code**: two patches went into those that they correct, and the presenter patch names the author of its idea. 160 patches became 158. The 202 files that the patches touch were compared after both series: identical.

| Before | Now |
| --- | --- |
| win32u-layered-source-dc-v2, win32u-layered-empty-part | [win32u-layered-source-dc-v3](../win32u-layered-source-dc-v3/README.md) |
| winewayland-hidden-owner-v2, winewayland-undrawn-below | [winewayland-hidden-owner-v3](../winewayland-hidden-owner-v3/README.md) |
| win32u-presenter-on-pr14 | [win32u-swapchain-presenter-v2](../win32u-swapchain-presenter-v2/README.md) |

Then, one commit for each, after the [review of step24](../../../docs/compatibility/review-request-step24.md):

| Patch | What is different |
| --- | --- |
| [winewayland-lost-release-v5](../winewayland-lost-release-v5/README.md) for v4, **now [v8](../winewayland-lost-release-v8/README.md)** | each press of a button is known by itself, and a refusal of the server doesn't leave it down (R141 to R144). v6: a process that stands still doesn't mix up two presses (R150 to R153). v7 and v8: a mutex that was refused is asked for again (R162, R171) |
| [win32u-foreign-cursor-names-v6](../win32u-foreign-cursor-names-v6/README.md) for v3 | the server counts the names of cursors apart from the images, so they never cost one (R147, R148). step25 and step26 have v4, step27 and step28 v5, the same code with other tests |
| [winewayland-initial-state-v2](../winewayland-initial-state-v2/README.md), new | a window that fills the screen is one from its first picture (R149) |
| [winewayland-maximized-size-limits](../winewayland-maximized-size-limits/README.md), new | a maximized window can be restored by its program in KWin without a panel. A fault of step24, found by the tests for R149 |
| [winewayland-no-walk-limits](../winewayland-no-walk-limits/README.md), new | no limits of 32 and 64 windows (R127) |
| [win32u-layered-copy-memory](../win32u-layered-copy-memory/README.md), new, **now [v2](../win32u-layered-copy-memory-v2/README.md)** for other formats (R156) | a layered window keeps its picture when there are no GDI handles for the copy (R129) |
| [win32u-one-state-update](../win32u-one-state-update/README.md), new, **not in step25, now [v2](../win32u-one-state-update-v2/README.md)** | a thread isn't stopped by our own messages. v2: a refused message doesn't lose the change of another thread (R157) |
| [winewayland-warp-no-pointer](../winewayland-warp-no-pointer/README.md), new, **since step28** | a program that moves the mouse doesn't end if there is none. A fault of Wine, found by L2 |
| [win32u-scaled-surface-target](../win32u-scaled-surface-target/README.md), new, **since step29, now [v2](../win32u-scaled-surface-target-v2/README.md)** | a program doesn't end when the mode of the screen changes while it draws. A fault of Wine, found by L2. v2: also if two threads replace the surface (R158) |
| [comctl32-toolbar-wrap-width](../comctl32-toolbar-wrap-width/README.md), new, **since step30, now [v2](../comctl32-toolbar-wrap-width-v2/README.md)** with a stricter test (R167) | a toolbar begins a new row where Windows does. A fault of Wine, seen since windows have the frame of Windows |
| [win32u-swapchain-import-failed](../win32u-swapchain-import-failed/README.md), new, **since step31, now [v2](../win32u-swapchain-import-failed-v2/README.md)** | a window keeps its last picture if the next one can't be opened (R163). v2: also if that one can't be given back (R170) |
| [win32u-swapchain-lost-image](../win32u-swapchain-lost-image/README.md), new, **since step32** | a program doesn't wait for ever for a picture that got lost (R169) |
| [win32u-layered-flush-order](../win32u-layered-flush-order/README.md), new, **since step32** | a layered window isn't cut off after a change of the mode. Found by the tests for R165 |
| [win32u-one-mode-position](../win32u-one-mode-position/README.md), new, **since step33** | two monitors aren't at the same place. A fault of Wine, found by the test of the window's states |
| [winewayland-quick-state-changes](../winewayland-quick-state-changes/README.md), new, **since step34** | of two quick changes of a window the last one counts. A fault of Wine, and the two below too |
| [winewayland-minimized-stays](../winewayland-minimized-stays/README.md), new, **since step34** | a window that its program minimizes stays minimized |
| [winewayland-fixed-size-maximized](../winewayland-fixed-size-maximized/README.md), new, **since step34** | a window of a fixed size can be maximized in KWin |
| version 2 of these three: [quick-state-changes](../winewayland-quick-state-changes-v2/README.md), [minimized-stays](../winewayland-minimized-stays-v2/README.md), [fixed-size-maximized](../winewayland-fixed-size-maximized-v2/README.md), **since step35** | R175 to R178 |
| [win32u-one-mode-position-v2](../win32u-one-mode-position-v2/README.md), **since step35** | R181 |
| [winewayland-restored-config](../winewayland-restored-config/README.md), new, **since step35, now [v4](../winewayland-restored-config-v4/README.md)**, also if the program shows a dialog then (R185), or before (R189) | a window that is maximized while it is in the task bar comes back large for its program too |
| [win32u-swapchain-destroy-refused](../win32u-swapchain-destroy-refused/README.md), new, **since step35, now [v2](../win32u-swapchain-destroy-refused-v2/README.md)** (R183) | a program doesn't wait for ever for pictures of a swapchain that is gone (R180) |
| [winewayland-state-mark-answer](../winewayland-state-mark-answer/README.md), new, **since step36** | an event of something else isn't taken for the answer of the compositor (R182) |
| [win32u-minimized-commands](../win32u-minimized-commands/README.md), new, **since step35, now [v2](../win32u-minimized-commands-v2/README.md)** (R184) | a command makes of a minimized window what it does on Windows |
| [winewayland-config-post-failed](../winewayland-config-post-failed/README.md), new, **since step38, now [v2](../winewayland-config-post-failed-v2/README.md)** (R194, R196) | a window still takes what the compositor asks for after one message failed (R190). A fault of Wine |
| [win32u-gl-shared-drawable](../win32u-gl-shared-drawable/README.md), new, **since step38, now [v3](../win32u-gl-shared-drawable-v3/README.md)** (R195, R197, R200 to R202) | several threads that show the same OpenGL picture don't stop for ever (R188) |
| [win32u-swapchain-orphans-v6-on-pr14](../win32u-swapchain-orphans-v6-on-pr14/README.md) | the same code, only its header is right now (R168) |

The older versions stay in their directories, because step1 to step24 are made from them. They go to docs/archive/ when the series is in patches/series.
