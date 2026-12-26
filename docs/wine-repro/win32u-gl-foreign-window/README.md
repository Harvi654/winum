# foreign.c: OpenGL in a window of another process

One process owns a window, another one draws into it, as the graphics process of a browser does. Results are in
[win32u-gl-foreign-window](../../../patches/candidates/win32u-gl-foreign-window/README.md).

    x86_64-w64-mingw32-gcc -O2 -o foreign.exe foreign.c -lopengl32 -lgdi32
    foreign.exe           the window belongs to another process
    foreign.exe own       the window belongs to the process that draws, inside of a window of another process

Each case prints how many of the four corners have the right color, in the front buffer and on the screen. Each frame has the colors in another
order, so an older frame is not taken for the right one. With the Wayland driver the screen can't be read (`ffffffff`).
