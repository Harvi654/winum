# White in layered windows

For [win32u-layered-first-picture](../../../patches/candidates/win32u-layered-first-picture/README.md), [winewayland-buffer-edge](../../../patches/candidates/winewayland-buffer-edge/README.md) and
[winewayland-ack-order](../../../patches/candidates/winewayland-ack-order/README.md). Reported on 2026-12-28 with step8 in Inventor: a line at the bottom of the screen at every click with the right mouse button, and now and then a window flashes over the screen.

| File | |
| --- | --- |
| layered-white.c | shows and removes a layered window of the size of the screen, in four orders of the calls |
| layered-steps.c, .py | fifteen changes of a layered window with a screenshot after each, to compare two builds |
| layered-part.c, run-measure.bat | for Windows: what a layered window shows where it was never drawn |

## What the video shows

Frame by frame, 60 frames per second, KDE Plasma on Wayland:

- three times, for one frame, a white translucent rectangle in the form of the screen, 84 % of its size, around its center. That is how KWin's effect "scale" opens and closes windows.
- in about 72 frames a white line of one pixel over the whole width near the lower edge. It moves with the same animation.

So both belong to a window of the size of the screen that opens and closes with the menu, and both are white.

## Results, 2026-12-28

The driver was changed, for the measurement only, to look at one row in the middle of every picture it sends, and at the row below the window. A window of 1920x1080 has a buffer of 1920x1152. KWin 5.27.11, nested in Xvfb.

| Order of the calls | step8, 100 rounds: pictures, white inside, white below |
| --- | --- |
| update: create, UpdateLayeredWindow(), show | 250, 0, all |
| show: create, show, UpdateLayeredWindow() | 199, **9**, all |
| grow: small first, then the size of the screen | 499, **183**, all |
| keep: one window, hidden and shown | 245, 0, all |

With the three patches: update, show and grow 200 rounds each, 2268 pictures of the layered window, and keep 150 rounds, 322 pictures. **None has a pixel inside that isn't transparent, none has white below.**
The numbers of step8 contain a few pictures of small sizes too, only white pixels were counted there.

- **Weston 13** ended the connection of step8 after 3 pictures, "Wrong configure serial": [winewayland-ack-order](../../../patches/candidates/winewayland-ack-order/README.md). With that patch 800 rounds passed.
- **layered-steps**, step8 against the three patches: 14 of 15 steps have the same picture. Step 6 differs, a larger window of which only a part is passed: white before, transparent now.
  Steps 12 to 15 were added because the first version of the patch was wrong there, it showed the picture of the step before.
- **The line and the flash were not seen on the screen here.** KWin 5.27 with its animation slowed down and drawing with llvmpipe shows neither, with step8 either. That KWin 6 makes the line out of the white row is concluded, not measured **[?]**.
- In KWin the first two windows after the start were sometimes placed in the middle of the screen, 639,399, instead of 0,0. With step8 and with the patches, at random. **Explained** on 2026-12-31: KWin took them for normal windows, see [winewayland-initial-state-v2](../../../patches/candidates/winewayland-initial-state-v2/README.md#a-test-of-wine-that-fails-more-often-with-it).

**Windows 10 (19045) and 11 (26300), 2026-12-28**, layered-part.exe, x86_64 and i686, the same on all four: [result-windows10.txt](result-windows10.txt), [result-windows11.txt](result-windows11.txt).

- Where nothing was drawn yet, the window is transparent, never white. That is what the patch does.
- With the same size, the parts outside of prcDirty keep their picture.
- **With a new size, larger or smaller, only prcDirty has a picture, all the rest is transparent.** The picture of the old size is gone.

The Windows 10 machine stopped with a blue screen at the first run and restarted; the second run was complete. Cause unknown, the stop code wasn't written down **[?]**.

## The first config, 2026-12-31

For [winewayland-initial-state](../../../patches/candidates/winewayland-initial-state/README.md): is a window of the size of the screen fullscreen from its first picture, or is it shown as a normal one before? [first-config.py](first-config.py) reads it from WAYLAND_DEBUG=1: the size in the first config that Wine confirms is 0,0 for a normal window. 25 windows in each run, x86_64, the compositor nested in Xvfb.

| Compositor, order of the calls | step24, first shown as a normal window | with the patch |
| --- | --- | --- |
| KWin 5.27.11, update | 0 and 0 | 0 |
| KWin, show | 11 and 7 | 0 and 0 |
| KWin, grow | 17 and 12 | 0 and 0 |
| KWin, keep | not run | 0 |
| Weston 13, show | 11 | 0 |
| labwc 0.7.1, grow | 4 | 4, it sends a config without a state first |

    WAYLAND_DEBUG=1 wine layered-white.exe grow 25 100 2> log
    python3 first-config.py log

## Repeat

    x86_64-w64-mingw32-gcc -O2 -o layered-steps64.exe layered-steps.c -lgdi32
    Xvfb :50 -screen 0 1280x800x24 &
    kwin_wayland --x11-display :50 --width 1280 --height 800 --socket wl-test --no-lockscreen &
    export WAYLAND_DISPLAY=wl-test
    DISPLAY=:50 python3 layered-steps.py run pictures-a wine layered-steps64.exe
    python3 layered-steps.py compare pictures-a pictures-b

Without a changed driver, WAYLAND_DEBUG=1 shows the sizes of the buffers and of the source of the viewport, and the serials of the configs.
