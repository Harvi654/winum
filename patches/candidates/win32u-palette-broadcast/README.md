# Display palette activation

The test appears first in win32u-palette-broadcast.patch. Apply the
user32 portion to an unmodified Wine 11.23 tree to check the baseline.
The independent palette test activates a second top-level window and
returns TRUE if queried. Its direct notification control is deliberate.
The reference is in docs/wine-repro/win32u-palette-broadcast.

The test and fix share one patch. test-palette.yml checks vanilla plus
the test, then compares the release collection with the same test against
the collection plus the full patch. The separate package includes the
remote GL and clipping overlays from ac9f5f3 and e01445d for CAD. Use
scripts/palette-trial.sh with a new directory and package to reproduce
the trial order. Never copy those overlays into the release implicitly.
Windows L1, paired L2 and the targeted AutoCAD check passed. See the
[validation record](../../../docs/patches/win32u-palette-broadcast.md)
for the remaining smoke tests and independent review.
