# Review of step35

[Guide](README.md) · [What was asked](review-request-step35.md) · [Review of step34](review-step34.md) · [One build from both sides](consolidation.md) · [The consolidated series](../../patches/candidates/consolidated/README.md)

Answers to the independent review (Codex) of step35, 2027-01-02. Its decision: step35 may take the place of step34 as the main reference after L4. Before the manifest is frozen R182 has to be corrected, and R183 to R185 tested. **That changed here:** a fault of step35 was found on the way, so step36 is to be tested in the programs in its place, and **step34 stays the main reference until then.** Nothing is approved for patches/series.

"Measured" means that the fault was made to happen in a test, "source" that it was only read. None of these was seen in a program.

## The findings

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R182** | the number of handled events has those of the display in it | **Measured:** three marks for a request in place of one, and 3 of 18 checks wrong | corrected, [winewayland-state-mark-answer](../../patches/candidates/winewayland-state-mark-answer/README.md) |
| **R183** | the message that a swapchain is gone can be overwritten, a hypothesis | **Measured,** as the review describes it: [the program waits for ever](../wine-repro/wayland-k1/lost-image.md#the-message-is-overwritten-r183) | corrected, [win32u-swapchain-destroy-refused-v2](../../patches/candidates/win32u-swapchain-destroy-refused-v2/README.md) |
| **R184** | SetWindowPlacement() changes what the window remembers also if the restore is refused | **Measured on Windows 10 and 11:** [Windows does the same](../wine-repro/win32u-minimized-commands/README.md#a-command-is-refused-r184). SetWindowPlacement() sets what the window remembers from its flags, refused or not. But the same measurement shows a fault of step35: with SW_SHOWNOACTIVATE it makes a maximized window, where Windows and Wine 11.23 make a normal one | [win32u-minimized-commands-v2](../../patches/candidates/win32u-minimized-commands-v2/README.md), 90 of 90 cases, step36 has 81. **Its test passed on Windows 10 and 11,** 439 tests. In step37 |
| **R185** | a config that comes while SC_RESTORE is handled, a hypothesis | **Measured.** The case of the review is right: two calls, the last config counts. No endless calls: one for each config. But in a program that shows a dialog there its window gets no config until that is closed. **A fault of step35,** step34 doesn't have it | corrected, [winewayland-restored-config-v2](../../patches/candidates/winewayland-restored-config-v2/README.md) |
| **R186** | the test says PASS though the size is wrong | agreed. State, size, messages and calls are counted apart now, and a known deviation is printed as KNOWN | corrected, [config-order](../wine-repro/winewayland-config-order/README.md) |
| **R187** | the header of win32u-swapchain-import-failed-v2 isn't exact | agreed | put off until the patches are tidied, as the review says |

The gap that stays is accepted under the condition that it is recorded. The review's point that a thread can be stopped there by the scheduler too is right, so it can also happen without the library. Its advice, to keep the normal size of the window when a maximize is refused or passes, is fault d, which waits for Hyprland.

## step36

step35 with the two new versions and winewayland-state-mark-answer, 177 patches.

step37 is step36 with [win32u-minimized-commands-v2](../../patches/candidates/win32u-minimized-commands-v2/README.md) in place of version 1, 177 patches, series 2916650ecc8f. Only one place in the code is different. **It is the one to test in the programs.**

## Tests of step36

Here, x86_64, without a graphics card, with the same code in a local build.

| | |
| --- | --- |
| [The order of requests and answers](../wine-repro/winewayland-config-order/README.md) | 0 of 25 checks wrong, without a pause, with 100 ms and with an event of something else. step35 has 1, and 4 with that event, step34 5. With 20 ms [the gap that stays](../wine-repro/winewayland-config-order/README.md#a-gap-that-stays), 1 wrong in one run |
| [Other programs' windows](../wine-repro/wayland-k1/lost-image.md#the-message-is-overwritten-r183) | backfail and back right, back in i686 too. 24 other cases of cycles.c: all end, no handle is left. Three of them didn't get their first window in one run, next to other tests. Run twice more alone they are right; why it was so isn't known |
| [The states of a window](../wine-repro/winewayland-window-states/README.md) | KWin 5.27, labwc, Weston, KWin with two monitors, i686 in KWin: 0 wrong. sway 11, sway with tiles 7, as before |
| the same with the task bar | KWin and labwc: 9 of 9 steps |
| quick changes, 60 rounds | KWin and Weston 0 wrong. labwc 6, the refusal that is known |
| user32 win (KWin), msg (Weston) | 15 and 31 failures, as many as with step34 and step35 |
| Dialogs, windows on the screen, edges | 12 of 13 (the other one can't be judged in KWin), 9 of 9, 8 of 8, as before |
| Moving, releases, splitters, a circle of owners, the limits of the mouse | right, 4, 8, 5 and 24 cases. Small windows with a hidden owner: Weston 18 of 18, KWin and labwc 15, the same lines as step34 |
| X11 (L2) | run 53222165859: nothing new, [the same as step35](review-step34.md#tests-of-step35) |
| L4 | not with this build, with step37 |

step37 once more, here: refused commands 90 of 90, all commands for a minimized window 48 of 48, user32 win and msg with failures in the same lines as step36. The table above was run again with it: the same numbers in each line, with the exception that no case of cycles.c but backfail was repeated. [Its own results](review-step37.md#step37-by-itself-r193).

## step35 in GNOME

2027-01-02, the maintainer, a quick look, Arch Linux with GNOME on Wayland, AMD RX 9060 XT, Mesa 26.3.3. Build step35, run 53213336994. The first test in a desktop other than KDE. Inventor's graphics driver wasn't written down. The version of GNOME isn't known: l4.sh wrote that of KWin, which was only installed. It is corrected.

- **AutoCAD 2027:** in order. 138 seconds, all images returned but one that was on its way when its swapchain ended, no warning. Exit 96, as always.
- **Inventor 2027:** in order but for one thing. 87 seconds, 264 of 264 images returned, no warning.

**The menu of the right button in Inventor is on a black surface.** In place of the model and the ribbon there is black all over, only the menu and its round buttons can be seen. Clicks beside it with either button don't close it, Escape does. After that the picture is right. It is so each time. Not seen in KDE. The coloured stripes in the recording are from the recorder, says the maintainer.

**Only recorded, nothing is changed for it,** by the maintainer's wish. For later, all **[?]**:

- The menu is probably a transparent window as large as the screen. winewayland asks for fullscreen for a window that covers the whole screen (source). The rules of xdg-shell say that a compositor must not show other windows behind a fullscreen surface that isn't opaque. Mutter may keep to that with black, and KWin may not. Then it would be right of GNOME, and a transparent window must not be made fullscreen by the driver.
- The clicks may belong to the same thing: Windows passes a click on a transparent place on to the window below, and that closes the menu.
- To find out: [the timeline of l4.sh](../wine-repro/winewayland-inventor/README.md) in GNOME, and a small test with a transparent window over the whole screen in Mutter. Hyprland should be looked at for the same.

**Measured since, without Inventor:** [a transparent window over the whole screen](../wine-repro/winewayland-clear-fullscreen/README.md) is black in Mutter, and no window gets the clicks.

## Not done

- L4 in KDE: step35 wasn't run there before its fault was found. Step37 will be the one to test.
- The black surface in GNOME, above.
- Hyprland, NVIDIA, scales of 125 and 150 %, two real monitors: wait for a tester with such a computer.
- Faults d and e of [the table](window-state-machine.md#what-isnt-right-and-why).
- The whole paired run under Wayland, when the series is closed.
- **Found on the way, source:** a new title of a window is only sent to the compositor when something else is sent. If a program changes it and then works without looking at its messages, the title bar and the task bar show the old one. In Wine 11.23 too.
