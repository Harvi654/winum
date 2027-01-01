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

## info-storm.c, R100

Threads change the transparency of a window all the time while the first one moves it. Counted is how often the driver asked for the title and the attributes 16 times, and how long the longest move took. 12 seconds, step10 without a limit against a trial with one of 16:

| | step10 | at most 16 times |
| --- | --- | --- |
| 3 threads, 1 ms between the changes | 833 moves, longest 14 ms | 1059 moves, longest 11 ms |
| 8 threads, 1 ms | **the first move never ended** | 14 moves, then none for 12 s |
| 1 or 3 threads without a pause | **the first move never ended** | the same |

So the endless asking exists: the limit was reached 833 to 1055 times in 12 s. But the window stands still with the limit too. Why isn't known **[?]**; the threads may simply take the lock from each other. The limit helps nothing that was measured, so it isn't in step12.

## lock-stress empty, R124

As `source`, with a part to be drawn that is outside of the layered window. 2026-12-31:

| | |
| --- | --- |
| Wine 11.23 | doesn't end (Weston) |
| step16 | **hangs** after 5 to 29 rounds, four runs of four, x86_64 and i686, KWin and Weston. The user lock against the lock of the surface |
| with [win32u-layered-empty-part](../../../patches/candidates/win32u-layered-empty-part/README.md) | 55102 rounds (Weston, x86_64), 40056 (KWin, i686) |

## after-storm.exe, R100

    DISPLAY=:N WAYLAND_DISPLAY=wl-test python3 after-storm.py wine after-storm.exe [ROUNDS]

Three threads move, resize, cut, hide and show one window for a second, about 1100 changes. Then they end, all messages are handled, and one last change gives the window a known place and size. The screen has to have exactly that. If it doesn't, the test looks again after two seconds.

2026-12-31, x86_64 and i686 together:

| | KWin 5.27.11 | Weston |
| --- | --- | --- |
| Wine 11.23 | **56 of 60** | 10 of 10, with an earlier version of the test |
| step16 | **91 of 95**, one more couldn't be judged | 24 of 24, and 10 of 10 with the earlier version |

- **In the wrong cases the window isn't on the screen at all,** two seconds later neither. Wine says that it is visible, at the right place and size. The same with and without our patches.
- Two of these were read with WAYLAND_DEBUG, one from each Wine: a subsurface was put above its parent and at its place, and then an image of the right size was committed, twice, without an error. Whether each request belongs to the living objects, and whether the right commit of the parent applies the place, wasn't checked. So this **doesn't** prove that everything was told (R130).
- Why it isn't shown is open **[?]**. Only KWin 5.27.11 did it here. KWin 6 and Hyprland weren't tried.
- The last change is one of its own, after the threads have ended. So the test shows whether the window recovers, not whether the last request of the threads arrives.
- In one run of step16 a wrong case showed a part of the window at another place after two seconds, and in the next case the main window wasn't seen. Not explained.
- Nobody has reported a window that is lost like this in a CAD program.

## all-stress.exe [SECONDS] [MASK]

Seven threads and the main one at the same time: windows with owners are made and destroyed, owners exchanged, a layered window drawn from a bitmap and from the DC of a window, windows resized and given regions, OpenGL drawn and swapped, icons and titles, monitors, and the caret, IME and cursor in the main thread. A thread that doesn't go on for 10 seconds is told, with STAY set it stays for hang-report.py.

2026-12-30, 25 seconds, the mouse moved from outside, KWin 5.27.11 (x86_64) and Weston (i686): step15 and step16 don't hang, no crash in the trace. The main thread makes only 28 to 88 rounds, it is kept busy by the messages of the others. No Vulkan in it, and one graphics card (llvmpipe).

## owner-storm.exe [SECONDS [THREADS [PAUSE]]], R128

Three windows own each other in a circle, by way of a child of each, and other threads change the circle all the time. A small window is owned by one of them and is moved, hidden and shown. Does get_next_owner() always come to its end? 2026-12-31:

| Pause between the changes | Wine 11.23 | step20, step21 |
| --- | --- | --- |
| 1 ms, 3 threads | 41785 moves, the longest 4 ms (Weston, x86_64) | 35801 moves, the longest 8 ms (Weston, x86_64, step20), 13965 and 5 ms (KWin, i686, step21) |
| 1 ms, 8 threads | - | 17005 moves, 8 ms (KWin, i686, step20), 4601 and 8 ms (Weston, x86_64, step21) |
| none, 1 thread | 2370 moves, 113 ms (Weston) | **no move is made** (Weston) |
| none, 3 threads | 2542 moves, 266 ms (Weston) | **no move is made** (Weston). step10 and step16 too |

- **The walk ends.** Without a pause the first thread isn't in SetWindowPos(), it is in PeekMessage(), which doesn't return: each change of an owner posts WM_WINE_UPDATEWINDOWSTATE to a visible window, and the message is handled inside of PeekMessage(). About 20000 changes a second come in faster than they are handled.
- Vanilla Wine posts nothing when the owner is changed. The message is from our patches for owners, at least since step10.
- No program is known that changes owners like that. **Open.** One message for each window at a time would be enough.
- **Corrected on 2026-12-31** by [win32u-one-state-update](../../../patches/candidates/win32u-one-state-update/README.md): a mark at the window that a message is waiting.

## owner-last.exe [ROUNDS [MS]]

A thread changes the owner of a dialog without a pause, stops, and [owner-last.py](owner-last.py) compares the last owner with the last parent that the compositor was told. Messages of the program are counted, and have to come in their order.

    WAYLAND_DEBUG=1 wine owner-last.exe 24 200 2> LOG; ./owner-last.py LOG

| | Rounds | Wrong owner | Messages missing | The longest PeekMessage() |
| --- | --- | --- | --- | --- |
| before the patch, KWin and Weston | 48 | 0 | 0 | 36 ms, a round of 0.4 s took up to 1.1 s |
| with it, KWin and Weston, 200 ms | 48 | 0 | 0 | 10 ms |
| with it, Weston, 5 ms | 60 | 0 | 0 | 3 ms |

The last column is of the last two rounds of each run.

## owner-refused.exe FILE [ROUNDS]

R157 of the review of step26. A thread changes the owner, and its message is refused by the server. Before that another thread has changed the owner again, and relied on the message of the first. Nothing is changed afterwards. Needs a build with [win32u-post-test](../../../patches/debug/win32u-post-test/README.md), since a real server can't be made to refuse one message.

    WINUM_POST_TEST=/tmp/refuse WAYLAND_DEBUG=1 wine owner-refused.exe Z:/tmp/refuse 2> LOG; ./owner-last.py LOG

| 2027-01-01, 6 rounds each, refused in all | Wrong owner at the end |
| --- | --- |
| [win32u-one-state-update](../../../patches/candidates/win32u-one-state-update/README.md), the code of step26, KWin x86_64 and Weston i686 | **6 of 6** |
| [version 2](../../../patches/candidates/win32u-one-state-update-v2/README.md), KWin x86_64 and i686, Weston i686 | 0 of 6 |

### More than one refusal, 2027-01-01

R159 and R160 of the [review of step30](../../compatibility/review-step30.md). Needs version 3 of the test patch. All with [win32u-one-state-update-v2](../../../patches/candidates/win32u-one-state-update-v2/README.md).

    owner-refused.exe FILE 6 2          two messages in a row are refused
    owner-refused.exe FILE storm        three threads change the owner without a pause for 3 s, and each message is refused

| | Result |
| --- | --- |
| one refusal, KWin x86_64 | 0 of 6 wrong |
| **two in a row,** KWin x86_64, Weston i686 | **6 of 6 wrong:** the compositor keeps the owner before |
| storm, KWin x86_64 and i686, Weston x86_64 | no thread hangs, 81 672 to 117 390 calls in 3 s. The longest call takes 0.24, 0.26 and 0.88 s. The change after it arrives |
| the same without refusals, KWin and Weston x86_64 | 142 278 and 122 055 calls, the longest 0.06 and 0.01 s |

In the storm the test itself reads a file for each message, which is part of the time.
