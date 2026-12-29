# Review of step10, answers, and what comes next

[Guide](README.md) · [What was asked](review-request-step10.md) · [Review of step5](review-step5.md) · [One build from both sides](consolidation.md)

The thirteenth independent review (Codex, read only, e9dad77) has twenty-one findings, R93 to R113. It keeps all eleven patches of step6 to step10, approves win32u-narrow-shape as a candidate for further validation, and approves nothing for patches/series. It recommends step10 as the build to go on with, not yet as the last stable one for Wine 11.23. The answers are of 2026-12-29.

**Measured** = a test shows it. **With help** = a wait or a failure was built into the test build at the place in question, the same in both builds. **Source** = read, not made to happen. **Hypothesis** = neither.
"Here" is KWin 5.27.11 in Xvfb without a graphics card, x86_64. **No CAD program has run with these corrections yet.**

## Builds

| | |
| --- | --- |
| **step11** | step10 and [win32u-narrow-shape](../../patches/candidates/win32u-narrow-shape/README.md), nothing else. As the review asks: one correction alone, for the edge in Inventor |
| **step11-trace** | the same, and it [says why](../../patches/debug/place-and-layer-trace/README.md) a window is placed by the compositor, and what is given to UpdateLayeredWindow(). For measurements only |
| **step12** | step11 and the seven corrections below |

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
| R103 | N1, menus of AutoCAD's status bar | **Measured, the reason is open.** See below | waits for step11-trace |
| R104 | N2, narrow windows | **Measured,** now with 1 to 8 wide, narrow parts and narrow regions | win32u-narrow-shape, in step11 |
| R106, R107 | buffer-edge, ack-order | **Agreed,** both stay and can wait | none |
| R109 | N3, how long the picture of a layered window lives | **Measured** on Windows and here. Not before the stable 11.23, as the review says | none |

### Where we differ from the review

- **R99:** it asks for a third result, "not finished", and no link then. Not needed: every link was made after the function had looked at it, with the same lock held. The links that exist make no circle, so the walk ends by itself.
- **R100:** with a limit of 16 the driver reached it 833 to 1055 times in 12 s, so the finding is right. But a window that eight threads change without rest stands still with the limit too ([numbers](../wine-repro/winewayland-lock-stress/README.md#info-stormc-r100)). A limit that changes nothing measured isn't taken in. That `managed` and the owner are asked for before, outside of the check, is right, and open.
- **R94** was a hypothesis in the review, with the advice to confirm it before a change. It is confirmed.

### R103, what is known

AutoCAD asks for the right places. Its window of 1x1 becomes a window of its own, and the compositor places it. Why the driver takes it for one is known only for our own program: there it is that the window is activated, or is the active one. [popup-place](../wine-repro/winewayland-popup-place/README.md) has the cases with AutoCAD's style now. The flags AutoCAD gives (0x1837) would also fit a window whose caption was taken away afterwards **[?]**. step11-trace writes the reason for the window itself. No correction before that. The review's limits for it are kept: no change of the rule for activated windows, no rule for 1x1 windows, cases d and h apart.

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

**Windows, waiting:** windows-measure-parts (layered-parts, first-show and last-move), for Windows 10 and 11. It has the sequence for the L1 of narrow-shape and the missing cases for R94, R109 and R112E.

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

**Measured, in Wine's server, not in Wayland.** If the mouse moves once more while the program takes the last move out of its queue, the new place is thrown away with the old message. 22 of 30 rounds in a test that aims at it, also for turns of the wheel. Found because single points of layered-size had no mouse message. [server-keep-last-mouse-message](../../patches/candidates/server-keep-last-mouse-message/README.md) corrects it, two lines, 0 of 5000. It is a proposal: not in step12, not measured on Windows, for the next review. No problem of a CAD program is known to come from it.

## L4, R108

What was run, and what wasn't written down:

| | step10 |
| --- | --- |
| Inventor 2027, DirectX 12 | **ran,** 2026-12-29: part, static analysis with 1.3 million elements, clicking the right button fast |
| Inventor 2027, DirectX 11 | **ran,** said by the maintainer without more: the edge of the tree can't be taken there either |
| AutoCAD 2027 | **ran.** Its graphics setup (Wine's Direct3D or DXVK) wasn't written down |
| save, open again, start again | **not written down** for either |
| the numbers of narrow-shape | from a trial DLL, not from a build |
| 1512 images given, 1506 back, run 2 | not explained. Images that are on their way when the program ends would give that **[?]** |

For the last 11.23 build, for each program and each of its graphics setups: start, part or drawing, assembly, save, open again, start again, and the thing that was corrected.

## Order

1. Inventor on step11, DirectX 11 and 12: the whole edge of the tree.
2. AutoCAD on step11-trace: the two menus of the status bar. Inventor on step11-trace: what it gives to layered windows.
3. Windows 10 and 11: windows-measure-parts.
4. N1 corrected, on top of step12.
5. Review of the corrections in step12 and of server-keep-last-mouse-message, then both programs in full, then the reference for 11.23.

After that: N3, the white flash, the first click in Inventor, NVIDIA and Hyprland with krokosik, tidying up, Wine 12.0, SOLIDWORKS.

## Not forgotten, new

- A second Vulkan surface for a window takes the picture away before it has an image. Not measured on Windows.
- A layered window drawn from the DC of a window shows nothing with winewayland.
- OpenGL tells the driver "shown" before eglSwapBuffers() has a result. Read.
- Calls of win32u with the window data locked: a message is posted (wayland_keyboard.c), regions, icons, monitor and DPI. No circle is known, the search through all of them isn't finished.
