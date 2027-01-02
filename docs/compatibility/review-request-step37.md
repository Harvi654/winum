# Review request: step37

[Guide](README.md) · [Answers to the review of step35](review-step35.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

**Answered 2027-01-02, [see there](review-step37.md).**

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, nothing is asked to be. Findings continue at R188.

Commits: `aaf03ad2` and all after it up to the commit of this file, on `topic/compatibility-guide`. Build: **step37,** run 53227533400, commit f17fe121, 177 patches, series 2916650ecc8f. **step34** is the main reference for tests and isn't changed.

**Measured** = a test shows it. **Source** = read, not made to happen. **[?]** = neither.

## What is new since step35

| | For | Where to look |
| --- | --- | --- |
| [winewayland-state-mark-answer](../../patches/candidates/winewayland-state-mark-answer/README.md) | R182 | **new:** the counter of the window in place of the number of events; a waiting config is old as soon as anything was asked |
| [win32u-swapchain-destroy-refused-v2](../../patches/candidates/win32u-swapchain-destroy-refused-v2/README.md) | R183 | the process that draws doesn't touch the fence when it gives an image back itself. Is it true that only one thread of it ever waits? |
| [winewayland-restored-config-v2](../../patches/candidates/winewayland-restored-config-v2/README.md) | R185 | the message is posted before SC_RESTORE, and nothing is called after it. **Version 1 had a fault,** found with the test for R185 |
| [win32u-minimized-commands-v2](../../patches/candidates/win32u-minimized-commands-v2/README.md) | R184 | SetWindowPlacement() alone. **Version 1 had a fault** with SW_SHOWNOACTIVATE, found by the measurement for R184 |

R186: the test counts state, size, messages and calls apart. R187 is put off until the patches are tidied.

## Results

[All of them](review-step35.md#tests-of-step36). In short:

- R182 and R183 were made to happen: three marks for a request in place of one, and a program that waited for ever. Both are right now.
- [The order of requests and answers](../wine-repro/winewayland-config-order/README.md): step34 5 of 25 checks wrong, step35 1, and 4 with an event of something else. step36 0 (step37 wasn't measured itself at that time, [it is now](../wine-repro/winewayland-config-order/README.md), 0 too). **The gap stays** with a pause of 20 ms, 1 wrong in one run.
- R184: [Windows 10 and 11](../wine-repro/win32u-minimized-commands/README.md#a-command-is-refused-r184) take what a minimized window remembers from the flags of SetWindowPlacement(), refused or not. step35 was right in what the review asked. step37 is as Windows in 90 of 90 cases, and in 48 of 48 with [all twelve commands](../wine-repro/win32u-minimized-commands/README.md#all-commands-of-setwindowplacement). The Wine test passed on both, x86_64 and i686.
- X11 (L2) for step35: [nothing new](review-step34.md#tests-of-step35).
- [step35 in GNOME](review-step35.md#step35-in-gnome), the maintainer: both programs in order, but for a black surface behind the menu of Inventor's right button.

**Not run with step37 at the time of writing:** L4, X11, Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors, L5.

## Wrong, and recorded

- **d** and **e** of [the table of the states](window-state-machine.md#what-isnt-right-and-why), as before.
- A window that isn't minimized: [four cases of SetWindowPlacement()](../wine-repro/win32u-minimized-commands/README.md#all-commands-of-setwindowplacement) are other than on Windows, in Wine 11.23 too.
- The black surface in GNOME. Probably the rule of xdg-shell for a fullscreen surface that isn't opaque **[?]**. Nothing is changed for it, by the maintainer's wish.

## Questions

1. Findings for the four patches, from R188.
2. Should the four cases of a window that isn't minimized be corrected for 11.23, or stay recorded? Nothing is known to need them.
3. A transparent window over the whole screen that the driver makes fullscreen: is it worth a measurement before Hyprland is tested, as Hyprland may do the same as GNOME?
4. Can step37 take the place of step34 as the main reference, when L4 is right?
5. What else has to be done before the manifest is frozen, but for Hyprland and NVIDIA?
