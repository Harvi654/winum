# Which child window can be seen

For step 3 and 4 of [the consolidation](../../compatibility/consolidation.md): one solution for order, visibility and clipping of the areas that the graphics card draws.
Rules and open questions: [who owns which picture](../../compatibility/surface-ownership.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o child-order.exe child-order.c -lopengl32 -lgdi32
    child-order.exe                                                    on Windows and X11, it looks at the screen itself
    DISPLAY=:N python3 child-order.py wine child-order.exe external    on Wayland, in a Weston that runs in the X server :N

24 cases with 80 points: two OpenGL windows that overlap, a GDI panel over them, a window inside of one, an owned popup, and a window of another process. They are raised, hidden and moved, and then **all draw again**. What has to be seen is
what the order of the windows says. Which one drew last must not matter. Order without drawing is not asked here, Windows itself shows old pixels then ([K1](../wayland-k1/README.md)).

## Measured in the container, 2026-12-27

No graphics card, x86_64. pr14-core-8 also as i686: the same.

| | winum-11.23-2, and the core with v3, A01 and A09 | pr14-core-8 |
| --- | --- | --- |
| two windows, order and raising (6) | **right** | 3 of 6 wrong: **whichever drew last goes below** |
| hidden, shown, moved (4) | **right** | 1 of 4 wrong, the same reason |
| a window inside of one (2) | **right** | 1 of 2 wrong, the same reason |
| an owned popup (3) | **right** | 1 of 3 wrong: not the popup, the two windows |
| another process, above and below (4) | **right** | 2 of 4 wrong, the same reason |
| a GDI panel over a part (2) | wrong: the graphics lie over the panel | wrong |
| a GDI panel covers one window as a whole, the other in part (1) | wrong: both can be seen | half: the window that is covered as a whole is hidden, the other isn't cut |
| the panel below, and hidden (2) | **right** | **right** |

In plain words: the released patch (v3) puts the areas in the right order, but doesn't know when one is covered. The two from pull request 14 (B02, B03) know when one is covered as a whole, but have no order. None of them cuts. **So neither
replaces the other, and step 3 needs both.** With them only the three cases of the panel over a part should be left, for step 4.

**With both, the same day:** [winewayland-client-surface-order](../../../patches/candidates/winewayland-client-surface-order/README.md) has 3 of 80 points wrong, x86_64 and i686, and they are these three.

With programs that draw all the time the wrong order would change with each frame. That Inventor doesn't show it means that its areas don't overlap, or that the upper one draws first.

## While everything changes: order-race.c

    order-race.exe 12 storm     raise, lower, move, hide, show, other parent, while four threads and another process draw
    order-race.exe 12 still     nothing changes, two of the four windows are covered by a panel

It ends with `ok` and the frames per second, or with `HANG` and where. x86_64, without a graphics card:

| | storm | still |
| --- | --- | --- |
| pr14-core-7 | **hangs while the windows change**, 1 of 1 | **the covered windows stop after one frame** |
| pr14-core-8 | **hangs while the windows change**, 3 of 3 | **the covered windows stop after one frame** |
| and the order | goes on, but the covered windows stop, 2 of 2 | the same |
| and [winewayland-gl-hidden-swap](../../../patches/candidates/winewayland-gl-hidden-swap/README.md) | ok, 2 of 2, i686 1 of 1 | ok, i686 too |

Two different defects, explained in the READMEs of the two patches.

**Limits.** Without a graphics card the images of the other process arrive black. `CHILD_ORDER_BLACK=cyan` takes black for that window, so its place is measured and its contents are not.
[Windows 10 and 11](../windows-measure-order-2026-12-27/README.md) show what the program expects, in 79 of 80 points. The one is a question that it asks too early.
