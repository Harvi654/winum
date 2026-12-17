# AutoCAD remote OpenGL diagnostic

Trial base: `topic/winum-11.23-2` at `144ea4e5aedb584794ced4f9b818ab5baf76158a`.
The binary's BUILDINFO records this full base separately from the diagnostic
commit. The collection includes d3dcompiler, blank separator characters,
z-order v3 and foreign cursors. The diagnostic workflow overlays only
`patches/debug/remote-gl-owner/remote-gl-owner-trace.patch`.

The trace distinguishes stalled operations from missing owner placement.
A successful
texture import or swap is an API result. The maintainer observes the actual
desktop. The Windows 10 visible-child reference showed green at 300x187
and blue at 380x227 on both architectures.

## Single desktop run

The diagnostic binary is the `remote-gl-owner-wine` artifact of run
[48676761292](https://github.com/Harvi654/winum/actions/runs/48676761292).
The helper verifies its checksum, embedded BUILDINFO, diagnostic commit and
release patches. The adjacent regular Build Wine job builds the release series.

From a Bash shell in the KDE Plasma Wayland session, close other applications
using the AutoCAD prefix, then run:

```bash
export GL_WORK="$(mktemp -d /mnt/nvme/remote-gl-owner.XXXXXX)"
git clone --quiet --depth 1 --branch topic/win32u-remote-gl-owner-trace https://github.com/Harvi654/winum.git "$GL_WORK/src"
export GL_DIAG="$GL_WORK/src/docs/wine-repro/remote-gl-owner"
bash "$GL_DIAG/trial.sh" prepare
bash "$GL_DIAG/trial.sh" acad
```

Optional, only when `GL_PREVIOUS` points to the original Step 0 work directory:

```bash
python3 "$GL_DIAG/old-logs.py" "$GL_PREVIOUS"/tests.*/{upstream,visible}.log
```

This reads the existing Step 0 logs. It groups FBO status by PID
and Wine function. A producer import size is available for the adjacent
producer blit check. The existing trace cannot reconstruct the attachment
format or context state at every failure. `0xdeadbeef` is the upstream GL
readback sentinel. The final logged assertion or marker bounds progress up to
the interruption and does not identify a blocking call.

For the single AutoCAD run, observe Start, hover over Open/New and the tiles
for five seconds in total, open a drawing and switch Start → Drawing2 → Start.
Wait at most two minutes after returning to Start, then close AutoCAD or end
the frozen application in KDE. Report whether hover repainted, whether the
page covered Drawing2 and whether returning to Start repainted it. Send only
filtered counts and these observations. The package, temporary directory
and output are under GL_WORK. The existing prefix is /mnt/nvme/acad-wl.
The launcher receives system Wine from the trial, native Wayland, ANGLE GL,
and the app-specific framebuffer setting. The runner restores the previous
EmulateModeset value after the launcher's cleanup. If the wrapper itself is
forcibly killed, run the generated `bash "$GL_WORK/acad/restore-registry.sh"`
after closing the application if that file exists. To recover the summary
without launching AutoCAD again:

```bash
python3 "$GL_DIAG/summary.py" "$GL_WORK"/acad/autocad-*.log
```

The analyzer pairs CREATE before a global handle exists using caller thread,
root and child. The reply NTSTATUS separates a timeout from a successful
reply carrying a zero handle. After creation, the matching key is the global
handle, its observed generation, and slot. The post return may follow its
receiver. The last unmatched step shows the boundary at the end of capture,
including whether the owner destroyed that chain. A wait before slot allocation
is reported per thread and chain. An interrupted or terminated capture can
legitimately end with unmatched operations.

`visibility` reports the existing Win32 check in the Wayland driver. Its
`visible=1` is compatible with a sibling covering the child. `position`
identifies hide, show and reorder notifications and their emitting process.
A completed v3 scan reports membership, local window data and client surface,
actual placement above another client or the parent, and the parent commit.
Incomplete scans cannot establish absence. Commit here means a Wayland
request was issued. A physical observation on KDE supplies the display result.

## Findings and follow-up

In run 48676761292, the owner completed 708 swaps and releases from
738 posted presents. The other 30 referenced chains destroyed by the
end of the capture. Nine CREATE calls timed out. All eleven observed
fence waits returned. The short desktop run did not reproduce a freeze.

The Home HWND occurred in 34 applied painter lists. None found local
window data or placed its surface. The page stayed above the drawing.
This lookup failure identified the scope of the [remote child ordering
trial](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md). That trial restored tab transitions but remains on
hold for the bottom strip and pauses. The [build map](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md) separates
the GL diagnostics from default Vulkan and Inventor GDI.
