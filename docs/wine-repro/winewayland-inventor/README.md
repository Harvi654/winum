# Inventor native-Wayland control (2026-11-07)

Prepared by Codex. No Wine patch. The procedure and subsequent maintainer
result are recorded here. See the [status-bar investigation](../comctl32-statusbar-erase/README.md)
for the XRender workaround and remaining frame artefact after ray tracing.

The maintainer confirmed a Wayland desktop session. The measured runs use
Wine's X11 driver, hence XWayland. This control selects `winewayland.drv`
instead, using the same original gpurt-v3 Wine/GPU/DLL configuration. It tests
menus, ordinary window transitions, then ray tracing/window transitions.

## Source checks and limits

Wine 11.20 mirror commit `7298a818b79446bae153b8d5aa27235ab3703bf9`:

- `programs/explorer/desktop.c:load_graphics_driver` reads
  `HKCU\Software\Wine\Drivers`, `Graphics`. Default order is
  `mac,x11,wayland`; a value of just `wayland` has no X11 fallback. The driver
  selected successfully is written as volatile `GraphicsDriver` under
  `HKLM\System\CurrentControlSet\Control\Video\{GUID}\0000`.
- `win32u/driver.c:load_desktop_driver` loads the selected desktop driver.
  A graphics-driver trace naming a library is not sufficient by itself:
  explorer also traces its attempted name when loading fails. Require an
  actual visible application and the successful driver's volatile registry
  value, not merely a tentative module-load line.
- `winewayland.drv` implements GDI window surfaces, OpenGL through EGL and
  native Vulkan surfaces. There is no GLX path and no XRender driver. The
  copied X11 `UseEGL=N` and `ClientSideWithRender=N` values do not select
  native-Wayland rendering paths. A successful result changes multiple host
  components (including GLX to EGL), so it cannot uniquely blame XWayland.
- Both repository build recipes request `--with-wayland`. Verify the driver
  files in the maintainer's installed build before copying a prefix.

The Inventor launcher/reference checkout at
`996576aa07b7ff153d341496d23bb76021db1fa2` was read for configuration and
startup. Its setup `cfg_wine_mode` explicitly selects `Graphics=x11`, so
unsetting `DISPLAY` alone would not be a sufficient test. Its setup comment
also records an earlier native-Wayland menu problem, without a runtime result
for this new control. The launcher itself does not call `cfg_wine_mode` on
every start; `sandbox_reg` does not reset `Graphics`.

## Preconditions and isolated prefix

Close Inventor and its old launcher first. Keep the RX 6400 bound to amdgpu,
with the same PRIME selection as before. The main prefix is stopped for a
consistent copy and never has its Graphics value changed by this procedure.
The copy contains the same program; do not install another CAD application
into either prefix. It remains private and must not be committed/uploaded.
Reflinks are used if supported; otherwise allow disk space for a full copy.
External document/font drive links remain external, so use a test document
without saving changes during the first comparison.

Terminal 1, before copying:

```bash
export INV_YEAR=2027
export INV_WINE=bundled
export INV_WINE_HOME="$HOME/.local/share/inventor-gpurt-v3"
export TEST_WINE="$INV_WINE_HOME/wine-inventor-11.20-6-x86_64"
export PATH="$TEST_WINE/bin:$PATH"
export WINE="$TEST_WINE/bin/wine"
export WINELOADER="$TEST_WINE/bin/wine"
export WINESERVER="$TEST_WINE/bin/wineserver"
export SOURCE_PREFIX="$HOME/.wine-inventor2027"
export WINEPREFIX="$SOURCE_PREFIX"

printf 'Session=%s Wayland=%s\n' "$XDG_SESSION_TYPE" "$WAYLAND_DISPLAY"
ls -l "$TEST_WINE/lib/wine/x86_64-unix/winewayland.so" "$TEST_WINE/lib/wine/x86_64-windows/winewayland.drv"
lspci -nnk -s 23:00.0 | grep -i 'driver in use'
du -sh "$SOURCE_PREFIX"
df -h "$HOME/.cache"
```

Require `wayland`, a nonempty Wayland display, both driver files, amdgpu and
enough space. If a check fails, stop and report that check; do not replace DLLs.

```bash
"$WINESERVER" -k
"$WINESERVER" -w
export WAYLAND_PREFIX="$HOME/.cache/winum-inventor-wayland-$(date +%Y%m%d-%H%M%S)"
mkdir "$WAYLAND_PREFIX" && cp -a --reflink=auto "$SOURCE_PREFIX/." "$WAYLAND_PREFIX/"
```

Wait for a successful copy before continuing. Repoint only the copy's C:
link, including when the original link was absolute:

```bash
ln -sfn ../drive_c "$WAYLAND_PREFIX/dosdevices/c:"
export INV_PREFIX="$WAYLAND_PREFIX"
export WINEPREFIX="$WAYLAND_PREFIX"
export INV_VDESKTOP=
export INV_GPU=6400
export DRI_PRIME=pci-0000_23_00_0
export INV_LOGDIR="$HOME/sb-snap/native-wayland-$(date +%Y%m%d-%H%M%S)"
export WINEDEBUG=err+all,fixme-all
mkdir -p "$INV_LOGDIR"
printf '%s\n' "$WAYLAND_PREFIX" > "$INV_LOGDIR/prefix.txt"
printf '%s\n' "$INV_LOGDIR" > "$HOME/sb-snap/wayland-test-logdir.txt"

printf 'Test prefix: %s\n' "$WINEPREFIX"
"$WINE" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d wayland /f
"$WINE" reg query 'HKCU\Software\Wine\Drivers' /v Graphics
"$WINESERVER" -k
"$WINESERVER" -w
cd ~/inventor-on-linux
bash scripts/launch-inventor.sh
```

The registry command initially starts the copy using its old X11 setting;
stopping its server afterwards is necessary before the native-Wayland launch.
Keep `DISPLAY` unchanged. Selection is explicit in the copied registry and
the surrounding Linux desktop/browser need not lose their X11 environment.

## Verify the active driver and test

Terminal 2, while Inventor is visible:

```bash
export WL_LOGDIR="$(cat "$HOME/sb-snap/wayland-test-logdir.txt")"
export WINEPREFIX="$(cat "$WL_LOGDIR/prefix.txt")"
export WINE="$HOME/.local/share/inventor-gpurt-v3/wine-inventor-11.20-6-x86_64/bin/wine"
export WINELOADER="$WINE"
export WINEDEBUG=-all
"$WINE" reg query 'HKCU\Software\Wine\Drivers' /v Graphics
"$WINE" reg query 'HKLM\System\CurrentControlSet\Control\Video' /s /v GraphicsDriver
```

Require `Graphics REG_SZ wayland` and active `GraphicsDriver` value
`winewayland.drv`. Report the filtered registry values and whether Inventor
is visible. If selection is ambiguous, do not classify a visual pass yet.

1. Check menu opening/clicking, keyboard input and opening/closing Options.
   Stop here if basic interaction is broken; the old setup comment makes
   this a real compatibility question, not a new status-bar conclusion.
2. Open a test part without saving. Before starting ray tracing, repeat
   Restore Down/maximise twice and observe viewport/ribbon/status text.
3. Enable ray tracing and confirm progressive rendering actually works.
   Observe the same transitions, both status text and the white frame edge.
4. If the frame artefact occurs, test actual minimise-to-taskbar/restore.
5. Close Inventor normally. Return the results, not a full original log.

If launch fails, provide only a bounded diagnostic excerpt:

```bash
grep -hE 'err:(waylanddrv|winediag|module):' "$WL_LOGDIR"/*.log | tail -n 25
```

## Stop and return

After closing Inventor, in Terminal 1:

```bash
"$WINESERVER" -k
"$WINESERVER" -w
export INV_PREFIX="$SOURCE_PREFIX"
export WINEPREFIX="$SOURCE_PREFIX"
```

Close the test terminals. The original prefix still has its previous X11
driver and XRender workaround; no registry rollback in it is necessary.
Keep the copied prefix and logs until the result is assessed. The next normal
launch uses the existing original-prefix gpurt-v3 procedure. This control
does not copy new DLLs, change GPU binding, or establish general native-Wayland
CAD compatibility from a single successful launch.

## Maintainer result and decision (2026-11-07)

The installed original gpurt-v3 build contains both native-Wayland driver
files, the session is Wayland, and RX 6400 is bound to amdgpu. The maintainer
reported after following the native-control procedure:

| Check | Reported result |
| --- | --- |
| WebView content | Does not work |
| Dialogs | Abnormal appearance/behaviour |
| Dimension value entry | Cannot type values |
| GPU ray tracing | Works |
| Restore Down/maximise | Abnormal, not satisfactory |

The active-driver registry output and a filtered diagnostic log have not been
returned. Record these as the maintainer's native-test observations, not a
symbol-level attribution of each fault or an instrument-verified backend
comparison. In particular, working ray tracing is not a general UI pass.

The practical working direction for this investigation remains Wine's X11
driver through XWayland, with per-application `ClientSideWithRender=N` and
the previously tested GLX/gpurt-v3 configuration. That path already passed
ordinary Inventor menus, part/assembly/drawing/PDF, dimension entry and
save/restart/reopen tests, with the post-ray-tracing frame artefact still
open. The native control introduces multiple basic UI failures, so expanding
this task into focus/input/popup/WebView compatibility work would substantially
increase scope without an established fix for the original fault.

Likely areas of compatibility work include Windows focus/text input, hosted
child windows and popup/dialog placement in the Wayland backend, but no exact
failed API or implementation defect is identified by this visual report.
Do not label the Linux Wayland desktop, WebView itself or Autodesk code as
the proven cause. The native-Wayland control is not recommended for ordinary
Inventor use in the tested configuration. Keep its copied prefix for later
comparison and return to the original X11 prefix; no production patch or
desktop/session change is required by this decision.

## Trial builds, 2026-12-26

[l4.sh](l4.sh) runs one smoke test of Inventor 2027 with a trial build. It
fetches and checks the build, copies the prefix once per build, sets the driver
and prints counts from the log. The original prefix is only read, and D: is an
empty folder.

```sh
bash docs/wine-repro/winewayland-inventor/l4.sh WORK_DIRECTORY BUILD DRIVER WEBVIEW
```

**The Home page normally does not use the core.** The installation starts
Inventor's WebView2 with `--disable-gpu`, so the page is drawn with GDI. The
Wayland driver does not show GDI drawing into a window of another process, so on
Wayland the page is expected to stay empty. With `gl` in the last place the copy
gets `--use-angle=gl`, and the page then goes through the remote GL swapchain.
Only a run with `created` above 0 says anything about the core.

Since 2026-12-27 it starts AutoCAD too, with `L4_PRODUCT=autocad` and its own prefix in `L4_SOURCE_PREFIX`, and it knows the two references of AutoCAD, `acad` and `acad-edit`:

With `L4_IN_PLACE=1` it makes no copy and starts the program in `L4_SOURCE_PREFIX` itself. It saves the registry files first, and puts its own settings back at the end, so the prefix is as before for its usual launcher. Files and settings that the program or the launcher write stay. For a prefix that is too large to copy, when the maintainer asks for it.
[baseline](../../compatibility/baseline.md).

| Run | What it answers |
| --- | --- |
| core x11 normal | does the build break what works today |
| core x11 gl | the routing change also applies to X11: does the Home page still follow the mouse there |
| core wayland gl | does the core show the Home page |
| pr14 wayland gl | the same with pull request 14 |
| pr14-core wayland gl | the pull request with our core ([what differs](../../../patches/candidates/pr14-with-core/README.md)) |

### Known problems with X11 to look at again

The same steps with X11 and with Wayland. Most were fixed for X11 in its own
driver, so the Wayland driver has to get them right by itself.

| Step | What went wrong with X11 | State with X11 |
| --- | --- | --- |
| Home page: move the mouse over the recent files | the highlight was one picture late | fixed for `normal`, late with the GPU |
| Close Application Options over the Home page | an old picture stays until a click | open |
| Sketch, Line or Rectangle: the input boxes | black rectangles around them | fixed, winex11-shape-alpha-xwayland |
| Extrude: type several digits into the depth | only one digit, the box lost the focus | fixed, winex11-stale-map-activation |
| Edit a dimension, do not move the mouse | the new value came only after a move | fixed, server-mousemove-on-show-hide |
| Hole command | Inventor closed | fixed, winex11-xinput-bad-device |
| Content Center: change the size, Table View to Select | rows of the hidden table shone through | fixed, server-restore-ancestor-visibility |
| Enter Frame Analysis | the left browser is not repainted | open with DirectX 12, [#64](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/64) |
| Assembly with 25 equal bolts | some bodies are not drawn | open with DirectX 12, [#59](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59), not expected to change |
| GPU ray tracing maximized, then restore and maximize | old text in the status bar, parts of the window shifted, a white strip | text has a workaround, the shift is open. With Wayland, step15, 2026-12-30: ray tracing works, the window is worse to work with while it is on, open |
| Move the window by its title bar to a second screen | could not be moved | reported, [#31](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/31) |
| Nastran: Generate Mesh, Run, result view | a black bar above the legend | open with X11. **Right with Wayland, step14, 2026-12-30** |

Record Inventor's graphics driver (DirectX 11 or 12) with every run and compare
only runs with the same one.

Checked so far without Inventor: the script with the real launcher of the
Inventor project, a made-up prefix and our cycles program in the place of
Inventor.exe. It counted 17 created swapchains and 191 images, and the made-up
original was not changed.

### Results, 2026-12-26

`handled` (called `shown` in summaries before 2026-12-26 evening, `host_release_calls` from pr14-core-5 on) counts how often the presenter began to give an image back, after its swap. It does not prove
that the picture was on the screen. That is only in the column of the maintainer.

Inventor 2027.2 with Nastran, a copy of the prefix, KDE Plasma on Wayland, AMD
RADV, 144 DPI, DirectX 12 in every run. All nine runs ended with exit code 0
and without an unhandled exception.

| Build, driver, Home page | created | handled | Seen by the maintainer |
| --- | --- | --- | --- |
| core x11 normal | 0 | 0 | everything in order |
| core x11 gl | 1 | 3 | everything in order |
| core wayland gl, 2 runs | 0 | 0 | no Home page; from a part back to Home the window hung in between, the way back to the part worked; a rectangle jumped back near 0,0 while drawn |
| pr14 wayland gl, 3 runs | 0 | 0 | no Home page; the first rectangle of the first sketch stalls under fast mouse moves and the second point is accepted only after a while, the second rectangle is fine |
| pr14-core wayland gl, 2 runs | 0 | 0 | the same as pr14 |

With pr14 and pr14-core, Extrude and Hole show a cross of four arms in the middle of the
window for a moment. Whether core shows it too is not settled.

**What this says about the core: nothing yet.** `created` is 0 in every
Wayland run, in pr14 as well, so no picture went between two processes. The
missing Home page, the stall and the cross are therefore not caused by the
exchange of pictures. The stall and the cross are the same with and without the core.

Measured without Inventor (public Chrome for Testing 142 for Windows, headless
weston, no GPU, `--use-angle=gl`): with the OpenGL vendor reported as AMD the
page goes through the remote path in ctl, v10, prP and prQ (109 to 125 pictures
in about 25 s). With the vendor reported as NVIDIA or Mesa the GPU process ends:
`WGL_NV_DX_interop2 is required but not present`. `--use-angle=gl` is therefore
no choice for NVIDIA. With `--use-angle=d3d11` the page stops after the swapchain
is created; it is not known if this happens with a real GPU.

Open, and not to be taken as causes yet:

- Why the Home page does not reach the remote path on the maintainer's AMD card
  although Chrome does here. `L4_TRACE=home` and `home-report.py` are for this.
- The cross may be the four narrow shadow windows of the property panel. The
  source of pull request 14 lets the application place them only when their
  owner is already visible; before that the compositor would put each of them in
  the middle. `L4_TRACE=windows` and `window-report.py` are for this and for the stall.

Both were answered the same day, see below.

The maintainer and krokosik agreed on 2026-12-21 (pull request 14) to work on
Wayland only. X11 stays selectable but is no longer tested, so the X11 runs above are the last ones.

### Causes, 2026-12-26

Runs with `L4_TRACE`, pr14-core, revision 606a397.

**Empty Home page: found.** The project sets `UseEGL=N` for Inventor.exe, for X11.
With the Wayland driver Inventor then has no OpenGL and cannot take a picture
from the browser: 353 frames drawn, none shown. See
[win32u-egl-required-driver](../../../patches/candidates/win32u-egl-required-driver/README.md).
Until a build has that patch, l4.sh sets `UseEGL=Y` in the copy for Wayland runs. The Home page then
appears, see the next section.

**Cross at Extrude and Hole: what it is, is measured.** Four windows of 6x335,
278x6, 6x335 and 278x6 were windows of their own for 10 to 50 ms and then parts of another
window, all four each time, at three moments of the run (the last time 6x461).
A window of its own is placed by the compositor, here in the middle, and four
such strips on one spot are the cross. Why they start that way is a conclusion
from the source: is_window_managed() of the pull request wants a visible owner,
and the panel they belong to would be shown after them. The visibility of the owner was not in the trace.
Repeated with a small program and a candidate written:
[winewayland-nearest-visible-owner](../../../patches/candidates/winewayland-nearest-visible-owner/README.md).

**Stall of the first rectangle: open.** The report looked for the mouse in the wrong debug
channel (`mouse moves=0`), so its `pauses=0` means nothing. Corrected.

### The Home page works, 2026-12-26

Revision 2e47bad, `UseEGL=Y`, Home page with OpenGL, DirectX 12, KDE Plasma on Wayland, AMD RADV, 144 DPI.

| Build | Seconds | Swapchains created / opened | Frames queued / handled |
| --- | --- | --- | --- |
| pr14-core | 765 | 127 / 126 | 3037 / 3037 |
| pr14-core, again | 139 | 55 / 54 | 708 / 708 |
| pr14 | 237 | 104 / 103 | 1646 / 1646 |

This is the first comparison of the two presenters in Inventor. Reported by the maintainer:

- Both draw the page, the mouse reacts smoothly (pr14-core). Maximizing, restoring and tiling to half of the screen always redraw it (pr14-core).
- Both show it scrambled for a fraction of a second at times when it comes back from a part. pr14-core also showed it
  black once; with pr14 that was not noticed, which does not exclude it. pr14-core always recovered by itself. With pr14 the
  scrambled picture sometimes stayed, rarely, until the mouse touched something that is drawn again.

Two defects that can explain it were then measured in the container and have candidates. That they are the cause in Inventor is a hypothesis until it runs with them:
[win32u-gl-resize-keeps-frame](../../../patches/candidates/win32u-gl-resize-keeps-frame/README.md),
[win32u-swapchain-acquire-context](../../../patches/candidates/win32u-swapchain-acquire-context/README.md).

Run with `L4_TRACE=windows`, pr14-core, 58 s: 11137 mouse moves, no window shown in two ways (whether Extrude or Hole was
opened is not known), ten pauses of 0.22 to 0.82 s. The longest began 17.28 s after the start, with three more starting between 16.6 and
18.2 s. What the program waits for there is not known.

### pr14-core-3, 2026-12-26

Revision 6520e88 of the scripts, DirectX 12 as in the runs before (not confirmed for these two), KDE Plasma on Wayland, AMD RADV, 144 DPI. Reported by the maintainer:

| Run | Seconds | Swapchains created / opened | Frames queued / handled | Result |
| --- | --- | --- | --- | --- |
| `gl` | 239 | 143 / 143 | 937 / 937 | changing between the part and Home is fine. The Home page was scrambled or black about once. 5 errors from present_framebuffer_surface |
| `normal`, `L4_TRACE=windows` | 151 | 0 / 0 | 0 / 0 | **no cross any more, the first rectangle does not stall.** After Restore Down only the drawing area was shown, not the rest of the window. The strip appears after Restore Down and maximizing. The Home page is not drawn |

- The scrambled page: most likely a defect of our own win32u-gl-resize-keeps-frame, see [v2](../../../patches/candidates/win32u-gl-resize-keeps-frame-v2/README.md). To be shown with pr14-core-4.
- window-report.py: no window shown in two ways, no narrow window of its own, 42 pauses, the longest 1.30 s at 18.2 s. The maintainer did not notice a stall, so a pause in the
  report alone is not a defect.
- The strip: the compositor gave the maximized window 1920x1040, the window had 1928x1048 at the end. That fits to a frame of 4 pixels on each side. Not looked at further.

### pr14-core-4, 2026-12-26

DirectX 12 in both runs, confirmed. KDE Plasma on Wayland, AMD RADV, 144 DPI, `gl`.

| Seconds | Swapchains created / opened | Frames queued / host_release_calls | Result |
| --- | --- | --- | --- |
| 262 | 86 / 85 | 699 / 699 | Home page at times scrambled, black, or with a black part at the right side |
| 206, `L4_TRACE=windows` | 69 / 68 | 496 / 495 | the same. Restore Down and maximizing are fine now, but the white strip at the bottom is there from the first time on |

- No errors from present_framebuffer_surface() any more (5 before).
- The scrambled pictures have blocks 128 pixels high, each moved by 128 or 256 more than the one below. So memory was shown that had been written with
  another width. One picture is cut at 1679 of 1920 pixels. Both are repeated in the container now, see [win32u-gl-foreign-window](../../../patches/candidates/win32u-gl-foreign-window/README.md).
- In both runs one swapchain more was created than opened. A producer that gives up after 100 ms leaves such a trace, it was not looked at.
- window-report.py: no window shown in two ways, 79 pauses, the longest 1.54 s. The strip: 1920x1040 from the compositor, the window 1928x1048, as with pr14-core-3.

### pr14-core-5, 2026-12-26

DirectX 12 in both runs, confirmed. KDE Plasma on Wayland, AMD RADV, 144 DPI, `gl`.

| Seconds | Swapchains created / opened | Frames queued / host_release_calls | Result |
| --- | --- | --- | --- |
| 188 | 109 / 108 | 951 / 951 | **ten changes between the Home page and a part without any drawing fault, artefact or black area** |
| 190, `L4_TRACE=windows` | 60 / 59 | 627 / 627 | the same, ten changes. **The rectangle in a sketch is slow and stutters** |

- The Home page is right. That confirms that at least one of the two new patches was its cause.
- The slow rectangle was not tried in the first run. The second one wrote a large trace at the same time, so it is not known whether the trace made it slow. window-report.py: 115
  pauses, the longest 2.67 s (483 mouse moves in it), then 1.68, 1.62 and 1.44. pr14-core-4 had 79, at most 1.54 s. A pause says only that the mouse moved and no
  window did, not who was waiting. For that there is busy-report.py now.
- One swapchain more created than opened in each run, as before. The test program has the same: the first request of a program comes while the presenter still starts, takes longer than
  100 ms, and is made again. That it is the same thing in Inventor is a hypothesis.
- The strip: 1920x1040 from the compositor, the window 1928x1048, as before.

### pr14-core-6, 2026-12-27

KDE Plasma on Wayland, AMD RADV, 144 DPI, `gl`, no trace. Reported by the maintainer: tried with DirectX 11 and with DirectX 12.

| Seconds | Swapchains created / opened | Frames queued / host_release_calls | Result |
| --- | --- | --- | --- |
| 311 | 51 / 51 | 547 / 547 | changes between the Home page and a part are right with both |
| 164 | 18 / 17 | 641 / 641 | **the first rectangle stutters with both**, while its second point is dragged |

So the trace was not the cause of the stutter with pr14-core-5, and neither DirectX 12 nor vkd3d-proton is alone. busy-report.py, 15 s of dragging, twice (vkd3d_queue was there, so
both with DirectX 12):

| | average | highest half second |
| --- | --- | --- |
| main thread of Inventor | 40%, 33% | 70%, 66% |
| wineserver | 22%, 24% | 33%, 41% |
| kwin_wayland | 10%, 8% | 16%, 14% |
| graphics card | about 8% | 16% |

Nothing is at its limit alone, and the graphics card is idle. The main thread waits in about half of the samples. Together, the main thread and wineserver reach 100% in the busiest
half seconds, as if the one mostly waits for the other. **Hypothesis:** each mouse move makes very many requests to wineserver. timeline-report.py is to show which, and whether they are the stutter
at all.

### timeline-report.py

    export L4_TRACE=time
    bash docs/wine-repro/winewayland-inventor/l4.sh WORK_DIRECTORY pr14-core-6 wayland gl
    python3 docs/wine-repro/winewayland-inventor/timeline-report.py "$L4_DIRECTORY/logs"      in a second terminal, while dragging

[timeline.c](timeline.c) is loaded next to Wine and looks at the clock before and after each request, wait and sleep of the main thread of Inventor. The report splits the time from one
mouse move to the next one into computing, requests to wineserver by name, and waits, for the steps of 50 ms and longer and for the short ones.

Checked with [timeline-test.c](timeline-test.c), a program with known pauses, in the container: 100 requests a step were counted as 100, a sleep of 80 ms as 80 ms, a wait of 80 ms for a lock as a
futex of 80 ms, and 80 ms of work as computing. What it does not see: which function of Inventor asked.

**Result, pr14-core-6, DirectX 12, 2026-12-27**, three times 15 s in one run (595 s, 5 / 4 swapchains, 142 frames, 0 warnings). For which of the rectangles was not noted:

| | 1 | 2 | 3 |
| --- | --- | --- | --- |
| steps from one mouse move to the next, a second | 491 | 489 | 439 |
| steps of 50 ms and longer | 20 | 33 | 19 |
| the longest, ms | 198 | 456 | 428 |
| a step of 50 ms and longer takes, ms | 97.6 | 112.8 | 145.6 |
| of that computing | 0.9 | 0.7 | 4.0 |
| of that requests to wineserver | 0.7 | 0.7 | 3.0 |
| of that waiting for the next message | **96.4** | **111.7** | **140.1** |

**The hypothesis above is wrong.** Inventor takes each move within 10 ms and is done with it in 1 to 2 ms. In the long steps it only waits, there is no move for it. So the
stutter is not many requests, and not the time that Inventor needs. It is also not what A20 (gdi32-empty-fallback, the speed of the DIM text in AutoCAD) is for: that one saves
computing in the main thread.

What is left: the hand stood still for a moment, the compositor sent nothing, the thread that reads the events was held up, the move went to another window, or the moves are fine and only the
picture comes late. The report could not tell these apart, so the second part was added.

**Second part**, `events-*.txt`: each move with the time that the compositor gave it, how long the thread that reads the events was away, each new image of each surface, and who waited for a lock of
winewayland.so and who had it. Checked in the container: Weston was stopped six times for 150 ms while the mouse moved, and the report found six late moves of 152 to 160 ms, with 8 to 9 ms by Weston's
own time. A native test with a lock held for 30 ms and a reader away for 20 ms gave 30.9 and 20.2 ms, with the right functions. The images of Mesa's OpenGL are seen, Vulkan was not tried.

### The rectangle that stands still, 2026-12-27

pr14-core-6, DirectX 12, three runs of the report and a screen recording of 62 s. Reported by the maintainer: also with a slow mouse, the second point of the rectangle doesn't stay at the cursor.
It stands still at certain places and jumps to it when the cursor is some millimetres away. **A click in that time sets no point.**

| | no command, only moving | first rectangle | first rectangle, again |
| --- | --- | --- | --- |
| moves from the compositor, a second | 917 | 797 | 393 |
| moves that came late | 0 | 0 | 0 |
| reader of the events away, waits for a lock of the driver | 0, 0 | 0, 0 | 0, 0 |
| new image of the drawing under a moving mouse after more than 50 ms | not counted | 26, up to 0.62 s | 70, up to 1.08 s |

Without a command there is nothing to draw but every 96 ms. The mouse is right: moves come in time and the main thread takes them. Inventor just doesn't do anything with them. In the recording the
coordinates in the status bar stand still together with the point.

The recording was measured picture by picture (cursor and yellow point). The point doesn't jump after a time but after a **distance**: 110 of the 211 jumps of 30 pixels and more are 78 to 97 pixels to the side or 52 to 62 up
or down, whether that takes 0.03 or 0.6 s. 72 are longer, many of them when the cursor goes back over the rectangle, up to 2.8 s and 320 pixels. So one window of a fixed size at the point can't explain
all of them.

**Hypothesis at that time:** an invisible window that moves with the point lies under the cursor, and takes the moves and the clicks. When the cursor leaves it, the drawing gets a move, and the window
comes after it. For the shorter jumps it would be about 170x110 pixels of the recording. The driver does send the mouse to invisible parts of windows, which winex11 doesn't:
[winewayland-window-shape-input](../../../patches/candidates/winewayland-window-shape-input/README.md). That this is it in Inventor is not shown yet. pr14-core-7 is pr14-core-6 with this one
patch, and [under-cursor.sh](../winewayland-window-shape-input/README.md#under-cursorc) shows the windows under the cursor. 

**Result, 2026-12-27, DirectX 12.** pr14-core-7: the rectangle follows the mouse without a stutter, and Finish Sketch works with the first click. Home and part, menus and windows as before.

under-cursor.sh with pr14-core-6, while the rectangle stood still: 712 looks, 136 different piles. On top is nearly always a dialog of Inventor (#32770) with a region of many parts, whose size
changes with the rectangle (186x150 to 536x353), and the cursor is in a part that is cut out. So the window is there, but cut out by a region and not transparent, and it changes its size, which explains
the longer jumps. Wine threw the moves and clicks over it away: [why](../winewayland-window-shape-input/README.md#why-a-region-worked-here-and-not-in-inventor). The window between the
dialog and its owner, which that needs, was not looked for in Inventor.

### Dialogs that go behind the main window, 2026-12-27

pr14-core-7. The dialog for constraints in an assembly, the small one with Play of Animate Results in the simulation, and others: a click on a part of the assembly, or anywhere else in the main window, puts
the dialog **behind** Inventor. It is still there as a window of KDE, and the user has to find it. The maintainer reports it for many dialogs.

Cause, from the source: these are dialogs with a caption and a system menu, so the driver makes them windows of their own (is_window_managed()). A window that has an owner always stays above it on Windows. winex11 tells
the window manager with XSetTransientForHint(). winewayland never calls xdg_toplevel_set_parent(), which is there for this; vanilla Wine 11.23 and 12.0-rc3 don't either. So KWin sees two windows that have nothing to do
with each other. **Measured** since then with a program of our own: [dialog-owner](../winewayland-dialog-owner/README.md).

None of the AutoCAD patches does it: A05 to A08 are for owned windows without a caption, which are parts of the main window. Neutron has a patch for it
(winewayland-owned-toplevel-set-parent), only its name and purpose were noted. Belongs to the step "owned windows" of [the plan](../../compatibility/consolidation.md).

Also reported: while the dialog of Animate Results is open, the results in the tree on the left (displacement, stress) can't be changed. The dialog has to be closed first. Whether it is the same on Windows is not known.
Don't mix it with the first problem: a missing parent doesn't explain it.

### busy-report.py

    python3 docs/wine-repro/winewayland-inventor/busy-report.py [SECONDS [DELAY]]

In a second terminal, while the rectangle is drawn, **without** L4_TRACE. It looks at /proc for 15 seconds and prints how much the threads of Inventor, of the
browser, of wineserver and of the compositor compute. If the main thread is near 100%, Inventor computes. If wineserver is, there are too many requests. If
nobody is, they wait for each other or for the graphics card. It needs no other program and changes nothing.

### What the tools can and can't say, since the eleventh review

- **timeline.c** (R76): a place in the record is taken with one atomic step and has a number, so a line that was overwritten or lost is noticed. It hooks every wl_pointer with the same listener as the first; others are told as
  `P`. `syscall()` still passes six arguments on, as glibc's own does: a call that needs fewer gets values that nobody reads.
- **timeline-report.py** (R77): turns of the loop with no, one, and more moves are counted apart. When lines were lost or a pointer was not recorded the answer is "inconclusive", not a cause. Images are "given to a surface", not "shown".
- **busy-report.py** (R78): `--pid`, stops if more than one Inventor runs, looks for new threads all the time and keeps those that ended. The old one missed a thread that computed for 1.5 s and ended.

The results above were made with the versions before that. They were enough to find the window under the cursor, which was then measured in another way; the numbers of threads and turns in them can be too low.

### Known problems with Wayland, not to be forgotten

| Problem | Reported | State |
| --- | --- | --- |
| The first rectangle of the first sketch stalls (pr14, pr14-core), and a click in that time sets no point | 2026-12-26 | **fixed with pr14-core-7**, one session with DirectX 12: [cause](#the-rectangle-that-stands-still-2026-12-27) |
| Dialogs with a caption (constraints, Animate Results) go behind the main window with a click into it | 2026-12-27 | [measured without Inventor](../winewayland-dialog-owner/README.md), step "owned windows" |
| While Animate Results is open, other results can't be selected in the tree | 2026-12-27 | not looked at, first compare with Windows |
| A cross in the middle of the window for a moment at Extrude and Hole | 2026-12-26 | gone with pr14-core-3 (winewayland-nearest-visible-owner-v2), one run |
| core only: a rectangle jumps back near 0,0 while drawn | 2026-12-26 | not seen with pr14, not looked at |
| core only: from a part back to Home the window hangs in between | 2026-12-26 | not reported again since the Home page works |
| The Home page is scrambled or black for a moment when it comes back from a part | 2026-12-26 | **fixed with pr14-core-5**, 20 changes in two runs |
| After Restore Down only the drawing area is shown, the rest of the window is missing (pr14-core-3, normal) | 2026-12-26 | not seen with pr14-core-4. Cause not known |
| With `normal` the Home page is not drawn (pr14-core-3) | 2026-12-26 | not looked at, `gl` draws it |
| Home page: the address shown when the mouse is over the Community link appears in the middle of the screen | 2026-12-26 | probably a window of the browser process placed by the compositor, not looked at |
| After the window is changed for the first time there is a white strip at its bottom, as with AutoCAD | 2026-12-26 | pr14-core-3: after Restore Down and maximizing. 1920x1040 from the compositor, 1928x1048 the window |
| Test program only: a window that a process draws itself loses its frame when it gets larger (`resize.exe local`) | 2026-12-26 | also with winum-11.23-2, Windows keeps it. Not looked at |
| The window can't be resized by dragging its edges, as with AutoCAD | 2026-12-26 | window-report.py now counts the requests |
| After a part has loaded (first one from New), the first click only wakes the window up: panels do not react to the mouse before it. In the Windows VM the window is active at once | 2026-12-26 | still so with pr14-core-7, a small thing for the maintainer, not looked at. step4: still so, and the cursor at the edges needs a click too. step5, 2026-12-28: only in the first document of a session. Put off by the maintainer. The second half, Finish Sketch needing two clicks after a rectangle, is **fixed with pr14-core-7** |
| White areas while the window is resized, in AutoCAD too | 2026-12-28 | step5, from two videos with 60 frames a second: mostly 2 to 35 frames, once 97, a strip or the whole window except the graphics. **From the source:** win32u makes a new surface for each new size and fills it with white, and a window that asks to be redrawn as a whole gets nothing of the old one (window_surface_create(), apply_window_pos()). The compositor may show it before the program has drawn. What Windows shows in that time isn't measured. Put off, it is the drawing of all windows |
| The border of the model tree follows the mouse slowly | 2026-12-28 | step5, from a video: a new position about every 6 frames, so 10 a second. The pointer is far ahead. **[?]** The program lays out all panels and changes the size of its graphics at each step. Not measured which of them takes the time, nor how Windows does. **2026-12-29, step11:** the same with DirectX 11 and 12. In the trace many steps are 100 to 120 ms apart, next to some of 10 to 30 ms. [drag-report.py](drag-report.py) reads the trace of L4_TRACE=layers for it. **2026-12-30, that trace of step11-trace, one drag of the maintainer in three parts:** 26 of 58 steps were longer than 60 ms. **Each of the 26 has one silence of 51 to 53 ms on the main thread, between NtUserGetDCEx and release_dc**, the steps up to 60 ms have none. So half of a long step is one pause of nearly always the same length, while the program has the DC of a window. The rest is work: about 2000 lines of trace and 40 changes of size in a step. It is always the same window of 1650x870. **2026-12-30, step11, L4_TRACE=time, 14 s of dragging, 107 steps of 50 ms and longer:** 56 ms of such a step are computing, against 8 ms in a short one. So the silence is work and no time limit, as was first thought here. Whose work, Wine's drawing or the program's, isn't known **[?]**. **The real reason for the edge being far behind is another one, found in a video of the same day:** the driver kept the pointer inside of the edge, which is 5 points wide, so no step was over 4 points. [winewayland-drag-outside](../../../patches/candidates/winewayland-drag-outside/README.md), in step14. **step14, 2026-12-30: right,** DirectX 12 |
| The menu of the right mouse button flies in from the lower right, on Windows it is there at once | 2026-12-31 | step24, KDE, DirectX 12. **Fixed with step26,** 2027-01-01: in a recording of 60 frames a second the menu is at its place from its first frame on. [Cause](../../../patches/candidates/winewayland-initial-state/README.md) |
| **A large pale rectangle flashes before the menu of the right mouse button opens** | 2027-01-01 | step26, KDE, kwin 6.8.4, seen in a recording of 43 s: 19 times, for 1 or 2 frames of 60 a second, each time a moment before a menu appears. Measured once: 1620x912 in the middle of the screen of 1920x1080, half transparent, it covers the ribbon too. Twice much brighter than the others. The menu isn't hindered. **Open, put off by the maintainer.** **[?]** It is in the proportion of the screen and 0.84 of its size, so it may be a window as large as the screen that KWin starts to fade in, before it gets its picture or its place. Not known: which window, and whether step24 has it |
| The edge of the model tree can't be taken with the mouse at all | 2026-12-29 | step10, DirectX 11 and 12. On step5 to step8 only its upper 128 points could. [Cause found](../winewayland-layered-size/README.md): Wine loses the shape of a window up to 8 points wide. The correction is a proposal and in no build |
