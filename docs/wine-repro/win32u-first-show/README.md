# What is on the screen before a window has painted itself?

For the white flash that Inventor sometimes shows with a menu, and for white areas while a window is made larger. Codex asked for the measurement in the [review of step10](../../compatibility/review-step10.md); a correction can wait.

Wine fills the surface of a new window with 0xff, dce.c. So a window that hasn't painted yet may be white. That this is Inventor's flash is **not shown**.

first-show.exe shows 13 windows in turn: with and without a brush, WM_ERASEBKGND answered in three ways, with a caption, layered with attributes or a picture before or after, layered with nothing, composited. After each is shown, made larger, and shown a second time, the program is busy for 300 ms. The color of a point is read after 0, 20, 50, 100, 200 and 300 ms and after the painting.

It reads the screen, so it says nothing on Wine with Wayland (everything is black there). It only is a reference of Windows. It is in the package windows-measure-parts, with [layered-parts](../winewayland-layered-parts/README.md).

## Windows 11, 2026-12-29

[Results](../winewayland-layered-parts/result-windows11.txt), 64 and 32 bit the same but for the first look at 0 ms. What is seen until the window has painted:

| | shown | larger, the new part |
| --- | --- | --- |
| popup with a brush | the brush, within 20 ms | the brush |
| popup without a brush, or WM_ERASEBKGND does nothing | **what is below** | what is below |
| with a caption and a brush | the brush | the brush |
| **with a caption, without a brush** | **white** | **black** |
| layered with attributes, without a brush | what is below | black |
| layered with a picture | the picture | what is below |
| layered with nothing, or composited | what is below | what is below |

Hidden and shown again: a layered window with attributes shows its last contents at once, the others start again.

So Windows doesn't show a popup white before it has painted. Wine's new surfaces are white (0xff, dce.c). That fits the flash in Inventor **[?]**. It isn't shown to be the reason, and a correction comes after the stable 11.23. Windows 10 wasn't reached.
