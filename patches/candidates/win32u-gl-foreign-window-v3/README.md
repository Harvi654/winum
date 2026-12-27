# OpenGL in a window of another process loses its frame, v3

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-8 instead of [v2](../win32u-gl-foreign-window-v2/README.md), which stays as it is.
The cause is explained in [v1](../win32u-gl-foreign-window/README.md), the measurements of cost and handles are in v2.

## What is new (R68)

v2 asked whether its list is empty before it took the lock of the list. Another thread may change the list in that moment. That is an access without synchronization, which C doesn't allow, even if
no wrong result is known.

In plain words: v2 looked into the drawer while somebody else could be putting something in. Now everybody waits until the drawer is closed.

[list-race.c](../../../docs/wine-repro/win32u-gl-foreign-window/README.md#list-racec) runs the functions of the real opengl.c in several threads under ThreadSanitizer:

| | v2 | v3 |
| --- | --- | --- |
| data races reported | 4 | 0 |
| drawables left after 16000 | 0 | 0 |

**Cost:** a lock and an unlock after each swap and each change of the current window, also in processes that never draw into another one's window. Not measured by itself.

foreign.c, 9 cases, x86_64 and i686: the same as v2, all four corners right. Chromium, Inventor and handles: not repeated with v3, only this line changed.

<!-- winum-test: l1 -->
