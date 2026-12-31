# Windows that own each other, more than 64

Status: **trial**, waits for review. Not in patches/series. In step12. Answers R99 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: windows that lie on each other were checked for a circle, but only 64 of them. With more, a circle was missed and the program ended.

## The problem

wayland_win_data_break_owner_circle() of [winewayland-dialog-parent-v2](../winewayland-dialog-parent-v2/README.md) stopped after 64 steps. **Measured** on step10: with 62 and 63 windows between the two that change places all is well, with 64, 65 and 128 KWin ends the connection.

## The fix

The limit is gone. The review asks for a third answer, "not finished". It isn't needed: every link was made after this function had looked at it, with the same lock held. So the links that exist make no circle, and the walk ends.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [owner-circle](../../../docs/wine-repro/winewayland-dialog-owner/README.md): 0, 61, 63, 64 and 128 windows 5 of 5 each, 0 also i686 |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- No CAD program is known to have such a chain.
- Weston 13 is busy without an end with 61 surfaces in each other, with both builds.
