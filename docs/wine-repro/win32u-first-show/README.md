# What is on the screen before a window has painted itself?

For the white flash that Inventor sometimes shows with a menu, and for white areas while a window is made larger. Codex asked for the measurement in the [review of step10](../../compatibility/review-step10.md); a correction can wait.

Wine fills the surface of a new window with 0xff, dce.c. So a window that hasn't painted yet may be white. That this is Inventor's flash is **not shown**.

first-show.exe shows 13 windows in turn: with and without a brush, WM_ERASEBKGND answered in three ways, with a caption, layered with attributes or a picture before or after, layered with nothing, composited. After each is shown, made larger, and shown a second time, the program is busy for 300 ms. The color of a point is read after 0, 20, 50, 100, 200 and 300 ms and after the painting.

It reads the screen, so it says nothing on Wine with Wayland (everything is black there). It only is a reference of Windows. **Not measured yet.** It is in the package windows-measure-parts, with [layered-parts](../winewayland-layered-parts/README.md).
