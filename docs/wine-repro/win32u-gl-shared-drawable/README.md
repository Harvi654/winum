# Several threads show a picture in the same window of another program

For R188 of the [review of step37](../../compatibility/review-step37.md), and R195, R197 and R198 of that of [step38](../../compatibility/review-step38.md). The patch is [win32u-gl-shared-drawable-v2](../../../patches/candidates/win32u-gl-shared-drawable-v2/README.md).

[crowd.c](crowd.c) opens a window, and a second process draws into it with OpenGL from several threads at once:

- **own:** each thread has its own context.
- **bare:** only the first thread has one, the others call SwapBuffers() without. Windows allows that.

Without a file name each thread shows 60 frames, and nothing fails on purpose. With one, each shows a single frame, holds its image for 400 ms and then can't import it. Options:

- **resize:** five seconds in place of 60 frames. The window changes its size every 30 ms, and is minimized and restored now and then.
- **nested:** the window answers slowly, and a message is sent to the first thread meanwhile. Its handler calls SwapBuffers() too.
- **cross:** the handler sends a message to the second thread in place of that. This one draws too, and looks at its messages after each frame.

Threads that come back, calls that return TRUE and pictures are three things, and counted apart (R198). **The pictures aren't measured,** and the output says so. TRUE only means that Wine returned TRUE. It does that for an image that can't be imported too.

A file name needs the test build of [win32u-gl-import-failed](../win32u-gl-import-failed/README.md), where the word "slow" in the file adds the wait before the import fails.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o crowd.exe crowd.c -lopengl32 -lgdi32
    wine crowd.exe bare 4
    wine crowd.exe bare 4 resize
    wine crowd.exe own 1 resize nested
    wine crowd.exe bare 2 resize cross
    WINUM_IMPORT_TEST=/tmp/hook wine crowd.exe bare 4 Z:/tmp/hook

## Results with a window that changes its size, 2027-01-02

The same computer. "Left" are swapchains that were opened and never destroyed, from the trace of d3dkmt. One is right for each drawable, it is the one in use.

| | Wine 11.23 | step35 | step38 | step39 |
| --- | --- | --- | --- | --- |
| bare 4 resize | the calls without a context return FALSE | **ends with a failed assertion,** two threads destroy the same swapchain | right, 1 left | right, 1 left |
| own 1 resize nested | **127 left** of 259 | **124 left** of 259 | **138 left** of 285 | right, 1 left |
| bare 4 resize nested | | | **30 to 36 left** | right, 1 left |
| bare 2 resize cross | | nobody comes back | **nobody comes back,** the first message is enough | right, 1 left |
| bare 4 resize cross | | | | right, 1 left |
| own 2 resize cross | | | right | right |

- **Wine 11.23 refuses** SwapBuffers() of a thread without a context in a window of another process. Windows allows it, and our [win32u-gl-foreign-window](../../../patches/candidates/win32u-gl-foreign-window/README.md) does too. So several threads can share such a drawable only since that patch, and the faults of "bare" are of our series, not of Wine. Those of "own" are of Wine.
- **own 1 resize nested** needs only one context and one thread that draws. So this is the one that an ordinary program could run into, when its window changes its size and a message comes in the same moment. Nobody has seen it in one.
- **The size of the frames (R195),** with a build that prints the size of the buffers, of the drawable and of the image for each frame, bare 4 resize: in step38 389 of 1825 frames were scaled from buffers of the old size. In step39 none of 1478, and none of 2129 with two threads. The buffers were always as large as Wine took them for, so nothing was read beyond them.
- **The depth (R197):** the handler of the test calls SwapBuffers() only once inside another call, and that came through each time. In "bare 4 resize" no call was inside another one.

**Not explained [?]:** once the drawing process ended with a damaged heap in "bare 4 resize nested", in the build that prints the sizes, with the code of step38. It didn't happen again in 14 more runs of that one, and in 14 each of step38 and step39 without the prints. At the **end** of the process a double free was seen now and then, in step34, in step38 and in the code of step39. One of them was looked at: the libraries of Mesa were taking themselves down while threads that the process had ended were still on their way out.

## Results of step34 to step38, 2027-01-02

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

Not looked at **[?]**: what the picture of a thread without a context looks like.
