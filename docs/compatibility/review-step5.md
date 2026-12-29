# Review of step5, answers, and what comes next

[Guide](README.md) · [What was asked](review-request-step5.md) · [One build from both sides](consolidation.md)

The twelfth independent review (Codex, read only, step5 at de64877) has fourteen findings, R79 to R92. It keeps step5 as the reference that works, and doesn't approve it for a release. The answers are of 2026-12-28 and are in builds **step6** and **step7** (R81). Nothing is approved for patches/series.

**Measured** = a test shows it. **Source** = read, not made to happen. **Hypothesis** = neither. **Accepted** = a known difference that stays for now.
"Here" is Weston in Xvfb with Mesa 25.2 in software, without a graphics card. step6 hasn't run in a CAD program yet.

## Answers

| | Finding | Answer | What was done |
| --- | --- | --- | --- |
| R79 | two images on their way at once | **Source: right. Not reached.** With valid calls it needs an old and a new swapchain on two queues, or a second thread after a failed OpenGL swap: with an interval, frame_mutex lets one swap through at a time. Mesa refuses the image of the old swapchain. NVIDIA unknown | they are counted, and with different sizes the whole buffer is shown, which is valid for each: [client-clip-v2](../../patches/candidates/winewayland-client-clip-v2/README.md) |
| R80 | a failed image leaves a wrong viewport | **Measured:** 45000 to 48000 points outside of the parent | the same patch, 0 points |
| R81 | the short ANSI structure sets the padding to 0 | **Measured on Windows and in Wine, 2026-12-28.** ANSI is wrong, and **so are Unicode and old programs in the full size**, which the finding didn't have. Windows takes the short number for border and padding together: 2 from 5/7 gives 1/1. [Table](../wine-repro/windows-measure-metrics-2026-12-28/README.md#what-windows-says-2026-12-28) | [win32u-padded-border-v2](../../patches/candidates/win32u-padded-border-v2/README.md) in step7: all 1344 numbers as on [Windows 11](../wine-repro/windows-measure-short-2026-12-28/README.md). Its test passed on Windows 10 and 11 |
| R82 | a window is moved after an old request | **Measured:** 3 of 3 old requests moved it, and a program that refuses was asked 14 times | [window-on-screen-v2](../../patches/candidates/winewayland-window-on-screen-v2/README.md), 8 of 8 |
| R83 | a large window jumps, monitors in an L | **Source.** It moves once each time the pointer crosses to the other side, not by itself. A corner without a monitor needs no move, as Wine's server lets the pointer in there. Neither was measured | written down as a limit |
| R84 | another way to change the viewport during an image | **Measured:** 3 of 3 changes during an image were wrong until the next one. The test also found that the correction was never sent to the compositor | client-clip-v2, 9 of 9. Only the position may change during an image |
| R85 | the dialog loses its owner when one in between changes | **Not reproduced under the tested conditions:** five new cases, step5 has all of them right, and Windows gives the same order | [dialog-parent-v2](../../patches/candidates/winewayland-dialog-parent-v2/README.md) finds the owner again each time, so that it doesn't depend on luck |
| R86 | pointers to a parent that is destroyed by another thread | **Source: right,** no crash seen. The test that was asked for found **two older defects, measured:** exchanged owners end the program, and windows in several threads lock each other up | dialog-parent-v2, and [window-info](../../patches/candidates/winewayland-window-info/README.md): 8 of 8 runs right, before 0 of 7 |
| R87 | one more button-up message after a drag | **Measured, accepted.** Windows sends none | stays, see [release-after-drag-v2](../../patches/candidates/winewayland-release-after-drag-v2/README.md). A more exact way after the rebase |
| R88 | swap intervals 2 and 3 are treated as 1 | **Verified for Mesa, nothing is lost:** EGL_MAX_SWAP_INTERVAL is 1 on Wayland, for all 50 configurations here, and eglSwapInterval() cuts a larger number to that. **NVIDIA is open** | nothing. To be asked on NVIDIA |
| R89 | tests can pass without a measurement | **Source: right** | [cases.py](../wine-repro/common/README.md): an incomplete run is INVALID. All results for step6 were made with it. child-order and hit-paths still count for themselves |
| R90 | the six new failures of sysparams | below | all six are explained. Windows' own caption sizes remain, with or without the patch |
| R91 | IsCompositionActive() needs its own reason | **Agreed.** The reason is that Windows says TRUE, and nothing else. It didn't help the edges of AutoCAD | [the README](../../patches/candidates/uxtheme-composition-active/README.md) says so, and names the risk. Its own decision before patches/series |
| R92 | documents that are behind | **Agreed for the candidates.** The README of the repository is not wrong: it is the same on main, and what is released there is for the maintainer to say. AGENTS.md: see below | corrected |

What the review didn't have: the correction that wasn't sent (R84), the circle and the lock-up (R86).

### R90, one by one

user32/tests/sysparams.c for subsystem 6.0, Weston 1280x800, pr14-core-9 against step6. 12 lines fail before, 18 after:

| Line | The test wants | step6 | Windows 10 and 11, 1920x1080 | |
| --- | --- | --- | --- | --- |
| 2794 iPaddedBorderWidth | 0 | 4 | 4 | the test is wrong |
| 2844 SM_CXFULLSCREEN | 1288 | 1280, the screen | 1920, the screen | the test is wrong |
| 2927 SM_CXMAXTRACK | 1284 to 1292 | 1300, the screen and 20 | 1940, the screen and 20 | the test is wrong |
| 2930 SM_CYMAXTRACK | 804 to 812 | 820, the screen and 20 | 1100, the screen and 20 | the test is wrong |
| 2860 SM_CYMIN | 34 | 42, the caption 26 and 16 | 39, the caption 23 and 16 | the rule is right, the caption isn't, with or without the patch |
| 2858 SM_CXMIN | 119 | 127 | 136, and 178 after any SET | the two frames in it are right, [measured with six pairs](../wine-repro/windows-measure-metrics-2026-12-28/README.md). The caption button and font aren't, with or without the patch |

For 5.2: one new line, 843, "Cannot reliably restore border width": the test gives up by itself if there is padding. The three lines about a message rectangle that differ there belong to another part of the test, they come and go by themselves, in 3 of 4 runs with step6 as with step7.

user32/tests/win.c still doesn't come to its end in the container, with or without the patch. A prefix with an old 0 for the padding: wine.inf never wrote PaddedBorderWidth, so only a program can have (source).

### Found on the way, and open

- **Not explained, stays here until it is:** one run of child-order in nine had no graphics in its first case with step6. It didn't come again in 143 runs of that case, and never with step5 **[?]**.
- ancestor-clip with another process and Vulkan: 2 of 18, the same since step4.

- New from Windows: a window with a caption and without a sizing frame has the frame of a sizing one if there is a padding, 8 instead of 3, for new programs. Not in step6, a patch of its own later.

### Which programs are tested

The maintainer, 2026-12-28. **Mandatory** = a release waits for its L4. **Experimental** = it is run with winum builds and what it shows is written down, no release waits for it. The rule is in [AGENTS.md](../../AGENTS.md).

| | State | |
| --- | --- | --- |
| Inventor 2027 | **mandatory**, primary | DirectX 11 and 12 |
| AutoCAD 2027 | **mandatory**, primary | |
| SOLIDWORKS 2026 | **experimental**, active | Installation Manager, native .NET Framework, WebView2, start and first graphics diagnostics, in its own repository. It becomes the third primary program when phase E begins |
| Revit 2027 | preliminary tests done, further work deferred | |

## What comes next

Agreed with the review, in this order. No new large feature before A is closed.

| | What | State |
| --- | --- | --- |
| **A** | **Close step5.** Answers, tests, then a last stable build on 11.23. step5 stays as the reference | step7 is step6 with the padding corrected. Its test passed on Windows. Both programs were run with it on 2026-12-28 (below). Left: step8, which is step7 with [winewayland-cursor-clip](../../patches/candidates/winewayland-cursor-clip/README.md), in both programs, and a second reading of step6 to step8 |
| **B** | **NVIDIA and Hyprland**, with krokosik, who has both. Through the maintainer | not asked yet. There: R79 with two queues, R88, the attached size of EGL, dialogs, scales 1.25 and 1.5 |
| **C** | **Clean up.** Which patch replaced which, old READMEs, traces apart, old ways into the archive, X11 apart from Wayland. One patch for each responsibility, below. Branches are deleted only when nothing in them exists nowhere else, by the maintainer | |
| **D** | **Wine 12.0.** Compare with upstream, drop what it has solved, move each part, L0 to L3, L4 in both programs with the same drivers, an independent review, a week of use. Then patches/series and a release | |
| **E** | **SOLIDWORKS 2026** becomes the third primary program: the whole Wayland list, and its own fixes | after D, first unchanged. Experimental tests go on meanwhile |

### step7 in both programs, 2026-12-28

KDE Plasma on Wayland, AMD. No BorderWidth set by hand. The graphics driver of the two Inventor runs wasn't written down **[?]**.

| | Seconds | Exit code | Images of the GL process: created, queued, given back | Unhandled exceptions | What was seen |
| --- | --- | --- | --- | --- | --- |
| Inventor 2027, run 1 | 458 | 0 | 125, 932, 932 | 0 | the menu of the right mouse button holds the mouse, [corrected in step8](../../patches/candidates/winewayland-cursor-clip/README.md). Nothing else reported |
| Inventor 2027, run 2 | 103 | 0 | 103, 699, 698 | 0 | nothing else reported |
| AutoCAD 2027 | 321 | 96, as always, unexplained | 94, 1215, 1214 | 0 | nothing reported |

The menu isn't new in step7: the two parts that cause it are in all builds since pr14-core-7.

step8 in Inventor, 2026-12-28, by a video: the menu was opened in many places. New to see were a white line at the bottom at every click with the right button and three white flashes, [corrected in step9, not confirmed yet](../../patches/candidates/win32u-layered-first-picture/README.md).
The white comes from Wine itself, not from pull request 14. On the way there a third mistake of Wine was found, [an old config acknowledged after a newer one](../../patches/candidates/winewayland-ack-order/README.md).

On 2026-12-29 Inventor hung after the menu had been opened for some time. Two threads waited for each other, because of **our own patches of step8 and step9 together**. Reproduced here and [corrected in step10](../../patches/candidates/winewayland-cursor-lock/README.md).
The stress test of step8 had missed it, there is a test for it now. For the review: every new lock in a flush has to be read against the locks that win32u holds there.

step10 in Inventor 2027, 2026-12-29, DirectX 12: no hang with fast clicking, the lines are gone, a longer session with a part and a static analysis went well. Still open there: a white window that flashes now and then, and the one click that is needed before the panels react in the first document.
A later run found that the edge of the model tree can't be taken with the mouse any more, and in AutoCAD the menus of the status bar open in the middle of the screen. Both are in the [review request for step6 to step10](review-request-step10.md), and are corrected after it.

### One patch for each responsibility

Not by source file, several of them touch the same one. Sorted before the rebase, joined after it, authors kept.

- **winewayland:** geometry of windows · owners · lifetime of the graphics areas · their order · how they are cut · presenting and its locks · mouse and dragging · pace of OpenGL
- **win32u:** sizes of the frame · images of another process · lifetime of swapchains · input and activation

### Pull request 14 by krokosik

At eac7111. The build takes his files from there and checks their SHA-256. He stays the author of each, and is named in each patch that was made from one.

| | In step6 |
| --- | --- |
| winewayland-gl-other-process (B01), -scale-event-deadlock (B06), -keep-compositor-fullscreen (B07), -captioned-not-fullscreen (B08), win32u-ulw-keep-layered-surface (B09), win32u-remote-swapchain-finish (B11), winewayland-initial-toplevel-scale (B13) | **kept** as they are |
| winewayland-hide-obscured-client (B02), -current-client-surface (B03) | **kept, and built on:** client-surface-order adds the order, client-clip uses the visible region that B02 asks for |
| winewayland-unmanaged-owned-popup-v2 (B04) | **kept, and built on:** nearest-visible-owner-v3 |
| winewayland-maximized-work-area (B10) | **kept, and built on:** crop-moves-clients, window-on-screen |
| win32u-swapchain-presenter-thread (B12) | **replaced** by the core, which came from it through A19 |
| winewayland-foreign-cursor (B05) | **left out,** win32u-cursor-foreign-process is released |
| winewayland-unmanaged-owned-popup (B14) | replaced by B04 in the pull request itself |
| the released winewayland-client-subsurface-zorder | taken out of the test builds. If the new order replaces it is decided in C |

### SOLIDWORKS 2026

It is there to ask whether the Wayland parts are general. Seen so far are only **loaded modules**: OpenGL, Direct3D 9 and 11, WPF, GDI+, and Chromium in a process of its own (swCefSubProc.exe). That doesn't say what draws. Known from before: panels that can't be seen and take clicks, and Enhanced Graphics Performance that differs between EGL and GLX.

1. No change of Wine for it before A to D are done. What is tested now, in its own repository, doesn't hold up a release.
2. Then a baseline on that unchanged build: start, panels, PropertyManager, FeatureManager, sketch and selection, turning and zooming, OpenGL with and without Enhanced Graphics Performance, Chromium, order of windows, maximizing and resizing, save and open.
3. Only then corrections, general ones.

Installer, prefix and .NET stay in the SOLIDWORKS repository. **DirectComposition** is a study of its own. That dcomp.dll is loaded in swCefSubProc.exe doesn't show that SOLIDWORKS needs it.

### Not before Wine 12.0

White areas while a window is resized: win32u isn't changed before Windows was measured (larger and smaller, each side, WVR_VALIDRECTS, WVR_REDRAW, SWP_NOCOPYBITS, CS_HREDRAW and CS_VREDRAW, WM_ERASEBKGND, a program that has stopped drawing). Also the first click in the first document, the slow panel of the tree, an exact cut for areas that aren't rectangles, an owner in another process.
