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

**Windows: not measured yet.** It is in the package windows-measure-parts.
