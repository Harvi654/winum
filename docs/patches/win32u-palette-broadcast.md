# Display palette messages during window activation

<!-- winum-test: l1 -->

Experimental candidate on 144ea4e. See the [standalone measurement](../wine-repro/win32u-palette-broadcast/README.md)
and the [AutoCAD timing evidence](https://github.com/Harvi654/winum/blob/8987124/docs/patches/winewayland-remote-gl-clip.md).
The startup thread waited for four WM_PALETTEISCHANGING replies for two
seconds each after Esc. The trace did not identify every recipient.

Wine 11.23 set_active_window asks a newly activated window for a palette.
A positive reply triggers a serial broadcast. Skip that query if the
screen DC reports nonzero raster capabilities without RC_PALETTE. Release
the DC before sending messages. No cache, app rule or timeout change.
Keep the old path if the DC or capability lookup fails. Check the cost
of obtaining the DC, real palette displays and activation reentrancy in
review. No behavior on a palette device was measured.

| Check | Evidence |
| --- | --- |
| Windows 10 MEASURE | Both widths, 32 bpp, RC_PALETTE clear, ten active transitions without either message |
| [Standalone L1](https://github.com/Harvi654/winum/actions/runs/50321031532) | Windows 10 offline VM, x86_64 and i686 passed at 264edca. Both reported queries=0, changes=0, failures=0 and exit 0. |
| Wine tests | 2026-12-18, 264edca, both widths. Vanilla and baseline failed both new assertions as expected. The candidate passed palette. [L2 comparison](https://github.com/Harvi654/winum/actions/runs/50321031532/job/155276356758) failed on ten unexpected todo successes per width in user32.msg. |
| CAD trial | Combined build passed at 264edca. Desktop check pending. |
| Independent review | Pending |

On 2026-12-19 v2 updates only existing msg expectations. The minimized
restore sequence now matches, and two popup sequences can reach
WM_ACTIVATEAPP without WM_QUERYNEWPALETTE. Both sides of L2 get the
same tests. The standalone palette assertions and win32u code are
unchanged. Paired verification remains pending.

For upstream, report the generic activation test separately from the
application timing. Do not assume every slow exit has this cause.
