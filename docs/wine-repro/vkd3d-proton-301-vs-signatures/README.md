# VS signature metadata diagnostics for Inventor #59

This test-run starts with the published
`vkd3d-proton-3.0.1-winum-1` corresponding source and applies both
input-layout and VS-signature diagnostic patches with TRACE enabled.
The maintainer observed a native Inventor `Bin\D3DCOMPILER_47.dll`
load and no `dxcompiler.dll` load in that run. The latter observation
does not identify the format of a precompiled shader.

`winum-il:` associates the draw and PSO with the input layout.
`winum-sig:` prints the hash of the supplied VS bytecode, the shader
model and chunk directory, and signature rows from each ISGN or ISG1
part, PSV0 v1+, `dx.entryPoints` (for DXIL), and the actual matching
signature used by the pipeline. ISGN/ISG1 are read independently of
the matcher and report one register per row.
DXIL and PSV0 retain row counts and report the semantic index for each
row. The comparison normalizes case and checks semantic, index and
register/mask when both sources expose a register allocation. The raw
system-value enums are printed separately since the formats use
different enumerations. Inapplicable, unsupported or malformed
sources are reported as absent or unavailable.

`winum-feat:` logs each CheckFeatureSupport request and HRESULT.
For supported scalar feature structs it prints the documented numeric
inputs and output words in struct order. Feature levels and format
info are logged field by field. Opaque/private payloads and pointers
are omitted. All logs contain API data or signature metadata. The
instrumentation does not emit shader instructions, raw containers,
IR or disassembly.

A difference between metadata sources calls for a synthetic reproducer.
It could reflect inconsistent input metadata or a parser issue. Equal
signatures without the instance semantics focus the next comparison on
the selected shader variant and feature-query responses. The raw log
and any capture stay with the maintainer.

## Maintainer run

Close Inventor before cloning the prefix. Run the following in Bash with
`gh` authenticated. Use the run ID from the successful
[signature diagnostics workflow](https://github.com/Harvi654/winum/actions/workflows/build-vkd3d-301-vs-signatures.yml?branch=test-run%2Fvkd3d-proton-301-vs-signatures).

```bash
(
  set -e
  export SIG_RUN=47668094839
  export SIG_WORK="$HOME/vkd3d-vs-signatures-59"
  export SIG_BASE="$HOME/.wine-inventor2027-renderdoc"
  export SIG_WINE="$HOME/.local/share/inventor-on-linux/winum-11.22-3-x86_64/bin"
  export INV_PREFIX="$HOME/.wine-inventor2027-renderdoc-vs-signatures"
  export INV_LOGDIR="$SIG_WORK/launcher"
  export SIG_ARTIFACT=vkd3d-proton-3.0.1-winum-1-vs-signatures

  test -d "$SIG_BASE/drive_c/windows" && test -x "$SIG_WINE/wine" &&
    test -x "$SIG_WINE/wineserver" && test ! -e "$INV_PREFIX" &&
    test ! -L "$INV_PREFIX" && test ! -e "$SIG_WORK" || {
      echo 'Check the base prefix, Wine runtime and unused diagnostic paths.' >&2
      exit 1
    }
  mkdir -p "$SIG_WORK" "$INV_LOGDIR"
  gh run download "$SIG_RUN" -R Harvi654/winum -n "$SIG_ARTIFACT" -D "$SIG_WORK"
  cd "$SIG_WORK"
  sha256sum -c "$SIG_ARTIFACT.tar.zst.sha256"
  tar --zstd -xf "$SIG_ARTIFACT.tar.zst"
  cd "$SIG_ARTIFACT"
  sha256sum -c SHA256SUMS

  cp -a --reflink=always -- "$(realpath "$SIG_BASE")" "$INV_PREFIX"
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

  unset VKD3D_CONFIG VKD3D_DISABLE_EXTENSIONS VKD3D_LOG_FILE VKD3D_LOG_BUFFERED
  unset RADV_DEBUG RADV_PERFTEST
  export PATH="$SIG_WINE:$PATH"
  export INV_WINE=system INV_VKD3D=none WINEPREFIX="$INV_PREFIX"
  export WINEDLLOVERRIDES='d3d12,d3d12core=n'
  export VKD3D_DEBUG=trace VKD3D_SHADER_DEBUG=none
  export WINEDEBUG='-all,+loaddll,+vkd3d-proton'
  "$SIG_WINE/wineserver" -k 2>/dev/null || true
  cd "$HOME/inventor-on-linux"
  bash scripts/launch-inventor.sh
)
```

With the main window ready, use a second terminal to make the marker
before opening `funkcna.iam`. Wait for loading to finish and check that
one bolt is visible. Close Inventor normally.

```bash
(
  set -e
  export SIG_WORK="$HOME/vkd3d-vs-signatures-59"
  shopt -s nullglob
  logs=("$SIG_WORK"/launcher/inventor-*.log)
  [ "${#logs[@]}" -eq 1 ] || { echo 'Expected one Inventor log.' >&2; exit 1; }
  wc -l < "${logs[0]}" > "$SIG_WORK/open-after.line"
)
```

Filter after Inventor exits. Send only `vs-signatures-filtered.txt`.
With no marker it selects the first matching draw in the full log.

```bash
(
  set -e -o pipefail
  export SIG_WORK="$HOME/vkd3d-vs-signatures-59"
  cd "$SIG_WORK"
  shopt -s nullglob
  logs=(launcher/inventor-*.log)
  [ "${#logs[@]}" -eq 1 ] || { echo 'Expected one Inventor log.' >&2; exit 1; }
  after=0
  if [ -s open-after.line ]; then read -r after < open-after.line; fi
  curl -fsSLo filter-vs-signatures.awk \
    'https://raw.githubusercontent.com/Harvi654/winum/649143d9b09f603ea743208c23a7257af195647e/docs/wine-repro/vkd3d-proton-301-vs-signatures/filter-vs-signatures.awk'
  printf '%s  %s\n' dcdadf000de0371885e05e7940145ae8d9c5ea2626d63a740b20f52c393dcf6c \
    filter-vs-signatures.awk | sha256sum -c -
  grep -nF -e 'winum-il:' -e 'winum-sig:' -e 'winum-feat:' "${logs[0]}" |
    awk -v after="$after" -f filter-vs-signatures.awk > vs-signatures-filtered.txt
  printf '%s\n' "$SIG_WORK/vs-signatures-filtered.txt"
)
```

## Result (2026-12-06)

Maintainer run with the artifact of run 47668094839 (d3d12 and
d3d12core from `e229771`). Deviations from the commands above: the
base prefix was a reflink copy of `l4-1123/inv-prefix` (the winum-11.23-1
L4 prefix, where #59 was seen) and the runtime was winum-11.23-1,
because the RenderDoc prefix no longer exists. Inventor 2027, Graphics
Driver **DirectX 12**; `funkcna.iam` showed one bolt.

The first `DrawIndexedInstanced` with 1212 indices and 26 instances
after the marker uses a pipeline whose input layout has seven elements:
`POSITION0`, `NORMAL0` and `TEXCOORD0` per vertex in slot 0, and
`TEXCOORD12`-`TEXCOORD15` (four `R32G32B32A32_FLOAT` at offsets 0, 16,
32, 48) per instance in slot 1, step rate 1 - a per-instance 4x4
transform.

Its vertex shader is DXBC, shader model 5.0, 2180 bytes, hash
`cf8cb1e6bdf7a9c7`. ISGN holds only `POSITION0` (register 0) and
`NORMAL0` (register 1); no `TEXCOORD12`-`15` and no instance ID system
value. The ISGN read independently of the matcher equals the signature
vkd3d-proton matched (`result=equal`); PSV0 and `dx.entryPoints` do not
apply to DXBC. vkd3d-proton therefore correctly translates two
attributes and omits elements 2-6 (`no-matching-vs-input`), with only
binding 0 (per vertex).

The shader cannot tell the 26 instances apart, so they are drawn at
one place: the single bolt. The signature is read correctly; the
question moves to why this pipeline pairs a per-instance layout with a
vertex shader that does not read it.

Counts over the whole log (no shader contents):

| | |
| --- | --- |
| ISGN rows with `TEXCOORD12`-`15` | 0 |
| ISGN rows with an instance ID system value | 0 |
| Pipelines with a per-instance Vulkan binding | 0 |
| Pipelines whose layout has per-instance elements | 2 (of 51) |
| Distinct vertex shader hashes | 2 |
| Instanced draws (`instances` > 1) | 474 |

Inventor created no vertex shader in this session that reads a
per-instance input, yet it issues 474 instanced draws. All
`CheckFeatureSupport` requests returned `S_OK` with values typical for
an RDNA GPU: feature level 12_1, shader model 6.0 (the highest it
asked for), resource binding tier 3, raytracing tier 1.1, the format
queries. None of them stands out as a reason to choose a shader
variant without instancing.

Open: whether Inventor on Windows, on the same scene with DirectX 12,
binds a vertex shader that reads `TEXCOORD12`-`15` (a RenderDoc
capture there would answer it), and whether the shaders are compiled
at run time (D3DCompile in Inventor's own `D3DCOMPILER_47.dll`) or
loaded precompiled. With only two vertex shaders in the session, a
variant that failed or was never requested is the next lead.

## Follow-up: is D3DCompile called? (2026-12-06)

Same base prefix (reflink copy of `l4-1123/inv-prefix`), winum-11.23-1,
vkd3d-proton as installed in the prefix (no diagnostic DLLs), DirectX
12, one bolt. `RelayInclude=d3dcompiler_47.*` in the copy's
`HKCU\Software\Wine\Debug`, `WINEDEBUG=-all,+loaddll,+relay`.

- Inventor's own `Bin\D3DCOMPILER_47.dll` (native) is loaded only while
  `funkcna.iam` opens, and unloaded later. The .NET (`D3DCompiler_47_cor3`)
  and WebView2 copies load at start.
- No relay `Call`/`Ret` line for any `d3dcompiler_47` export, not even
  from WebView2's copy, which compiles shaders at start. Most likely
  relay is not set up for native modules on x86-64; not a sign that
  D3DCompile is not called.
- Inventor writes no shader cache of its own during the run; only
  vkd3d-proton's pipeline cache (`Bin\vkd3d-proton.cache`). A stale
  application cache is ruled out.

Next: the same run with Wine's builtin `d3dcompiler_47` (relay works
there and shows the target and entry point strings and the HRESULT of
each compile call), then a RenderDoc reference on Windows.

## Follow-up: Wine's builtin d3dcompiler_47 (2026-12-06)

Same prefix copy and settings, with `WINEDLLOVERRIDES` adding
`d3dcompiler_47=b`, so that relay can see the calls. DirectX 12; still
one bolt.

| Phase | Export | Calls | HRESULT |
| --- | --- | --- | --- |
| opening `funkcna.iam` | `D3DReflect` | 31 | `S_OK` each |
| opening `funkcna.iam` | `D3DCreateBlob` | 31 | `S_OK` each |
| any | `D3DCompile`, `D3DCompile2`, `D3DCompileFromFile` | 0 | - |

Inventor does not compile shaders at run time: its shaders are
precompiled DXBC, and it loads `D3DCOMPILER_47.dll` only to reflect
them while the assembly opens. The result is the same with Microsoft's
compiler DLL (previous run) and with Wine's, so the compiler DLL is not
the cause.

State after three rounds (signatures, native relay, builtin relay): the
instanced bolt draw binds a precompiled vertex shader without instance
inputs; vkd3d-proton parses and matches it correctly; Inventor's
feature queries get ordinary answers. Best hypothesis: Inventor's own
renderer chooses this shader (or chooses to batch the bolts into one
instanced draw) from something that differs from Windows. Per the
three-round rule the Wine-side search stops here; the next step is a
reference on Windows with a GPU: a RenderDoc frame of the same
assembly with DirectX 12, looking only at the bolt draw (one
`DrawIndexedInstanced` with 26 instances or separate draws; the vertex
shader's input signature). The capture stays on the maintainer's
machine; only those facts are recorded here.

## Windows reference (2026-12-06)

The maintainer's Windows 10 (dual boot, same machine): AMD Radeon RX
9060 XT, driver 32.0.32029.2010, Inventor 2027.2 build 334 (the same
build as in the Linux prefix), Graphics Driver DirectX 12, Performance,
the same `funkcna.iam` (Pack and Go). RenderDoc 1.47 frames, examined
only in the event list and the input assembler state; no shader
disassembly was opened, the captures stay on that machine.

- All 26 bolts are drawn, with GPU ray tracing off and on.
- No draw in the frame has more than one instance
  (`$action(numInstances > 1)` is empty).
- The bolts are one `DrawIndexedInstanced(35880, 1)` (35880 = 26 x
  1380) and their edges one `DrawIndexedInstanced(6552, 1)` (6552 =
  26 x 252): the geometry of all bolts merged into one vertex buffer
  (413504 bytes, stride 32) and one 16-bit index buffer (71760 bytes).
- Its input layout has three per-vertex elements only (`POSITION0`,
  `NORMAL0`, `TEXCOORD0`, the last unused by the shader); no per-instance
  slot.

Under Wine, Inventor takes another path for the same scene: hardware
instancing with a per-instance 4x4 matrix (`TEXCOORD12`-`15`) and a
vertex shader that does not read it. The choice is Inventor's and is
made before anything reaches vkd3d-proton.

Inventor's own graphics diagnostics (Application Options, Hardware,
Diagnostics) are identical on both systems - "Microsoft WHQL certified",
AMD Radeon RX 9060 XT, `AIRViz Device Manager \ VirtualDeviceDx12`,
Feature Level 5_1, Performance Mode, Hardware Renderer - except one
line:

| | Windows | Wine (winum-11.23-1, vkd3d-proton 3.0.1) |
| --- | --- | --- |
| Graphics driver file | `amdxc64`, version 32.0.32029.2010 | `Unknown`, version `Unknown` |

GPU ray tracing on or off makes no difference under Wine either (one
bolt). Next lead: where Inventor looks up the driver file and its
version, what Wine returns there, and whether an unknown driver makes
Inventor choose instancing.

## Where Inventor looks for the driver file (2026-12-06)

Relay of the registry, SetupAPI, version and D3DKMT exports (builtin
DLLs only), same prefix copy, DirectX 12. While the assembly opens and
the Diagnostics window is shown, Inventor opens the display adapter's
class key (`Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}\0000`,
found through the device's `Driver` value) and reads:

| Value | Wine |
| --- | --- |
| `Driver` (device key) | found |
| `DriverVersion` | found |
| `InstalledDisplayDrivers` | `ERROR_FILE_NOT_FOUND` (2) |

At start it also opens `Control\Video\{...}\0000` and gets
`ERROR_FILE_NOT_FOUND` for `InstalledDisplayDrivers` there, while
`HardwareInformation.MemorySize` is found. No `GetFileVersionInfo` call
for a display driver file follows; the only file versions read are
Autodesk, .NET and system files. Diagnostics then shows "Graphics
driver file Unknown is version Unknown".

Hypothesis: Inventor takes the driver file name from
`InstalledDisplayDrivers` (on Windows it shows `amdxc64`), which Wine
does not create, and an unknown driver selects the instancing path.
Next: the value on Windows (name and type only, filtered), and an
experiment on a prefix copy with the value added.

## Registry experiments (2026-12-06)

Wine creates the display adapter keys anew when the wineserver starts
(the `Control\Video\{...}` GUID changes every time), so values were
added to the running session of the prefix copy, not before it.

1. `InstalledDisplayDrivers` = `amdxc64` (`REG_MULTI_SZ`) in the class
   key, added before the assembly was opened: Diagnostics then shows
   "Graphics driver file amdxc64 is version 35.0.21025.1024" (the
   version from Wine's `DriverVersion`). Still one bolt.
2. In addition `HardwareInformation.MemorySize` = `0xffffffff` and
   `HardwareInformation.qwMemorySize` = 16 GiB (Wine has 0 and an empty
   QWORD), written before `Inventor.exe` started. Still one bolt.

Neither the missing driver file nor the zero memory size in the
registry makes Inventor choose instancing; this group is closed.

The DXVK log of the same runs shows a `QueryInterface` on the DXGI
adapter for `f0db4c7f-fe5a-42a2-bd62-f2a6cf6fc83e` that DXVK does not
know. In the public `dxcore_interface.h` that is `IID_IDXCoreAdapter`.
Next: whether Inventor uses DXCore (Wine's builtin `dxcore.dll`) and
what it gets from it.

## State at the end of 2026-12-06

Ruled out, each with a run on a copy of `l4-1123/inv-prefix` (DirectX
12, Inventor 2027.2 build 334, one bolt every time):

- vkd3d-proton's signature parsing and input matching (equal to ISGN);
- the shader compiler DLL (Inventor compiles nothing; it reflects 31
  precompiled shaders, with Microsoft's and with Wine's d3dcompiler);
- an Inventor shader cache on disk (none);
- GPU ray tracing on or off (Windows draws 26 bolts both ways);
- the driver file name and the memory size in the display class key of
  the registry (`InstalledDisplayDrivers`, `HardwareInformation.*`);
- DXCore (`dxcore.dll` is never loaded; the one `IDXCoreAdapter` query on
  the DXGI adapter fails on Windows too);
- the video memory size and budget (about 16 GB on both, see
  `measure/README.md`).

Not conclusive: `DXVK_CONFIG="dxgi.customVendorId = 10de"` (one bolt,
but Inventor's diagnostics take the adapter name from the registry, so
the run does not show whether its DX12 layer saw the other vendor).

Best hypothesis: `OGSDeviceDx12.dll` chooses between merging and
instancing from what DXGI and D3D12 report when it creates its device,
and one of the values that differ from Windows (`measure/README.md`)
selects instancing. Strongest candidates: the user-mode driver version
from `CheckInterfaceSupport` (32.0.65535.65535 from DXVK instead of the
real 32.0.32029.2010), the zero subsystem and revision IDs, the empty
`GetDesc3` data, the missing WARP adapter, and vkd3d-proton's
`OPTIONS` tiers (tiled resources 4 instead of 3, 40 instead of 47
virtual address bits per resource).

Next (needs a diagnostic build, as for d3d12 here): a DXVK `dxgi.dll`
that logs which adapter and factory methods Inventor calls and what
they return, with environment overrides for the UMD version, the
subsystem and revision IDs and `GetDesc3`; and a vkd3d-proton
override for the `OPTIONS` tiers and address bits. Changing one value
at a time to the Windows value shows which one Inventor uses. The fix
then belongs to DXVK or vkd3d-proton (a report with a small test to
their project), not to Wine.
