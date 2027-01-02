# Review of step39

[Guide](README.md) · [Review of step38](review-step38.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step39, 2027-01-02. Its decision: step39 may be tested in the programs, step34 stays the main reference, winewayland-config-post-failed-v2 and winewayland-restored-config-v4 are accepted as candidates, win32u-gl-shared-drawable-v2 on conditions. **That changed here:** step39 can stop a program for ever, so step40 is to be tested in its place. **Step34 stays the main reference until then.** Nothing is approved for patches/series.

"Measured" means that the fault was made to happen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R200** | the context of the program isn't current while messages are handled, source | **Measured, and older than our lock: Wine 11.23 does it too.** In each of 111 calls there, and in 120 of 120 in step39, the handler saw our settings, and what it changed was lost | corrected, [win32u-gl-shared-drawable-v3](../../patches/candidates/win32u-gl-shared-drawable-v3/README.md). The program's own framebuffer binding was not tested apart |
| **R201** | size and interval are written outside the lock | **Right, from reading.** It was not made to happen, 0 of more than 1000 frames, also with pauses in the right place. That it lasts for one frame was not proven either | both are written with the lock held now. It isn't held for all of opengl_drawable_flush() |
| **R202** | nobody looks whether our context could be made current | **Measured, and it really fails:** 1981 of 2162 times with four threads that share a picture, EGL_BAD_ACCESS, because another thread has our surface. Without an effect that can be seen, as long as there is a swapchain | corrected, the same patch: 0 failures on the usual way, and one that is made to happen ends without a swapchain too many |
| **R203** | "is being restored" may stay for a new toplevel, a hypothesis | **Not confirmed,** [cases 24 and 25](../wine-repro/winewayland-config-order/README.md) are right in step39 | nothing changed. Case 26 came out of it, see below |
| **R204** | crowd doesn't look at the calls of the handler | agreed | corrected, they are counted apart, and it checks that the second window has got the message |
| **R205** | tell an abrupt end from an orderly one | agreed, and both have a fault of their own | option graceful. The cause is open, see below |

**About winewayland-config-post-failed-v2** the review is right, two sentences were too short: a refused config isn't tried again, but if new ones came faster than they are refused, the loop would go on. And the last one that is refused stays unused until another one comes.

## A program could stop for ever

Found with the tests for R205, and **step39 has it too.** If the other process gives us no swapchain, a frame goes to our own surface of the window. If the window got another size just before its first frame, the second frame that goes this way waits for the compositor for ever, and all other threads that draw in that window wait for it. One thread and one context are enough. It needs two requests that fail, which happens when the other process doesn't answer within 100 ms, so on a busy computer. [How it was found](../wine-repro/win32u-gl-shared-drawable/README.md#the-second-frame-waits-for-ever). Corrected in the same patch. Whether Wine 11.23 does it was not tested **[?]**.

## Open

- **A damaged heap when threads without a context end,** in step39 and in the new code, in about one of 50 runs. It is found by the C library when a thread ends, after all drawing. Who made it isn't known. Mesa alone doesn't show it. [Numbers](../wine-repro/win32u-gl-shared-drawable/README.md#a-damaged-heap-when-the-threads-end). Not with threads that have their own context. Three rounds were spent on it, so it waits.
- **A click that is lost,** case 26: the program hides and shows its window while the user restores it, and then refuses. The next click does nothing, the one after that works. step35 does the same. What Windows does isn't measured **[?]**.

## step40

step39 with version 3 of win32u-gl-shared-drawable: 179 patches, series 59e084299faf. Only dlls/win32u/opengl.c differs. **It is the one to test in the programs.**

## Tests of step40

Here, without a graphics card, with the same code in a local build. x86_64 if nothing else is said.

| | |
| --- | --- |
| [Several threads](../wine-repro/win32u-gl-shared-drawable/README.md), nine kinds, and three of them in i686 | all come back, no swapchain is left, the program's context is as it left it |
| "early" with a build that makes no swapchain, also i686 | right, step39 stops each time |
| bare 4 resize nested graceful, again and again | 154 runs, all threads came back in each. One ended with a damaged heap after that |
| One activation of our context refused | all come back, no swapchain is left. Measured before the last change, which doesn't touch it |
| Pictures of a window of another program, foreign.exe | the same as step39, also from a thread without a context |
| Other programs' windows, cycles.c | pair, last, gone, vanish, foreign, busy, and backfail with and without the fault: all end, no handle is left |
| [The order of requests and answers](../wine-repro/winewayland-config-order/README.md) | 0 of 51 and 0 of 6 wrong. i686 with the code before the last change, the same |
| opengl32 opengl (KWin) | 9 failures, in the same lines as step39 |
| user32 win (KWin), msg (Weston) | win 18 failures, msg 31. In the same lines as step39, run side by side. An earlier run of step39 had 15 in win: three that ask for the position of the mouse, win.c 11516 to 11524, come and go |
| X11 (L2), L4 | wait |

Not run again: the states of a window, the dialogs. Only the OpenGL part of win32u is another one, and step39 was right in them.

## Not done

- L4 with Inventor (DirectX 11 and 12) and AutoCAD, and the maintainer's Plasma. Also open a dialog, close it, open it again, and change the size of the window.
- NVIDIA: whether threads without a context find the framebuffer of another one **[?]**.
- The rest [as before](review-step38.md#not-done).
