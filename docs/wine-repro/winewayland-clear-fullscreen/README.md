# A transparent window over the whole screen

For the [black surface behind the menu of Inventor in GNOME](../../compatibility/review-step35.md#step35-in-gnome). **It is measured here without Inventor. Nothing is corrected yet.**

[clear-fullscreen.c](clear-fullscreen.c) has a green window and over it a second one that is transparent but for a red square in its middle. [clear-fullscreen.py](clear-fullscreen.py) looks at the screen, and clicks on the transparent part. Right is: green is seen there, and the green window gets the click.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o clear-fullscreen.exe clear-fullscreen.c -lgdi32
    python3 clear-fullscreen.py wine clear-fullscreen.exe

The compositor runs in an X server, and DISPLAY names that one. Mutter: `MUTTER_DEBUG_DUMMY_MODE_SPECS=1280x800 dbus-run-session -- mutter --nested --wayland --no-x11 --wayland-display NAME`.

## Results, 2027-01-02, the code of step38

| The upper window | Mutter 46.2 (GNOME) | Weston | sway | KWin 5.27 | labwc |
| --- | --- | --- | --- | --- | --- |
| opaque, whole screen | right | right | right | right | right |
| **transparent, whole screen,** with an owner | **black, no click** | **black, no click** | **black, no click** | right | right |
| the same without an owner | **black, no click** | **black, no click** | **black, no click** | right | right |
| the same, topmost tool window | **black, no click** | **black, no click** | **black, no click** | right | right |
| the same, not activated | **black, no click** | **black, no click** | **black, no click** | right | right |
| the same over a window that isn't maximized | **black, no click** | **black, no click** | **black, no click** | right | right |
| **transparent, one pixel smaller,** with an owner | right | right | right | right | right |
| the same without an owner | right | right | green, but no click | right | right |

A window as large as the work area is black too, here that is the whole screen. In one run of Weston the red of the first two cases was still dark, because it fades a new window in.

## What it shows

- **Measured:** where there is black, the click is lost too, each time. Neither of our windows gets it. **That they have one cause is likely [?], not proven:** sway also loses a click where the green can be seen, with a window one pixel smaller and without an owner. So a click can get lost without the black.
- **Measured:** winewayland asks for fullscreen for each of these windows (WAYLAND_DEBUG), and not for those that are one pixel smaller.
- **Documented:** xdg-shell says that a compositor must not show what is below a fullscreen surface that isn't opaque, but for surfaces of its own tree. So Mutter, Weston and sway are right, and KWin and labwc are kind.
- **Hyprland [?]** isn't measured. It may do either.
- **Wine 11.23** asks for fullscreen too. In Mutter it showed the green in four runs, and black in one of eight cases in a fifth one. It doesn't acknowledge the answer of the compositor until something is drawn again. That looks like luck **[?]**. And there the transparent window gets all clicks, which is wrong in another way.
- **That Inventor's menu is such a window is still [?].** Everything that is known of it fits: the black, the menu that can be seen, the clicks that do nothing.

## What could be done, later

Not to ask for fullscreen for a window whose picture has transparent places, but to put it on its owner as one a pixel smaller is. Then it belongs to the tree of the owner, and the rule doesn't apply. Open **[?]**: one without an owner, one that becomes opaque later, a game with a layered window, and a panel of the desktop that would stay above it. A ban of fullscreen for all layered windows would be too much.
