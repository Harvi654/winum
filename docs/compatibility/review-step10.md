# Review of step10, answers, and what comes next

[Guide](README.md) · [What was asked](review-request-step10.md) · [Review of step5](review-step5.md) · [One build from both sides](consolidation.md)

The thirteenth independent review (Codex, read only, e9dad77) has twenty-one findings, R93 to R113. It keeps all eleven patches of step6 to step10, approves win32u-narrow-shape as a candidate for further validation, and approves nothing for patches/series. It recommends step10 as the build to go on with, not yet as the last stable one for Wine 11.23. The answers are of 2026-12-29.

**Measured** = a test shows it. **With help** = a wait or a failure was built into the test build at the place in question, the same in both builds. **Source** = read, not made to happen. **Hypothesis** = neither.
"Here" is KWin 5.27.11 in Xvfb without a graphics card, x86_64. step11 and step14 have run in Inventor and AutoCAD, step12 and step13 not by themselves.

## Builds

| | |
| --- | --- |
| **step11** | step10 and [win32u-narrow-shape](../../patches/candidates/win32u-narrow-shape/README.md), nothing else. As the review asks: one correction alone, for the edge in Inventor |
| **step11-trace** | the same, and it [says why](../../patches/debug/place-and-layer-trace/README.md) a window is placed by the compositor, and what is given to UpdateLayeredWindow(). For measurements only |
| **step12** | step11 and the seven corrections below |
| **step13** | step12, with [winewayland-hidden-owner](../../patches/candidates/winewayland-hidden-owner/README.md) for the menus of AutoCAD and [server-keep-last-mouse-message](../../patches/candidates/server-keep-last-mouse-message/README.md) |
| **step14** | step13 and [winewayland-drag-outside](../../patches/candidates/winewayland-drag-outside/README.md) |

## Findings in the patches

| | Finding | Answer | Correction, in step12 |
| --- | --- | --- | --- |
| R93 | text input and window data are locked in two orders | **Measured:** step10 hangs in each run, without help | [winewayland-ime-lock-order](../../patches/candidates/winewayland-ime-lock-order/README.md) |
| R94 | UpdateLayeredWindow() from the DC of a window | **Measured:** step10 hangs after 5 rounds, without help. So the whole way can be reached | [win32u-layered-source-dc](../../patches/candidates/win32u-layered-source-dc/README.md) |
| R95 | relative motion for a window without a surface | **Measured with help:** the program ends | [winewayland-relative-motion-surface](../../patches/candidates/winewayland-relative-motion-surface/README.md) |
| R96 | an older cursor replaces a newer one | **Measured with help,** 28 of 70. Without help 0 of 18 | [winewayland-cursor-request-order](../../patches/candidates/winewayland-cursor-request-order/README.md) |
| R97 | a failed image hides the last one | **Measured with help** | [win32u-failed-present](../../patches/candidates/win32u-failed-present/README.md) |
| R98 | two images on their way with the same size, the window changed in between | **Hypothesis,** not measured. The driver can't know which of the two images the compositor gets last | none |
| R99 | the search for a circle of owners ends after 64 | **Measured:** 63 windows are right, 64 end the program | [winewayland-long-owner-chain](../../patches/candidates/winewayland-long-owner-chain/README.md) |
| R100 | get_window_info() asks again without an end | **Measured, and a limit doesn't help.** See below | none |
| R101 | one of two held buttons is released | **Measured:** the window is moved with a button held | [winewayland-held-buttons](../../patches/candidates/winewayland-held-buttons/README.md) |
| R102 | a picture is sent between the drawing and the new attributes | **Source.** Could only be seen for one picture | in win32u-layered-source-dc, as both are the same lock |
| R103 | N1, menus of AutoCAD's status bar | **Measured, the reason is known** since the evening of 2026-12-29. See below | [winewayland-hidden-owner](../../patches/candidates/winewayland-hidden-owner/README.md), in step13 |
| R104 | N2, narrow windows | **Measured,** now with 1 to 8 wide, narrow parts and narrow regions | win32u-narrow-shape, in step11 |
| R106, R107 | buffer-edge, ack-order | **Agreed,** both stay and can wait | none |
| R109 | N3, how long the picture of a layered window lives | **Measured** on Windows and here. Not before the stable 11.23, as the review says | none |

### Where we differ from the review

- **R99:** it asks for a third result, "not finished", and no link then. Not needed: every link was made after the function had looked at it, with the same lock held. The links that exist make no circle, so the walk ends by itself.
- **R100:** with a limit of 16 the driver reached it 833 to 1055 times in 12 s, so the finding is right. But a window that eight threads change without rest stands still with the limit too ([numbers](../wine-repro/winewayland-lock-stress/README.md#info-stormc-r100)). A limit that changes nothing measured isn't taken in. That `managed` and the owner are asked for before, outside of the check, is right, and open.
- **R94** was a hypothesis in the review, with the advice to confirm it before a change. It is confirmed.

### R103, what is known

AutoCAD asks for the right places. step11-trace says why its window of 1x1 becomes a window of its own: it is the active one, and it has an owner, but one that is **never shown**. WPF does that for each window without a taskbar button, and our own WPF program is wrong in the same way, with the same style and flags. So neither the size nor the activation alone is the reason, and AutoCAD does nothing special.

The correction keeps the limits of the review: no change for activated windows without an owner, no rule for 1x1, the real owner stays. It also ends case d for windows with a hidden owner, as that has the same reason. Case h is apart and open.

## Findings in the measurements

| | Finding | What was done |
| --- | --- | --- |
| R105 | splitter.py looks only at the end | it judges the messages too, and is INVALID if a way is missing. **A seventh way does what Inventor does: wrong on step10, right with narrow-shape** |
| R108 | records of L4 aren't complete | below |
| R110 | layer-report can't know whether a size was given | step11-trace writes it, with flags, source, dirty part and result. Without the trace the report says "unknown" |
| R111 | place-report gives a style to the wrong window | the trace has the handle now. Lines are put together by process and thread, and a child that moves is followed |
| R112 | layered-size counts and compares wrongly | A to D corrected. E: [layered-parts](../wine-repro/winewayland-layered-parts/README.md) has the alpha of the picture and of the window together |
| R113 | wpf-edge can read an old result | a new directory for each run, INVALID if something is missing |

The white flash: [first-show](../wine-repro/win32u-first-show/README.md) measures what Windows shows before a window has painted. Whether that is Inventor's flash isn't known.

**Windows 11, 2026-12-29:** [layered-parts](../wine-repro/winewayland-layered-parts/README.md#windows-11-2026-12-29) has all narrow cases as Wine with narrow-shape. [first-show](../wine-repro/win32u-first-show/README.md#windows-11-2026-12-29): no popup is white before it has painted. [last-move](../wine-repro/server-last-mousemove/README.md#windows-11-2026-12-29): the last move always comes. **Windows 10 didn't finish, twice.** It gets a shorter one, run-quick.bat.

## Nothing else broke

The driver and win32u of step12, built here from the patches as the build does it:

| | |
| --- | --- |
| dialog-owner | 13 of 13, x86_64 and i686 |
| on-screen | 9 of 9, x86_64 and i686 |
| edge-drag, drag-release | 8 of 8 (two ways), 4 of 4 |
| cursor-clip | 24 of 24, x86_64 and i686 |
| owner-circle, owner-stress | 5 of 5 (i686), no error of the protocol with 1 and 4 threads |
| present-race | 9 of 9, x86_64 and i686, the same win32u and a driver that also had a limit for R100 |
| lock-stress | no hang, no call failed |
| menu-stress | 195 and 177 rounds in 20 s, no hang |
| shapes of the cursor | labwc and KWin set them, no error |
| popup-place, a to i | the same cases right and wrong as step10 |
| splitter, layered-parts | 7 of 7, and the same as with the corrections before they were split. Case 12 of layered-parts lost one mouse message there, see below |

The tests of Wine (L2 as AGENTS.md has it) weren't run.

## A new finding: the last move of the mouse gets lost

**Measured, in Wine's server, not in Wayland.** If the mouse moves once more while the program takes the last move out of its queue, the new place is thrown away with the old message. 22 of 30 rounds in a test that aims at it, also for turns of the wheel. Found because single points of layered-size had no mouse message. [server-keep-last-mouse-message](../../patches/candidates/server-keep-last-mouse-message/README.md) corrects it, two lines, 0 of 5000. It is in step13, for the next review. On Windows 11 the last move always came. No problem of a CAD program is known to come from it.

## The edge of the tree follows slowly

Reported before and again for step11, both DirectX versions. In the trace the steps are often 100 to 120 ms apart, with others of 10 to 30 ms in between. A video of step5 had about 10 places a second, too. [drag-report.py](../wine-repro/winewayland-inventor/drag-report.py) read that trace, 2026-12-30: each of the 26 long steps has one silence of 51 to 53 ms on the main thread, while it has the DC of a window. The short steps have none. A run with timeline-report.py says that it is computing, not waiting. Whose isn't known **[?]**.

**But that isn't why the edge stays behind.** A video of 2026-12-30 shows that it stops as soon as the mouse does, over 1000 points away, and that all steps of one drag are the same and at most 4 points. The driver kept the pointer inside of the window where the button was pressed, and the edge is 5 wide. Corrected in [winewayland-drag-outside](../../patches/candidates/winewayland-drag-outside/README.md), in step14. Our splitter.exe has 43 to 50 steps a second in the container, so a layered narrow window alone isn't slow.

R110: Inventor gives the size, 5x3 and then 5x872, with each picture. So N3, a picture without a size, has nothing to do with this edge.

## step14 in the programs, 2026-12-30

KDE, AMD, WebView2 with OpenGL.

| | Inventor 2027, DirectX 12 | AutoCAD 2027 |
| --- | --- | --- |
| Time | 363 s | 244 s |
| Images of other processes | 776, all given back | 677, all given back |
| Warnings of the core | 0 | 0 |
| Exit code | 0 | **96** **[?]** |
| The maintainer | the panel can be made larger as it should, nothing new found | the windows appear where they belong, and the command line can be made larger better than before. All fine |

- Saving, opening again and restarting were asked for and aren't named in the answer. So this isn't the full L4.
- **AutoCAD's exit code 96** was there on step7 too, and 0 on step10 and step11-trace. Nothing was seen of it. The reason isn't known.

### With Nastran

2026-12-30, step14, KDE, AMD, 408 s, exit code 0, 212 images of other processes and all given back, 0 warnings of the core. DirectX 12. The maintainer: all right, and the fields above the scale of the results are drawn. **With X11 they were black.** So meshing, solving and the result view work on Wayland. Whether the solver's numbers are those of Windows wasn't looked at, that comes later.

- **Seen in the screenshot, not reported [?]:** in Nastran's tree, below Results, lines lie on top of each other: "Parameters" and "Coordinate Systems" between "von Mises" and "Deformed", and a rest of a word, "nt". As if the tree had grown and wasn't drawn again as a whole. Not known: whether it goes away with a movement of the mouse, whether X11 or Windows have it too.
- **All L4 runs before this one had no Nastran**, although it was in their prefix: its add-in names its file without a full path, as Wine at the time of that installation couldn't run the script that writes it. [find-nastran.py](../wine-repro/winewayland-inventor/find-nastran.py) tells such prefixes apart.

### With the Vault client and GPU ray tracing

2026-12-30, step14, KDE, AMD, DirectX 12, 614 s, exit code 0, 423 images of other processes and all given back, 0 warnings of the core.

- **Vault: works.** It starts and signs in to a Vault server in a Windows VM. The maintainer: works well.
- **GPU ray tracing: gray in the options**, with X11 the same prefix has it. A fault with this effect was found here without Inventor, [opengl32-window-format-10-bit](../../patches/candidates/opengl32-window-format-10-bit/README.md). Corrected in step15.

**step15, the same day,** a new copy of that prefix, DirectX 12, two runs of 297 and 121 s: exit code 0, 334 and 480 images of other processes and all given back, 0 warnings of the core. The option is on, a part is ray traced to the end, the panel says GPU.

**Open: with ray tracing on, working with the window is worse** than without it, said by the maintainer without details. Without ray tracing nothing is wrong. It doesn't have to be solved now. With X11 there was a shift of parts of the window too when restoring with ray tracing on, see the [list of steps](../wine-repro/winewayland-inventor/README.md). Whether it is the same isn't known **[?]**.

## L4, R108

What was run, and what wasn't written down:

| | step10 |
| --- | --- |
| Inventor 2027, DirectX 12 | **ran,** 2026-12-29: part, static analysis with 1.3 million elements, clicking the right button fast |
| Inventor 2027, DirectX 11 | **ran,** said by the maintainer without more: the edge of the tree can't be taken there either |
| AutoCAD 2027 | **ran.** Its graphics setup (Wine's Direct3D or DXVK) wasn't written down |
| save, open again, start again | **not written down** for either |
| the numbers of narrow-shape | from a trial DLL. **step11, 2026-12-29:** Inventor 2027 with DirectX 12 (331 s, 855 images given and 855 back) and 11 (154 s, 521 and 521), in the order that was asked for. The maintainer: the edge works in both, all the rest is fine. Saving and opening again was asked for, and not named in the answer. AutoCAD on step11-trace, 45 s, 366 and 366 |
| 1512 images given, 1506 back, run 2 | not explained. Images that are on their way when the program ends would give that **[?]** |

For the last 11.23 build, for each program and each of its graphics setups: start, part or drawing, assembly, save, open again, start again, and the thing that was corrected.

## Order

1. **Done:** Inventor on step11, DirectX 11 and 12. The edge can be taken along its whole length. It still follows slowly, see below.
2. **Done:** the traces of AutoCAD and Inventor on step11-trace, and Windows 11.
3. Windows 10, run-quick.bat.
4. **Done, a first run:** both programs on step14, 2026-12-30. See below. **Inventor with Nastran too,** the same day. **The Vault client works.** GPU ray tracing was gray on step14 and **works on step15,** see above.
5. [Review of the corrections in step11 to step15](review-request-step15.md), then both programs in full, then the reference for 11.23.

After that: N3, the white flash, the first click in Inventor, NVIDIA and Hyprland with krokosik, tidying up, Wine 12.0, SOLIDWORKS.

## Not forgotten, new

- A second Vulkan surface for a window takes the picture away before it has an image. Not measured on Windows.
- A layered window drawn from the DC of a window shows nothing with winewayland.
- OpenGL tells the driver "shown" before eglSwapBuffers() has a result. Read.
- Calls of win32u with the window data locked: a message is posted (wayland_keyboard.c), regions, icons, monitor and DPI. No circle is known, the search through all of them isn't finished.
- Inventor: moving, restoring and maximizing the window while ray tracing is on. See "With the Vault client and GPU ray tracing".
- SOLIDWORKS on a trial that is built on step14, said by the maintainer on 2026-12-30: the window is always as large as the screen, covers the panel, and can't be restored or resized. Its main window was 1920x1080 at 0,0 on a screen of that size. What the program asks for isn't measured. Not urgent, for the SOLIDWORKS phase.
