# AutoCAD remote OpenGL diagnostic

Trial base: `topic/winum-11.23-2` at `144ea4e5aedb584794ced4f9b818ab5baf76158a`.
The binary's BUILDINFO records this full base separately from the diagnostic
commit. The collection includes d3dcompiler, blank separator characters,
z-order v3 and foreign cursors. The diagnostic workflow overlays only
`patches/debug/remote-gl-owner/remote-gl-owner-trace.patch`.

The open question is which operation first stops completing, and whether the
owner's drawable follows the foreign child on a tab switch. A successful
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
python3 "$GL_DIAG/old-logs.py" "$HOME"/remote-gl.qlj8rO/tests.*/{upstream,visible}.log
bash "$GL_DIAG/trial.sh" prepare
bash "$GL_DIAG/trial.sh" acad
```

The Python command reads the existing Step 0 logs. It groups FBO status by PID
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
the two summaries and these observations. The package, temporary directory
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

## Separate candidate after diagnosis

If the child is in v3's painter order but its active owner-side client surface
is missing from the lookup, propose `winewayland-remote-child-zorder` as a
separate candidate. Associate the owner-side client with its actual child
HWND and live root-surface generation, and use that association in v3's
existing placement pass. Define which drawable is active on replacement.
Reevaluate the ancestor visibility and ordering on hide/show, tab switches or
sibling reorder, including periods with no presents. Detach hidden content,
reapply placement for a visible child and commit the affected parent. Keep
queries outside win_data_mutex. Reuse v3 generation validation across
reparent, destruction and resize. If placement and commit already follow the
tab switch, isolate clipping/occlusion or a stale drawable before choosing a
fix. A blocking exchange gets its own investigation from the last paired step.

Start with the first demonstrated failure and its matching upstream change or
local fix. Then select framebuffer GL for the foreign-root case, follow with
Vulkan, and keep the Inventor GDI backing-surface case separate. The
maintainer will cross-review the eventual candidate.

For the proposed stacking candidate, check hide/show and sibling cover/uncover
separately. A hidden child should disappear without mouse movement; a visible
child behind the drawing should stay behind it. Show it again, resize it, then
destroy it with queued frames. Check `present-stack-vk` nested/raise/plain
and the existing layered control for changes to v3 order. The GL Windows
reference provides two colors across resize; the AutoCAD tab sequence checks
the application behavior.
