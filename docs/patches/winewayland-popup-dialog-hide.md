# Keep the command strip anchored during Cancel

<!-- winum-test: l3-only: Wayland roles have no Windows API equivalent. Check placement separately on Windows. -->

The earlier modal test destroyed the dialog before re-enabling its owner.
On each of two KDE runs the first Cancel promoted the strip at hide +2 ms,
while the strip was enabled and the dialog still existed. The visible
symptom was a brief centered strip. Subsequent closes did not promote it.

The incremental trial retains the disabled-pair rule. With an enabled
strip, require an existing attachment, unchanged geometry, a visible
non-minimized real owner, at least one hidden managed owned window and
no visible managed owned window. No timer or application-specific geometry.
Visibility checks run outside the window data lock. Review races during
destruction, hidden long-lived windows, and the extra list walk.

[Cancel probe](https://github.com/Harvi654/winum/actions/runs/50529679802)
extends the interval between hide and destroy to sample both enable orders.
The original Windows modal test passed visually. Extended Windows, paired CI,
desktop placement, repeated Start Open, drawing controls, other consumer
and independent review are pending. A passing candidate without a failing
baseline does not demonstrate coverage. No shutdown or repaint fix claimed.
