# Review of step26, step27 and step28

[Guide](README.md) · [Review of step24](review-step24.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step26, 2027-01-01. Its decision: **step26 stays as the reference on Wine 11.23, and the review of the whole series may begin.** Nothing is approved for patches/series, and Wine 12.0 waits.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R150** | the shared serials can go back, as reading and writing are two requests | **Reproduced in the model,** 2 237 times in 20 000 orders, if a process stands still between two requests. With processes that only take turns it never happened. A mutex of the processes keeps the requests together now | [winewayland-lost-release-v6](../../patches/candidates/winewayland-lost-release-v6/README.md) |
| **R151** | an old release can arrive after the next press | **Reproduced in the same model,** 7 times. The event is sent with the mutex held now | the same patch |
| **R152** | the way back after a refused release isn't complete | **Reproduced,** 1 406 times. The press isn't taken away before the release is sent, so nothing has to be restored, and the next enter sends it | the same patch |
| **R153** | sequences runs each event as a whole, and excuses too much | **Agreed.** It stops at each request, refuses presses too, counts faults during refusals, and excuses one press and not the rest of a run. That showed one more fault of version 5: the release of a press that was refused was sent | [sequences](../wine-repro/winewayland-release-lost/README.md#a-process-that-stands-still-2027-01-01) |
| **R154** | the test of a long name needs a structure that was zeroed | **Done, passed on Windows 10 and 11,** 122 tests, 0 failures. The characters are compared within a limit, and the end of the string is looked at apart, in a structure that isn't cleared. The package asks Defender for the name it gives and has the SHA-256 of the files. Its protection stays on | [win32u-foreign-cursor-names-v6](../../patches/candidates/win32u-foreign-cursor-names-v6/README.md), [the package](../wine-repro/windows-l1-names5-toolbar-2027-01-01/README.md) |
| **R155** | user32 input, line 3221, fails more often | **Explained.** With the same place of the real pointer Wine 11.23 and ours have the same result, to the point. The place differs because a full window of an earlier test was at a wrong place in Wine 11.23. The fault itself is Wine's | [raw-move](../wine-repro/winewayland-raw-move/README.md) |
| **R156** | the copy of a layered picture looks only at the number of bits | **Read in the source:** with Wayland the formats are always the same. With winex11.drv they are those of the visual. The whole format is compared now, before anything is emptied, and another one is converted by GDI as before our patch. Why there is no test for Windows is on the page | [win32u-layered-copy-memory-v2](../../patches/candidates/win32u-layered-copy-memory-v2/README.md) |
| **R157** | a message that fails loses the change of another thread | **Measured, it was so:** the last owner was wrong in 6 of 6 rounds, now in 0 of 6 | [win32u-one-state-update-v2](../../patches/candidates/win32u-one-state-update-v2/README.md), [owner-refused](../wine-repro/winewayland-lock-stress/README.md) |
| **sway** | our frame makes it worse than Wine 11.23 | **Agreed, open.** It isn't closed because vanilla has the fault too. **The cause is measured** side by side in KWin, Weston, labwc and sway: sway refuses the maximized state, and Wine then calls the window a normal one but keeps the place and size of a maximized one. Where the compositor maximizes, ours is right and Wine 11.23 is 4 points beside. Two ways to correct it are written down, without the name of a compositor and without a fixed shift. Hyprland has to be measured before one is chosen | [max-place](../wine-repro/winewayland-max-place/README.md) |
| Documents | old lines about step25, R148, KWin 6 | Corrected. "L3 wasn't run in KWin 6" and "L4 was right in KWin 6.8.4" are told apart now | the pages of the patches |
| The list of the patches | freeze them with SHA-256, origin and dependencies | Made by a script from the assembled series | [LIST.tsv](../../patches/candidates/consolidated/LIST.tsv) |

None of R150 to R153, R156 and R157 was seen in a program.

## What stays wrong, and is known

- R150 to R153: if the server has no memory for the mark of a press **and** a process stands still for a whole click, the release can be sent twice. 176 of 20 000 orders with both in the model of KWin.
- If a process is stopped while it holds the mutex, the others wait 500 ms once, and one click was released twice. The mouse goes on.

## step27

**step27** is step26 with the three new versions, 163 patches, run 53075771194, both architectures (L0). Its file is called step26 by mistake, what is inside is right. **Not for use, step28 takes its place.**

**step28** is step27 with [winewayland-warp-no-pointer](../../patches/candidates/winewayland-warp-no-pointer/README.md), 164 patches, run 53080480427, both architectures (L0). Right in Inventor and AutoCAD, see below. step26 stays for comparison.

**step29** is step28 with [win32u-scaled-surface-target](../../patches/candidates/win32u-scaled-surface-target/README.md) and the stricter test of [win32u-foreign-cursor-names-v6](../../patches/candidates/win32u-foreign-cursor-names-v6/README.md), 165 patches, run 53154279194, both architectures (L0). Not tested in a program, step30 has all of it.

**step30** is step29 with [comctl32-toolbar-wrap-width](../../patches/candidates/comctl32-toolbar-wrap-width/README.md), 166 patches, run 53160074321, both architectures (L0). **Right in Inventor and AutoCAD,** see [below](#l4-of-step30). It takes the place of step28 for the tests, step26 stays the reference.

## L2, the tests of Wine

Run 53070043084, 2027-01-01, both architectures. Patches/series of Wine 11.23 against the series of **step26,** the same tests on both sides. kwin 6.8.4, Mesa 26.3.3, no GPU.

| | Units | New failures | Fixed | Not comparable |
| --- | --- | --- | --- | --- |
| X11: user32, win32u, gdi32, comctl32, imm32, uxtheme, opengl32, dxgi, d3d9, d3d11, ntdll, kernel32 | 282 | 8 | 10 | 0 |
| Wayland: user32 and a choice of the others | 68 | 3 | 9 | **12** |

Each new failure was looked at. All but the last are in both architectures:

| | What it is |
| --- | --- |
| opengl32 opengl, lines 5909, 5929, 5964 | **not a fault:** "Test succeeded inside todo block". Wine does now what Windows does there |
| user32 msg, ten lines | **not a fault.** Wine sent WM_QUERYNEWPALETTE, the test notes that as something only Wine does. It comes no more, through win32u-palette-broadcast |
| user32 sysparams, line 843 | **known,** R90: the test gives up by itself if a frame has padding, as on Windows now |
| **comctl32 toolbar, lines 1550 and 1552, X11** | **a fault of Wine 11.23's toolbar, measured,** that the thin frame had hidden. With the width of a frame that Windows has, the client area is 8 points narrower. Windows 10 and 11 have the same 664 points there and [still keep the button in its row](../wine-repro/windows-l1-names5-toolbar-2027-01-01/README.md#results), Wine doesn't. Windows takes the width of the parent's window there, [measured](../wine-repro/comctl32-toolbar-wrap-width/README.md#the-result). Corrected by [comctl32-toolbar-wrap-width](../../patches/candidates/comctl32-toolbar-wrap-width/README.md), since step30 |
| imm32 imm32, x86_64, Wayland: ends with an access violation | **a fault of Wine that comes and goes.** Repeated here in KWin: 2 of 28 runs with Wine's own imm32.dll, 4 of 24 with the one of our series, each time a NULL pointer with the offset 0x98. It is in ime_ui_paint() in Wine's own. Not corrected |

**What couldn't be compared, all Wayland:** user32 input, msg and win ended on both sides because KWin has no mouse there, see step28. dxgi, opengl32 and d3dkmt, see below.

### The second run, Wayland only

Run 53080480454, the released series with the correction for the mouse against the series of **step28.** input, msg and win come to their end now, on both sides and in both architectures: **the correction for the mouse is confirmed in KWin 6.8.4.**

68 units, 8 with new failures, 11 with fixed ones, 6 not comparable. New against the table above:

| | What it is |
| --- | --- |
| user32 win, line 1791, both architectures | **a fault of Wine 11.23 too, it comes and goes.** The other window belongs to Wine's explorer.exe, which still makes its windows when the program makes its own. [Measured in KWin 6](../wine-repro/user32-new-desktop-order/README.md): x86_64 7 of 30 new desktops with the released build and 11 of 30 with step28, i686 15 and 16. Not corrected |
| win32u win32u, lines 792 and 848, i686 | **comes and goes.** The same series had no difference there in the first run. Line 792 is a success the test doesn't expect, 848 compares two lists sorted by the value of their handles. 0 of 4 runs here with each side (x86_64, KWin 5.27). **[?]** That only the values of the handles decide it |
| imm32 imm32, i686, lines 1780 and 1836 | **comes and goes:** "spurious" messages, 11 more on i686 and one less on x86_64. Without our series it has 403 to 444 failures here too |
| user32 win, fixed | 21 lines on i686, 5 on x86_64. **[?]** How many of them are the series: some of these lines vary from run to run |

Not comparable, because one side or both don't come to their end:

| | |
| --- | --- |
| dxgi, lines 7671 | **a fault of Wine 11.23 too.** `clip-after-mode.c` in [user32-new-desktop-order](../wine-repro/user32-new-desktop-order/README.md): after a change to 640x480 the clip rectangle is the whole screen in the units of the smaller mode, -64,0 to 704,480 on 1280x800. The same with vanilla Wine and with the series. Not corrected |
| dxgi, ends with exit code 1, or takes too long | **a fault of Wine 11.23 too.** An access violation in the thread that reads the events: the target of a scaled surface was freed while it was flushed. Corrected by [win32u-scaled-surface-target](../../patches/candidates/win32u-scaled-surface-target/README.md), since step29. An earlier version of this table said that the connection to KWin ended, that was wrong |
| opengl32 | the released one doesn't end in 240 s. With the series it ends, without a failure but the three lines above |
| d3dkmt | exit code 3 on both sides with Mesa 26.3.3. Here with an older Mesa it ends: 44 failures with vanilla Wine, **0 with the series** |

### The third run, Wayland only

Run 53154279095, the released series with the corrections for the mouse and for the scaled surface against the series of **step29.** 68 units, 5 with new failures, 13 with fixed ones, 6 not comparable. The run is marked as failed because there are differences. **None of them is unexplained:**

| | What it is |
| --- | --- |
| user32 msg, nine lines, and sysparams, line 843, both architectures | not faults, see the first table |
| imm32 imm32, x86_64, line 1780 | comes and goes, see the second. This time 13 more on x86_64 and one check less on i686 |
| user32 win | **no new failure.** Line 1791 didn't come, five others are fixed in both architectures |

| Not comparable | |
| --- | --- |
| dxgi | **with the series it ends now, in both architectures:** 17016 tests, 2 failures, both line 7671, the clip rectangle above. The released build is still stopped after 240 s. **[?]** Why it takes that long isn't known, the correction for the scaled surface is in both |
| opengl32 | as before |
| d3dkmt | as before, neither side comes to a proper end: the series with exit code 3, the released one without a code. 0 failures with the series up to there, 17 with the released one. **[?]** Open: what ends it with Mesa 26.3.3 |

comctl32-toolbar-wrap-width came after this run. Its L2 is on [its page](../../patches/candidates/comctl32-toolbar-wrap-width/README.md#validation).

The trees of the local checks up to here didn't have win32u-palette-broadcast. The other files of winewayland, win32u, the server, user32, dxgi, explorer, winevulkan and opengl32 are those of the series, apart from the correction for the mouse. The builds have all patches.

## The addendum of the review, 2027-01-01

The repeated L3 tests of step26 in KWin, Weston, labwc and sway satisfy what was open about presentation. They are repeated only if a change touches their paths. The L4 of step26 is acknowledged. R150 to R157 stay as they are. step26 remains the frozen reference, and nothing is approved for patches/series.

## L4 of step28

The maintainer, 2027-01-01, KDE, kwin 6.8.4, Radeon RX 9060 XT, radv, Mesa 26.3.2, Home page with OpenGL:

| | Time | What he said |
| --- | --- | --- |
| Inventor 2027, DirectX 12 | 606 s | all right, nothing new |
| Inventor 2027, DirectX 11, the same prefix started again | 316 s | all right, nothing new |
| AutoCAD 2027 | 178 s | all right, nothing broken. Exit code 96 as before |

- No warning of the remote path, no unhandled exception, the same kinds of errors as with step26. The line of wayland_process_init comes once for each program that loads the driver, as in every build since step3.
- **Save, close, start again and open the same file: confirmed in words** for Inventor and AutoCAD, 2027-01-01. Whether AutoCAD offered its Drawing Recovery after the exit code 96 he didn't say apart.
- He has the impression that Inventor needs less memory: about 6.5 of 32 GB for the whole system with one part. **[?]** It wasn't measured before, so there is nothing to compare it with, and no patch is known to do it.

## L4 of step30

The maintainer, 2027-01-01, the same computer and versions as for step28:

| | Time | What he said |
| --- | --- | --- |
| Inventor 2027, DirectX 12 | 295 s | all right, exit 0 |
| Inventor 2027, DirectX 11, the same prefix started again | 145 s | all right, exit 0 |
| AutoCAD 2027 | 136 s | all right, exit code 96 |
| AutoCAD 2027, started again | 38 s | all right, exit code 96 |

- No warning of the remote path, no unhandled exception.
- **AutoCAD never offered its Drawing Recovery** since the crashes at saving are corrected, in any build. The exit code 96 was there from the first tests on, before this series.
- One line is new in the output, once: `err:module:alloc_tls_slot`. It is in Wine's loader, which the series doesn't change. By the source, Wine couldn't ask a thread for its data while a module was loaded, and went on. **[?]** That the thread was just ending.
- **The exit code 96 is 0xF060,** the value of SC_CLOSE, and AutoCAD gives it to ExitProcess() itself. [Measured](../wine-repro/program-exit-code/README.md#autocad) with `L4_TRACE=exit`. It isn't a crash.
- That run says `winex11=1`. It was a mistake of l4.sh: it counted a line of the relay channel that only names winex11.drv. Corrected, only loaded files are counted now.

## Before an approval

1. sway: choose a way, see above.
2. ~~The package for Windows~~, done: R154 and [the toolbar](../wine-repro/windows-l1-toolbar-2027-01-01/README.md#results).
3. NVIDIA, Hyprland, 1.25 and 1.5.
4. Exit code 96 of AutoCAD: saving, opening again and starting again are right, and no recovery is offered. [The whole code](../wine-repro/program-exit-code/README.md#autocad) isn't one of a failure. Open: whether its helpers end by themselves. The project's launcher ends what is left when AutoCAD is closed, so nothing stays behind there, but that doesn't answer it.
5. L5, a week of use.
6. The review of the whole series, by area: [asked for](review-request-step30.md).

What may come later: the pale rectangle before the menu, long names of cursors, two seats, the other ways to lose the capture, a maximized window that is minimized, DirectComposition, SOLIDWORKS.

For [winewayland-no-walk-limits](../../patches/candidates/winewayland-no-walk-limits/README.md) the lengths 31, 32, 33, 63, 64, 65 and a longer chain whose owner changes stay as a regression test.
