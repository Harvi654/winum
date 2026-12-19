# Keep an owned strip in place during a modal dialog

<!-- winum-test: l3-only: Wayland surface roles have no Windows API equivalent. Win32 observations come from the offline VM. -->

AutoCAD Start Open can center the command strip behind the file dialog.
The main window owns the strip and the strip owns the dialog. Drawing
Open and Save As used the root as owner in one unaffected run. Save As
has varied across runs.

On 2026-12-19 the [modal probe](https://github.com/Harvi654/winum/actions/runs/50519424525)
at 4665a19 returned identical Windows 10 x86_64 and i686 results, ten
samples and exit 0 each. Both cases kept the visible strip at 120,440.
It stayed at the bottom on screen. Activation passed from strip to dialog
to root. KDE Plasma 6 on 2b0f1e5 matched the Win32 fields on both widths,
but the strip also appeared in the center. Both strips became toplevels
while disabled before the dialog existed. The strip owning the dialog
remained a toplevel through restack. The other returned to a subsurface
by the mapped sample. No protocol matches.

The active disabled-owner check can promote the strip before mapping.
The managed owned-popup check can keep it there afterwards. Preserve
only a live attachment with the same owner and generation. No change
to HWND ownership, focus or the framed dialog. Review ordering against
other managed popups and teardown during modality.

## Trial d2569db

[Run 50520123223](https://github.com/Harvi654/winum/actions/runs/50520123223)
built the package. Paired comparison reported no regressions in 58 X11
units or the comparable Wayland units (four advisory, one known flaky
change). On both architectures KWin strip top requests went from six to
zero. Both framed dialogs remained toplevels. The candidate job failed
the existing application-menu activation check, also observed on baseline.

On physical KDE both probe widths matched Windows visually with zero exit
and no protocol matches. In AutoCAD the strip no longer remained centered
during Start Open, drawing Open or Save As. The first Start Cancel still
flashed. Driver D5 switched from sub to top at y=1010 with flags 0x3c17,
2050 ms after D6 mapped. The second Start dialog did not show this change.
Observer W2 was enabled again before W1 in consecutive samples. The two
clocks are independent. Verify the strip style and dialog teardown order
before relaxing either disabled-state check.

Repeated Start Open/Cancel sometimes briefly exposed gray behind the
dialog. No compositor frame capture identifies the cause. Other consumer,
independent review and the remaining activation discrepancy are open.

The second, normally closing run reproduced one promotion among 21
file-sized dialogs. Both first Cancel traces showed promotion 2 ms after
hide with the strip enabled, 10–11 ms before dialog destruction. See the
[comparison](../wine-repro/winewayland-owned-popup-placement/README.md#first-cancel-comparison-on-d2569db).
This transition alone cannot account for the difference in shutdown time.
