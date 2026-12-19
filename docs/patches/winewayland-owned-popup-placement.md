# Active owned windows on Wayland

<!-- winum-test: l3-only: winewayland.drv surface roles have no Windows counterpart. The Win32 placement probe has a Windows 10 reference on both widths. -->

The AutoCAD A menu was centered even though the observed Win32 origin
was (0,28). The strip flashed at center on Esc. Its role changed when
the active window was restacked. See the [reproducer and traces](../wine-repro/winewayland-owned-popup-placement/README.md).

Wine 11.23 winewayland.drv/window.c checks activation first in
is_window_managed. This can prevent WAYLAND_WindowPosChanged from using
the owner surface even when the owner is present. SWP_NOACTIVATE does
not rule out the calling thread already reporting the window as active.

The trial lets the existing subsurface path handle active borderless
popups and borderless system-menu windows with a real, visible, enabled
owner. Reject a point-based hint, minimized owner, dialog frame, caption,
resize frame, fullscreen, application window or managed owned popup.
Check the owner's local top-level role under the existing lock. The
additional Win32 queries happen before taking that lock. No explicit
activation, input injection, forced coordinates or compositor requests
for focus are added. Check keyboard handoff, transient owner changes,
nested windows and unrelated borderless tools in review.

| Check | Evidence |
| --- | --- |
| [Windows 10](https://github.com/Harvi654/winum/actions/runs/50489041148) | edf2c6c, x86_64 and i686, eight samples each, matching results and exit zero |
| KDE baseline | 264edca, both widths. Strip promoted on restack. Both menus mapped as top-level then subsurface with root active. No protocol matches. |
| Trial L0, paired L2 and KWin probe | Pending. The inherited z-order workflow treats Wayland user32 win and msg as advisory and retains its two known IME exclusions. Inspect the reports. |
| L4 | Pending on the combined KDE trial. Check A placement, menu typing and dismissal, Options modality, Command Line input, repeated Esc, tab switches and other applications. |
| Independent review | Pending |

Keep the candidate out of the release until reviewed and validated.
