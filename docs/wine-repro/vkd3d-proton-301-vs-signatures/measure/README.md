# DXGI and Direct3D 12 adapter MEASURE

Prints what DXGI and Direct3D 12 report about each adapter, as
`key=value` lines: the DXGI adapter description and memory sizes, the
video memory budget, the user-mode driver version from
`CheckInterfaceSupport`, whether the adapter answers a query for
`IDXCoreAdapter`, `GetDesc3`, and a set of `CheckFeatureSupport`
results and `ID3D12Device` interface versions. Original code; no
vendor code or data.

Purpose: Inventor's DirectX 12 renderer (`OGSDeviceDx12.dll`) merges the
26 bolts of `funkcna.iam` into one draw on Windows and uses instancing
under Wine (see `../README.md`). The decision is made when it creates
its device; this compares the inputs it can see.

Build (Arch: `pacman -S mingw-w64-gcc`):

    x86_64-w64-mingw32-gcc -O1 -o dxgi-d3d12-measure.exe dxgi-d3d12-measure.c -ldxgi -ld3d12 -lole32

Run on Windows with the real GPU and in the Inventor prefix under Wine
(with that prefix's DXVK and vkd3d-proton), then compare the two text
files. The adapter LUID is not printed.

## Results (2026-12-06)

Windows: the maintainer's Windows 10 (build 19041 runtime) on the
dual-boot machine with the real GPU (not the offline VM, which has no
GPU), AMD driver 32.0.32029.2010. Wine: winum-11.23-1, the Inventor
prefix copy with its DXVK `dxgi` and vkd3d-proton 3.0.1 `d3d12`.
Same AMD Radeon RX 9060 XT (vendor 0x1002, device 0x7590).

Equal on both: `D3D12CreateDevice`, one node, highest shader model
asked (6.0), `ARCHITECTURE`/`ARCHITECTURE1` (not UMA), `OPTIONS1`,
`OPTIONS5` (raytracing tier 1.1), root signature 1.1,
`ID3D12Device1`-`5`, `IDXCoreAdapter` not supported by the DXGI adapter
(`E_NOINTERFACE` on Windows too), memory sizes and budgets of the same
order (about 16 GB local).

Different:

| Key | Windows | Wine |
| --- | --- | --- |
| DXGI adapters | 2 (GPU and "Microsoft Basic Render Driver", WARP) | 1 |
| `SubSysId`, `Revision` | `0x063d1043`, `0xc0` | 0, 0 |
| UMD version (`CheckInterfaceSupport`) | 32.0.32029.2010 | 32.0.65535.65535 |
| `GetDesc3` flags, graphics preemption | `0x2c`, 1 | 0, 0 |
| highest of 11_0..12_2 | 12_1 | 12_2 |
| `OPTIONS` TiledResourcesTier | 3 | 4 |
| `OPTIONS` MaxGPUVirtualAddressBitsPerResource | 47 | 40 |
| `OPTIONS2` ProgrammableSamplePositionsTier | 2 | 0 |
| `OPTIONS3` ViewInstancingTier | 1 | 0 |
| `OPTIONS4` MSAA64KBAligned, SharedResourceCompatibilityTier | 1, 2 | 0, 0 |
| `GPU_VIRTUAL_ADDRESS_SUPPORT` (per resource, per process) | 47, 48 | 40, 40 |

Of the queries Inventor itself made (`../README.md`, VS signature run):
`FEATURE_LEVELS` (it asks for 12_0 and 12_1 and gets 12_1), `SHADER_MODEL`,
`ARCHITECTURE`, `OPTIONS5` are equal; `OPTIONS` differs in the tiled
resources tier and the virtual address bits; its format support
queries are not measured here yet. The DXGI-level differences
(adapter count, subsystem and revision IDs, UMD version, `GetDesc3`)
can be read by Inventor without a trace showing them.

## Format queries Inventor makes (2026-12-06)

The same 16 `FORMAT_SUPPORT` queries, 3 `MULTISAMPLE_QUALITY_LEVELS`
and the `FORMAT_INFO` query as Inventor, in its order (adapter 0, AMD).
The Wine answers equal what Inventor got in the VS signature run.
Equal: formats 0x10, 0x02, 0x36, 0x22, 0x23, 0x00, 0x0b, 0x2d, all
multisample and format info answers. Different (bits that Windows sets
and Wine does not, and the reverse):

| DXGI format | Windows support1 / support2 | Wine support1 / support2 | Difference |
| --- | --- | --- | --- |
| 0x29 `R32_FLOAT` | `06f4d7fb` / `000002c8` | `06f4d7fb` / `000002ff` | Wine adds UAV atomic add, bitwise, compare-store, signed and unsigned min/max (support2 0x37); Windows: exchange, typed load/store, tiled only |
| 0x0a `R16G16B16A16_FLOAT` | `32fcd3f3` | `02fcd3f3` | video processor input/output (Windows only) |
| 0x41 `A8_UNORM` | `02e4d3f0` | `02e4d3f3` | Wine adds buffer and IA vertex buffer |
| 0x1c `R8G8B8A8_UNORM` | `33fcd3f3` | `03fcd3f3` | video processor bits |
| 0x1d `R8G8B8A8_UNORM_SRGB` | `31fcd3f0` | `01fcd3f1` | video processor bits; Wine adds buffer |
| 0x57 `B8G8R8A8_UNORM` | `33fcd3f3` | `03fcd3f3` | video processor bits |
| 0x18 `R10G10B10A2_UNORM` | `33fcd3f3` | `03fcd3f3` | video processor bits |
| 0x58 `B8G8R8X8_UNORM` | `30f4d3f3` / `00000200` | `02f4d3f3` / `000002c0` | video processor bits; Wine adds typed UAV and typed load/store |

Candidates for the value that selects instancing, among the answers
Inventor reads: the `R32_FLOAT` UAV atomics (the first format it asks
about; Windows reports exchange only), `OPTIONS` TiledResourcesTier
(4 instead of 3) and MaxGPUVirtualAddressBitsPerResource (40 instead
of 47), and the extra typed UAV and buffer bits. The video processor
bits are unlikely to matter for drawing. Next: a diagnostic
vkd3d-proton with an environment override per value, set to the
Windows answer one at a time.
