# Several threads show a picture in the same window of another program

For R188 of the [review of step37](../../compatibility/review-step37.md). The patch is [win32u-gl-shared-drawable](../../../patches/candidates/win32u-gl-shared-drawable/README.md).

[crowd.c](crowd.c) opens a window, and a second process draws into it with OpenGL from several threads at once:

- **own:** each thread has its own context.
- **bare:** only the first thread has one, the others call SwapBuffers() without. Windows allows that.

Without a file name each thread shows 60 frames, and nothing fails on purpose. With one, each shows a single frame, holds its image for 400 ms and then can't import it. That needs the test build of [win32u-gl-import-failed](../win32u-gl-import-failed/README.md), where the word "slow" in the file adds the wait before the import fails.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o crowd.exe crowd.c -lopengl32 -lgdi32
    wine crowd.exe bare 4
    WINUM_IMPORT_TEST=/tmp/hook wine crowd.exe bare 4 Z:/tmp/hook

## Results, 2027-01-02

x86_64, Weston without a screen and without a graphics card, the images are carried by a stand-in. One run each, if nothing else is said.

| | threads | step34 | step35 | step37 | step38 |
| --- | --- | --- | --- | --- | --- |
| own, nothing fails | 2 | | | right, 120 frames | |
| own, no import works | 4 | | right | right | |
| bare, nothing fails | 2 | | | right, 120 frames | |
| **bare, nothing fails** | 4 | **none comes back** | **none comes back** | **none comes back** | right, 240 frames |
| **bare, no import works** | 4 | | right | **three of four come back** | right |

- **With a context of its own** each thread gets its own drawable and its own swapchain: the trace has four swapchains for four threads. They never wait for each other's images.
- **bare, no import works:** the fourth thread waits for an image. The other three give theirs back, and since step36 that wakes nobody. It is not woken by another good frame either.
- **bare, nothing fails** is another fault and older: two threads use the one swapchain at the same time, without a lock.
- In step38 they come one after another, so the slowest of the four has waited 1.6 seconds for the four failures of 0.4 seconds.

Not looked at **[?]**: what the picture of a thread without a context looks like, and how Wine 11.23 does it, which can't draw into the window of another process in this way.
