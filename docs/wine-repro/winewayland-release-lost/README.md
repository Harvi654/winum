# Is a button released when its window was closed by the press?

[release-lost.c](release-lost.c) opens a window over another one, and the window goes away while a button is pressed in it. All processes count what their windows get in shared memory. A case is **right** if every press has one release, none comes while the button is still pressed, the button is held for the programs as long as it is pressed, and not afterwards. [release-lost.py](release-lost.py) moves and presses the mouse, prints what the compositor sent, and says NOT COMPLETE if a case is missing or xdotool failed.

    x86_64-w64-mingw32-gcc -O2 -Wall -o release-lost.exe release-lost.c -lgdi32
    DISPLAY=:N WAYLAND_DISPLAY=... release-lost.py LOG wine release-lost.exe      in a compositor that runs in the X server :N
    release-lost.exe 7 12                                                       some of the cases

## Results, 2026-12-31

x86_64, [winewayland-lost-release](../../../patches/candidates/winewayland-lost-release-v4/README.md) version 1 (step21) and 3 (step23). Version 4 (step24) has the results of version 3 in KWin, Weston and labwc 0.7.1. sway 1.12 and labwc 0.20.3 with versions 3 and 4 have the results of version 1, runs 53022546118 and 53033732733. "Early" is a button that is let go for the programs while the finger is still down:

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

## The first results

The first version of this test counted only in one process, so its "never two" wasn't shown for case 5. It is in the history of this file.
