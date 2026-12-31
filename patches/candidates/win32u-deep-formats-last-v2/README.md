# Formats with more than 8 bits per channel come last, version 2

Status: **trial**, waits for review. Not in patches/series. In step16, with [opengl32-window-format-10-bit](../opengl32-window-format-10-bit/README.md). Replaces [win32u-deep-formats-last](../win32u-deep-formats-last/README.md), answers R122. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: as version 1. It can't fail anymore.

## The problem

Codex asked which of the two patches is needed, and whether the order has to change for every program. **Measured** with Wine's opengl32 test, where the lines in question describe what Windows 10 gave, llvmpipe in KWin, 2026-12-30:

| | ChoosePixelFormat, color 32, no alpha | color 24, alpha 8, and the same with wglChoosePixelFormatARB |
| --- | --- | --- |
| Wine 11.23, no patch of ours | 10/10/10/2, 7 lines fail | 10/10/10/0, 4 lines fail |
| only the description | 10/10/10/2, **7 lines fail** | right |
| only the order | right | 10/10/10/0, **4 lines fail** |
| both | right | right |

So each of them corrects something that the other one doesn't. Which one the check of Inventor needs isn't known, and doesn't have to be.

## The fix

The formats are moved within the list.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L1 | as [opengl32-window-format-10-bit](../opengl32-window-format-10-bit/README.md) |
| L2 | opengl32's opengl.c, x86_64: 2 failures, which Wine 11.23 has too (`test_16bit_bitmap_rendering`), it has 13 |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l1 -->

## Open

- NVIDIA, and a program that draws with 10 bits per channel on purpose.
