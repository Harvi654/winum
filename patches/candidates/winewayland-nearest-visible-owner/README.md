# Shadows shown before their panel become windows of their own

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-2. Goes on top of krokosik's
winewayland-unmanaged-owned-popup-v2 (pull request 14), which solved the other order.

In plain words: with Wayland a program cannot place its own windows, only parts of a
window it has. The narrow shadows around a panel were made parts of it only when the panel was on
the screen already. Shown a moment earlier, they became four separate windows, and the desktop put
them all in the middle: the cross at Extrude and Hole.

## Fix

Use the nearest visible owner to decide whether a window is placed by the application, and as its parent.
A window without any visible owner is handled as before.

## Measured, 2026-12-26

[shadows.c](../../../docs/wine-repro/winewayland-owned-shadows/README.md), container, x86_64. Windows of their own (1 is right, the main window):

| shown | winum-11.23-2 | pull request 14 | with the patch |
| --- | --- | --- | --- |
| panel first, activated | 5 | 1 | 1 |
| shadows first, activated | 7 | 6 | 1 |
| panel never shown, activated | 5 | 6 (pr14-core 5) | 1 |
| each without activation | 1 | 1 (measured with pr14-core only) | 1 |

Counted are calls, so a window that changes its kind counts twice. In the case "never shown, not
activated" the four were parts of the hidden panel and so could not be seen; now they are parts of the main window.
The pattern of the first unpatched case, own for some 50 ms and then a part, is the one of Inventor. That Inventor's shadows are shown with
activation is not measured yet; window-report.py now prints the flags.

## Open

- Inventor with the patch.
- If a visible owner is hidden later, the windows it owns vanish with it. Not looked at.

<!-- winum-test: l3-only: Wayland roles, no Windows counterpart -->
