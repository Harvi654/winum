# Review request: step34

[Guide](README.md) · [Answers to the review of step31](review-step31.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

**Answered 2027-01-01, [see there](review-step34.md).**

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, nothing is asked to be. Findings continue at R175.

Commits: `bdea43e4..` up to the commit of this file, on `topic/compatibility-guide`. Build: **step34,** run 53199529700, commit d6464e9e, 173 patches, series ae468c410979. **step31** is the main reference for tests and isn't changed, step30 the stable one before it, step26 the old build for comparison.

**Measured** = a test shows it. **Source** = read, not made to happen. **[?]** = neither.

## What is new since step31

| | For | Since | Where to look |
| --- | --- | --- | --- |
| [win32u-swapchain-lost-image](../../patches/candidates/win32u-swapchain-lost-image/README.md) | R169 | step32 | can an image be counted twice, or be given back by both sides? |
| [win32u-swapchain-import-failed-v2](../../patches/candidates/win32u-swapchain-import-failed-v2/README.md) | R170 | step32 | when is a new swapchain made, and when is the old one kept? |
| [winewayland-lost-release-v8](../../patches/candidates/winewayland-lost-release-v8/README.md) | R171 | step32 | the mutex while its process is stopped or ends |
| [win32u-layered-flush-order](../../patches/candidates/win32u-layered-flush-order/README.md) | the layered window that was cut off | step32 | the order of the two flushes |
| [win32u-one-mode-position](../../patches/candidates/win32u-one-mode-position/README.md) | found on the way | step33 | two lines, all drivers |
| [winewayland-quick-state-changes](../../patches/candidates/winewayland-quick-state-changes/README.md) | fault b of [the table](window-state-machine.md#what-isnt-right-and-why) | step34 | **the most important one,** see the questions |
| [winewayland-minimized-stays](../../patches/candidates/winewayland-minimized-stays/README.md) | fault a | step34 | when does a window come back, and when doesn't it? |
| [winewayland-fixed-size-maximized](../../patches/candidates/winewayland-fixed-size-maximized/README.md) | fault c | step34 | one commit more |

R172 and R173 are corrected in the documents. R174 is a tool, [with the numbers of real runs](review-step31.md#l4-of-step34).

Faults a, b and c are in Wine 11.23 too. They were corrected, and not only recorded, because Windows 10 and 11 were measured and the maintainer's own Plasma had them.

## Results

| | |
| --- | --- |
| [Windows](../wine-repro/windows-measure-windows-2027-01-02/README.md#results-of-the-second-version) | the states of a window: 31 of 31 as the program wanted, Windows 10 and 11, both architectures. 60 rounds of quick changes: 0 wrong. Small windows: 18 of 18, after a fault of the test was corrected |
| [The states, Linux](../wine-repro/winewayland-window-states/README.md) | 0 wrong in KWin 5.27, labwc, Weston, KWin with two monitors, **and in the maintainer's Plasma with KWin 6.8.4,** where step31 had 5. sway 11 as before |
| [L2, X11](review-step31.md#step32-to-step34) | step32 and step33: nothing new but the two that are known. step34 changes only winewayland |
| L2, Wayland | only user32 win and msg for the three patches, no new failure. **The whole paired run waits for the final series,** as decided |
| [L4](review-step31.md#l4-of-step34) | Inventor 2027 with DirectX 12 and 11, AutoCAD 2027, all right |

**Not run with step34:** Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors, L5.

## Still wrong, and recorded

- **Added after the request was sent:** SW_SHOWNORMAL of a window that was maximized and then minimized makes a maximized one of it, Windows a normal one. **Measured** on Windows 10 and 11. A fault of win32u, also in Wine 11.23 with winex11, that winewayland-minimized-stays uncovers. [What is known, and the program that measures the rest](../wine-repro/win32u-minimized-commands/README.md). Not corrected yet.
- **d.** A compositor that refuses to maximize: the window keeps the large size. Measured in sway only. Hyprland first, then the decision between [A and B](../wine-repro/winewayland-max-place/README.md#two-ways-to-correct-it).
- **e.** A window maximized in a small mode keeps that size when the mode goes back. Also in Wine 11.23. What Windows does isn't measured.
- A window that the compositor shows again without making it the active one stays minimized for its program until somebody clicks on it. Made with a script in KWin, not seen in use.
- labwc refuses to maximize a minimized window, and Wine takes the refusal: 6 of 60 random rounds end with a normal window in place of a maximized one. Wine 11.23 had 6 wrong rounds too, whether the same ones wasn't compared.

## Questions

1. Findings for the eight patches, from R175.
2. **quick-state-changes tells an old answer from a refusal by the order of wl_display.sync and the configs.** Is there a compositor, or an order of events, where a config that has to count is dropped? A dropped one isn't acknowledged; the next one is.
3. In the same patch: a request that fails for lack of memory isn't marked, and then the driver does as before. Is that good enough?
4. minimized-stays takes "activated" for the wish of the user to have the window back. Is there a better sign in xdg-shell?
5. Can step34 take the place of step31 as the main reference?
6. May the series be closed now for the paired Wayland run, but for what Hyprland and NVIDIA bring? Or should d or e be corrected before?
