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

step26, 2027-01-01: 9 of 9, in Weston and in KWin 5.27.11, x86_64 and i686. Its source needs [version 2 of the test patch](../../../patches/debug/winewayland-present-test/winewayland-present-test-v2.patch).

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

step26: 4 of 4, x86_64 and i686, with the same picture in the row that isn't judged.

The second row isn't judged, what Windows shows there isn't measured. It comes from set_client_surface(), which takes the old picture away when a surface is created. Wine 11.23 has the same call, read, not run.

    x86_64-w64-mingw32-gcc -O2 -Wall -I VULKAN-HEADERS -o present-overlap.exe present-overlap.c -lgdi32
    DISPLAY=:N python3 present-failed.py wine present-overlap.exe Z:/tmp/present failed

## present-overlap.c

Two swapchains of one window, the old one gives its image later than the new one. Vulkan allows that. **Mesa 25.2 doesn't take the image of the old one** (VK_ERROR_OUT_OF_DATE_KHR), x86_64 and i686, step5 and step6, and the program goes on. lavapipe has one queue, so the two calls can't be in the host at the same time. So the dangerous order wasn't reached. **Not known:** NVIDIA, and drivers with more queues.

## present-two.exe, present-two.py

R115 of the [review of step15](../../compatibility/review-step15.md). Two swapchains of two windows in one vkQueuePresentKHR(). One image is good and the first one of a new surface, the other one is right, of an old swapchain, of another size, or of a window that is gone. With and without pResults, and in both orders. KWin 5.27.11, lavapipe, 2026-12-30:

| | good image on the screen |
| --- | --- |
| step10 | 16 of 16 |
| **step15** | **13 of 16**. Without pResults: an old swapchain in both orders, a window that is gone when the good one is first |
| step16 and step26, x86_64 and i686 | 16 of 16 |

    DISPLAY=:N python3 present-two.py wine present-two.exe

It needs no build with a test patch. present-failed.py does, without one it says INVALID ("the image didn't fail"). Since 2026-12-30 both judge the picture at its place in the window, found by a yellow square, and not only by the number of points.
