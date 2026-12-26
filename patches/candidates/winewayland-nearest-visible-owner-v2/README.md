# Owned windows follow their nearest visible owner, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-3. It replaces
[v1](../winewayland-nearest-visible-owner/README.md), which stays as it was reviewed, and goes on top of krokosik's
winewayland-unmanaged-owned-popup-v2 (pull request 14).

In plain words: on Wayland a small panel is a part of the window it belongs to. If that window is hidden, the
panel disappears with it, although for the program it is still there. v2 looks for a new place for it whenever its
owner is shown or hidden, and draws it there again.

## Measured, 2026-12-26

[owners.c](../../../docs/wine-repro/winewayland-owned-shadows/README.md), container, x86_64. A main window owns a panel, the panel owns a popup.
Derived from the Wayland requests: does the popup have contents and a visible parent?

| step | pull request 14 | v1 | v2 |
| --- | --- | --- | --- |
| hidden: main hidden, the popup stays | own window, seen | **not seen** | own window, seen |
| hidden: main shown again | own window | own window | part of main |
| later: panel shown after the popup | own window | part of main | part of the panel |
| later: panel hidden | **part of the hidden panel** | **part of the hidden panel, empty** | part of main, seen |
| later: panel shown again | own window | **part of main, but empty** | part of the panel, seen |
| newowner: another owner is set | follows after the next change of the frame | the same | the same |
| disabled main window, popup with caption | own window | the same | the same |
| activate, main moved | own window | part of main | part of main |

shadows.c: one window of its own (right) in all five combinations that were run, as with v1.

What the program sees is the same with v1 and v2 in all seven cases: which window is active, in the
foreground, enabled, and which one is under the middle of the popup.

## Open

- Whether an owned popup stays visible when its owner is hidden or minimized has to be measured on Windows
  with owners.exe. Here the popup stays visible for the program in both cases. Minimized it is not on the
  screen, as its parent isn't.
- Modality: checked only that a disabled owner doesn't change the kind of a dialog with a caption. The rules for activation are those of pull
  request 14. The probes of A05, A07 and A08 follow with the combined build.
- Inventor and AutoCAD.

<!-- winum-test: l3-only: Wayland roles, no Windows counterpart -->
