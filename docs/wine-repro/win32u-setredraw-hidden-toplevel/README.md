# MEASURE: a hidden top-level window made visible through its style

Original AI-assisted (Claude), LGPL-2.1-or-later. Written 2026-12-14 for
`patches/candidates/win32u-setredraw-show-repaint`. **Windows results: not
measured yet** - the expected values of the candidate's test come from
this program's Windows run, which is still to be done.

## Why

Autodesk Inventor 2027 shows "Non-Unique Project File Names" (when an
assembly references a file name that exists more than once in the
project) as a white window with only its "Other" button drawn. A `+win`
trace of Inventor showed that nothing calls `ShowWindow` for this dialog:
while it is still hidden Inventor sends it `WM_SETREDRAW(FALSE)`
(`RedrawWindow(RDW_VALIDATE | RDW_ALLCHILDREN)` in `DefWindowProc`), fills
the list, and `WM_SETREDRAW(TRUE)` sets `WS_VISIBLE`. Wine's
`update_window_state()` then maps the window with `SWP_NOREDRAW`, so the
window and its children never get `WM_PAINT`. On Windows the dialog is
drawn, so Windows paints such a window - this program measures how.

## What it does

`measure.c` creates a hidden top-level window (class with a counting
window procedure) and a visible child, then makes the top-level window
visible in one of four ways and prints, per case:

- `IsWindowVisible` and the `WS_VISIBLE` bit;
- `GetUpdateRect` of the window and of the child right after the change;
- `WM_PAINT`, `WM_ERASEBKGND` and `WM_NCPAINT` counts before and after
  500 ms of message pumping.

Cases: overlapped window with `WM_SETREDRAW` FALSE then TRUE; with
`WM_SETREDRAW` TRUE only; with `SetWindowLong(GWL_STYLE)` adding
`WS_VISIBLE`; an already visible overlapped window with `WM_SETREDRAW`
FALSE then TRUE (control: the documented case where the application
redraws); a captioned popup (like the dialog) with `WM_SETREDRAW` FALSE
then TRUE. `hold` as argument keeps the last window on screen for 15 s
for a look.

## Build and run

```sh
x86_64-w64-mingw32-gcc -municode -O2 -o measure-x86_64.exe measure.c -luser32 -lgdi32
i686-w64-mingw32-gcc   -municode -O2 -o measure-i686.exe   measure.c -luser32 -lgdi32
```

On Windows: run both from a console on a quiet, unlocked desktop and keep
the printed text (`measure-x86_64.exe > windows-x86_64.txt`). The program
writes no files and reads nothing but its own windows. Return the two text
files.

On Wine: `wine measure-x86_64.exe`.

## Results

| Run | Hidden window made visible by its style | Visible window, WM_SETREDRAW FALSE/TRUE |
| --- | --- | --- |
| winum-11.23-1 (`wine-2026-12-14/winum-11.23-1.txt`) | no update region, no WM_PAINT for window or child | no update region, no WM_PAINT |
| winum-11.23-1 + candidate (`wine-2026-12-14/candidate.txt`) | whole window and child invalid; one WM_PAINT, WM_ERASEBKGND and WM_NCPAINT each | unchanged: no update region, no WM_PAINT |
| Windows 10 x64 / i686 | to be measured | to be measured |

Both Wine runs were on KDE Plasma 6 (KWin, Xwayland), in a fresh prefix.
