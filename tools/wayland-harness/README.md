# Wayland harness: window behaviour tests without a person at the screen

Runs a Wine build on the Wayland driver inside a nested Hyprland, drives
the compositor with `hyprctl` and checks screenshots by script. One
scenario takes about 25 s. Written 2026-12-18 for the Inventor Wayland
work (frame stripes, cut-off contents, black WebView after maximize),
where each "build, ask the maintainer to try, wait for a description"
round took an hour and the descriptions could not say which pixel row
was wrong.

## What it checks
`frametest.c` is a small Win32 program whose client area is pure green
and whose OpenGL child window (lower half) is pure blue. Options make it
behave like the program being debugged (see the comment at its top):
`custom` lays out a maximized window from the monitor work area, like
Inventor's custom frame; `remote` creates the GL child from a second
process, like WebView2's GPU process; `lazy` draws only when the window
changes, like WebView2.

`scenario.sh` steps the window through tiled, maximized, tiled,
maximized, tiled, floating, tiled. After each step `analyze.py` reads
the window box from `hyprctl clients` and the screenshot and prints:

- `left/top/right/bottom`: rows or columns at each edge, in physical
  pixels, that are not client color - frame borders, stripes, a caption
  (a normal window's caption is 26 at scale 1.25 and is expected);
- `gl_blue`/`gl_black`: share of the GL child area that is drawn / black;
  when not drawn, it is checked again 4 s later (`after4s`), which tells
  a transient frame from one that stays;
- the window's own view (`size max=.. window=.. client=.. work=..`) from
  `frametest.log`.

`lat.py` measures how long the frames of the remote GL child wait for the
main window's process (`busy` makes the main window's thread sleep
300 ms each second, like an application busy starting up):

```sh
WDBG=+d3dkmt,+wgl,+timestamp,+pid timeout 12 ./wine.sh WINE_DIR frametest.exe dpi remote busy > lat.log 2>&1
python3 lat.py lat.log    # drawn=.. lost=.. presented=.. latency median=.. p90=.. max=..
```

Its numbers decide; look at the screenshots
(`$WLT_STATE/shot-*.png`) only to understand a failure.

## Use
Needs Hyprland, `hyprctl`, `jq`, `grim` (fetched with nix if missing),
`uv`, and zig (or MinGW) for the test program.

```sh
nix shell nixpkgs#zig --command zig cc -target x86_64-windows-gnu -O1 \
    frametest.c -o frametest.exe -luser32 -lgdi32 -lopengl32
WLT_HOST_DISPLAY=<parent wayland socket> ./start.sh
./scenario.sh /path/to/wine-build dpi custom remote lazy
WDBG=+wgl,+d3dkmt,+timestamp,+pid ./scenario.sh /path/to/wine-build ...   # traces in frametest.log
./stop.sh
```

`WINE_DIR` is anything with `bin/wine` and `bin/wineboot`: a built
winum from the flake, or a build tree. For quick iterations, build Wine
once in a tree (`nix develop <winum drv> --command bash -c 'source
$stdenv/setup; unpackPhase; patchPhase; configurePhase; make -j8'`),
then rebuild only the changed DLLs (`make dlls/winewayland.drv/all
dlls/win32u/all`) and point the harness at the tree: a change is tested
in about a minute.

The parent display: the nested Hyprland opens a window in it. To keep
it off the screen, run it inside a hidden compositor, e.g. an
agent-workspace KWin session (its socket is the session's
`workspace-wayland`); its own Hyprland backend did not start with
Hyprland 0.57 (Lua config) at the time of writing. Mode and scale are
in `hyprland.lua` (3840x2160 at 1.25, gaps 5, no animations, magenta
background so uncovered areas stand out).

## Lessons from the first use
- Rare failures need repeated runs: loop the scenario 6 to 12 times and
  count, e.g. "black in 2 of 10" before against "0 of 12" after.
- Heavy traces change timing; some failures only appeared without
  `+waylanddrv`. Trace the narrowest channels first.
- Make the test program's behaviour vary one thing at a time (`lazy`,
  `late`, `noclip`) to split a cause: "drawn once more 1 s later is
  never black" showed the pipeline worked and frames were lost.
- `pkill -f` with the program name also matches the shell running the
  loop; use `pkill -x`.
- A fresh prefix (delete `$WLT_STATE/pfx-*`) finds first-run bugs that a
  reused one hides.

## Pointer: vptr
Hyprland nested in another compositor has no pointer device, so no
window in it receives `wl_pointer` events: hover and clicks cannot be
tested, and `wlrctl pointer` only creates a pointer for one command.
`./vptr.sh start` builds `vptr.c` (a `zwlr_virtual_pointer_v1` client
that stays connected) and starts it; it reads one command per line from
the FIFO `$WLT_STATE/vptr/in`:

```sh
echo "move 400 300" > "$WLT_STATE/vptr/in"   # layout (logical) pixels
echo click > "$WLT_STATE/vptr/in"
./vptr.sh stop
```

`frametest.exe` logs `WM_MOUSEMOVE` and `WM_MOUSELEAVE` (with
`TrackMouseEvent(TME_LEAVE)` like Chromium) to `frametest.log`, to see
whether Wine delivers the pointer to a GL child window.

## Hyprland 0.57 with a Lua config
`hyprctl dispatch` takes Lua there, the old dispatcher syntax fails:

```sh
./hc.sh hyprctl dispatch 'hl.dsp.window.fullscreen({ mode = "maximized", action = "toggle" })'
./hc.sh hyprctl dispatch 'hl.dsp.window.float({ action = "toggle" })'
./hc.sh hyprctl dispatch 'hl.dsp.cursor.move({ x = 100, y = 100 })'
./hc.sh hyprctl dispatch 'hl.dsp.window.close()'
```

## A real application: Inventor (`inventor/`)
The synthetic test program does not show everything: the WebView2 of
Inventor's Home page is drawn by another process (Edge's GPU process,
ANGLE on D3D11, DXVK) into a child window of Inventor, so its frames go
through win32u's remote swapchain path. `inventor/e2e.sh` runs an
Inventor build from the Inventor-for-Linux flake in the nested Hyprland
and reports what the user would see:

```sh
./start.sh && ./vptr.sh start
COMPANION=1 inventor/e2e.sh /path/to/result-inventor-2027-wayland run1
```

It waits for the Home page, hovers the first recent file (`hover_on`
and `hover_off` are the times until the row changes and changes back),
then maximizes, tiles and floats the window (`inventor/steps.sh`: per
step the size, `fs=1` if the compositor still has it maximized, and the
white, black and Home-page share of the WebView area), hovers again and
closes Inventor. `COMPANION=1` puts a second window (`foot`) on the
workspace: alone, a tiled window has the size of a maximized one, and
bugs of the maximize state stay hidden. Not a weston demo client: with
`weston-flower` or `weston-smoke` on the screen each `grim` screenshot
took 1.2 s instead of 0.2 s, so every hover time came out as 1.2 s or
2.4 s. Time `grim` when hover times look like steps. `MAXSTART=1` maximizes
right after the window appears.

Inventor runs as the user, on a **copy** of the user's state
(`$INV_TEST/{data,state,cache}`, used as its XDG directories): make it
from a backup of `~/.local/share/autodesk-inventor-2027`, never point it
at the state in use, and delete it after the tests, because it contains
the sign-in. Screenshots show the user's recent files: they are for
local diagnosis only and are never published.
