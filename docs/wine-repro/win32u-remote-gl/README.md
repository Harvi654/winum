# Wine 11.23 remote GL swapchain diagnostic

The debug trial adds z-order v3 and a trace in win32u/opengl.c on top of
winum main 944ba52. The trace records the driver's return once per call,
before any later texture use. Results are grouped by PID, stage, return
value and dimensions. Handles and the slot are process-local or
swapchain-local. Counts across processes cannot identify a particular
frame. A successful import alone does not establish correct pixel content,
synchronization or compositor presentation.

Wine 11.23's unchanged opengl32_test.exe opengl runs
test_other_process_window and test_other_process_parent, including the
reparent case. They compare glReadPixels from a GL context, sometimes the
owner's back buffer, and include existing todo_wine assertions. The
instrumented runtime preserves their return values. Interactive mode
adds colour traces and short pauses. Unsupported WGL extensions may
skip the relevant calls. Inspect the per-stage totals even on exit 0.

visible-child is a separate measurement. A draws a black window. B owns
its child and GL context. B swaps green, waits for A to sample its
on-screen centre, resizes the child to A's new client area, swaps blue,
waits for the second sample and exits. A pumps messages throughout and
enforces a timeout. Exit 0 means the sequence completed. Record both
RGB triples and the actual colours in order. Windows supplies the
reference. GetDC(NULL)/GetPixel may differ from physical output on KDE.
Keep the window uncovered and the pointer still. This tests orderly
helper exit. Producer crash and GPU fence coverage belong to later stages.

## Results and scope

Windows 10 showed green then blue across resize on both architectures.
On KDE the original probe stopped without samples. The upstream suite
was interrupted with 42 reported failures in the foreign tests. Its
last assertion does not identify a blocking call. [Later RGBA8 results](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#producer-format-check)
explain the producer FBO errors in the extended KDE probe.

[AutoCAD Start](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md) rendered fully after an initial white page in this
trial with ANGLE GL plus WebView2 EmulateModeset. It reported zero
incomplete FBOs. The page stayed above the drawing and AutoCAD later
stopped responding. This build predates the cursor fix. See the
[build map](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md) for the later owner and ordering trials.

## Reproduce the original trial

Use the verified artifacts from the [debug trial](https://github.com/Harvi654/winum/actions/runs/48585142143)
and the scripts in this directory:

```bash
export GL_WORK="$(mktemp -d "/mnt/nvme/remote-gl.XXXXXX")"
export GL_TRIAL="$GL_WORK/winum-remote-gl-debug"
gh repo clone Harvi654/winum "$GL_WORK/src" -- --depth 1 --branch topic/win32u-remote-swapchain-dmabuf
export GL_DIAG="$GL_WORK/src/docs/wine-repro/win32u-remote-gl"
bash "$GL_DIAG/trial.sh" prepare
bash "$GL_DIAG/trial.sh" tests
bash "$GL_DIAG/trial.sh" acad
```

The tests run from C: in a new native-Wayland prefix with EmulateModeset.
Close AutoCAD and programs using acad-wl normally before the CAD command.
On Start Page leave the window visible for five seconds and close it
normally. The launcher writes locally to a new log directory. The script
restores the original app-specific REG_SZ EmulateModeset value on exit.
Send the filtered terminal output and a short description of the visible
colours or page. Repeat the summary locally with
`python3 summary.py PATH/TO/LOG`.

For the offline Windows 10 reference, transfer only the SHA-verified
remote-gl-windows folder to a fresh directory in the VM. Run
`run-measure.bat` from that directory. Keep both windows uncovered, then
return the two screen samples and completion/exit status per architecture.
Use the same two-colour reading on Linux.
