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

There are three images, so after eight failures in a row each of them had been given back.

**Without a graphics card.** The machine has none, and images can't be shared there. A local stand-in, which isn't in the repository, carried the points from one process to the other through the shared file. So this shows what Wine does with a failure, not when a real driver fails.
