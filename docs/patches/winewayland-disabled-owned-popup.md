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

L0, paired L2, KWin role checks, physical KDE, AutoCAD, other consumer
and independent review pending. Keep the known menu activation mismatch
visible. No claim about shutdown or bitmap alpha.
