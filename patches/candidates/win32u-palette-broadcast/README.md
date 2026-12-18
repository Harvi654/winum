# Display palette activation

The test appears first in win32u-palette-broadcast.patch. Apply the
user32 portion to an unmodified Wine 11.23 tree to check the baseline.
The independent palette test activates a second top-level window and
returns TRUE if queried. Its direct notification control is deliberate.
The reference is in docs/wine-repro/win32u-palette-broadcast.
