# Is a button released when its window was closed by the press?

[release-lost.c](release-lost.c) opens a window over another one, and the window goes away while a button is pressed in it. All processes count what their windows get in shared memory. A case is **right** if every press has one release, none comes while the button is still pressed, the button is held for the programs as long as it is pressed, and not afterwards. [release-lost.py](release-lost.py) moves and presses the mouse, prints what the compositor sent, and says NOT COMPLETE if a case is missing or xdotool failed.

    x86_64-w64-mingw32-gcc -O2 -Wall -o release-lost.exe release-lost.c -lgdi32
    DISPLAY=:N WAYLAND_DISPLAY=... release-lost.py LOG wine release-lost.exe      in a compositor that runs in the X server :N
    release-lost.exe 7 12                                                       some of the cases

## Results, 2026-12-31

x86_64, [winewayland-lost-release](../../../patches/candidates/winewayland-lost-release-v4/README.md) version 1 (step21) and 3 (step23). Version 4 (step24) has the results of version 3 in KWin, Weston and labwc 0.7.1. sway 1.12 and labwc 0.20.3 with versions 3 and 4 have the results of version 1, runs 53022546118 and 53033732733. **step26 has the same verdict in each of the 13 cases, in both,** run 53064461561. The job of labwc is red as before, since case 7 isn't valid there. "Early" is a button that is let go for the programs while the finger is still down:

| | step19, KWin | v1 and v3, KWin and Weston | v3, labwc 0.7.1 | v1, sway 1.12 | v1, labwc 0.20.3 |
| --- | --- | --- | --- | --- | --- |
| 0 the window stays | right | right | right | right | right |
| 1 destroyed when pressed | never released | right | early | right | early |
| 2 hidden when pressed | right | right | early | right | early |
| 3 destroyed by the second press | never released | right | early | right | early |
| 4 destroyed, the one below takes the mouse | never released | right | early | right | early |
| 5 destroyed, another process below | never released | right | early | right | early |
| 6 destroyed, nothing below | never released | never released | never released | never released | never released |
| 7 destroyed by the right button | never released | right | early | right | not valid |
| 8 destroyed 200 ms after the press | never released | right | early | right | early |
| 9 destroyed, and released at once | never released | right | right | right | right |
| 10 destroyed, and the one below it 100 ms later | never released | right | early | early | early |
| 11 another process below, two buttons | never released | right | early | right | early |
| 12 destroyed together with the one below it | not run | right (v1 not run) | early | early | early |

In case 6 the button is free as soon as the pointer comes into a window of Wine. In case 11 KWin and Weston don't tell anybody of the second button, so the programs see one press and one release.

**Every press has one release at most,** in all of them but labwc 0.7.1 with version 1, where case 10 had two.

What the compositors send is different, see the table in version 4. sway and labwc 0.20 were run by [test-lost-release.yml](../../../.github/workflows/test-lost-release.yml) with [run-ci.sh](run-ci.sh) in the current packages of Arch, run 53012477573. **No result for KWin 6,** after three runs. In an X server KWin 6.8.4 ends by itself, it wants DRI3 1.2 (run 53017649261). In a sway without a graphics card it runs, but nothing of it reaches the screen and the mouse stays where it was. It would need a mouse from inside, `org_kde_kwin_fake_input` with `kwin_wayland --virtual` **[?]**. Weston 16 of Arch has no backend for X11.

Version 2 was right in all but case 6 in KWin, Weston and labwc 0.7.1, because labwc tells of the release there. In labwc 0.20 it would never be released: the enter has the next serial, and no release follows.

## Every order of the events

[sequences.c](sequences.c) takes the `wayland_pointer.o` of the driver as it is built, and plays the compositor, the server and three processes around it. The events of one action reach the processes in any order, the end of a resize as late as it likes. A real compositor can't be made to do that, and not to let a request to the server fail. [sequences.sh](sequences.sh) builds and runs it, it needs no display. With 20 000 orders it takes a few minutes:

    sequences.sh WINE-SOURCE WINE-BUILD DRIVER-SOURCE OUTPUT [COUNT]
    OUTPUT/sequences kwin 1 7 -v         one order with everything that is sent

Right is: one release for each press, not before the finger goes up, none held after a move into the next window, and a window where a drag arrives knows of it.

**It shows what the driver does with these events, not what a compositor sends.** That was measured with the programs above. What is excused: the early release in labwc, and a drag over surfaces with another serial in between.

2026-12-31, 100 000 orders for each, of 100 000 are wrong:

| | version 4 (step24) | version 5 |
| --- | --- | --- |
| KWin | 38 780: a drag isn't known in the window it came to, a press ends with the resize before it | 0 |
| KWin, a key in between | 17 136 | 0 |
| KWin, serials over a border | 38 944 | 0 |
| KWin, NtUserSetProp() fails one time in four | 18 752: the release was told, and the button stays down | 0 |
| KWin, the button events fail one time in four | 23 245: pressed again without a release | 0 |
| Weston, sway | 6 321 to 6 447, with failures 24 081 to 33 887 | 0 |
| labwc, both | 3 331 to 3 358, with failures 24 125 to 34 913 | 0 |

The numbers say how often the orders meet a fault, not how often a user does.

### A process that stands still, 2027-01-01

The first version of sequences.c ran each event of a process as a whole. Codex asked what happens between two requests to the server (R150, R151, R153). Now a process gives up its turn at each request:

- `between`: the processes take turns at each request.
- `stall`: a process may also stand still there while the user goes on.
- `send` also refuses presses, and then looks whether a refused release is made up for when the mouse comes into the next window. `props` refuses new properties only: the server replaces an existing value without needing memory, read in its source.
- An older serial that takes the place of a newer one is a fault by itself. What is excused belongs to one press, no more to the rest of the run.

20 000 orders for each, wrong are:

| | version 5 (step25, step26) | version 6 |
| --- | --- | --- |
| KWin and Weston: nothing else, `keyboard`, `wrap`, `props`, `between`, `between,keyboard` | 0 | 0 |
| KWin, `stall` | **2 152:** 2 237 older serials over newer ones, 7 releases sent twice, 7 presses without a release before | 0 |
| KWin, `send` | **12 538:** the release of a press that was refused was sent, and 1 406 refused releases weren't made up for | 0 |
| KWin, `stall,send` | 12 749 | 0 |
| Weston, `stall` / `send` | 2 107 / 12 000 | 0 / 0 |
| sway, labwc, labwc-told, the same modes | not run | 0 |
| KWin, **`stall,props`** | 3 213 | **176** |
| labwc-told, `stall,props` | not run | **304** |
| Weston, sway, labwc, `stall,props` | 2 164 for Weston | 0 |

**What is left:** the server has no memory for the property of a press, **and** a process stands still for a whole click. Then nothing tells it that the release it holds is an old one, and it is sent a second time. Left as it is: without that property the driver does what vanilla Wine does.

[hold-pointer.c](hold-pointer.c) is the other side, in a real compositor: another process takes the mutex of version 6, keeps it for 5 s and is ended with it. With drag-release over a window of another process in KWin, x86_64: the mouse goes on. Of 4 clicks 3 are right, one is released twice, and none stays down. The first draft waited 500 ms at each event. There 2 of 4 were wrong, and one button stayed down for the program.

## The first results

The first version of this test counted only in one process, so its "never two" wasn't shown for case 5. It is in the history of this file.

## The mutex is refused once, 2027-01-01

R161 and R162 of the [review of step30](../../compatibility/review-step30.md).

- `mutex`: the server refuses the first try to create the shared mutex. The model has one mutex for all processes, so all go on without it. With real processes each has its own try.
- A press while the button is down was excused whenever the server refused events. Now it is a fault also then, unless the release before it was refused. Those are counted apart and aren't faults.

20 000 orders for each, KWin:

| | [version 6](../../../patches/candidates/winewayland-lost-release-v6/README.md) | [version 7](../../../patches/candidates/winewayland-lost-release-v7/README.md) |
| --- | --- | --- |
| `mutex` | 0 wrong | 0 wrong |
| `mutex,stall` | **3 623 wrong:** 2 348 released twice, 1 588 older serials over newer ones | 0 wrong |
| `mutex,stall,send` | **3 530 wrong** | 0 wrong |
| `send`: pressed again after a refused release | 644 | 644 |
| `stall,send`: the same | 729 | 729 |

Version 7 has 0 wrong in all 65 kinds, for each of the five compositors. `stall,props` is as before: 176 with KWin, 304 with labwc-told.

**Corrected 2027-01-01 (R172):** the model refuses the mutex only once in a whole run of 20 000 orders, and its NtClose() does nothing. So the table says that the driver goes on rightly after a refusal, not that each way to get the mutex is right. That is the next test.

## The mutex in a new process, 2027-01-01

[mutex-init.c](mutex-init.c) has the driver's own wayland_pointer.c in it, and each case is a new process. It counts what the server is asked for, what it refuses and what is closed, and each handle is another one. Two threads are stopped where both have seen that there is no mutex yet.

    sh mutex-init.sh WINE-SOURCE WINE-BUILD DRIVER-SOURCE OUTPUT

| | version 7 | [version 8](../../../patches/candidates/winewayland-lost-release-v8/README.md) |
| --- | --- | --- |
| nothing is refused: asked for once, always the same | right | right |
| refused once, then five times: asked for again at each event, then the same | right | right |
| two threads, both get one: one is used, the other is closed | right | right |
| two threads, **one is refused after the other got it** | goes on without one for this event (R171) | uses the one of the other thread |
| two threads, both are refused: the next event gets one | right | right |

After each case one handle is open, and it is the one that is used.
