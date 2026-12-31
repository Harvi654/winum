# Sizing a layered window with nearly no GDI handles left (R129)

[layered-no-handles.c](layered-no-handles.c) uses up all GDI handles but 0 to 8 and sizes a layered window. [layered-no-handles.py](layered-no-handles.py) looks at the screen afterwards.

    x86_64-w64-mingw32-gcc -O2 -Wall -o layered-no-handles.exe layered-no-handles.c -lgdi32
    Xvfb :50 -screen 0 1280x800x24 &
    printf '[shell]\npanel-position=none\n' > ~/.config/weston.ini
    DISPLAY=:50 weston --backend=x11 --renderer=pixman --shell=desktop --width=1280 --height=800 --socket=wl-test &
    export WAYLAND_DISPLAY=wl-test
    DISPLAY=:50 ./layered-no-handles.py wine layered-no-handles.exe 2500 0 8
    DISPLAY=:50 ./layered-no-handles.py wine layered-no-handles.exe 2500 70000 70000      with all handles, for comparison

The results are in [win32u-layered-copy-memory](../../../patches/candidates/win32u-layered-copy-memory/README.md).

**Use Weston.** In KWin 5.27.11 inside of Xvfb the layered window isn't seen above a window that fills the screen, also in Wine 11.23 and with all handles free. With a smaller window below it is seen. Whether that is KWin inside of another display or also a real desktop wasn't looked at **[?]**.
