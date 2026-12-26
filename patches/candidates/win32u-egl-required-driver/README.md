# UseEGL=N leaves the Wayland driver without OpenGL

Status: candidate, waits for review. Not in patches/series. In the trial build
pr14-core-2. Applies to wine-11.23 with patches/series and to the trees with the core and
with pull request 14. 12.0-rc3 has the same code in other words and needs an adapted patch.

In plain words: Wine's registry has a switch that makes a program use the older
of two ways to OpenGL. It is meant for X11. Wine obeys it with Wayland too, but
there the older way does not exist, so the program has no OpenGL at all. The
Inventor project sets the switch for Inventor.exe (its migration 0003, for GPU
ray tracing with X11).

## What the user saw

The Home page of Inventor is empty with the Wayland driver, with our core and with
pull request 14.

## Cause

`HKCU\Software\Wine\AppDefaults\Inventor.exe\X11 Driver`, `UseEGL`=`N`.
win32u's sysparams.c reads it for every driver. display_funcs_init() in opengl.c then
skips egl_init(), and WAYLAND_OpenGLInit() returns STATUS_NOT_SUPPORTED.
Inventor hosts the window that the browser's GPU process draws into. Without
OpenGL it cannot create the swapchain, and every frame is lost.

## Fix

If the driver reports STATUS_NOT_SUPPORTED while EGL is turned off, load EGL and
ask the driver again. GLX with the X11 driver stays as chosen. One thing changes for X11: where
libGL cannot be loaded, the program now gets EGL instead of no OpenGL.

## Measured, 2026-12-26

Inventor 2027.2, pr14-core, KDE Plasma on Wayland, AMD RADV, DirectX 12, with
`L4_TRACE=home`: `EGL is disabled, skipping initialization` and `Failed to create external swapchain`
in a process that is not the browser. All 353 frames of the browser's GPU
process lost.

Container, no GPU (the images are placeholders), cycles.c `exit`, x86_64, one run each:

| UseEGL=N for | before | with the patch |
| --- | --- | --- |
| nobody | 192 frames shown | 192 |
| the host | 0, the same two messages as in Inventor | 192 |
| the producer | 0, the test ends with code 10 | 192 |

With `UseEGL=Y` set by hand Inventor shows its Home page (pr14 1646 of 1646 frames, pr14-core 3037 of 3037).
Not measured: Inventor with the patch, i686, X11.

<!-- winum-test: l3-only: a registry setting of Wine, no Windows counterpart -->
