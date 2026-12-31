# No old config after a newer one

Status: **trial**, waits for review. Not in patches/series. In step9.

In plain words: the desktop tells a window its size with numbered messages, and the window confirms them. Wine could confirm number 14 and then number 13. That is forbidden, and a strict desktop closes the whole program for it.

## The problem

Found with [layered-white.exe](../../../docs/wine-repro/winewayland-layered-white/README.md) in Weston 13 on 2026-12-28, not reported by a user. The program was gone after 3 pictures, with step8 and with the first version of the other two patches:

    xdg_surface@34.configure(13)
    xdg_surface@34.configure(14)
    -> xdg_surface@34.ack_configure(14)
    -> xdg_surface@34.ack_configure(13)
    wl_display@1.error(xdg_wm_base@15, 4, "Wrong configure serial: 13")

The thread of the window works on 13 while another thread flushes the window for the first time and acknowledges 14. wayland_surface_reconfigure_xdg() is the same in Wine 11.23, so it isn't from pull request 14. KWin 5.27 doesn't complain. Hyprland was not tried.

## The fix

A config that is older than the acknowledged one is dropped.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here. The whole build is step9 |
| L2 | together with win32u-layered-first-picture, see [there](../win32u-layered-first-picture/README.md#validation) |
| L3 | layered-white.exe in Weston: before the end after 3 to 5 pictures in all runs, with this 800 rounds passed |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Notes for a Wine bug report

A program creates a popup of the size of the screen, shows it and destroys it, again and again. In Weston it ends with "Wrong configure serial" after a few rounds.
