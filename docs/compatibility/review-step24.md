# Review of step24, and step25

[Guide](README.md) · [What was asked](review-request-step24.md) · [Review of step21](review-step21.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step24, 2026-12-31. Its decision: **the consolidation on 11.23 begins.** The stable release waits. Nothing is approved for patches/series. step16 and step24 stay as they are.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R141** | a late end of a resize takes the mark of the next press | **Measured, it was so:** a press of 1.5 s was over after 0.8 s, 3 of 3 in KWin and Weston. Each press has a mark of its own now | [winewayland-lost-release-v5](../../patches/candidates/winewayland-lost-release-v5/README.md) |
| **R142** | enter before leave: the new window doesn't know that the button is held | **Found by a model** of the five compositors, not with real windows. The enter and the leave write first and look afterwards | the same patch, [sequences](../wine-repro/winewayland-release-lost/README.md) |
| **R143, R144** | what if the server refuses the mark, or the release? | The same model: a button stayed down. Now the release is passed on as in vanilla, or the press is kept for the next one who can send it | the same patch |
| **R145** | two buttons at once | **Measured:** the second button stays down until it goes up, in KWin, Weston and labwc. No change was needed | [drag-release two](../wine-repro/winewayland-drag-release/README.md) |
| **R146** | "the same serial or the next one" isn't in the protocol | **Agreed.** It stays, and is called a heuristic, with the case where it is wrong | the page of the patch |
| **R147** | the names of cursors can use up the room of the images | **Measured, it was so:** 237 of 243 images, now 243. Publishing again without names isn't enough, as earlier names have used the room already. The server counts them apart | [win32u-foreign-cursor-names-v4](../../patches/candidates/win32u-foreign-cursor-names-v4/README.md), now [v5](../../patches/candidates/win32u-foreign-cursor-names-v5/README.md) with a corrected test |
| **R148** | the test didn't look at the result of GetObjectW(), so two sizes of zero would have been the same | **Agreed.** The result is checked now, and the size of the mask where it is known. Apart from that, a cursor of 252x252 has its names now, which came with R147 | the same patch. Its [test for Windows](../wine-repro/windows-l1-cursor-names3-2026-12-31/README.md) ran on Windows 10 and 11: 118 of 119 checks passed, with these two findings. Our expected length of a long name was wrong. The [corrected test](../wine-repro/windows-l1-cursor-names4-2027-01-01/README.md) **passed on both, 119 of 119** |
| **R149** | the state is asked for twice; minimized, hidden, another owner | **Measured,** 15 ways to change it: none got worse, and there are not more configs than before. The text says now that the cause in Inventor is an assumption | [winewayland-initial-state-v2](../../patches/candidates/winewayland-initial-state-v2/README.md), [state-changes](../wine-repro/winewayland-initial-state/README.md) |
| **R127** | limits of 32 and 64 | **Measured, both are wrong at exactly that number.** With 64 hidden owners a dialog lost its window. With 32 popups in each other the next window wasn't seen | [winewayland-no-walk-limits](../../patches/candidates/winewayland-no-walk-limits/README.md), with the table that was asked for |
| **R129** | results of GDI calls | **Measured:** with one or two free handles a layered window loses its picture. The copy needs none now | [win32u-layered-copy-memory](../../patches/candidates/win32u-layered-copy-memory/README.md) |

## Found on the way

- **A fault of step24:** in KWin without a panel, a program couldn't restore its maximized window. It worked in Wine 11.23, by an error there. 0 of 9, now 5 of 5: [winewayland-maximized-size-limits](../../patches/candidates/winewayland-maximized-size-limits/README.md). With a panel that takes room nothing was wrong, so neither program showed it.
- **A maximized window that its program minimizes comes back,** as far as the program knows. KWin and labwc, **Wine 11.23 too.** It is [explained](../wine-repro/winewayland-initial-state/README.md#open) and has no patch.
- KWin 5.27 inside of Xvfb doesn't show a layered window above one that fills the screen, with Wine 11.23 either. Whether a real desktop does the same isn't known **[?]**.

## step25

**step25** is the first build of the consolidated series: 162 patches, run 53054784266. Until its page says otherwise it is **not tested in a program.** What was tested is the same source, compared file by file, in a build made here.

| Checked with that source, x86_64 if not said | |
| --- | --- |
| drag-release `other` KWin, Weston, labwc; `again` KWin; `two` Weston | 4 of 4 each, 3 of 3, 3 of 3 |
| release-lost, KWin | 12 of 13, number 6 is wrong as in step24 |
| dialog-owner Weston, on-screen, edge-drag and owner-circle KWin, i686 too | 13, 9, 8, 5: all |
| splitter, cursor-clip 24 cases, all-stress, KWin | all right, ends with 0 |
| layered-parts 54 cases, layered-steps 15 pictures | the same as without the last patch |
| user32 win, three rounds | the same 15 failures. One round had 3 more, see [the patch](../../patches/candidates/win32u-layered-copy-memory/README.md) |
| user32 msg, dce, cursoricon, KWin | no new failure, one round |
| user32 input, KWin | **17 failures of one line come in each run,** in step24 in 7 of 19, in Wine 11.23 in 3 of 4. [Explained](../../patches/candidates/winewayland-initial-state-v2/README.md#a-test-of-wine-that-fails-more-often-with-it): in the other runs a window was at a wrong place |
| present-race, present-two and the tests of Wine for the other changed DLLs | **not run again** with this source. With step26: present-race 9 of 9 (Weston, KWin 5.27.11), present-failed 4 of 4, present-two 16 of 16, all x86_64 and i686, 2027-01-01 |

## step26

Its own review is [here](review-step26.md).

**step26** is step25 and one patch: [win32u-one-state-update](../../patches/candidates/win32u-one-state-update/README.md), for the flood of WM_WINE_UPDATEWINDOWSTATE. A thread that changes an owner without a pause doesn't stop the thread of the window anymore, and the last owner was right in 108 of 108 rounds. It is a build of its own, so that a fault can be told apart. The programs are tested with step26, step25 is for comparison.

The build is run 53058590090, revision 6effe815, 163 patches, both architectures (L0). In sway 1.12 and labwc 0.20.3 the tests for the release have the results of step24, run 53064461561. **Found with it, and older than step24:** [sway doesn't maximize a window](../wine-repro/winewayland-splitter/README.md), so its frame is seen and the mouse can stay caught. Vanilla Wine has both, we have twice the frame. Open.

### In the programs, 2027-01-01

KDE Plasma on Wayland, kwin 6.8.4, RX 9060 XT, radv Mesa 26.3.2, `gl`, no trace. The maintainer: everything in both programs is in order.

| | Inventor 2027, DirectX 12, 541 s | DirectX 12, 86 s | **DirectX 11,** 98 s | AutoCAD 2027, 272 s |
| --- | --- | --- | --- | --- |
| exit code | 0 | 0 | 0 | 96, as with the builds before |
| unhandled exceptions, warnings of the core | 0, 0 | 0, 0 | 0, 0 | 0, 0 |
| swapchains of the core, created / opened / frames | 30 / 29 / 1030 | 17 / 16 / 217 | 21 / 20 / 185 | 11 / 11 / 660 |
| DLLs loaded by the program | native d3d9, d3d11, d3d12, d3d12core, dxgi | the same | the same | the same, and Wine's wined3d. A second acad.exe has d3d11 and dxgi only |

- AutoCAD's graphics: DXVK and vkd3d-proton are loaded, and vkd3d-proton writes 1066 lines about d3d12_command_allocator_Release, so Direct3D 12 is used. wined3d is loaded too, for what wasn't looked at.
- Inventor's driver is as the maintainer told: the last run was with DirectX 11. The DLLs don't tell, they are the same in all three.
- **The menu of the right mouse button doesn't fly in anymore.** A pale rectangle flashes before it, [recorded as open](../wine-repro/winewayland-inventor/README.md), put off.

## Order

1. L1 on Windows: done, 2027-01-01.
2. step26 in Inventor and AutoCAD: done, 2027-01-01, right, Inventor with DirectX 12 and 11.
3. L2 with and without the series. NVIDIA, Hyprland, 1.25 and 1.5.
4. Apart: capture-lost, exit code 96 of AutoCAD, two seats. Then a review of the whole series, Wine 12.0, SOLIDWORKS.
