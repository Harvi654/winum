# Where a menu and the small window below it end up

AutoCAD 2027 on step10, 2026-12-29: the menus of the status bar (scale, workspace) open near the middle of the screen, not at their button. The maintainer's pictures from Windows show them at the button. Their lower ends are at the same height, about 518 of 1080, whatever their size.

popup-place.exe opens a popup (100x300, has to be at 1000,440) in nine ways, in four of them with a small anchor window below it (20x20, at 1000,740). popup-place.py finds both on the screen by their colour.

    x86_64-w64-mingw32-gcc -O2 -o popup-place.exe popup-place.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 popup-place.py wine popup-place.exe

## Results, 2026-12-29, 1280x800, KWin 5.27.11

step5 and step10 are the same, x86_64. The first four cases also with i686 and step10.

| | Case | Popup | Anchor |
| --- | --- | --- | --- |
| a | the anchor has no owner, is shown without being activated, and owns the popup | right | right |
| **b** | **the same, but the anchor is activated** | **630,90** | **630,390, the middle of the screen** |
| c | the anchor is owned by the main window | right | right |
| **d** | the anchor has no owner and is never shown | **not on the screen** | - |
| **e** | no owner, activated when shown | **590,250, the middle** | - |
| f | no owner, not activated | right | - |
| g | as f, 1x1 at 0,0 first, moved later | right | - |
| **h** | no owner, not activated, begins above the screen (y -50) | **590,250** | - |
| i | as f, activated later | right | - |

Weston: the same cases are wrong, only the places differ.

## Why

**Source, Wine 11.23:** is_window_managed() says yes for every window that is activated when it is shown. Then it is an xdg_toplevel, and the compositor chooses its place. The popup is a part of the anchor, so it keeps its distance to it and moves along. In case h win32u looks for a window below the left upper corner, there is none, and the popup becomes a window of its own. The rule is in Wine without our patches; there it was read, not run.

**That AutoCAD does what case b does is a hypothesis [?].** It fits: both menus end at the middle of the work area, and one that begins above the screen is not what a compositor does with a window of its own. To be shown with

    export L4_TRACE=windows
    python3 docs/wine-repro/winewayland-inventor/place-report.py LOG_DIRECTORY

It lists the small windows that the compositor places, and what lies on them.

## Not run

Windows. popup-place.c itself wasn't run there, only the menus of AutoCAD were compared.
