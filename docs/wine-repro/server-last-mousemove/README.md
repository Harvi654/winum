# Does a window hear where the mouse stopped?

For [server-keep-last-mouse-message](../../../patches/candidates/server-keep-last-mouse-message/README.md).

last-move.exe sets the mouse to a point and right after that, 0 to 200 microseconds later, to the point beside it. Then it waits up to a second for the WM_MOUSEMOVE of the second one. With `wheel` it turns the wheel twice by 120 and waits for 240. A round only counts as lost if the mouse really is there.

    x86_64-w64-mingw32-gcc -O2 -Wall -o last-move.exe last-move.c -lgdi32
    wine reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d null /f
    wine last-move.exe 30
    wine last-move.exe 30 wheel

The driver `null` shows nothing. It is used so that no compositor has a part in it.

| 2026-12-29, step12's files | rounds | lost |
| --- | --- | --- |
| x86_64 | 30 | **22** |
| i686 | 30 | **22** |
| wheel, x86_64 | 25 | **16** |
| with the patch, x86_64 and i686 | 5000 each | 0 |
| with the patch, wheel, x86_64 | 2000 | 0 |

A lost round takes a second, so without the patch 30 rounds are enough.

## Windows 11, 2026-12-29

1000 rounds each, [results](../winewayland-layered-parts/result-windows11.txt):

| | 64 bit | 32 bit |
| --- | --- | --- |
| two moves | **lost 0,** 1002 messages | **lost 0,** 1003 messages |
| wheel | lost 2, 1993 messages | lost 17, 1962 messages |

- **The last move always comes on Windows.** Windows nearly always makes one message of the two, with the last place.
- For the wheel Windows 11 loses a few too, 2 and 17 of 1000. Where they went isn't known **[?]**. So for the wheel there is no clean reference, only that it is seldom there, and 16 of 25 in Wine.
- Windows 10 wasn't reached. It is in run-quick.bat.

## filter-queue.exe [CASE]

R114 of the [review of step15](../../compatibility/review-step15.md). The mouse moves over one window while the program reads the messages of another one, or other messages. Then the queue is read without a filter: how many moves were waiting? 2026-12-30, without a graphics driver:

| 1000 moves | step10 | step15 | with [version 2](../../../patches/candidates/server-keep-last-mouse-message-v2/README.md) |
| --- | --- | --- | --- |
| no reading, keys only | 1 waiting | 1 | 1 |
| another window, WM_NCMOUSEMOVE, look at another window, another window in a hook | 1 waiting, 0.12 s | **1000 waiting, 34.3 s** | 1, as step10 |
| look only | 1 | 2 | 2 |

The last place was right and the order too in all of them. More than 2 waiting is called BAD, that limit is ours, Windows isn't measured yet.

## last-move, 2026-12-30

It counted calls of Sleep(1) for the time that it waits, up to 16 ms each on Windows. It uses the clock now, ends after 40 seconds, and a round counts as lost only if the window is the active one and has the mouse.

## Windows 10 and 11, 2026-12-30

[Results](../windows-measure-quick-2026-12-30/README.md#results-2026-12-30). No move is lost on either, 800 rounds. Of the wheel 44 of 400 on Windows 10 and 9 of 400 on Windows 11. filter-queue wasn't valid: it read before Windows had put the moves into the queue. Since then it waits 200 ms before it empties the queue, and 1 ms after each of 100 moves. In Wine it says the same as before: version 2 passes (x86_64), step16 without it passes (i686), step15 has 100 of 100 waiting.

**2026-12-31:** the corrected filter-queue is right on Windows 10 and 11, 21 of 21 in each run ([results](../windows-measure-small-2026-12-31/README.md#results)).
