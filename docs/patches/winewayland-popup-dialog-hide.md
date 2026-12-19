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

## Cancel reference and baseline

The 29c303c probe produced byte-identical Windows 10 offline VM results
on x86_64 and i686. Both exited 0 with ten samples. In hidden-live the
strip remained visible and active at 120,440, with root/strip enabled
1/1 or 0/1 respectively. The maintainer saw no centered strip.

On KDE Plasma 6 with d2569db, both architectures matched all ten Win32
samples and exited 0 without protocol matches. In both orders, the strip
changed from sub to top between mapped and hidden-live, then back to sub
before return. The maintainer observed the misplaced white strip. This
reproduces the Cancel symptom despite matching Win32 fields. Check both
the driver transitions and physical placement on the candidate.

## Candidate 2c34475

The [paired trial](https://github.com/Harvi654/winum/actions/runs/50529789772)
built the package. X11 (58 units) and the Wayland comparator reported zero
regressions with four advisory Wayland units not comparable. KWin Cancel
strip top requests went from four to zero on each width. Move and modal
checks passed. The candidate job failed the existing application-menu
activation assertion, also differing from Windows in the baseline.

Physical KDE, both widths and both enable orders, kept the strip as a
subsurface with no protocol matches. **Activation regression** in hidden-live
on both widths and orders: active=root instead of active=strip on Windows
and d2569db. The CI role assertion did not cover this value. Do not promote
on the visual result alone.

In AutoCAD the first Cancel no longer flashed the command strip. Nine
file-sized dialog mappings, zero strip top requests. A gray background
flash was reported at first Open and around the sixth. Cases 1, 4, 5 and
6 had identical remote bound counts (12 visible, zero empty or unavailable
at Open). The process exited normally before watch completion. This run
did not capture the intermittent long exit. Other consumer and independent
review remain pending.
