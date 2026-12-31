# A layered window is drawn before it is shown

Status: **trial**, waits for review, for a test in Wine's test suite and for L4. Not in patches/series. In step10. v1 is in step9 and [hangs](../winewayland-cursor-lock/README.md). After win32u-ulw-keep-layered-surface of pull request 14.

In plain words: the menu of the right mouse button lies in a transparent window as large as the screen. Wine first gave the window an empty sheet, which is white, and painted it afterwards. If the desktop looked in between, it showed the white sheet. Now the sheet
starts transparent and is painted first.

## The problem

Inventor on step8, KDE, 2026-12-28, with a video: at some clicks with the right mouse button a translucent white rectangle in the form of the screen, for one frame.

- window_surface_create() in win32u/dce.c fills a new surface with 0xff. In a layered surface that is white and opaque.
- NtUserUpdateLayeredWindow() called apply_window_pos() with the new surface, then drew. Between them another thread can flush the surface, winewayland does it when the first configure arrives.

Wine 11.23 has both lines, the white doesn't come from pull request 14. Whether one of its patches makes the moment more frequent was not measured. **That the flash in the video is this picture is concluded from its form, its color and its size [?].**

## The fix

- A new layered surface starts transparent.
- Draw, set the alpha mask, then give the surface to the window.
- What waits for the flush is taken away while the window is changed, and flushed at the end. Then the driver knows the new size.

The third point came from two mistakes. The first draft showed the picture of the step before after small changes of the size; layered-steps.exe has steps for it now. v1 let the flush happen during the change and repeated it. That flush came with the user lock held, and Inventor hung.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here. The whole build is step10 |
| L1 | what Windows shows was measured with [layered-part.exe](../../../docs/wine-repro/winewayland-layered-white/README.md) on Windows 10 and 11, x86_64 and i686, 2026-12-28: transparent where nothing was drawn, as with the patch. A test in Wine's test suite is **not written yet** |
| L2 | on-screen 8 of 8, dialog-owner 13 of 13 (both x86_64 and i686), edge-drag 8 of 8 (two ways), drag-release 4 of 4, cursor-clip 24 of 24, dialog-owner stress without an error. The tests of user32 were not run |
| L3 | [layered-white.exe](../../../docs/wine-repro/winewayland-layered-white/README.md): step8 sends 9 white pictures in 100 rounds, or 183 when the window grows, with this none of 1871 has a wrong pixel. layered-steps.exe: 14 of 15 pictures as before, one was white. [menu-stress.exe](../../../docs/wine-repro/winewayland-cursor-lock/README.md): v1 hangs, v2 doesn't, also without winewayland-cursor-lock |
| L4 | Inventor 2027 on step10, 2026-12-29, DirectX 12, KDE, AMD: usable for longer work. **A white window still flashes now and then.** AutoCAD 2027 on step24, 2026-12-31: right |

## Open

- **It takes the edge of Inventor's model tree away from the mouse.** The upper 128 points of that edge could be taken only because of the white. The cause is another fault, in Wine 11.23, [a proposal is there](../win32u-narrow-shape/README.md). Windows shows no white in this place either.
- **The flash isn't gone in Inventor, step10.** The white first picture of a layered window was one way to it, there is another one. Every window that isn't layered still starts white, and the list below the menu may be such a window **[?]**. Next: a video frame by frame, or the trace of the windows.
- With a new size Windows drops the old picture outside of prcDirty. Wine does that only when the size needs a new surface, at steps of 128 pixels. With a smaller change the old picture stays there. Read in the source, not run. It was like that before the patch.
- winex11 uses the same code and was not run.
- A window that Wine scales for its DPI goes through a second surface. Read, not run.
- A window with SetLayeredWindowAttributes() still starts white, as every other window does.
