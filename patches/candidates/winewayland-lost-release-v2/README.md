# A button whose window was closed by the press, version 2

Status: **replaced by [version 4](../winewayland-lost-release-v4/README.md)** on the same day. In step22, which nobody should use: in sway 1.12 and labwc 0.20 the serials are other ones than here, and the button stays down there. Not in patches/series. Applies after [winewayland-held-buttons-v2](../winewayland-held-buttons-v2/README.md). The problem is described with [version 1](../winewayland-lost-release/README.md): KDE tells nobody that a button was released if the window where it was pressed is gone, and Inventor waited for it for 20 s.

In plain words: the first version said "no button is held" whenever the mouse came into a window. That is right for KDE, but not for every desktop. This one finds out whether the button was really released, and says so once.

## The fix

- **When the pointer leaves,** the process writes down which buttons were held, and the serial of that event. Nobody else writes it. The next surface may belong to another process, so it is a property of the desktop window.
- **When it enters,** the process that gets there takes it away. If the enter has the next serial after the leave, nothing happened in between, and the button is still held. Otherwise its release was one of the events in between, and it is released for the programs.
- **A release is only sent for a button that is down.** A compositor may tell another process of the release after a resize.

**The rule about the serials is measured, the protocol doesn't promise it.** A compositor counts its events for all programs, also those that no window gets:

| | enter minus leave, the button released in between | the button still held |
| --- | --- | --- |
| KWin 5.27.11, Weston | 2 or more, in every case | never seen |
| labwc 0.7.1 | the pointer came back into a window, 13 or more | 1, in every case |

If a compositor doesn't follow it, there are two ways to go wrong. A release that is taken for a held button stays down until the next click, as without the patch. A held button that is taken for a released one is let go too early, as with version 1.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step19 with --fuzz=0, the driver builds here without a warning. The build is step22 |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests. user32 input: the same failures as step21 (Weston, x86_64) |
| L3 | [release-lost](../../../docs/wine-repro/winewayland-release-lost/README.md), counted over all processes: 12 of 13 cases right in KWin, Weston and labwc, x86_64 and i686, and in KWin and labwc also with a wait of 0.3 s built in where two processes could disagree. One release for each press, none before the finger goes up. The 13th is below, "Open". [drag-release](../../../docs/wine-repro/winewayland-drag-release/README.md) with a window of another process below: one release in KWin, Weston and labwc, version 1 gave two. Without it 4 of 4 (KWin, Weston). edge-drag 8 of 8, splitter 8 of 8, on-screen 9 of 9, cursor-clip 24 of 24, owner-circle 5 of 5, dialog-owner 13 of 13 (Weston), all-stress 25 s without a hang |
| L4 | version 1: Inventor and AutoCAD with step20, the mouse was always seen. **This version: not run** |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->

## Open

- If there is no window of Wine below, nobody tells the programs anything. The button stays down until the pointer comes into one.
- KWin 6, which the maintainer has, and Hyprland: the rule isn't measured there yet.
- Two mice on two seats aren't told apart.
- A window that is destroyed while the compositor moves it wasn't tried.
