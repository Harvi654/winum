# 10-bit window formats without alpha are 32-bit

Status: **trial**, works in Inventor, waits for review. Not in patches/series. In step15. Goes after `opengl32-window-format-color-bits.patch` of the series, and with [win32u-deep-formats-last](../win32u-deep-formats-last/README.md).

In plain words: a program can ask in two ways which kind of picture it may draw with OpenGL. On Wayland the two ways gave different answers, and Inventor takes that as a graphics card that can't do ray tracing.

## The problem

Inventor 2027 on step14, DirectX 12, KDE on Wayland, AMD RX 9060 XT, 2026-12-30: GPU ray tracing is gray in the options. The same prefix has it with X11.

**On step15 the option is there and ray tracing draws on the GPU,** 2026-12-30, on a copy of the same prefix. So one of the two patches, or both, is what Inventor needed. The calls Inventor made weren't traced. On X11 the option was gray for the same reason until 2026-11-06, with 8 bits per channel. See [the page of that patch](../../../docs/patches/opengl32-window-format-color-bits.md).

**Measured here** with [measure.c](../../../docs/wine-repro/opengl32-pixel-format-alpha/README.md), which makes the calls of Inventor's check, llvmpipe on Weston:

| | Windows 10 | step14 | step15 |
| --- | --- | --- | --- |
| ChoosePixelFormat, color 24, alpha 8 | 8/8/8/8 | **10/10/10/0**, color 30 | 8/8/8/8 |
| then wglChoosePixelFormatARB, alpha 8 | the same | another one, 8/8/8/8 | the same |
| then SetPixelFormat with it | works | **fails** | works |
| ChoosePixelFormat, color 24, alpha 0 | 8/8/8/8 | 10/10/10/0 | 8/8/8/8 |
| ChoosePixelFormat, color 32, alpha 0 | 8/8/8/8 | 10/10/10/2 | 8/8/8/8 |

EGL on Wayland offers window formats with 10 bits per channel. GLX, which the project sets for Inventor on X11, had none in the measurement on the RX 6400. A format without alpha came with a size of 30 bits, which is nearer to 24 than 32, and the color counts before the alpha.

## The fix

Such a pixel has 32 bits, 2 of them unused, and is described so. It is the rule that Windows was measured to have for 8 bits per channel. The other patch keeps 10-bit formats behind the 8-bit ones. Without it this one alone gives 10/10/10/2 to who asks for no alpha.

## Validation

| Level | |
| --- | --- |
| L0 | builds here, x86_64 and i686 |
| L1 | the test of the earlier patch, `test_choosepixelformat_alpha`, 0 failures on Windows 10 on 2026-11-06. On Weston: **step14 4 failures of 44, step15 0**, x86_64 and i686 |
| L2 | [foreign.c](../../../docs/wine-repro/win32u-gl-foreign-window/README.md): 9 cases as with step14. Wine's own opengl32 tests weren't run |
| L4 | Inventor 2027, step15, DirectX 12, KDE on Wayland, AMD RX 9060 XT, 2026-12-30, two runs of 297 and 121 s, exit code 0: the option is on, a part is ray traced to the end and the panel says GPU. DirectX 11, AutoCAD on step15 and NVIDIA: open |

<!-- winum-test: l1 -->

## Open

- What Windows says of a 10-bit window format without alpha **[?]**. The driver that was measured has none.
- Memory DCs keep 30, as with the earlier patch.
