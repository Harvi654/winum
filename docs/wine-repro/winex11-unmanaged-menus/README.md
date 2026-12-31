# winex11: a captionless popup shown without activation stays managed

Original synthetic C reproducer, written with AI assistance; LGPL 2.1 or later.
No Autodesk, DevExpress or Microsoft code, binaries, symbols or disassembly
were used.

`menu.c` creates three windows the way DevExpress creates its menus in Vault
Explorer 2027 (seen with the trace patch that logs which rule of
`is_window_managed()` made a window managed):

| Window | Created | Before the first show | Shown with |
|---|---|---|---|
| `caption` (control) | overlapped, style `04c00000` after creation | unchanged | `SWP_SHOWWINDOW \| SWP_NOACTIVATE`, topmost |
| `menu` | overlapped, `WS_EX_TOOLWINDOW` | style set to `WS_POPUP \| WS_CLIPSIBLINGS` (`94000000` when shown) | same |
| `menu-layered` | the same plus `WS_EX_LAYERED` | the same | same |

On Windows a popup without caption, frame or sysmenu that is shown without
activation is an ordinary popup. Wine marks every overlapped window managed at
creation (it always has `WS_CAPTION` then) and never switches it back, so the
menus become managed X windows. Under KWin they end up below KWin's own
override-redirect shadow window: the menu opens, but is not visible.

`check.sh` runs the program and asks the X server about each window
(`check.py`, libX11 through ctypes): override-redirect or managed, and whether
the window manager lists it in `_NET_CLIENT_LIST`.

## Build and run

```sh
x86_64-w64-mingw32-gcc -O2 -Wall -o /tmp/menu.exe menu.c -lgdi32 -luser32
export WINEPREFIX=$(mktemp -d)/wxr-prefix
wineboot -i >/dev/null 2>&1; bash check.sh /tmp/menu.exe
```

Use a new throwaway prefix, not a CAD prefix. Not directly in `/tmp`:
Wine refuses to create a prefix in a folder the user does not own
("'/tmp' is not owned by you"), and `check.sh` then prints nothing.

## Results, 2026-12-05 (before the patch)

Released `winum-11.23-1`, Arch + KDE Plasma 6 on Wayland (Xwayland), AMD
RX 9060 XT (maintainer):

| Window | `winum-11.23-1` |
|---|---|
| `caption` | managed, WM client |
| `menu` | managed, WM client |
| `menu-layered` | managed (not listed by the WM) |

The same as on 11.20 without the candidate: the bug is still there on
11.23.

## Results, 2026-12-05 (with the patch)

Test build of `test-run/winex11-unmanaged-before-map-1` (`3814490`, the
winum-11.23-1 series plus the candidate; [run
47471068886](https://github.com/Harvi654/winum/actions/runs/47471068886),
`winum-11.23-1-x86_64.tar.xz` sha256 `c7270f93...a3206`), same machine,
new throwaway prefix:

| Window | Test build |
|---|---|
| `caption` | managed, WM client |
| `menu` | override-redirect |
| `menu-layered` | override-redirect | The three grey windows are shown
for four seconds; don't click them.

## Results, 2026-11-07

Arch (CachyOS), KDE Plasma 6 on Wayland with Xwayland, Wine 11.20 with the
Inventor project's winex11 patches (`wine-11.20-6`):

| Window | Unpatched | With the candidate |
|---|---|---|
| `caption` | managed, WM client | managed, WM client |
| `menu` | managed, WM client | override-redirect |
| `menu-layered` | managed (not yet listed by the WM) | override-redirect |

In Vault Explorer 2027 with the dark theme, all menus and context menus were
visible with the candidate, also when opened a second time.

## Paired L2, 2026-11-08

`user32_test.exe win` and `msg` (Wine 11.20, x86_64), each run twice with the
unpatched and the patched `winex11.so` (otherwise identical `wine-11.20-6`
runtime), fresh prefix per build, on the live KDE Plasma 6 / Xwayland desktop
(screen lock off, nobody at the machine):

| Build | `win` round 1 | `win` round 2 | `msg` round 1 | `msg` round 2 |
|---|---|---|---|---|
| unpatched | 6 failures | 7 failures | 0 | 0 |
| candidate | 7 failures | 7 failures | 0 | 0 |

The failing `win` lines are the same in both builds: 10689/10690 (mouse
hit test through a transparent window) in every run, and one focus or
activation block that varies from run to run (11079, or 11495/11506 with
`WM_ACTIVATEAPP`). Every line the candidate failed also failed without it.
An earlier run with the screen lock active failed more of the same
focus/activation tests in both builds and was discarded. The summary counts
are one or two higher than the five `Test failed` lines in each log; the
remaining failure was not attributed (the logs were not kept).
