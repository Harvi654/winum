# A shared picture can't be opened (R163)

[import-failed.c](import-failed.c) has a window, and a second process draws into it with OpenGL: three green frames, then blue ones that fail, then a blue one that is right. First the import fails in the process that draws, then in the one of the window. [present-failed.py](../winewayland-present-race/present-failed.py) looks at the screen. Right is: the last good picture stays, and the next good one is shown.

Needs a build with [win32u-gl-import-test](../../../patches/debug/win32u-gl-import-test/README.md), which reads a file to know whose import should fail:

    x86_64-w64-mingw32-gcc -O2 -Wall -o import-failed.exe import-failed.c -lopengl32 -lgdi32
    echo none > /tmp/import; export WINUM_IMPORT_TEST=/tmp/import
    DISPLAY=:N WAYLAND_DISPLAY=... ../winewayland-present-race/present-failed.py wine import-failed.exe Z:/tmp/import      in a compositor that runs in the X server :N

2027-01-01, Weston 13 (x86_64) and KWin 5.27.11 (i686), the same in both:

| | step30 | with [win32u-swapchain-import-failed](../../../patches/candidates/win32u-swapchain-import-failed/README.md) |
| --- | --- | --- |
| the process that draws: one fails, then seven more | **black** | the last green one stays |
| then one that is right | shown | shown |
| the process of the window: one fails, then seven more | the last green one stays | the same |
| then one that is right | shown | shown |

**Corrected 2027-01-01 (R173):** this page said that eight failures show that each of the three images was given back. They don't: the image with the lowest number is taken first, so it was the same one each time. [images-report.py](../winewayland-inventor/images-report.py) counts it in the log: image 0 was taken 24 times, queued 16 times, given back 8 times by the process that draws and 16 times by the other one. Nothing is left over, one swapchain was enough.

## Both fail, 2027-01-01

R170: the import fails, and the image can't be given back either. With `twice` after the file the program does that, and [fault.c](../wayland-k1/fault.c) refuses the mutex. Put `env LD_PRELOAD=.../fault.so` in front of present-failed.py. Right is: the picture stays as long as one of the three images is left, and the next good one is shown. What is seen with a new swapchain isn't judged, it has no picture.

| | [version 1](../../../patches/candidates/win32u-swapchain-import-failed/README.md) | [version 2](../../../patches/candidates/win32u-swapchain-import-failed-v2/README.md) |
| --- | --- | --- |
| one fails | the last green one stays | stays |
| the second and the third | **black in Weston,** black after the second in KWin | stays |
| the fourth | black | stays, a new swapchain is made |
| the fifth to the eighth | now green, now black in KWin | black |
| then one that is right | shown | shown |
| swapchains in all | 9 | 3 |
| the longest SwapBuffers() | 86 ms | 89 ms |

86 to 97 ms is also the longest without a second failure, so nobody waits for an image.

**Without a graphics card.** The machine has none, and images can't be shared there. A local stand-in, which isn't in the repository, carried the points from one process to the other through the shared file. So this shows what Wine does with a failure, not when a real driver fails.
