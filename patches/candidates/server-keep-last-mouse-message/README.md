# The last place of the mouse isn't lost

**Replaced on 2026-12-30 by [server-keep-last-mouse-message-v2](../server-keep-last-mouse-message-v2/README.md).** This one stays as it was reviewed.

Status: **trial, waits for review and for Windows 10.** In step13, not in patches/series. Found on 2026-12-29 while [layered-size](../../../docs/wine-repro/winewayland-layered-size/README.md) was corrected (R112).

In plain words: the mouse moves once more just when the program is taking the last move out of its queue. Wine wrote the new place into the old message, and then threw that message away. The program never heard where the mouse stopped. The same happened to turns of the wheel.

## The problem

A test sometimes had no WM_MOUSEMOVE for one of its points, in every build. It looked like a slow test. But the log of Wayland showed that the motion had come, and GetCursorPos() and WindowFromPoint() were right.

find_mouse_message() in server/queue.c finds the message that a new one is merged into. get_hardware_message() gives a message to a thread and leaves it in the queue until accept_hardware_message. In between the new move was merged into it, and removed with it.

The code is the same in Wine 11.23 without patches, read. What was run is winum's wineserver. It has nothing to do with Wayland: it was measured without any graphics driver.

## The fix

A message that was given to a thread has a unique_id. Nothing is merged into it any more, a new message is queued.

## Validation

| Level | |
| --- | --- |
| L0 | applies to Wine 11.23 alone and after the series, with --fuzz=0. wineserver builds here |
| L1 | **not reached.** [Windows 11](../../../docs/wine-repro/server-last-mousemove/README.md): the last move came in 1000 of 1000 rounds, 64 and 32 bit. Turns of the wheel: 2 and 17 of 1000 were lost there as well. Windows 10 is open, a test in Wine's test suite isn't written |
| L2 | step12 with this wineserver: on-screen 9 of 9, dialog-owner 13 of 13, cursor-clip 24 of 24, x86_64. **The tests of user32 weren't run**, they are needed |
| L3 | last-move, two moves right after each other: 22 of 30 rounds lost the last one, with the patch 0 of 5000, x86_64 and i686. Two turns of the wheel: 16 of 25 lost one, with the patch 0 of 2000, x86_64 |
| L4 | in step14 for Inventor 2027 (DirectX 12) and AutoCAD 2027, 2026-12-30: nothing new was found. No fault of a program was known that it corrects |

## Open

- Whether a CAD program shows it isn't known. It fits things that need one more movement of the mouse before they react **[?]**. No such problem was traced to it.
- A program that looks at the mouse without taking the message (PM_NOREMOVE) gets one message more than before.
- The loss only stays when the mouse stops there. With the next move all is right again, so it is easily missed.
- merge_unique_message() for the clip and the shape of the cursor has the same pattern. Read, not run.
