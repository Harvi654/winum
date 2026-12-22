# Windows, coordinates and visibility

[Guide](README.md) · [Rendering](rendering.md) · [Experiments](evidence.md)

A window handle (HWND) identifies a window. A drawing may have its own
child HWND, a popup may be owned by the main window, and the pixels may
come from a separate process. Record these relationships independently.

## Which relationship changed?

| Relationship | Observation to collect | Counterexample to try |
| --- | --- | --- |
| Parent and child | Parent chain, child styles, ancestor visibility and client rectangles | Hide only the grandparent, then show it again |
| Owner and owned top-level window | Owner, activation, screen coordinates and stacking | Let a menu extend outside the owner, then minimize and restore the owner |
| Siblings | Order before and after a raise, flags and overlap | Move one with SWP_NOZORDER while the lower one keeps drawing |
| Input target | Window under the point, hit-test reply, focus and mouse capture separately | Repeat over an opaque child and a child returning HTTRANSPARENT on the same thread |

Use [Window Features](https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features)
to distinguish ownership from parentage and
[SetWindowPos](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos)
to choose the operation. Clipping every owned menu to its owner's client
area would hide part of a legitimate popup. A child can retain WS_VISIBLE
while an ancestor hides it. See the [Inventor regression](../patches/server-restore-ancestor-visibility.md).

## Compare rectangles in one space

1. Record the caller's DPI awareness, window DPI, monitor and work area
   with [GetMonitorInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getmonitorinfow).
   A panel or taskbar can leave less usable space than the monitor.
2. [GetWindowRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect)
   reports screen coordinates and may include invisible resize borders.
   For visible frame bounds also query
   [DWMWA_EXTENDED_FRAME_BOUNDS](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute).
   These bounds are in screen space without DPI adjustment. Normalize units
   before comparing them to a virtualized GetWindowRect result. [GetClientRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getclientrect)
   starts at the client's own origin. Use
   [MapWindowPoints](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-mapwindowpoints)
   on a single rectangle at a time. Preserve negative coordinates and use
   exclusive right and bottom edges.
3. Log [WM_GETMINMAXINFO](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo)
   before and after the application handles it. It can override the default
   maximized size, position and tracking limits. Capture the proposed and returned rectangles around
   [WM_NCCALCSIZE](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccalcsize).
   Record the eventual geometry after the change settles. Compare button
   maximize and drag-to-top separately, then restore and repeat.
4. Probe every edge and corner using
   [WM_NCHITTEST](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-nchittest).
   Compare the actual target with a direct query to the root. Verify a
   physical drag changes the expected edge. A resize cursor alone proves little.
5. Cross monitors in both directions. Record the suggested rectangle on
   [WM_DPICHANGED](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged),
   the application's response and the compositor scale. Keep logical
   coordinates separate from buffer pixels. For Per-Monitor v2 also record
   child notifications [before](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged-beforeparent)
   and [after](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged-afterparent)
   the top-level DPI change. Check the final child bounds after both.

**Example calculation.** For a custom frame with no separate caption, an outer rectangle starting at (-8,-8) with size
1936×1056 and eight-pixel insets on each side yields a client at (0,0)
of size 1920×1040. In another transition a 1920×1040 outer window with
a two-pixel bottom inset gives 1920×1038. That difference suggests where
to look for a strip. It does not justify adding two pixels to every window.
