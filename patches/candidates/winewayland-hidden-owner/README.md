# A window whose owner is never shown

**Replaced on 2026-12-30 by [winewayland-hidden-owner-v2](../winewayland-hidden-owner-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, right in AutoCAD, waits for review. Not in patches/series. In step13. Answers N1, R103 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: some menus open from a tiny window of 1x1 that lies at the button. That window belongs to another one that is never shown, so Wine didn't know where it belongs, and the compositor put it in the middle of the screen.

## The problem

AutoCAD 2027: the menus for the scale and the workspace in the status bar open near the middle of the screen. step11-trace, 2026-12-29, the same for all six openings:

    own window 1x1 at 1706,1012  style 0x16080000 flags 00001837
        managed=1 reason=ACTIVE ex_style=00080000 owner=yes active=itself

So it has an owner. is_window_managed() has a rule for windows with an owner, no caption and no sizing frame: they are placed by the program, also when they are active. But the rule needs an owner that is **visible**, and this one has none.

WPF gives such an owner to each window with ShowInTaskbar=false. [Our own WPF program](../../../docs/wine-repro/winewayland-popup-place/README.md#a-wpf-program) gets the same style, ex_style and flags, and is wrong in the same way. That AutoCAD uses WPF for it is a conclusion from that, its files weren't looked at.

A second fault with the same reason: if the small window isn't activated, it wasn't shown at all (case d of the review, for windows with a hidden owner).

## The fix

If a window of that kind has only hidden owners, it becomes a part of the toplevel of the same process that lies below its corner. win32u looks at the same point for a window without an owner. It stays with that toplevel until one of the two is hidden. If the one below is hidden first, the window becomes one of its own.

Not changed, as the review asked: the rule for activated windows without an owner, and nothing depends on the size 1x1. The owner that programs see is the same as before.

## Validation

| Level | |
| --- | --- |
| L0 | the series of step13 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here |
| L2 | dialog-owner 13 of 13, on-screen 9 of 9, edge-drag 8 of 8, owner-circle 5 of 5, owner-stress with 4 threads without an error, x86_64. The tests of Wine weren't run |
| L3 | [popup-place](../../../docs/wine-repro/winewayland-popup-place/README.md) p, q and r, x86_64 and i686, and the WPF program: right, before all wrong or not shown. a to o as before |
| L4 | **AutoCAD 2027 on step14, 2026-12-30, KDE, AMD:** the windows appear where they belong, as the maintainer says. Inventor 2027 on step14, DirectX 12: nothing new |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- Outside of every window of the program nothing changes: active it is placed by the compositor, not active it isn't shown.
- A part is always above the window that it lies on, and moves along with it. On Windows a window with a hidden owner can go behind. Seen for windows with a visible owner in the same way.
- After the window below was hidden and shown again, the other one stays a window of its own and can be behind it (case t), as before the patch.
- Windows without any owner that are activated (b, e, j, l, m) and one above the screen (h) are as before.
