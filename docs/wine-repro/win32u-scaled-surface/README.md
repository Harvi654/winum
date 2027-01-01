# A window is drawn while the mode of the screen changes

`mode-flush.c`: one thread changes the mode of the screen (640x480, 800x600, 1024x768) and two others draw into its window and wait for messages, which makes Wine flush the windows. It runs 15 seconds and prints `DONE`. If Wine has the fault, the process ends before that, and `WINEDEBUG=-all,trace+seh` shows `handle_syscall_fault code=c0000005`.

    x86_64-w64-mingw32-gcc -O2 -Wall -o mode-flush.exe mode-flush.c -lgdi32
    WINEDEBUG=-all,trace+seh wine mode-flush.exe 15

Needs the Wayland driver and a compositor for which Wine emulates the modes.

Measured here 2027-01-01, each run with a prefix of its own. "Ended" is the access violation, without `DONE`:

| Compositor | Wine 11.23 | consolidated series of step28 | with [win32u-scaled-surface-target](../../../patches/candidates/win32u-scaled-surface-target/README.md) |
| --- | --- | --- | --- |
| KWin 5.27, x86_64 | 3 of 3 ended | 1 of 1 ended | 2 of 2 right |
| KWin 5.27, i686 | not run | 3 of 3 ended | 2 of 2 right |
| Weston 13, x86_64 | 1 of 1 ended | 1 of 1 ended | 2 of 2 right |
| Weston 13, i686 | not run | 1 of 1 ended | 1 of 1 right |
| labwc, x86_64 | 1 of 1 right | 2 of 2 right | 1 of 1 right |

labwc doesn't show the fault. Why isn't measured. **[?]** It changes about eight times as many modes in the same time, so it may really change the mode and not need the emulated one.

**Not to be run on Windows again.** On Windows 10 it came to its end, 765 and 750 changes, but the screen of the VM froze and it had to be restarted. Windows 11 in the VM refused every change, so nothing was measured there. [Details](../windows-measure-toolbar-modes-2027-01-01/README.md#results).

The first version called GdiFlush() and never met the fault, in six runs: in Wine that function does nothing. A thread that waits for messages does flush.
