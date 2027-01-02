# Review of step38

[Guide](README.md) · [Review of step37](review-step37.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step38, 2027-01-02. Its decision: step38 may be tested in the programs, and take the place of step34 as the main reference after that and after R194 is looked at. **That changed here:** R194 is real and new in step38, so step39 is to be tested in its place, and **step34 stays the main reference until then.** Nothing is approved for patches/series.

"Measured" means that the fault was made to happen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R194** | the mark for a posted message stays when the window is hidden, source | **Measured,** [case 21](../wine-repro/winewayland-config-order/README.md): after that the window takes no size from the compositor any more, for ever. **New in step38,** step35 and step37 are right | corrected, [winewayland-config-post-failed-v2](../../patches/candidates/winewayland-config-post-failed-v2/README.md). A number for each role wasn't needed: an old message that is still in the queue may be used for the new window, case 22 |
| **R195** | the size of the drawable is written without the new lock, source | **Measured,** [crowd with "resize"](../wine-repro/win32u-gl-shared-drawable/README.md): in step38 389 of 1825 frames were scaled from buffers of the old size. After the last change of the size the frames were right, and nothing was read beyond the buffers | the frames are right now, [win32u-gl-shared-drawable-v2](../../patches/candidates/win32u-gl-shared-drawable-v2/README.md). The size and the interval are still written without the lock. This page said that it lasts for one frame, [that isn't proven](review-step39.md#the-findings) (R201) |
| **R196** | a config that comes while posting fails has no message, source | **Measured,** [case 32](../wine-repro/winewayland-config-order/README.md#a-message-cant-be-posted-r190) | corrected, the same patch as R194. Each refused one is tried once. If new ones came faster than they are refused, the loop would go on |
| **R197** | the same thread may present again while it waits for a swapchain, a hypothesis | **Measured, and older than the lock: Wine 11.23 does it too.** 127 of 259 swapchains were never destroyed there, 138 of 285 in step38. One thread with one context is enough | corrected, the same patch as R195. |
| **R198** | crowd says PASSED if the calls fail | agreed | corrected: threads, calls and pictures are counted apart, and the pictures are NOT_MEASURED |
| **R199** | case 31 doesn't ask whether a message was refused. The number of the message in refuse-post.c is wrong | agreed | corrected, both |

## Found on the way

- **The lock of step38 can stop a program for ever.** The program's own handler runs while the thread waits for the other process, and the lock was held there. If that handler sends a message to another thread that waits for the lock, both wait. Measured, [crowd with "cross"](../wine-repro/win32u-gl-shared-drawable/README.md). Only for threads that share a drawable. Now the lock isn't held there.
- **A hidden and minimized window,** case 23: what the compositor did with it was taken back, because the driver remembered the state of the window from before it was hidden. Corrected, one line, [winewayland-restored-config-v4](../../patches/candidates/winewayland-restored-config-v4/README.md).
- **Where the shared drawable comes from:** Wine 11.23 refuses SwapBuffers() without a context in a window of another process, and Windows allows it. It works since our win32u-gl-foreign-window. So R188 and the hang that was called older are faults of this series, not of Wine.

## The black surface in GNOME

The review is right that "one cause" was too much. Where there is black the click is lost too, each time. But sway loses a click also where the green can be seen. It is likely **[?]**, and [the page says so now](../wine-repro/winewayland-clear-fullscreen/README.md#what-it-shows). Nothing is changed for it. The test is ready for Hyprland.

## step39

step38 with version 2 of winewayland-config-post-failed and of win32u-gl-shared-drawable, and version 4 of winewayland-restored-config: 179 patches, series 8d58a85b0ceb. Not for the programs any more: [it can stop for ever](review-step39.md#a-program-could-stop-for-ever), step40 is corrected.

## Tests of step39

Here, x86_64, without a graphics card, with the same code in a local build.

| | |
| --- | --- |
| [The order of requests and answers](../wine-repro/winewayland-config-order/README.md) | 0 of 45 checks wrong, without a pause, with 100 ms and with an event of something else. With 20 ms only the last 20 checks, 0 wrong |
| A message can't be posted | 0 of 6 wrong |
| [Several threads](../wine-repro/win32u-gl-shared-drawable/README.md) | all come back, also with a window that changes its size, with calls inside of calls and with messages between the threads. No swapchain is left |
| The same, no image can be imported | four of four come back, with and without own contexts |
| Other programs' windows, cycles.c | backfail with and without the fault, pair, last, gone, vanish, foreign and busy: all end, no handle is left |
| [The states of a window](../wine-repro/winewayland-window-states/README.md) | KWin 5.27, labwc, Weston, KWin with two monitors, i686 in KWin: 0 wrong. sway 11, sway with tiles 7, as before |
| the same with the task bar | KWin and labwc: 9 of 9 steps |
| quick changes, 60 rounds | KWin and Weston 0 wrong. labwc 6, as before |
| user32 win (KWin), msg (Weston), opengl32 opengl (KWin) | 15, 31 and 9 failures, in the same lines as with step38 |
| Dialogs, windows on the screen, edges, releases, splitters, a circle of owners, the limits of the mouse, small windows with a hidden owner | the same numbers as step38 |
| X11 (L2), paired with Wine 11.23 on GitHub, 2027-01-02 | the same two differences as step37 and step38 |
| L4 | not run, step40 takes its place |

crowd and config-order in i686: [with step40](review-step39.md#tests-of-step40).

## Not done

- L4 with Inventor (DirectX 11 and 12) and AutoCAD, and the maintainer's Plasma.
- What the picture of a thread without a context looks like while others draw, and which picture Windows shows last when a call comes inside another one **[?]**.
- A damaged heap, once, in a build that only measures, [not explained](../wine-repro/win32u-gl-shared-drawable/README.md#results-with-a-window-that-changes-its-size-2027-01-02).
- R187 and R191, the clean-up of the versions, Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors, faults d and e, the whole paired run under Wayland: [as before](review-step37.md#not-done).
