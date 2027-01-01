# In which order do the requests and the answers come?

For R175, R176 and R177 of the [review of step34](../../compatibility/review-step34.md). A real compositor answers at once and nearly always in the same order, so these can't be seen there.

- [order-compositor.c](order-compositor.c) is a small Wayland compositor that shows nothing. **The program tells it what to do by the title of its window:** answer late, refuse, send a config now. It prints each request, config and acknowledgement. It never answers set_minimized, which xdg-shell allows. It also says when a window gets another transparency, for [layered-change](../win32u-layered-format/README.md#three-changes-at-once).
- [config-order.c](config-order.c) is the program, 10 cases with 17 checks.
- [pause-listener.c](pause-listener.c) makes the moment of R175 as long as one likes: a thread waits after it has made a wl_callback and before that has its listener. Wine isn't changed for it.

Build:

    for p in xdg-shell viewporter; do
        xml=/usr/share/wayland-protocols/stable/$p/$p.xml
        wayland-scanner server-header $xml $p-server.h
        wayland-scanner private-code $xml $p.c
    done
    xml=/usr/share/wayland-protocols/staging/alpha-modifier/alpha-modifier-v1.xml
    wayland-scanner server-header $xml alpha-modifier-v1-server.h
    wayland-scanner private-code $xml alpha-modifier-v1.c
    gcc -O1 -Wall -Wno-strict-prototypes -I. -o order-compositor order-compositor.c xdg-shell.c viewporter.c alpha-modifier-v1.c $(pkg-config --libs wayland-server)
    gcc -O1 -Wall -shared -fPIC -o pause-listener.so pause-listener.c -Wl,--no-as-needed -lwayland-client -ldl
    x86_64-w64-mingw32-gcc -O2 -Wall -Werror -static -o config-order.exe config-order.c -lgdi32

Run, 20 seconds, in a prefix that has the Wayland driver set:

    ./order-compositor wl-order sh -c "wine config-order.exe"
    ./order-compositor wl-order sh -c "env PAUSE_MS=100 LD_PRELOAD=$PWD/pause-listener.so wine config-order.exe"

## Results, 2027-01-01, x86_64

step35: five runs without a pause and three with 100 ms, all the same. With 20 ms: [see below](#a-gap-that-stays).

"Wrong" of 17 checks. The expected values are what the program or the user asked for last. Windows has no such answers, so nothing of this can be measured there.

| Case | Wine 11.23 | step34 | step34, pause of 100 ms | step35, pause 0 and 100 ms |
| --- | --- | --- | --- | --- |
| 1 maximized, and the user takes it back | 1 | 0 | **1** | 0 |
| 2 refused, at once and later | 0 | 0 | **2** | 0 |
| 3 two requests before the first answer | 2 | 0 | 0 | 0 |
| 4 a late answer with the state of an old request | 1 | 0 | 0 | 0, see below |
| 5 minimized, and the user wants it back | 2 | **1** | **2** | 0 |
| 6 a config waits when the window is minimized | 1 | **1** | **1** | 0 |
| 7 the same with "activated" | 1 | 0 | 0 | 0 |
| 8 restored by the user, minimized by the program | 1 | 0 | **1** | 0 |
| 9 a fixed size, and a config for its limits at once | 1 | **1** | 0 | 0 |
| 10 the same, that config comes later | 1 | 0 | 0 | 0 |
| **All** | **11** | **3** | **7** | **0** |

- **R175,** the pause: after the lost answer every config counts as an old one. What the user does in the compositor has no effect any more, and a minimized window can't be brought back.
- **R176,** case 6: step34 never acknowledged the config that waited. In the output "config f 17" has no "ack 17".
- **R177,** case 9: step34 maximized the window, took that back and maximized it again.
- The one of case 5, and the check of case 6 that fails: [winewayland-restored-config](../../../patches/candidates/winewayland-restored-config/README.md), found here.

**Case 4 looks better than it is.** It only checks that the window is a normal one in the end. It is, but in two of the three runs it was maximized again for a moment and kept the large size, 1296 in place of 500. The late answer is sent after the compositor has seen the second request, so nothing in the protocol tells that it is an old one. No compositor that we know does that.

### A gap that stays

With a pause of **20 ms** two of four runs of step35 had one check wrong, in case 3: the window was maximized again for a moment, and kept the large size. The library sends the mark to the compositor and holds the request back. If the compositor sends the answer to the request before in exactly these 20 ms, it comes after the mark, and looks like a new one.

Without the library nothing is between the two but a few instructions. Another thread may send the mark in that moment **[?]**, so the gap is very small, but it isn't gone. To send the mark after the request doesn't help: then the right answer may come before it. The state is right in the end, only the size isn't, and that has the reason of [fault d](../../compatibility/window-state-machine.md#what-isnt-right-and-why).

The first version of the program read the state before it waited for the answer, and had many wrong failures. The pause stopped the program at its start, until the library sent what was waiting before it paused.
