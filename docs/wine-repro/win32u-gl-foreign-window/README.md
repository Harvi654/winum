# OpenGL in a window of another process

## foreign.c

One process owns a window, another one draws into it, as the graphics process of a browser does. Results are in
[win32u-gl-foreign-window](../../../patches/candidates/win32u-gl-foreign-window/README.md) and [on Windows](../windows-measure-gl-2026-12-26/README.md).

    x86_64-w64-mingw32-gcc -O2 -o foreign.exe foreign.c -lopengl32 -lgdi32
    foreign.exe           the window belongs to another process
    foreign.exe own       the window belongs to the process that draws, inside of a window of another process

Each case prints how many of the four corners have the right color, in the front buffer and on the screen. Each frame has the colors in another
order, so an older frame is not taken for the right one. Where the screen can't be read, as with the
Wayland driver, it prints `screen=-`.

Since 2026-12-26 each step is checked: the context that is current, the size of the window, the answer of the other process, the errors of OpenGL. If one is not
as it has to be, the program prints INVALID and returns 2. A result counts only with `9 cases measured` and the exit code 0. The
results of the first version did not have that (R65).

## batch.c

    x86_64-w64-mingw32-gcc -O2 -o batch.exe batch.c -lopengl32 -lgdi32
    batch.exe [WINDOWS]

Draws into many windows of another process (32), which are then destroyed, and counts the handles that stay (R61). Then the time of glViewport() and of a frame, with one thread
and with four at the same time (R66). It measures, it does not judge.

`run-gpu.sh WORK_DIRECTORY PACKAGE_DIRECTORY BUILD...` runs it with builds that l4.sh has downloaded, on a real graphics card.

## list-race.c

    bash list-race.sh WINE_SOURCE

Takes the functions for the drawables of foreign windows out of the opengl.c of a Wine source and runs them in several threads under ThreadSanitizer (R68), with
stand-ins for the windows. No Wine is needed. Prints the data races and the drawables that are left. v2 of the patch: 4 races, v3: none.
