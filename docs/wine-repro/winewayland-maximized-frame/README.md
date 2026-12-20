# Maximized frame and work area

The native KDE Wayland frame trace on f660d13 recorded a 1920x1040
configure. At mark 5 the outer window shrank from 1928x1088 to 1920x1040
at (-4,-4). The client returned by WM_NCCALCSIZE remained (0,0)-(1920,1078).
At mark 7 a direct transition from 1149x1040 produced the same client.
Restore at 6 and 8 returned to matching rectangles. At mark 3 the tiled
width changed from 960 to 1149 without a logged SC_SIZE. This is compatible
with compositor resizing. The trace cannot establish untiled edge behavior.

Wine 11.23 dlls/winewayland.drv/display.c initializes rc_work from
rc_monitor. In dlls/win32u/window.c get_maximized_rect may use rcWork,
and calc_ncsize accepts the returned client. Check the actual API
values before choosing a fix. Neither a taskbar height nor a frame
thickness can be inferred from the client overrun alone.

## Measurement

[Bundle 50677423168](https://github.com/Harvi654/winum/actions/runs/50677423168)
uses the same two executables on both systems. Keep a visible desktop
panel with auto-hide off. Use one monitor at 100% where possible.

* Run `bash "$POPUP_BASE" vkclip3 max-frame` on KDE. The script downloads
  and checks the bundle and runs both programs in a disposable prefix.
* Copy the clean bundle to offline Windows 10 and run run-measure.bat.
  Return both result-max-frame files and exitcodes.txt. The bundle-only
  command is `bash "$POPUP_BASE" bundle max-frame`.

Each case shows, maximizes, restores, changes normal size and maximizes
again. Standard uses DefWindowProc. Work-client deliberately sets the
maximized client to the monitor work area. It models one possible
application policy and makes no claim about AutoCAD internals.
All boxes are screen edges. SPI_GETWORKAREA describes the primary monitor.
The last NCCALCSIZE pair per interval can precede a later reposition.
Positive overflow means the client extends past the outer right or bottom
edge. Compare client to work and monitor as well. A window with a normal
frame may legitimately extend beyond the work area. Completion and exit
zero mean the measurement ran, without asserting a particular geometry.
