# Review of step37

[Guide](README.md) · [What was asked](review-request-step37.md) · [Review of step35](review-step35.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step37, 2027-01-02. Its decision: step37 may take the place of step34 as the main reference after L4 and the comparison under X11. Before the manifest is frozen R188 to R190 are to be looked at. **That changed here:** R189 is real and was new since step36, so step38 was to be tested in the programs in its place ([now step39 is](review-step38.md)), and **step34 stays the main reference until then.** Nothing is approved for patches/series.

"Measured" means that the fault was made to happen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R188** | a process that gives an image back itself may leave another of its threads waiting, a hypothesis | **Measured,** [crowd](../wine-repro/win32u-gl-shared-drawable/README.md): three of four threads come back. Only for threads without a context of their own, the way the review found. Threads with one have a swapchain each. **The same test found an older fault:** four such threads stop for ever without any failure made on purpose, in step34 and step35 too | corrected, [win32u-gl-shared-drawable](../../patches/candidates/win32u-gl-shared-drawable/README.md): one thread at a time. R183 stays corrected |
| **R189** | the config is used up in WM_QUERYOPEN, a hypothesis | **Measured,** [cases 15 and 17](../wine-repro/winewayland-config-order/README.md): the window comes back small. **New since step36,** step35 is right. The test found an older fault too: what the compositor did with a window while it was minimized was taken back | corrected, [winewayland-restored-config-v3](../../patches/candidates/winewayland-restored-config-v3/README.md) |
| **R190** | after one failed post a window gets no config any more | **Measured,** [cases 30 and 31](../wine-repro/winewayland-config-order/README.md#a-message-cant-be-posted-r190), in Wine 11.23 too | corrected, [winewayland-config-post-failed](../../patches/candidates/winewayland-config-post-failed/README.md). The newest config is kept |
| **R191** | SetInternalWindowPos() uses the same function | **Source,** agreed: it sets no flags, so a minimized window may forget that it was maximized. What Windows does isn't measured. No program is known that calls it | recorded, for the next measurements on Windows |
| **R192** | KNOWN hides any other wrong size | agreed | corrected: only the exact size and messages that were seen are known, and the height counts |
| **R193** | the results of step36 and step37 are mixed | agreed | corrected, below |

The four cases of SetWindowPlacement() for a window that isn't minimized stay recorded, as the review says. They are looked at again on Wine 12.0.

## Step37 by itself (R193)

| | step36 | step37 |
| --- | --- | --- |
| config-order, the first 25 checks | 0 wrong | 0 wrong |
| the same with a pause of 100 ms, and with another event | 0 wrong | 0 wrong |
| the same, with 20 ms | 1 wrong in one run | not run |
| backfail, x86_64 | right | right |
| the other 24 cases of cycles.c | all end | not run, the code of the swapchain is the same |
| refused commands | 81 of 90 | 90 of 90 |
| all commands for a minimized window | not run | 48 of 48 |
| the states of a window, dialogs, mouse | [the table](review-step35.md#tests-of-step36) | the same numbers |
| The build on GitHub | 53222165899, right | 53227533400, right |
| X11 (L2) | run 53222165859, 118 units: only the two known differences of step35, 14 units fixed | run 53227533359, 118 units: the same two known differences, 15 units fixed |

## The black surface in GNOME

**It is measured without Inventor,** as the review advised: [a transparent window over the whole screen](../wine-repro/winewayland-clear-fullscreen/README.md). In Mutter, Weston and sway there is black in place of what is below, in KWin and labwc not. The clicks get lost there together with the picture, which makes one cause likely, but [it isn't proven](review-step38.md#the-black-surface-in-gnome). With a window that is one pixel smaller the picture is right everywhere.

Nothing is changed for it. That Inventor's menu is such a window is still **[?]**.

## step38

step37 with winewayland-restored-config-v3 in place of v2, and the two new patches: 179 patches, series 5940bf361b15. Run 53231780100, commit 5e135064, built on GitHub. It was to be tested in the programs, but [it has a fault](review-step38.md#the-findings), and step39 takes its place.

## Tests of step38

Here, x86_64, without a graphics card, with the same code in a local build.

| | |
| --- | --- |
| [The order of requests and answers](../wine-repro/winewayland-config-order/README.md) | 0 of 37 checks wrong, without a pause, with 20 ms, 100 ms and an event of something else. One run each, so the 20 ms say nothing about [the gap that stays](../wine-repro/winewayland-config-order/README.md#a-gap-that-stays) |
| A message can't be posted | 0 of 3 wrong |
| [Several threads](../wine-repro/win32u-gl-shared-drawable/README.md) | right, with and without the failure |
| Other programs' windows, cycles.c | backfail with and without the fault, pair, vanish, last, foreign, busy and gone: all end, no handle is left |
| [The states of a window](../wine-repro/winewayland-window-states/README.md) | KWin 5.27, labwc, Weston, KWin with two monitors, i686 in KWin: 0 wrong. sway 11, sway with tiles 7, as before |
| the same with the task bar | KWin and labwc: 9 of 9 steps |
| quick changes, 60 rounds | KWin and Weston 0 wrong. labwc 6, as before |
| user32 win (KWin), msg (Weston), opengl32 opengl (KWin) | 15, 31 and 9 failures, in the same lines as with step37 |
| Dialogs, windows on the screen, edges, releases, splitters, a circle of owners, the limits of the mouse, small windows with a hidden owner | the same numbers as step36 and step37 |
| X11 (L2) | run 53231780148, 118 units: the same two known differences as step35 to step37, 14 units fixed |
| L4 | waits |

## Not done

- L4 with Inventor (DirectX 11 and 12) and AutoCAD, and the maintainer's Plasma.
- R187, and the clean-up of the versions: when the patches are tidied.
- Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors.
- Faults d and e of [the table](window-state-machine.md#what-isnt-right-and-why).
- The whole paired run under Wayland, when the series is closed.
