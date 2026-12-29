# What if an image fails, or the window changes while one is on its way?

For Codex's twelfth review, R79, R80 and R84. Both programs need a build with [winewayland-present-test](../../../patches/debug/winewayland-present-test/README.md), which holds an image back or lets it fail.

    x86_64-w64-mingw32-gcc -O2 -Wall -o present-race.exe present-race.c -lopengl32 -lgdi32
    export WINUM_PRESENT_TEST=/tmp/present
    DISPLAY=:N python3 present-race.py wine present-race.exe Z:/tmp/present
    x86_64-w64-mingw32-gcc -O2 -Wall -I VULKAN-HEADERS -o present-overlap.exe present-overlap.c
    wine present-overlap.exe Z:/tmp/present

## present-race.c, present-race.py

A green OpenGL child is larger than its blue parent. "outside": green points outside of the parent. "missing": points inside that aren't green. Weston with the x11 backend in Xvfb, llvmpipe, 2026-12-28:

| Case | step5, outside | step5, missing | [step6](../../../patches/candidates/winewayland-client-clip-v2/README.md) |
| --- | --- | --- | --- |
| two images | 0 | 0 | right |
| the third has another size and fails | 0 | 0 | right |
| then the parent is made smaller | **45000** | 0 | right |
| and larger | 0 | 8200 | right |
| images again | 0 | 0 | right |
| fails with the same size, the parent is smaller | **48000** | 0 | right |
| maximized while an image is on its way | 0 | **16800** | right |
| restored while an image is on its way | **20500** | 0 | right |
| the parent is made larger while an image is on its way | 0 | **57600** | right |

step5 4 of 9 (points that are missing after a failed image aren't judged), step6 9 of 9, x86_64 and i686.

An image that fails doesn't happen in normal use here. The last three need no failure, only bad luck with the time.

## present-overlap.exe FILE failed, present-failed.py

Two surfaces of one window, R97 of the [review of step10](../../compatibility/review-step10.md). The first image of the second one fails. KWin 5.27.11, lavapipe, 2026-12-29, x86_64, and the correction also i686:

| Case | step10 | corrected |
| --- | --- | --- |
| the first surface has an image | green | green |
| the second surface was created, it has no image. Only observed | **nothing** | **nothing** |
| the first surface has another image | green | green |
| the first image of the second surface failed | **nothing** | green |
| the second surface has an image | blue | blue |

The second row isn't judged, what Windows shows there isn't measured. It comes from set_client_surface(), which takes the old picture away when a surface is created. Wine 11.23 has the same call, read, not run.

    x86_64-w64-mingw32-gcc -O2 -Wall -I VULKAN-HEADERS -o present-overlap.exe present-overlap.c -lgdi32
    DISPLAY=:N python3 present-failed.py wine present-overlap.exe Z:/tmp/present failed

## present-overlap.c

Two swapchains of one window, the old one gives its image later than the new one. Vulkan allows that. **Mesa 25.2 doesn't take the image of the old one** (VK_ERROR_OUT_OF_DATE_KHR), x86_64 and i686, step5 and step6, and the program goes on. lavapipe has one queue, so the two calls can't be in the host at the same time. So the dangerous order wasn't reached. **Not known:** NVIDIA, and drivers with more queues.
