# A fullscreen window is one from its first picture

Status: **candidate**, approved for the consolidation and L4 by the review of step24. In the [consolidated series](../consolidated/README.md), not in patches/series. The code is the one of [version 1](../winewayland-initial-state/README.md), its text said more about Inventor than was measured.

In plain words: Wine showed the desktop a window and told it afterwards that it fills the screen. Sometimes the desktop was faster and put the window somewhere first. Then it moved it to its place, with an animation. Now Wine says it at once.

## The problem

Reported by the maintainer in Inventor 2027 on step24, KDE Plasma 6.8.4, DirectX 12, 2026-12-31, with a video: the menu of the right mouse button comes flying from somewhere, on Windows it is at the click at once. A small thing, for later.

Measured in the video, 60 frames a second, three openings: the menu has its full size from the start and moves for a quarter of a second, always from the lower right, slower and slower. The way fits a cubic curve that starts half a screen to the right and below, 960 and 540 points, and takes 257 to 259 ms. That is what the script of KWin 5.27 for a window that becomes fullscreen does: 250 ms, OutCubic. The menu is drawn in a transparent window of the size of the screen, see [layered-white](../../../docs/wine-repro/winewayland-layered-white/README.md). Half a screen is where a window without a size is placed when it is centered, so the whole window would move from there. **That this is the cause in Inventor is an assumption** until the program was run with the patch. That KWin 6.8.4 has the same script wasn't checked **[?]**, and Inventor's own protocol wasn't recorded.

`wayland_surface_make_toplevel()` commits the new toplevel. `xdg_toplevel_set_fullscreen()` came after it, from `wayland_surface_update_state_toplevel()`. If the compositor answers the commit before it reads the request:

    -> xdg_surface.get_toplevel()
    -> wl_surface.commit()
    -> xdg_toplevel.set_fullscreen(nil)
    xdg_toplevel.configure(0, 0, array[0])           a normal window
    -> xdg_surface.ack_configure()
    -> wl_surface.commit()                           shown as one
    xdg_toplevel.configure(1280, 800, array[4])      fullscreen

Wine 11.23 has the same order, so it is neither from pull request 14 nor from us. A maximized window has the same fault, and the same correction.

## The fix

Get the state before the role is given, and ask for it before the first commit. The request that came later stays.

**The state is asked for twice then** (R149). Measured with [state-changes](../../../docs/wine-repro/winewayland-initial-state/README.md): the second request gives no further config in KWin and Weston, and 15 ways to change the state end as they did without the patch.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step24 with --fuzz=0, the driver builds here. No whole build yet |
| L1 | nothing to measure: Windows has no such request |
| L2 | the driver has no tests. user32 win and msg, x86_64, KWin: the same failures with and without the patch, 15 of 91333 and 50 of 30704 |
| L3 | [layered-white.exe](../../../docs/wine-repro/winewayland-layered-white/README.md#the-first-config-2026-12-31), windows that were first shown as normal ones: KWin 5.27 **47 of 150 before, 0 of 150 now**; Weston 13 11 of 25 before, 0 of 25 now; labwc 0.7.1 4 of 25 before and now. Unchanged: popup-place and layered-parts 1 to 14 (the same output as before), splitter 8 of 8, edge-drag 8 of 8, on-screen 9 of 9, all-stress (KWin), dialog-owner 13 of 13, owner-circle 5 of 5 (Weston) |
| L4 | not run |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- labwc 0.7.1 sends a config without a state first, even if it was asked in time. It has no animation there. Nothing to correct in Wine.
- KWin 6.8.4 and Hyprland weren't measured.
- KWin may have other animations when a window opens or closes, a fade for example. They are a setting of the desktop and stay.

## Notes for a Wine bug report

A program creates a popup of the size of the screen, shows it and destroys it, again and again. In KWin it sometimes flies in from the middle or the lower right instead of being there at once. WAYLAND_DEBUG=1 shows that the fullscreen state is requested after the first commit.
