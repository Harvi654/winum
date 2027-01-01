# On which window does a small window lie?

WPF and other toolkits give their menus and floating bars an owner that is never shown. Under Wayland such a window has to be a part of a main window, or the compositor puts it in the middle of the screen. The driver looks for the one below its corner: get_toplevel_at() in winewayland, from [winewayland-hidden-owner](../../../patches/candidates/winewayland-hidden-owner-v3/README.md).

[popup-target.c](popup-target.c) asks what a user can see: is the small window seen whole, at its place from the main window, and does a click go to it without activating it? It doesn't ask which window is the parent inside Wine.

    x86_64-w64-mingw32-gcc -O2 -Wall -o popup-target.exe popup-target.c -lgdi32
    DISPLAY=:N WAYLAND_DISPLAY=... python3 popup-target.py wine popup-target.exe external     in a compositor that runs in the X server :N

On Windows `popup-target.exe` alone, [there is a package](../windows-measure-windows-2027-01-02/README.md). **Windows 10 and 11 do what the test expects** in 17 of 18 cases, and the 18th was a fault of the test, [see there](../windows-measure-windows-2027-01-02/README.md#results). It is corrected and has to be run there again.

| | Case |
| --- | --- |
| T1 | two main windows side by side, one popup over each |
| T2, T4 | two that overlap, the popup over both. Then the other one is brought to the front |
| T3 | one main window, the popup is moved by the program |
| T5 | the owner is destroyed. The window below, that isn't the owner, is destroyed |
| T6 | opened over a transparent window that lets the mouse through, which is gone then |
| T7 | a popup over another popup, and the lower one goes first |
| T8 | opened where a window of another process lies |
| T9 | on the second monitor, after the main window was moved there |
| T10 | the owner is changed while it is shown, to the main window and back, then that one is destroyed |

## Results, 2027-01-01, x86_64

18 cases, with two monitors 19. Not right are:

| | Wine 11.23 | step32 |
| --- | --- | --- |
| Weston 13 | 13 | **0** |
| KWin 5.27.11 | 13 | 3: T1 over the first, T4, T8 |
| labwc 0.7.1 | not run | 3, the same |
| KWin, two monitors, with [win32u-one-mode-position](../../../patches/candidates/win32u-one-mode-position/README.md) | not run | 3, the same. T9 right |
| Weston, two monitors, with that patch | 13, and no second monitor | 2: T1 over the first, T4. T9 right |

The program alone, as it runs on Windows, was tried with the X11 driver without a window manager: 18 of 18.

**In Wine 11.23 such a window is never seen.** Only the cases where it has to be gone are right.

The three that are left have one reason: the popup is a part of the main window, and goes where that goes.

- T1 and T4: the compositor has put the other main window in front. The program can't change that, SetForegroundWindow() doesn't bring a window to the front under Wayland. The test says "the main window below is covered itself".
- T8: the window of the other process lies over the main window, and so over its popup. Wayland doesn't tell a program where windows of others are.

In T1 and T4 the driver has chosen the window that is below by the order of Windows. That is the one the program means. It was not tried to choose by what the compositor shows, as nobody tells it.

With step34 the corrected test has the same results: 18 of 18 in Weston, 15 in KWin and labwc, and it is T1, T4 and T8 again.

The first version of this test left the pointer on the popup, and it was in the next picture. That made five failures in Weston that weren't there.
