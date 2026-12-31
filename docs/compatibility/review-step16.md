# Review of step16, and answers

[Guide](README.md) · [What was asked](review-request-step16.md) · [Review of step15](review-step15.md) · [Results of the maintainer](baseline.md)

The fifteenth independent review (Codex, read only, 82cd3525, 2026-12-31) has eight findings, R124 to R131.

**Its verdict: step16 stays as it is, as the reference for Wine 11.23.** NVIDIA and Hyprland can start, and preparing the consolidation. It isn't a fully validated release, and nothing is approved for patches/series. R115 to R119 are solved for the cases of the last review, R120 is much better with cases left at the edge. Both patches for the pixel formats stay, that answer has changed because of the measurements.

**Measured** = a test shows it. **Source** = read, not made to happen. **Hypothesis** = neither.

## Findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R124** | a layered window with nothing to draw touches the DC of the source window with the surface locked, the circle of R94 again | **Measured, it hangs.** `lock-stress.exe empty` stands still on step16 after 5 to 29 rounds, four runs of four, and hang-report.py shows the circle of the two locks | [win32u-layered-empty-part](../../patches/candidates/win32u-layered-empty-part/README.md), 55102 and 40056 rounds without a hang. In step17, not in step16 |
| **R125** | the search for the window below a menu ends at the first one that covers the point, also if that one can't be a parent | **Measured** for a layered window that was never drawn: the menu isn't shown at all. The two cases are kept apart: a window without a role is passed over, one that is on the way to be a toplevel isn't | [winewayland-undrawn-below](../../patches/candidates/winewayland-undrawn-below/README.md), in step21 |
| **R126** | the window is chosen, the lock is given back, and it may be another kind of window when it is used | **Not found.** With a wait of 20 ms built in between, and a window below that changes all the time, the menu was right in 30 of 30 rounds, and nothing crashed | [below-storm](../wine-repro/winewayland-popup-place/README.md#the-window-below-changes-all-the-time-2026-12-31), no patch |
| **R127** | limits of 32 and 64 in functions that walk along different relations | Source, agreed. With 33 subsurfaces in a row the toplevel isn't found | a table of them, and cases with 31 to 65, at the consolidation |
| **R128** | get_next_owner() ends if the owners stay as they are. If other threads change them all the time, nothing proves it | Agreed. owner-stress and all-stress change owners from several threads and end, but don't aim at this walk. **Measured** with a circle of three that three and eight threads change: it ends. Something else was found: about 20000 changes a second keep PeekMessage() busy with our own messages | [owner-storm](../wine-repro/winewayland-lock-stress/README.md#owner-stormexe-seconds-threads-pause-r128), no patch. The messages stay open |
| **R129** | copy_layered_surface() doesn't look at the results of its GDI calls | Source, agreed. A part of it is Wine's own | with N3, the lifetime of layered windows |
| **R130** | after-storm doesn't prove a fault of the compositor | **Agreed, we said too much.** See below | its own open problem, apart from R100 |
| **R131** | the records of L4 need to be more exact | Agreed, see below | l4.sh is done, the READMEs at the consolidation |

R100 is closed as "not shown to be the cause of anything".

## R130, what the test says and what it doesn't

after-storm makes one more explicit change after its threads have ended. So it shows whether a window recovers, not whether the last request of the threads themselves arrives. That a window is missing in KWin 5.27.11 in about one of twenty cases is measured, for Wine 11.23 too. Two logs had the place, the size and the image. **Not looked at:** whether these belong to the living wl_subsurface and its parent, a later attach(NULL), which commit of the parent applies the place, and the state of the ancestors. Until then the cause is open. Next: KWin 6 and Hyprland.

## R131, what l4.sh writes now

- `runtime`: a number of all files of the build that was started, so a kept build that was changed is noticed. The same for everybody who has the same build.
- The desktop and its version, the card, the driver and its version, and `vkd3d`: whether Direct3D 12 was loaded.
- The counters stay what they are: calls that began. A missing one is no proof of a leak. Separate counters for begun and done need a change of the core, so not in step16.

Old READMEs of the patches that say "L4: not run" are about the patch alone. What was run together is in [the baseline](baseline.md) and in [Wine's own tests](review-step15.md#wines-own-tests).

## Where it stands

| | |
| --- | --- |
| Save, close and open again | **right,** the maintainer, 2026-12-31 |
| Graphics driver of the Nastran run | not written down |
| AutoCAD ends with code 96 in one of two runs | open, before a release |
| user32 input, lines 4612 and 4616 | open, see [the table](review-step15.md#wines-own-tests) |
| 456 of 457 images, 86 of 87 swapchains in one run of Inventor | open, no proof of a leak |

## step17

step16 and win32u-layered-empty-part, nothing else: the source differs in one function of dlls/win32u/window.c. It isn't a new reference. Corrections that are proven after step16 are collected there. **NVIDIA and Hyprland are tested with step16,** so that the results can be compared. No CAD program is known to run into R124.

Besides the test of R124: ulw-failed as step16 but for the corrected result, ulw-threads 9960 calls without a failure, all-stress 20 s without a hang, layered-parts 54 cases, the same line for line as step16, user32 win and msg with as many failures as step16.

## step18, and Windows

step17 and [winewayland-destroyed-cursor](../../patches/candidates/winewayland-destroyed-cursor/README.md), for the mouse that is sometimes not seen in Inventor. [Windows 10 and 11](../wine-repro/windows-measure-small-2026-12-31/README.md#results) were measured on 2026-12-31: a cursor in use that is destroyed stays in use. The same package closes two open points: filter-queue is valid now and right (R114), and the new cases of ulw-failed are as with the correction for R124.

**Inventor with step18, 2026-12-31:** the mouse wasn't seen once, so the cause isn't found yet. The maintainer also reported that the arrow over the Home page is another one than over the program, since the patch for foreign cursors. That is **explained and reproduced**, [win32u-foreign-cursor-names](../../patches/candidates/win32u-foreign-cursor-names/README.md), in step19. [Windows 10 and 11](../wine-repro/windows-measure-cursor-names-2026-12-31/README.md#results) return the names to another process too, measured on the same day. **Inventor with step19: the arrow is the same everywhere.** The mouse wasn't seen again after the first part had loaded, so that is still open. The first record of it wasn't read, because libwayland 1.26 writes the time in another way than cursor-report.py knew. Corrected. It says that the programs themselves ask for no cursor and then set no other one, see [winewayland-cursor-lost](../wine-repro/winewayland-cursor-lost/README.md).

**The cause, 2026-12-31:** a double click closes the dialog while the button is down, and KWin tells nobody of the release. Inventor waited for it for 20 s, held the mouse, and showed no cursor. Reproduced in KWin and Weston, corrected with [winewayland-lost-release](../../patches/candidates/winewayland-lost-release/README.md) in step20. **Inventor with step20: the mouse is always seen, everything right** (the maintainer, DirectX 12, two runs). winewayland-destroyed-cursor corrects something else that was measured, but not this.

## step21

step20 and [winewayland-undrawn-below](../../patches/candidates/winewayland-undrawn-below/README.md). The names of a foreign cursor are in [version 2](../../patches/candidates/win32u-foreign-cursor-names-v2/README.md), the same code with a test in user32, which has to be run on Windows. The next review is about [step17 to step21](review-request-step21.md).

## Order

1. NVIDIA and Hyprland with step16, [the guide](testing-nvidia-hyprland.md). If card and compositor are both different, a difference can't be put down to one of them: one run with only one of the two different is worth a lot, AMD with Hyprland or NVIDIA with KDE.
2. ~~R125, R126 and R128 as tests~~, done, see above. R127 and R129 at the consolidation.
3. ~~Windows~~, done, see above. The user32 test for the names of a cursor is still to be run there.
4. Consolidation on 11.23, Wine 12.0, SOLIDWORKS.
