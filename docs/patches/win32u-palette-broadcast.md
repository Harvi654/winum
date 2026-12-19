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
| [v2 L0 and L2](https://github.com/Harvi654/winum/actions/runs/50421967309/job/155598832281) | 2026-12-19, 7423c70. Package passed. 86 units, zero regressions, four improved units (msg and palette on both widths), eight check-count changes. |
| AutoCAD L4, targeted | 2026-12-19, 264edca on 144ea4e with remote GL and clipping overlays. KDE Plasma 6 native Wayland, acad-wl, ANGLE GL and WebView2 EmulateModeset. Drawing D3D backend unconfirmed for this run. No reported stalls on open, Esc, Command Line click or close. |
| Other consumer and extended smoke | Pending |
| Independent review | Pending |

On 2026-12-19 v2 updates only existing msg expectations. The minimized
restore sequence now matches, and two popup sequences can reach
WM_ACTIVATEAPP without WM_QUERYNEWPALETTE. Both sides of L2 get the
same tests. The standalone palette assertions and win32u code are
unchanged.

The combined trial recorded one Esc with 40 seconds of follow-up. The
previous trace had 14 palette timeouts before Esc (28,001 ms) and four
in the following ten seconds (8,000 ms). The trial had zero palette
replies or timeouts in all three intervals. No incomplete FBO or protocol
matches. The registry was restored and the launcher exited successfully.

Command Line still flashes at screen center on every Esc. Track this
separately under CAD issues 4 and 9. Check window coordinates and
Wayland role transitions before assigning a cause.

For upstream, report the generic activation test separately from the
application timing. Do not assume every slow exit has this cause.
