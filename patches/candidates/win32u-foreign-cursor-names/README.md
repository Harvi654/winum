# The names of a cursor of another process

Status: **trial**, in step19 and step20. Not in patches/series. The test in user32 is in [version 2](../win32u-foreign-cursor-names-v2/README.md), with the same code. Applies after [win32u-cursor-foreign-process](../../../docs/patches/win32u-cursor-foreign-process.md).

In plain words: over the Home page of Inventor the mouse is a white arrow, over the rest of the program it is the black one of the desktop. It should be the same arrow.

## The problem

Reported by the maintainer on 2026-12-31 with a video, and there since the released patch for foreign cursors. Before that patch no mouse was seen over the page at all.

The Home page is a window of another process (WebView2). The Wayland driver asks for the name of a cursor. If it is a known one of the system, the compositor draws its own, from the theme of the desktop. For a cursor of another process win32u returned the image without a name, so the driver drew the image that Wine has.

**Measured** with [cursor-foreign](../../../docs/wine-repro/winewayland-cursor-lost/README.md) in labwc: the arrow and the hand of another process are images without the patch, and shapes of the compositor with it.

## The fix

The names of the module and of the resource are published with the image.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step18 with --fuzz=0, win32u builds here. The build is step19 |
| L1 | **measured on Windows 10 and 11, 2026-12-31:** another process gets the same names as the own one, 24 of 24 cases on each ([cursor-names](../../../docs/wine-repro/windows-measure-cursor-names-2026-12-31/README.md#results)). Wine with the patch too. The Wine test is in version 2 |
| L2 | user32 cursoricon, x86_64: no failure, before and after |
| L3 | cursor-foreign: 25 looks in labwc 0.7.1 (x86_64) and in KWin 5.27.11 (i686). KWin 5.27 has no shapes, so it can't show the difference |
| L4 | Inventor 2027, step19, KDE Plasma 6.8.4, radv, 2026-12-31: **the arrow is the same everywhere now** (the maintainer). Exit 0, 330 images. DirectX 11 or 12 wasn't noted. AutoCAD 2027 with step20: as before |

<!-- winum-test: l3-only: cursor-names was run on Windows, the test in user32 is in version 2 -->

## Open

- That the mouse sometimes isn't seen in Inventor is another question. This patch isn't meant to change it.
- A cursor that a program made itself, or copied, has no name and stays an image.
