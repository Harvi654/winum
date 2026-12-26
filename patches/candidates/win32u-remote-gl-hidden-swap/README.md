# A producer that waits for a hidden surface

Status: candidate, waits for review. Not in patches/series. Applies after
[win32u-swapchain-orphans-v3](../win32u-swapchain-orphans-v3/README.md), but
does not need it.

In plain words: a program draws into another one's window, and the other one is
busy for a moment. Then Wine showed the frame in a hidden surface of its own and
waited until the display had shown it. That never happens.

## Measured

cycles.c, `busy`: the presenter stands still for 800 ms and then goes on.
Container, 2026-12-25, x86_64.

| Build | Producer |
| --- | --- |
| without any of our candidates | did not return from its second frame, also not 7 s after the presenter went on |
| with the others, without this one | the same |
| with this one | loses six frames, then draws all others |

Only with a window of the producer inside of the host's window. If the window
itself belongs to the host, nobody hung.

Found while measuring R25, not part of the review. The poll without a timeout
was seen in the process. That it is the EGL platform waiting for a frame
callback is a conclusion from the source and from the effect of the patch. The
line comes from unpatched Wine, but plain Wine was not measured, nor X11.
