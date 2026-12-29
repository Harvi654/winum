# Threads of one program in the driver at the same time

For R93 to R96 of the [review of step10](../../compatibility/review-step10.md). "With a wait" means that a wait was built into the driver at the place in question, in both builds. It makes the moment longer in which the fault can happen, it doesn't make the fault.

    x86_64-w64-mingw32-gcc -O2 -Wall -o lock-stress.exe lock-stress.c -lgdi32
    wine lock-stress.exe ime 15          # or source, pointer. xdotool moves the mouse all the time
    WAYLAND_DEBUG=1 wine cursor-order.exe 25 2>log; python3 cursor-order.py log

KWin 5.27.11 in Xvfb, x86_64, 2026-12-29:

| | step10 | with the correction |
| --- | --- | --- |
| R94, `source`: a layered window is drawn from the DC of another one | **hangs** after 5 rounds | 8533 to 9653 rounds, no call failed |
| R93, `ime`: the caret moves while another window becomes a child | **hangs** in each run, after 186 to 2326 rounds | 101679 rounds |
| the same with a wait of 0.5 ms | hangs after 3 to 7 rounds | 18521 to 22545 rounds |
| R95, `pointer`: the window under the mouse loses its surface, with a wait of 2 ms | **the program ends** | 351 rounds |
| R96, cursor-order: the cursor changes while the pointer comes in, with a wait of 100 ms | the old cursor stayed in **28 of 70** checks | 0 of 70 |
| the same without a wait | 0 of 18 | 0 of 21 |

- R94 and R93 were seen as closed circles of locks by [hang-report.py](../winewayland-inventor/hang-report.py): for R93 win_data_mutex against the mutex of the text input, for R94 the user lock against the lock of the surface.
- hang-report.py finds the program by its name. With several of these at once it read the wrong one, and showed no circle. Run it alone then.
- R95: read of address 0x100 in the thread that reads the events, Wine then says "Failed to read events from the compositor". KWin sends no relative motion inside of an X server, so the builds for this row call that function with each ordinary motion. With a real mouse it comes from the compositor.
- lock-stress prints STUCK if a thread makes no round in 5 seconds. With the variable STAY it waits then, for hang-report.py.
