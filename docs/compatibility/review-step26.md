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
| **R154** | the test of a long name needs a structure that was zeroed | **Agreed, not changed yet.** It goes with the next measurement on Windows, so the maintainer runs the VM once: compare the 130 characters, and look at the terminator apart. The name that Defender gives, and the SHA-256 of the file, are written down then. Its protection stays on | open |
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

**step28** is step27 with [winewayland-warp-no-pointer](../../patches/candidates/winewayland-warp-no-pointer/README.md), 164 patches. **It isn't tested in a program yet.** step26 stays for comparison.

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
| user32 msg, ten lines | **not a fault,** the same |
| user32 sysparams, line 843 | **known,** R90: the test gives up by itself if a frame has padding, as on Windows now |
| **comctl32 toolbar, lines 1550 and 1552, X11** | **open.** Seen here in KWin too. With the width of a frame that Windows has, the client area is 8 points narrower, and Wine's toolbar wraps one button earlier than the test expects. **[?]** That Windows doesn't wrap there with the same width, so that the fault is in Wine's toolbar and was hidden by the thin frame. To be measured on Windows with the next test |
| imm32 imm32, x86_64, Wayland: ends with an access violation | **a fault of Wine that comes and goes.** Repeated here in KWin: 2 of 28 runs with Wine's own imm32.dll, 4 of 24 with the one of our series, each time a NULL pointer with the offset 0x98. It is in ime_ui_paint() in Wine's own. Not corrected |

**What can't be compared yet, all Wayland:** user32 input, msg and win ended on both sides. At least input did so since KWin has no mouse there, see step28. dxgi and opengl32 finish with our series and not with the released one. dxgi has one failure then, line 7671: a fullscreen program at 640x480 has the clip rectangle 0,-16 to 640,496. That is the whole screen of 1280x1024 in the units of the smaller mode. **[?]** That Wine 11.23 does the same. d3dkmt ends with exit code 3 on both sides.

The second run has the correction for the mouse on both sides, and only the Wayland units.

## Before an approval

1. sway: choose a way, see above. The cursor test, R154.
2. L2: the second run for Wayland, and the toolbar on Windows, together with R154.
3. NVIDIA, Hyprland, 1.25 and 1.5.
4. L4 of step27 in Inventor and AutoCAD, with **save, reopen and restart** confirmed in words. In step26 they weren't asked for. Exit code 96 of AutoCAD: does it change saving, the restored session, or the end of its helpers?
5. L5, a week of use.
6. The review of the whole series, by area.

What may come later: the pale rectangle before the menu, long names of cursors, two seats, the other ways to lose the capture, a maximized window that is minimized, DirectComposition, SOLIDWORKS.

For [winewayland-no-walk-limits](../../patches/candidates/winewayland-no-walk-limits/README.md) the lengths 31, 32, 33, 63, 64, 65 and a longer chain whose owner changes stay as a regression test.
