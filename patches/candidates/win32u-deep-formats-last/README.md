# Formats with more than 8 bits per channel come last

**Replaced on 2026-12-30 by [win32u-deep-formats-last-v2](../win32u-deep-formats-last-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, works in Inventor together with the other one, waits for review. Not in patches/series. In step15, with [opengl32-window-format-10-bit](../opengl32-window-format-10-bit/README.md), which has the measurements.

In plain words: a program that doesn't ask for more colors gets the usual kind of picture, as on Windows and as with X11.

Between formats that fit equally well, the one with the lowest number is chosen, and EGL lists 10 bits per channel first. So on Wayland a program that asked for 32 bits of color and no alpha got 10/10/10/2. On Windows 10 it got 8/8/8/8. Now formats with more than 8 bits in a channel come after the others. Within both groups the order of EGL stays.

A program that asks for 10 bits per channel with wglChoosePixelFormatARB() gets them as before: 10/10/10/2 on step14 and step15, and it can draw with it. Checked with a small program on Weston, 2026-12-30.

This changes the numbers of the formats with EGL, on X11 too. They only count within one session, and all processes have the same order.

Validation: as opengl32-window-format-10-bit. The line for ChoosePixelFormat without alpha is the one that needs this patch.

<!-- winum-test: l1 -->
