# A button whose window was closed by the press, version 4

Status: **replaced by [version 5](../winewayland-lost-release-v5/README.md)** after its review, which has the faults that were found. In step24, stays as it is. Applies after [winewayland-held-buttons-v2](../winewayland-held-buttons-v2/README.md). The problem is described with [version 1](../winewayland-lost-release/README.md): the desktop tells nobody that a button was released if the window where it was pressed is gone, and Inventor waited for it for 20 s.

In plain words: a button is let go for the programs when the mouse comes into the next window, but only if the window where it was pressed is really gone, or if something has happened in between. If both windows are there, the drag goes on.

## The fix

- **Each press leaves a ticket,** a property of the desktop window for that button. **Only who removes it sends the release.** Two processes may get to know of the end at the same time. With this there is one release, not two and not none.
- **When the pointer leaves,** the process writes down which buttons were held, the serial of the event, and whether nobody will tell of the release: the window is gone, or the compositor moves or resizes it.
- **When it enters,** the process that gets there takes that away. If nobody will tell, the buttons are released. Otherwise they stay held if the enter has the same serial or the next one.
- **The enter may be handled before the leave,** they go to two processes. Each writes what it knows and looks for the other afterwards, so at least one of them sees both.

## Why the first three weren't enough

**Measured,** 2026-12-31. "Gone" is a window that was destroyed or hidden by the press:

| | window gone: the enter comes | and the release | both windows there, button held |
| --- | --- | --- | --- |
| KWin 5.27.11 | at the release | never told | leave and enter with the same serial, the release is told later |
| Weston 13 | at the release | never told | no leave |
| sway 1.12 | at the release, **with the next serial** | never told | not measured: splitter clicked beside the border there |
| labwc 0.20.3 | at once, with the next serial | **never told** | no leave |
| labwc 0.7.1 | at once, with the next serial | told later | no leave |

- **Version 1** released at every enter. In KWin that ends a drag that goes from a layered window to the one below, [splitter](../../../docs/wine-repro/winewayland-splitter/README.md) modes 6 and 7. step20 and step21 have this fault, step19 doesn't.
- **Version 2** believed the serials alone. In sway and in labwc 0.20 the button would stay down. No package with it was given to anybody.
- **Version 3** left the end of a resize to the process whose window it was. labwc 0.20.3 tells nobody that a resize is over, so over a window of another process the button stayed down in two of four drags, in the other two there were two releases (step23, run 53022546118). It also lost the button if the enter was handled before the leave. That was written down there as not seen. **Measured** then in labwc 0.7.1: 13 us before.

## What is still not right

- **sway and labwc: the button is let go too early** if the enter comes while the finger is down. Nothing in the events tells it apart from the case where the release never comes, and a button that stays down is worse. A drag that begins in a window that is destroyed at once ends there. This is a deviation from Windows, **accepted by the maintainer on 2026-12-31.** KWin and Weston don't have it.
- If there is no window of Wine below, nobody tells the programs anything. The button stays down until the pointer comes into one.
- If a program is ended while a button is pressed in it, and the compositor doesn't tell another one, the button stays down until the next click.
- **KWin 6 and Hyprland aren't measured.** Version 1 was right in Inventor on KWin 6.8.4.
- Two mice on two seats aren't told apart. A window that is destroyed while the compositor moves it wasn't tried.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step19 with --fuzz=0, the driver builds here without a warning. The build is step24 |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests. user32 input: the same number of failures as step21 (Weston, x86_64) |
| L3 | [drag-release](../../../docs/wine-repro/winewayland-drag-release/README.md) over a window of another process, one press and one release: 4 of 4 in KWin and Weston (x86_64 and i686) and in labwc 0.7.1 (three times x86_64, twice i686), and 4 of 4 three times with a driver that ignores what labwc 0.7.1 tells afterwards, as labwc 0.20 does. The same driver with version 3 had the fault of the real one. [release-lost](../../../docs/wine-repro/winewayland-release-lost/README.md): 12 of 13 in KWin and Weston, none too early; labwc 0.7.1: too early in 10, never two, never held afterwards but in case 6. splitter 8 of 8 (KWin x86_64 and i686, Weston). edge-drag 8 of 8, on-screen 9 of 9, cursor-clip 24 of 24, owner-circle 5 of 5 (KWin), dialog-owner 13 of 13 (Weston), drag-out as before, all-stress 25 s without a hang. **The build itself, step24, in sway 1.12 and labwc 0.20.3,** x86_64, [run 53033732733](https://github.com/Harvi654/winum/actions/runs/53033732733): drag-release 4 of 4 in both, splitter 8 of 8 in labwc (no result in sway). release-lost: sway 10 of 13, early in cases 10 and 12; labwc 2 of 13, early in 9, case 7 isn't valid there. One release for each press but in case 6 |
| L4 | **step24, KDE Plasma 6.8.4, radv Mesa 26.3.2, 2026-12-31, both right** (the maintainer). Inventor 2027, DirectX 12, two runs of 399 and 120 s, exit 0: the mouse was held 361 and 41 times. The longest that were looked at ended with the release of the button, or were an open menu. AutoCAD 2027, 176 s, exit 96 as before |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->
