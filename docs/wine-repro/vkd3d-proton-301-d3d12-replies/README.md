# Inventor #59: D3D12 capability replies and bolt instancing

On Windows 10 build 19041, Inventor 2027.2 build 334 submits the 26
bolts in one merged draw with one instance. The same assembly under
Wine uses 26 instances with a precompiled VS that reads no instance
inputs. The RX 9060 XT is the same on both systems. The Windows
reference driver is AMD 32.0.32029.2010.

The [graphics reference](../vkd3d-proton-301-vs-signatures/README.md#windows-reference-2026-12-06)
and [Windows/Wine capability measurements](../vkd3d-proton-301-vs-signatures/measure/README.md)
document both paths. The current question is whether any D3D12 reply
that Inventor reads at device creation selects the Wine path.

This debug DLL is built from the published vkd3d-proton 3.0.1-winum-1
corresponding source. It changes only the returned structures of
successful format, options and GPU address queries. It leaves the
HRESULT, the device's internal capabilities, Vulkan execution and
normal builds alone. A log line contains the original and returned
values once per format or reply field per process.

Format syntax is `format:support1:support2`, comma-separated if needed.
A dash preserves that field. Use just one row in the table for each run.
The VA override takes `per-resource:per-process`; one number uses the
same value for both fields. The measured case explicitly specifies
`47:48`.

## Order

| Round | Case | Change |
| --- | --- | --- |
| 1 | `r32` | `R32_FLOAT` Support2 from `0x2ff` to `0x2c8`. Support1 is equal on both. |
| 2 | `tiled` | `TiledResourcesTier` from 4 to 3. |
| 2 | `va` | VA reporting from 40/40 to 47/48, including 47 in `OPTIONS`. |
| 3 | `bgrx-uav` | `B8G8R8X8_UNORM` typed UAV-related bits only. |
| 3 | `a8-buffer` | `A8_UNORM` buffer and IA vertex-buffer bits. |
| 3 | `srgb-buffer` | `R8G8B8A8_UNORM_SRGB` buffer bit only. |
| 3 | `video-0a`, `video-1c`, `video-1d`, `video-57`, `video-18`, `video-58` | Add the measured video processor bits for each format separately, keeping its other fields. |
| 3 | `bgrx-full`, `srgb-full` | Exact measured Windows reply for each of the two formats with both kinds of differences. |

Stop at the first case that draws 26 bolts. If all three rounds end
with one bolt, record the results and the remaining hypothesis. A case
without its expected override line does not count as a measurement.
For `va`, the `OPTIONS` and GPU VA lines distinguish which APIs the
application actually queried.

## Run on a prefix copy

Close Inventor first. Run this Bash block from a terminal with `gh`
authenticated. Change only `WINUM_CASE` to the case being tested.
The block downloads the package once, verifies the archive and DLLs,
makes a separate reflink copy per case and launches with winum-11.23-1.
Keep DirectX 12 and Performance in all cases. Open `funkcna.iam`,
wait for loading to finish, count the bolts and exit Inventor normally.

```bash
(
  set -e
  export WINUM_CASE=r32
  export WINUM_RUN=47696355462
  export WINUM_WORK="$HOME/vkd3d-d3d12-replies-59"
  export WINUM_BASE="$HOME/nvme/l4-1123/inv-prefix"
  export WINUM_BIN="$HOME/.local/share/inventor-on-linux/winum-11.23-1-x86_64/bin"
  export WINUM_PACKAGE=vkd3d-proton-3.0.1-winum-1-d3d12-replies
  export INV_PREFIX="$HOME/nvme/l4-1123/inv-prefix-d3d12-$WINUM_CASE"
  export INV_LOGDIR="$WINUM_WORK/logs/$WINUM_CASE"

  unset WINUM_D3D12_FORMAT_OVERRIDE WINUM_D3D12_TILED_TIER WINUM_D3D12_VA_BITS
  case "$WINUM_CASE" in
    r32)          export WINUM_D3D12_FORMAT_OVERRIDE='0x29:-:0x2c8' ;;
    tiled)        export WINUM_D3D12_TILED_TIER=3 ;;
    va)           export WINUM_D3D12_VA_BITS='47:48' ;;
    bgrx-uav)     export WINUM_D3D12_FORMAT_OVERRIDE='0x58:0x00f4d3f3:0x200' ;;
    a8-buffer)    export WINUM_D3D12_FORMAT_OVERRIDE='0x41:0x02e4d3f0:-' ;;
    srgb-buffer)  export WINUM_D3D12_FORMAT_OVERRIDE='0x1d:0x01fcd3f0:-' ;;
    video-0a)     export WINUM_D3D12_FORMAT_OVERRIDE='0x0a:0x32fcd3f3:-' ;;
    video-1c)     export WINUM_D3D12_FORMAT_OVERRIDE='0x1c:0x33fcd3f3:-' ;;
    video-1d)     export WINUM_D3D12_FORMAT_OVERRIDE='0x1d:0x31fcd3f1:-' ;;
    video-57)     export WINUM_D3D12_FORMAT_OVERRIDE='0x57:0x33fcd3f3:-' ;;
    video-18)     export WINUM_D3D12_FORMAT_OVERRIDE='0x18:0x33fcd3f3:-' ;;
    video-58)     export WINUM_D3D12_FORMAT_OVERRIDE='0x58:0x32f4d3f3:-' ;;
    bgrx-full)    export WINUM_D3D12_FORMAT_OVERRIDE='0x58:0x30f4d3f3:0x200' ;;
    srgb-full)    export WINUM_D3D12_FORMAT_OVERRIDE='0x1d:0x31fcd3f0:-' ;;
    baseline)     ;;
    *) echo "Unknown test case: $WINUM_CASE" >&2; exit 1 ;;
  esac

  test -x "$WINUM_BIN/wine"
  test -x "$WINUM_BIN/wineserver"
  test -d "$WINUM_BASE/drive_c/windows"
  test ! -e "$INV_PREFIX" && test ! -L "$INV_PREFIX" && test ! -e "$INV_LOGDIR" || {
    echo 'Diagnostic prefix or log directory already exists. Move it aside to repeat this case.' >&2
    exit 1
  }
  mkdir -p "$WINUM_WORK"
  cd "$WINUM_WORK"
  if [ ! -f "$WINUM_PACKAGE.tar.zst" ] || [ ! -f "$WINUM_PACKAGE.tar.zst.sha256" ]; then
    gh run download "$WINUM_RUN" -R Harvi654/winum -n "$WINUM_PACKAGE" -D "$WINUM_WORK"
  fi
  sha256sum -c "$WINUM_PACKAGE.tar.zst.sha256"
  tar --zstd -xf "$WINUM_PACKAGE.tar.zst"
  cd "$WINUM_PACKAGE"
  sha256sum -c SHA256SUMS

  cp -a --reflink=always -- "$(realpath "$WINUM_BASE")" "$INV_PREFIX"
  for arch in x64 x86; do
    case "$arch" in
      x64) slot=system32 ;;
      x86) slot=syswow64 ;;
    esac
    target=$(realpath -e "$INV_PREFIX/drive_c/windows/$slot")
    case "$target" in
      "$(realpath "$INV_PREFIX")"/drive_c/windows/*) ;;
      *) echo "Unexpected DLL destination: $target" >&2; exit 1 ;;
    esac
    for dll in d3d12.dll d3d12core.dll; do
      install -m 0644 -T "$arch/$dll" "$target/$dll.winum-diag"
      mv -fT "$target/$dll.winum-diag" "$target/$dll"
      cmp "$arch/$dll" "$target/$dll"
    done
  done

  mkdir -p "$INV_LOGDIR"
  unset VKD3D_CONFIG VKD3D_DISABLE_EXTENSIONS VKD3D_LOG_FILE VKD3D_LOG_BUFFERED
  unset RADV_DEBUG RADV_PERFTEST
  export PATH="$WINUM_BIN:$PATH"
  export INV_WINE=system
  export INV_VKD3D=none
  export WINEPREFIX="$INV_PREFIX"
  export WINEDLLOVERRIDES='d3d12,d3d12core=n'
  export VKD3D_DEBUG=warn
  export VKD3D_SHADER_DEBUG=none
  export WINEDEBUG='-all,+vkd3d-proton'
  cd "$HOME/inventor-on-linux"
  bash scripts/launch-inventor.sh
)
```

This filter runs from any terminal. Use the same case name and send
only the case and bolt count (`1` or `26`) plus these lines.

```bash
export WINUM_CASE=r32
grep -hF 'winum-override:' "$HOME/vkd3d-d3d12-replies-59/logs/$WINUM_CASE"/inventor-*.log | sort -u
```

## Results (2026-12-06)

Maintainer runs with the artifact of run 47696355462, winum-11.23-1,
DirectX 12, Performance, Inventor 2027.2 build 334. Base prefix: a
reflink copy of `~/nvme/d3dcompile-59-prefix` (itself a copy of
`l4-1123/inv-prefix`, used through the earlier runs that day), because
a fresh copy of `l4-1123/inv-prefix` stopped at Autodesk's "Licensing
Error" - most likely its stored sign-in had been superseded by the
newer copy's; nothing was changed in the licensing, only the base.

Every case logged its expected `winum-override:` line(s); every case
drew **one bolt**:

| Case | Override | Bolts |
| --- | --- | --- |
| `r32` | `R32_FLOAT` Support2 `0x2ff` -> `0x2c8` | 1 |
| `tiled` | TiledResourcesTier 4 -> 3 | 1 |
| `va` | MaxGPUVirtualAddressBitsPerResource 40 -> 47 (only the `OPTIONS` line appeared: Inventor does not query `GPU_VIRTUAL_ADDRESS_SUPPORT`) | 1 |
| `bgrx-uav` | `0x58` Support1 `0x02f4d3f3` -> `0x00f4d3f3`, Support2 `0x2c0` -> `0x200` | 1 |
| `a8-buffer` | `0x41` Support1 `0x02e4d3f3` -> `0x02e4d3f0` | 1 |
| `srgb-buffer` | `0x1d` Support1 `0x01fcd3f1` -> `0x01fcd3f0` | 1 |
| `video-0a`, `video-1c`, `video-1d`, `video-57`, `video-18`, `video-58` | video processor bits added | 1 each |
| `bgrx-full` | `0x58` exact Windows reply | 1 |
| `srgb-full` | `0x1d` exact Windows reply | 1 |
| `all` (added for this run) | all of the above at once: 8 formats, tiled tier, VA bits - 10 override lines | 1 |

The `all` case was run with the block's `baseline)` line replaced by

    all) export WINUM_D3D12_FORMAT_OVERRIDE='0x29:-:0x2c8,0x0a:0x32fcd3f3:-,0x41:0x02e4d3f0:-,0x1c:0x33fcd3f3:-,0x1d:0x31fcd3f0:-,0x57:0x33fcd3f3:-,0x18:0x33fcd3f3:-,0x58:0x30f4d3f3:0x200'; export WINUM_D3D12_TILED_TIER=3; export WINUM_D3D12_VA_BITS='47:48' ;;

With every `CheckFeatureSupport` answer Inventor reads set to the
Windows value, it still takes the instancing path. The capability
replies are ruled out, singly and together.

Open leads for the next session:

1. Timing instead of capabilities: the merged Windows draw (one vertex
   buffer with all 26 bolts) looks like the result of a consolidation
   step. If Inventor first draws instanced and replaces it with the
   merged geometry once a background step finishes, that step may not
   finish (or fail) under Wine. Check: a RenderDoc capture on Windows
   immediately after `funkcna.iam` opens (instanced draws before the
   merged one?), and Wine `err:`/`fixme:`/exceptions around the open.
2. D3D12 calls other than `CheckFeatureSupport`: `QueryInterface` for
   newer `ID3D12Device` and command list versions, heap and resource
   allocation answers.
3. DXGI after all: DirectX 11 draws all bolts but its renderer may
   never choose instancing, so the DXGI differences
   (`../vkd3d-proton-301-vs-signatures/measure/README.md`) are not fully
   ruled out. A match with the Windows bolt
count is an application result for this configuration. Any upstream
test should report the real adapter and driver, and cite the measured
Windows answer as a reference for that one setup.
