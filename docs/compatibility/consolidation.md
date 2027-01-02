# One Wayland build from both sides

[Guide](README.md) · [Who owns which picture](surface-ownership.md) · [Baseline](baseline.md) · [Inventory with links to every patch](inventory.md) · [Neutron, Proton, Staging, Wine 12](external-comparison.md)

State on 2026-12-27. A = our AutoCAD work (Codex, up to 8190ece), B = krokosik's
[pull request 14](https://github.com/Harvi654/winum/pull/14) at eac7111, C = the remote GL core and later candidates.
This is the list that nothing may drop out of. "Proposed" is a proposal until measured. Nothing here is approved for
patches/series.

Codex agreed with this plan on 2026-12-26 ([sixth review](../wine-repro/win32u-keyed-mutex-owner-exit/review-v7.md)), with remarks that are
worked in below, also those of the [seventh](../wine-repro/win32u-keyed-mutex-owner-exit/review-v8.md). The
[eighth](../wine-repro/win32u-keyed-mutex-owner-exit/review-v9.md) approved this plan for experiments. It approved the direction for
experiments on 11.23, not all patches in full. That is still needed before any approval.

**The maintainer gave the go-ahead on 2026-12-27**, after the [eleventh](../wine-repro/win32u-keyed-mutex-owner-exit/review-v12.md). The base is pr14-core-7. References that nobody changes: 9b6b87c for AutoCAD (A01 to A20), 8190ece for AutoCAD with
A21 and A22, pr14-core-7 for Inventor. **One combined build on 11.23 that keeps the best of both** is the goal; then review, then Wine 12.0.

## What the test builds are

| Build | A | B | C | Meant for |
| --- | --- | --- | --- | --- |
| 9b6b87c (fallback) | A01–A20 | only as A17, A18, A19 | none | reference for AutoCAD |
| pr14 | A17, A18 (the same files) | B01–B04, B06–B13 | RGB10 | reference for Inventor |
| core (k1-host-exit-v8) | A01, A09, A17, A19 | B01 (is A17) | core | tests of the core only |
| pr14-core, -2 to -7 | A17, A18, and A19 inside of the core | B01–B04, B06–B11, B13 | core, RGB10; -2: four fixes; -3: two of them newer; -4: resize v2 and rare failures; -5: windows of another process, own images; -6: leaks and a hang after failures; -7: the mouse goes through invisible parts of a window | which presenter is better, in Inventor. **pr14-core-7 is the reference for Inventor** (2026-12-27: the rectangle and Finish Sketch are right; with -6 already: the Home page is right, DirectX 11 and 12) |

| pr14-core-8 | as -7 | as -7 | -7 with newer versions of two patches, after the eleventh review | base for the next steps |
| step1 | and A04, A15, A16, A20, A21, A22 | as -7 | as -8 | first step with AutoCAD, run 52143726632 |
| step1-a16 | the same without A15 | as -7 | as -8 | whether A15 is needed |
| pr14-core-9 | as -7, and the order of v3 and A01 | as -7 | as -8, and a wait that ended never | **new base.** -7 and -8 can hang, see step 3 |
| step3 | as step1 and pr14-core-9 | as -7 | as pr14-core-9 | the first build that is meant for both programs. **AutoCAD and Inventor are fine with it** (2026-12-27), but for the strip and the edges |
| step3-bar | as step3 | as -7 | and explorer-taskbar-not-hidden | the white strip at the bottom of AutoCAD |
| step3-frame | as step3 | as -7 | and uxtheme-composition-active too | and its edges |
| step3-fit | as step3 | as -7 | as step3-frame, and winewayland-crop-moves-clients | the graphics beside their place after maximizing |
| step3-edge | as step3 | as -7 | as step3-fit, and win32u-padded-border | the edges of AutoCAD, 2026-12-28: five of eight work |
| step4 | as step3 | as -7 | as step3-edge, and winewayland-window-on-screen and winewayland-client-clip | the other three edges, and the graphics that stand out of the window: both right in AutoCAD, 2026-12-28 |
| step5 | as step3 | as -7 | as step4, and winewayland-release-after-drag and winewayland-dialog-parent | the button after dragging, and the dialogs that go behind: both right, 2026-12-28 |
| step6 | as step3 | as -7 | as step5, with -v2 of window-on-screen, client-clip, release-after-drag and dialog-parent, and winewayland-window-info | the [answers to the review of step5](review-step5.md). Not run in a CAD program yet |
| step7 | as step3 | as -7 | as step6, with win32u-padded-border-v2 | the last answer to the review, [R81](review-step5.md). Run in both programs on 2026-12-28, no new problem but the menu of the right mouse button in Inventor |
| step8 | as step3 | as -7 | as step7, with winewayland-cursor-clip | the mouse in the [menu of the right button](../../patches/candidates/winewayland-cursor-clip/README.md) of Inventor. To be run in both programs |
| step9 | as step3 | as -7 | as step8, with win32u-layered-first-picture, winewayland-buffer-edge and winewayland-ack-order | the [flash and the lines](../../patches/candidates/win32u-layered-first-picture/README.md) at the menu of the right button. **Can hang with that menu**, use step10 |
| step10 | as step3 | as -7 | as step9, with win32u-layered-first-picture-v2 and winewayland-cursor-lock | the [hang](../../patches/candidates/winewayland-cursor-lock/README.md) of Inventor with the menu of the right button, 2026-12-29. Inventor, DirectX 12, 2026-12-29: no hang, no lines, a white flash now and then, and the edge of the model tree can't be taken any more ([before only in its upper 128 points](../wine-repro/winewayland-layered-size/README.md)). AutoCAD, 2026-12-29: menus of the status bar open in the middle of the screen, because the compositor places a [window of 1x1](../wine-repro/winewayland-popup-place/README.md) below them. [Review request](review-request-step10.md) |
| step11 | as step3 | as -7 | as step10, with win32u-narrow-shape | the edge of the [model tree](../../patches/candidates/win32u-narrow-shape/README.md) in Inventor. **Right in Inventor, DirectX 11 and 12, 2026-12-29.** step11-trace is the same with more in the log |
| step12 | as step3 | as -7 | as step11, with seven corrections | [the review of step10](review-step10.md). Not run by itself, it is in step14 |
| step13 | as step3 | as -7 | as step12, with winewayland-hidden-owner and server-keep-last-mouse-message | the [menus of AutoCAD's status bar](../../patches/candidates/winewayland-hidden-owner/README.md), and the last move of the mouse. Not run by itself, it is in step14 |
| step14 | as step3 | as -7 | as step13, with winewayland-drag-outside | the [edge of Inventor's model tree](../../patches/candidates/winewayland-drag-outside/README.md) stays with the mouse, and every other drag that leaves its window. **Right in Inventor, DirectX 12, and in AutoCAD, 2026-12-30** |
| step15 | as step3 | as -7 | as step14, with opengl32-window-format-10-bit and win32u-deep-formats-last | [GPU ray tracing in Inventor](../../patches/candidates/opengl32-window-format-10-bit/README.md), gray on step14. **It works on step15,** 2026-12-30, DirectX 12 |
| step16 | as step3 | as -7 | as step15, with version 2 of six patches and four new ones, without server-keep-last-mouse-message | [the review of step15](review-step15.md), and a hang that Wine's own test found |
| step17 | as step3 | as -7 | as step16, with win32u-layered-empty-part | a hang that [the review of step16](review-step16.md) found. **step16 stays the reference** |
| step18 | as step3 | as -7 | as step17, with winewayland-destroyed-cursor | the [invisible mouse](../../patches/candidates/winewayland-destroyed-cursor/README.md) in Inventor after the first document has loaded. It wasn't the cause, see step20 |
| step19 | as step3 | as -7 | as step18, with win32u-foreign-cursor-names | the [white and the black arrow](../../patches/candidates/win32u-foreign-cursor-names/README.md) in Inventor. **The same everywhere,** 2026-12-31 |
| step20 | as step3 | as -7 | as step19, with winewayland-lost-release | the invisible mouse in Inventor: a button that is [never released](../../patches/candidates/winewayland-lost-release/README.md) after a double click has closed a dialog. **Always seen, in Inventor with DirectX 12,** 2026-12-31. AutoCAD as before |
| step21 | as step3 | as -7 | as step20, with winewayland-undrawn-below, and win32u-foreign-cursor-names-v2 for its first version | a menu over a [window that was never drawn](../../patches/candidates/winewayland-undrawn-below/README.md), R125. The other one has the same code and a test |
| step22 | as step3 | as -7 | as step21, with winewayland-lost-release-v2 and win32u-foreign-cursor-names-v3 | not for use, see step23 |
| step23 | as step3 | as -7 | as step22, with winewayland-lost-release-v3 | not for use, see step24 |
| step24 | as step3 | as -7 | as step22, with winewayland-lost-release-v4 | [the review of step21](review-step21.md): a drag that step20 ended in KWin, a button that was released twice or stayed down, and the image of a large cursor. **All right in Inventor with DirectX 12 and in AutoCAD,** 2026-12-31. The next build gets [winewayland-initial-state](../../patches/candidates/winewayland-initial-state/README.md) too: the menu that flies in |
| step25 | as step3 | as -7 | [the consolidated series](../../patches/candidates/consolidated/README.md), 162 patches | [the review of step24](review-step24.md), R127 and R129. Not tested in a program yet |
| step26 | as step3 | as -7 | step25 with win32u-one-state-update, 163 patches | [the flood of our own messages](../../patches/candidates/win32u-one-state-update/README.md). **All right in Inventor and in AutoCAD,** 2027-01-01, [details](review-step24.md) |
| step27 | as step3 | as -7 | step26 with winewayland-lost-release-v6, win32u-layered-copy-memory-v2 and win32u-one-state-update-v2, 163 patches | [the review of step26](review-step26.md), R150 to R153, R156, R157. Not tested in a program yet |
| step28 | as step3 | as -7 | step27 with winewayland-warp-no-pointer, 164 patches | a fault of Wine that [the paired tests](review-step26.md#l2-the-tests-of-wine) found. **All right in Inventor and in AutoCAD,** 2027-01-01, [details](review-step26.md#l4-of-step28) |
| step29 | as step3 | as -7 | step28 with win32u-scaled-surface-target, 165 patches | another fault of Wine that [the paired tests](review-step26.md#l2-the-tests-of-wine) found. Not tested in a program, step30 has it |
| step30 | as step3 | as -7 | step29 with comctl32-toolbar-wrap-width, 166 patches | the last new failure of [the paired tests](review-step26.md#l2-the-tests-of-wine) that was a fault. **Right in Inventor (DirectX 12 and 11) and AutoCAD** |
| step31 | as step3 | as -7 | step30 with win32u-scaled-surface-target-v2, winewayland-lost-release-v7 and win32u-swapchain-import-failed, 167 patches | [the review of step30](review-step30.md), R158, R162, R163, R167, R168. **Right in Inventor (DirectX 12 and 11) and AutoCAD,** 2027-01-01, [details](review-step30.md#l4-of-step31). For comparison |
| step32 | as step3 | as -7 | step31 with win32u-layered-flush-order, win32u-swapchain-lost-image, win32u-swapchain-import-failed-v2 and winewayland-lost-release-v8, 169 patches | [the review of step31](review-step31.md), R169 to R171. Not for the programs, step33 has it |
| step33 | as step3 | as -7 | step32 with win32u-one-mode-position, 170 patches | [two monitors at the same place](../../patches/candidates/win32u-one-mode-position/README.md). For comparison with step34 |
| step34 | as step3 | as -7 | step33 with winewayland-quick-state-changes, winewayland-minimized-stays and winewayland-fixed-size-maximized, 173 patches | [the states of a window](window-state-machine.md#what-isnt-right-and-why). **Right in Inventor (DirectX 12 and 11) and AutoCAD,** 2027-01-01, [details](review-step31.md#l4-of-step34). **The main reference for tests** |
| step35 | as step3 | as -7 | step34 with version 2 of its three patches and of win32u-one-mode-position, and winewayland-restored-config, win32u-swapchain-destroy-refused and win32u-minimized-commands, 176 patches | [the review of step34](review-step34.md), R175 to R181, and the commands for a minimized window. Not for the programs, [it has a fault](review-step35.md#the-findings), step36 is corrected |
| step36 | as step3 | as -7 | step35 with version 2 of winewayland-restored-config and of win32u-swapchain-destroy-refused, and winewayland-state-mark-answer, 177 patches | [the review of step35](review-step35.md), R182, R183, R185. Not for the programs, step37 has it |
| step37 | as step3 | as -7 | step36 with version 2 of win32u-minimized-commands, 177 patches | the same review, R184. Not for the programs, [it has a fault](review-step37.md#the-findings), step38 is corrected |
| step38 | as step3 | as -7 | step37 with version 3 of winewayland-restored-config, and winewayland-config-post-failed and win32u-gl-shared-drawable, 179 patches | [the review of step37](review-step37.md), R188 to R190. Not for the programs, [it has a fault](review-step38.md#the-findings), step39 is corrected |
| step39 | as step3 | as -7 | step38 with version 2 of winewayland-config-post-failed and of win32u-gl-shared-drawable, and version 4 of winewayland-restored-config, 179 patches | [the review of step38](review-step38.md), R194 to R199. Not for the programs, [it can stop for ever](review-step39.md#a-program-could-stop-for-ever), step40 is corrected |
| step40 | as step3 | as -7 | step39 with version 3 of win32u-gl-shared-drawable, 179 patches | [the review of step39](review-step39.md), R200 to R205. To be run in both programs |

**None of them is the combined build.** pr14-core-7 has 3 of the 22 AutoCAD patches, and the released
winewayland-client-subsurface-zorder v3 is taken out of it, because B02 and B03 change the same functions. AutoCAD is expected
to be worse with it than with 9b6b87c. Don't use it to judge AutoCAD.

9b6b87c does not have A21 and A22 either. They need a reference of their own: 9b6b87c with and without the two.

## Every patch and what happens to it

| Area | A | B | Proposed | Decided by |
| --- | --- | --- | --- | --- |
| GL of another process | A17 | B01, the same file | take one, author krokosik | done |
| Finish before queueing | A18 | B11, the same file | take one, author krokosik | done |
| Presenter thread | A19, adapted from B12 | B12 | the core, which is A19 with the defects of both fixed; credit krokosik | measured: cycles 22 of 22 against 2 of 22; one session each in Inventor |
| Order and visibility of GPU areas | released v3, A01, A09 | B02, B03 | **write one solution.** Start from v3 and A01 (order across processes); add from B02 "fully covered is hidden" and from B03 "only the current picture of a window"; v3, A01, A09, B02 and B03 complement each other, none replaces another. A09 goes only if transitions between surfaces were measured without it | both references with both programs, K1 probes |
| Clipping of partly covered GPU areas | A02, A03, A10, A11 | none (B02 only hides whole ones) | keep A, port on top of the row above | client-clip and vk-clip probes, AutoCAD drawing switches |
| Owned windows: menus, panels, shadows | A05, A07, A08 | B04 | one rule, starting from B04 with winewayland-nearest-visible-owner. A05, A07 and A08 only where their probes still fail. Their probes stay as regression tests in any case. A08 has a known activation regression | popup, modal and cancel probes; Extrude, command line, Open/Cancel |
| Dialogs with a caption stay above their owner | none | none | **new**, reported and [measured](../wine-repro/winewayland-dialog-owner/README.md) 2026-12-27: tell the compositor the owner, xdg_toplevel_set_parent(). Own patch. It has to follow a hidden, changed and destroyed owner, and an owner that is itself a subsurface. Neutron has one, taking it is the maintainer's decision | the test; constraints and Animate Results in Inventor |
| Moving such a window without a repaint | A06 | inside of B04 | take B04's, keep A06's probe as a regression test | the move probe |
| Maximized size and work area | A12, A13, A14 | B10 | take B10. A12 and A13 are experiments for 96 DPI with a size given by hand, they stay as a record. A14 see the next row | max-frame probe with its Windows results; AutoCAD's white strips |
| Resizing by dragging the edge, white strip after Restore Down and maximizing | A14, only a trial | open | **a general way is on trial since 2026-12-27**, [without A12 to A14](../wine-repro/winewayland-window-edges/README.md). Before: **The maintainer asks for the one from AutoCAD.** It can't be taken as it is: A12 and A14 do something only at 96 DPI and with `WINUM_WORK_RECT` set by hand, Inventor runs with 144. What A14 does (frame of a maximized window outside of the work area) has to be written in general, first in this row. A14 restored it in AutoCAD in the original 96 DPI trial, so it stays as the measured reference that a fix is compared with | 9b6b87c with A14, window-report.py, then a probe |
| Cursor of another process | released v4 | B05 | keep the released one, B05 omitted | its test; unsupported shapes separately |
| Deadlock at a scale change | inside of released v3 | B06 | drops out again when v3 is back | source |
| Fullscreen, captions, first scale | none | B07, B08, B13 | take B | probes, two monitors with different scale |
| Layered windows (WPF) | none | B09 | take B | alpha and resize at 100% and 125% |
| Palette broadcast | A04 | none | keep A, own review | its test |
| Delete key | A15, A16 | none | keep A16, which made Delete work in AutoCAD; A15 alone did not. A15 goes only if A16 without A15 was tested and Delete still works | probe, AutoCAD, active composition, real IME |
| Speed of DIM text | A20 | none | keep A, own review | text tests, AutoCAD DIM |
| Line breaks and width in EDIT | A21, A22 | none | keep A, own review | L1 on Windows |
| B14 | | B14 | replaced by B04 in the pull request itself | done |

C, needed whatever is chosen above: server-keyed-mutex-handle-owner-v4, server-keyed-mutex-64bit-key, server-d3dkmt-fence-waiters,
win32u-swapchain-host-exit-v5, win32u-swapchain-orphans-v6, win32u-swapchain-post-failure-v2, win32u-remote-gl-hidden-swap, win32u-rgb10-framebuffer,
win32u-egl-required-driver, win32u-swapchain-acquire-context, win32u-gl-resize-keeps-frame-v2, win32u-gl-foreign-window-v3, win32u-swapchain-own-images-v2, win32u-d3dkmt-failed-create, winewayland-window-shape-input-v2, winewayland-client-surface-order, winewayland-gl-hidden-swap. winewayland-nearest-visible-owner-v3 goes with B04.

Dry run on pr14-core-8 with zero fuzz, one after another: A04, A13, A15, A16, A20, A21 and then A22 apply. A17 and A18 are in it, A19 is replaced. A01 to A03, A05 to A11 don't apply and need work by hand.
A13 changes nothing without a setting that is given by hand, so it is left out.

Earlier, on the pr14-core tree, each patch alone (A20–A22 one after another): A04, A12–A16, A20–A22 apply. A01–A03, A05–A08, A10 and
A11 do not, A09 neither; they need work by hand. A patch that applies is not yet a patch that works.

Neutron: a source of test cases, see [the comparison](external-comparison.md). Look into it when a row above has no
good solution on either side (edge resizing, stacking with many children). Its maintainer agreed with ours on 2026-12-26 that
public patches may be used both ways, under their license (LGPL-2.1-or-later) and with their authors named, and that standalone regression tests are
exchanged. Taking code is still a decision of the maintainer for each patch. The Wine builds stay separate, and this
plan does not change. AutoCAD 2027 is reported to work in Neutron already. First test: [dxgi-dirty-rects](../wine-repro/win32u-keyed-mutex-owner-exit/review-v7.md#neutron-dirty-rectangles).

## Order of work

Agreed on 2026-12-27. Each step is built and tested by itself, and gets worse than neither reference before the next one starts.

| | Step | State |
| --- | --- | --- |
| 1 | **Baseline and a stable core.** Both programs on both references with [the same list](baseline.md). The findings of the eleventh review | core: pr14-core-8, [answers](../wine-repro/win32u-keyed-mutex-owner-exit/review-v12.md). Baseline: [run](baseline.md) in AutoCAD with both |
| 2 | **AutoCAD patches that depend on nothing else**: A04, A15 with A16, A20, A21 with A22 | [read and measured in the container](review-autocad-step1.md) one by one, built together as step1. In step3 AutoCAD has no trouble left with Delete, DIM and the command line |
| 3 | **One solution for order, visibility and lifetime of GPU surfaces**, from v3, A01, B02, B03 and, if its cases remain, A09 | [rules and questions](surface-ownership.md) written, and a [test](../wine-repro/winewayland-child-order/README.md): **v3 has the order right and B02 the covering, neither has both.** 12 of 80 points are wrong with pr14-core-8, 4 with v3. [First version](../../patches/candidates/winewayland-client-surface-order/README.md) that has both: 3, and these belong to step 4. **Found on the way:** pr14-core-8 hangs when windows change while they draw, and threads that draw into a covered window [stop](../../patches/candidates/winewayland-gl-hidden-swap/README.md). Both corrected in pr14-core-9 and step3, both programs run well with step3. Windows [measured](../wine-repro/windows-measure-order-2026-12-27/README.md). A09 is open |
| 4 | **Clipping** of OpenGL (A02, A03) and Vulkan (A10, A11), on the same visible region | right in AutoCAD with step4, one [patch](../../patches/candidates/winewayland-client-clip/README.md) for all four, with a [test](../wine-repro/winewayland-ancestor-clip/README.md): 11 of 18 cases were wrong, now 0. One rectangle: a panel over the middle isn't solved |
| 5 | **Owned windows**: popups from B04 with nearest-visible-owner-v3, dialogs with a caption | the dialog has a [reproducer](../wine-repro/winewayland-dialog-owner/README.md) and a [patch](../../patches/candidates/winewayland-dialog-parent/README.md), **right in Inventor with step5**: as on Windows in each case with an owner |
| 6 | **Maximized size, DPI, dragging the edges**, from B10. No size given by hand | taken forward, it is all that is left in AutoCAD. [Two wrong answers of Wine found](../wine-repro/winewayland-window-edges/README.md), a trial for each. **The strip at the bottom is gone** (2026-12-27). A third, graphics beside their place, is corrected in step3-fit. The edges: five of eight with step3-edge, the others [need the position of the window](../../patches/candidates/winewayland-window-on-screen/README.md): **all of them work with step4** |
| 7 | **All tests** on KDE/AMD and Hyprland/NVIDIA, both programs | |
| 8 | **Review of the whole series** by somebody who did not write it | done for steps 4 to 6: [R79 to R92, answers and roadmap](review-step5.md). step6 has the corrections and needs a second reading |
| 9 | **Wine 12.0**, and the tests again. Only then patches/series and a release | |

B07, B08, B09, B13 are in the base already.

**After each step**, x86_64 and i686: K1 local and remote with hiding and repainting, cycles.c with its 22 ends, foreign.c, resize.c, owners.c, shape-input.c and hit-paths.c, dialog-owner.c, child-order.c and order-race.c, the probes of the patches that came in, then a short run of
AutoCAD and of Inventor. What fails already before a step is written down first (`resize.exe local`, child-order.c until step 4, dialog-owner.c until step 5), so it isn't taken for new.

**What stops a step:** a finding that a picture is lost or belongs to another window, a hang, a leak that grows, or one of the two programs worse than its reference.

**A09** can't be dropped by reading. It is decided with two builds that differ only in it, and pauses of 0, 300, 499 and 501 ms between the frames.

The combination is made on 11.23, because both references are 11.23 builds: a difference is then caused by the combination
and not by a new Wine. This replaces the earlier idea to add the rest of pull request 14 only on 12.0.

Not part of a step, each with its own measurement first: the message that is dropped when a window lies between a shape and its owner (process_mouse_message(), every driver), alpha 0 and the color key in WindowFromPoint(), popups of a minimized window.
