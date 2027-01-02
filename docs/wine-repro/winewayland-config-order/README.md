# In which order do the requests and the answers come?

For R175, R176 and R177 of the [review of step34](../../compatibility/review-step34.md). A real compositor answers at once and nearly always in the same order, so these can't be seen there.

- [order-compositor.c](order-compositor.c) is a small Wayland compositor that shows nothing. **The program tells it what to do by the title of its window:** answer late, refuse, send a config now. It prints each request, config and acknowledgement. It never answers set_minimized, which xdg-shell allows. It also says when a window gets another transparency, for [layered-change](../win32u-layered-format/README.md#three-changes-at-once).
- [config-order.c](config-order.c) is the program, 26 cases with 51 checks. The first ten, with 17 checks, are from the review of step34, the next four, 25 checks in all, from that of [step35](../../compatibility/review-step35.md), the next six, 37 checks in all, from that of [step37](../../compatibility/review-step37.md), the next three, 45 in all, from that of [step38](../../compatibility/review-step38.md), and the last three from that of [step39](../../compatibility/review-step39.md). State, size, messages and calls are counted apart (R186). KNOWN is only printed for exactly the wrong size and messages that are known, any other one is a failure (R192). The height counts too. With "refuse" it runs three more cases, with "1" or "2" the first 14 or the others, so that both halves can run at the same time.
- [pause-listener.c](pause-listener.c) makes the moment of R175 as long as one likes: a thread waits after it has made a wl_callback and before that has its listener. Wine isn't changed for it. With OTHER_EVENT=1 it does another thing, [see below](#an-event-of-something-else-r182).
- [refuse-post.c](refuse-post.c) lets one message of the driver fail, [see below](#a-message-cant-be-posted-r190).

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
    gcc -O2 -Wall -shared -fPIC -DMESSAGE=0x80001001 -o refuse-post.so refuse-post.c -ldl
    x86_64-w64-mingw32-gcc -O2 -Wall -Werror -static -o config-order.exe config-order.c -lgdi32

Run, 75 seconds, in a prefix that has the Wayland driver set:

    ./order-compositor wl-order sh -c "wine config-order.exe"
    ./order-compositor wl-order sh -c "env PAUSE_MS=100 LD_PRELOAD=$PWD/pause-listener.so wine config-order.exe"
    ./order-compositor wl-order sh -c "env REFUSE_POST_FILE=/tmp/refuse LD_PRELOAD=$PWD/refuse-post.so wine config-order.exe refuse"

## Results of the cases 24 to 26, 2027-01-02, x86_64 and i686

For R203: the program hides and shows its window while it is being restored. Does the mark "is being restored" stay for the new toplevel?

- **24:** in WM_QUERYOPEN, with the window still minimized, and then it allows the restore. Right in step39.
- **25:** in WM_SYSCOMMAND, and the window is normal by then. Right in step39.
- **26, only printed:** it does the same as in 24 and then refuses, while another config waits. Everybody agrees that the window is minimized, but the next click of the user to restore it is lost. The one after that works. step35 does the same. What Windows does isn't measured **[?]**.

**step39 has 0 of 51 and 0 of 6 wrong,** x86_64 and i686, run in two halves of 25 and 26.

## Results of the cases 21 to 23 and 32, 2027-01-02, x86_64

| | Wine 11.23 | step35 | step37 | step38 | step39 |
| --- | --- | --- | --- | --- | --- |
| **21,** a config waits when the window is hidden, and it is shown later (R194) | size without the frame, as always there | right | right | **takes no config any more** | right |
| 22, the same, and it is shown before it looks at its messages | the same | right | right | right | right |
| 23, a minimized window that was maximized is hidden and shown, forgets that, and the compositor maximizes it | wrong | right | wrong | **wrong** | right |
| **32,** another config comes while the message for the first one fails, and no third one (R196) | not run | not run | wrong, as it is after each failure | **never used** | right |

- **21 is new in step38,** so that one isn't for the programs.
- **22** shows that the old message must go on counting: it is still there, and the new window uses it.
- **23** was found while 21 was written.
- **step39 has 0 of 45 and 0 of 6 wrong.** The 45 once without a pause, with 100 ms and with OTHER_EVENT=1. With 20 ms only the cases 15 to 23, so that says nothing about [the gap that stays](#a-gap-that-stays).

## Results of the 37 checks, 2027-01-02, x86_64

| | wrong | which |
| --- | --- | --- |
| Wine 11.23 | 24 | all but 2. Its maximized windows are 1280x800, without the frame, and that alone counts as a wrong size |
| step34 | 12 | 5, 6, 9, 12, 13, 15, 16, 17, 18 (two checks), 19, 20 |
| step35 | 5 | 14, 16, 18, 19, 20 |
| step37 | 6 | 15, 16, 17, 18 (two checks), 19 |
| step37, pause of 100 ms, and with OTHER_EVENT=1 | 6 | the same |
| **step38,** without a pause, with 20 ms, with 100 ms, with OTHER_EVENT=1 | **0** | |

step37 was measured here itself, it has 0 of the first 25 wrong (R193).

- **15, 17 (R189):** the program looks at its messages before it lets its window be restored, in WM_QUERYOPEN or before it hands WM_SYSCOMMAND on. The config was used up while the window was still minimized, and it came back small. **New since step36,** step35 is right.
- **16:** it refuses, and allows it later. The refusal is right everywhere. Later the window came back small, for the reason of 19.
- **18:** both dialogs, one after the other.
- **19:** the compositor maximizes a window that stays minimized, and then the user brings it back. It came back small in all builds before step38.
- **20,** the other way round: nobody has changed anything in the compositor, and the program itself forgets that its window was maximized. It has to come back normal. step35 is wrong because of R184.
- **4:** the known deviation, 1296x816 and "+oM+N", in step38 as before.

### A message can't be posted (R190)

The driver stores a config and posts a message to the window. refuse-post.so lets one of these fail, as when the server has no memory.

| | Wine 11.23 | step35 | step37 | step38 |
| --- | --- | --- | --- | --- |
| 30, a normal window, then another config | never used | never used | never used | right |
| 31, a window that is being restored, then another config | never used | never used | never used | right |

Case 31 only said so, now it is a failure if no message was refused (R199). Case 32 holds the thread for 800 ms before it learns of the failure, and the other config comes in that time.

As a config is stored already, no later one was ever posted. See [winewayland-config-post-failed](../../../patches/candidates/winewayland-config-post-failed/README.md).

## Results of the first 25 checks, 2027-01-02, x86_64

| | wrong | which |
| --- | --- | --- |
| Wine 11.23 | 16 | all but 2. Its maximized windows are 1280 wide, without the frame, and that alone counts as a wrong size |
| step34 | 5 | 5, 6, 9, 12, 13 |
| step35 | 1 | **14** |
| step35 with OTHER_EVENT=1 | 4 | 7, 8, 11, 14 |
| step36, without a pause, with 100 ms, with OTHER_EVENT=1 | **0** | |

- **11,** a config waits in the driver when the program asks for another state.
- **12,** the program refuses to be restored, looks at its messages meanwhile, and another config comes. It is asked twice, and the second one counts.
- **13,** it refuses each time. Six calls for six configs, and it stays minimized. Each call is inside the one before, because the program itself looks at its messages there. step34 and Wine 11.23 do the same.
- **14,** the program shows a dialog when it is restored, and the user maximizes its window before the dialog is closed.
- **KNOWN** in step36: case 4 keeps the size of 1296 and is maximized again for a moment. One size and one line of messages.

In all three cases where a config has to wait (6, 7 and 8) it now comes later, from a timer of the compositor: the title of a window is only sent when the program looks at its messages, so some of them hadn't waited before.

### An event of something else (R182)

With OTHER_EVENT=1 in place of PAUSE_MS the library lets an event come that has nothing to do with the request: the delete_id of another callback, in the moment before the driver looks whether its answer is there. The thread that reads the events stands still for that time. step35 took it for the answer, asked three times, and didn't know the waiting config for an old one.

## Results of the first 17, 2027-01-01, x86_64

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
