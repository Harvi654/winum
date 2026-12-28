# Is the graphics of a child cut at the edges of its parents?

From AutoCAD with step3-edge, 2026-12-28: while the window was made smaller, the drawing stood out of it, and the Start page became visible below. Windows cuts a child at the client area of each parent, measured by Codex on Windows 10 with client-clip and vk-clip (9b6b87c).

[ancestor-clip.c](ancestor-clip.c): a window, in it a panel, in that a child with Direct3D 11. The colour of each point tells its position in the child, so a part that was cut wrongly is seen too, and not only one that isn't cut. The child draws all the time, or stands still.
[ancestor-clip.py](ancestor-clip.py) compares each point of the screen.

    x86_64-w64-mingw32-gcc -O2 -Wall -o ancestor-clip.exe ancestor-clip.c -ld3d11 -ldxgi -lgdi32
    wine reg add 'HKCU\Software\Wine\Direct3D' /v renderer /t REG_SZ /d vulkan /f      or gl
    DISPLAY=:N ancestor-clip.py wine ancestor-clip.exe [other]
    wine ancestor-clip.exe [other] stress

Weston with the x11 backend in Xvfb, Mesa llvmpipe and lavapipe. `+vulkan` shows vkQueuePresentKHR for the second one.

## Results, 2026-12-28

Wrong cases of 18. Before is step3-edge, after has [winewayland-client-clip](../../../patches/candidates/winewayland-client-clip/README.md):

| | before | after |
| --- | --- | --- |
| OpenGL, x86_64 | 11 | 0 |
| Vulkan, x86_64 | 11 | 0 |
| another process, OpenGL, x86_64 | 11 | 0 |
| OpenGL and Vulkan, i686 | not run | 0 |
| OpenGL, x86_64, Weston with scale 2 | not run | 0 |

Before, up to 87139 points were seen outside of the window.

Another process is black without a graphics card, so ANCESTOR_CLIP_BLACK=1 looks for black. That shows where it is cut, not whether the right part of the image is seen.

## step6, 2026-12-28

[winewayland-client-clip-v2](../../../patches/candidates/winewayland-client-clip-v2/README.md): 18 of 18 with OpenGL and with Vulkan, and with another process and OpenGL, each on x86_64 and i686. `stress` right too.

**Another process with Vulkan: 2 of 18**, the same with step4 and step5. None of the points in its area is black. What is seen there instead wasn't looked at **[?]**.
