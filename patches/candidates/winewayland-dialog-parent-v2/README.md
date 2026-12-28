# A dialog stays above its owner, v2

Status: **trial**, waits for review. Not in patches/series. In step6. After winewayland-release-after-drag-v2. [v1](../winewayland-dialog-parent/README.md) says what it is for, and stays as it was reviewed.

## Why v2

Codex's twelfth review, R85 and R86.

- **R85, not confirmed:** the windows between a dialog and the main window may get or lose a caption, be hidden or shown, and the dialog isn't told. Five such cases are in [dialog-owner](../../../docs/wine-repro/winewayland-dialog-owner/README.md) now. step5 has all 13 right, v2 too. v2 doesn't depend on it any more: the driver keeps the nearest owner of each window and finds the parent from that.
- **R86, read in the source:** a surface that was destroyed kept its link to the parent, and the parent could be freed. Now the link is taken away first. No crash was seen with v1.
- **Found while testing R86, measured:** two owned windows without a caption change places, so that the owner becomes the owned one. For a moment each lies on the other, a protocol error that **ends the program**. [owner-circle.exe](../../../docs/wine-repro/winewayland-dialog-owner/README.md): step5 ends after the first of 5 cases, v2 has **5 of 5**, x86_64 and i686. The code that makes these surfaces is older than this patch.

owner-stress.exe with one and with four threads: see [winewayland-window-info](../winewayland-window-info/README.md).

## Open

The points of v1.
