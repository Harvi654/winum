# A menu that is opened again and again

For [winewayland-cursor-lock](../../../patches/candidates/winewayland-cursor-lock/README.md). Inventor hung on 2026-12-29 after its menu of the right mouse button had been opened for some time.

menu-stress.c opens and closes a layered window of the size of the screen, menu-stress.py moves the mouse in it, and [hang-report.py](../winewayland-inventor/hang-report.py) tells who waits for whom.

    x86_64-w64-mingw32-gcc -O2 -o menu-stress64.exe menu-stress.c -lgdi32
    Xvfb :50 -screen 0 1280x800x24 &
    kwin_wayland --x11-display :50 --width 1280 --height 800 --socket wl-test --no-lockscreen &
    export WAYLAND_DISPLAY=wl-test
    DISPLAY=:50 python3 menu-stress.py wine menu-stress64.exe 20 destroy

## Results, 2026-12-29, KWin 5.27.11 nested in Xvfb

| Build | Rounds |
| --- | --- |
| step7 | 205 in 20 seconds, no hang |
| step8 | 203 in 20 seconds, no hang |
| step9 | **hangs after 0 to 4 rounds, in all 6 runs**, one of them in labwc |
| step9 with winewayland-cursor-lock | 1115 in three runs, no hang |
| step9 with v2 of win32u-layered-first-picture | 177 in 20 seconds, no hang |
| step10, both | x86_64 590, i686 633, Weston 595, 60 seconds each, no hang |

Some of the runs had 3 to 5 ms more between the two locks of the cursor, in a build made for that only. step7 (174 rounds), step8 (293) and the two patches together or alone held there too; 3 of the 6 runs of step9 were without it.
