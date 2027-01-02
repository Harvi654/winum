# Review request: step35

[Guide](README.md) · [Answers to the review of step34](review-step34.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

**Answered 2027-01-02, [see there](review-step35.md).**

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, nothing is asked to be. Findings continue at R182.

Commits: `83c4a79d..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step35,** run 53213336994, commit 948058be, 176 patches, series e59507bee494. **step34** is the main reference for tests and isn't changed.

**Measured** = a test shows it. **Source** = read, not made to happen. **[?]** = neither.

## What is new since step34

| | For | Where to look |
| --- | --- | --- |
| [winewayland-quick-state-changes-v2](../../patches/candidates/winewayland-quick-state-changes-v2/README.md) | R175, R178 | the private queue and the move to the event queue; what happens if a request fails |
| [winewayland-minimized-stays-v2](../../patches/candidates/winewayland-minimized-stays-v2/README.md) | R176 | the two marks, and when each is taken back |
| [winewayland-fixed-size-maximized-v2](../../patches/candidates/winewayland-fixed-size-maximized-v2/README.md) | R177 | the commit before the mark |
| [winewayland-restored-config](../../patches/candidates/winewayland-restored-config/README.md) | found here | **new:** a config that restores a minimized window is applied after SC_RESTORE |
| [win32u-one-mode-position-v2](../../patches/candidates/win32u-one-mode-position-v2/README.md) | R181 | one condition |
| [win32u-swapchain-destroy-refused](../../patches/candidates/win32u-swapchain-destroy-refused/README.md) | R180 | **new:** may the fence be signalled if the release failed? |
| [win32u-minimized-commands](../../patches/candidates/win32u-minimized-commands/README.md) | the difference in SW_SHOWNORMAL | **new:** the rules of Windows, all drivers |

R179 is corrected in the documents.

## Results

[All of them](review-step34.md#tests-of-step35). In short:

- R175, R176 and R177 were made to happen in [a compositor that does what it is told](../wine-repro/winewayland-config-order/README.md): step34 3 of 17 checks wrong, with a pause in the moment of R175 7, step35 0.
- **[A gap stays](../wine-repro/winewayland-config-order/README.md#a-gap-that-stays):** with a pause of 20 ms one check of 17 is wrong in two of four runs. Without a pause five runs were right.
- R180 was made to happen too: a program that draws waited for ever.
- Commands for a minimized window: 168 of 168 as in Windows. The Wine test has 0 failures of 239 on Windows 10 and 11, x86_64 and i686.
- [Region, transparency and size changed at once](../wine-repro/win32u-layered-format/README.md#three-changes-at-once), the test that the review asked for: no fault found. Windows is right in all six orders; here the picture with the transparency can't be seen, only what Wine sends.

**Not run with step35 at the time of writing:** L4, the maintainer's Plasma, Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors, L5. The comparison under X11 is running, 53213337084.

## Still wrong, and recorded

- **d.** A compositor that refuses to maximize: the window keeps the large size. Hyprland first.
- **e.** A window maximized in a small mode keeps that size when the mode goes back. Windows isn't measured.
- Maximized **and** fullscreen set by the compositor while the window is minimized: the wrong size. Made with a script in KWin, step34 too, not seen in use.
- The messages and the CBT hook for commands of a minimized window differ from Windows in details.

## Questions

1. Findings for the seven patches, from R182.
2. Is the gap that stays acceptable, or is there a sign in the protocol that we don't use?
3. win32u-minimized-commands changes all drivers. Is it narrow enough for the series of 11.23?
4. Can step35 take the place of step34 as the main reference, when L4 is right?
5. What else has to be done before the manifest is frozen, but for Hyprland and NVIDIA?
