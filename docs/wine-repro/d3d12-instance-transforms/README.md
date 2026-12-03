# D3D12 instance transform measurement

This standalone test probes the instance-transform path seen in
[Inventor issue #59](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59).
It contains original shaders and synthetic data. Each case draws 26
indexed triangle instances into a 256×128 texture and reads back the
centers of 32 cells. The first 26 cells must be white and the six unused
cells must remain clear. Unused transform records point to cell 31,
making a missed buffer-view offset or base index visible. No application
files, network, window or swap chain are needed.

## Cases

- Control: shader-generated placement from `SV_InstanceID`, no transform buffer.
- SRV: offsets and four affine matrix layouts, in both `StructuredBuffer`
  and `ByteAddressBuffer`. Both a root SRV and a descriptor-table SRV
  are tested with the same shader and data.
- Structured SRV views: the two 48-byte matrix layouts, with
  `FirstElement=3`. Compare with the corresponding table cases with
  `FirstElement=0`.
- CBV: dynamically indexed arrays of `float4x4`, `float4x3` and
  `float3x4`, as both root CBV and descriptor-table CBV.
- Each buffer case has an index-only and a root constant case. The latter
  adds 25 to the instance ID. All draws use `StartInstanceLocation=0`.
  The synthetic base has no assumed relationship to application internals.

Both major orders are tested for the rectangular matrices. The two
three-vector layouts (row-major 3×4 and column-major 4×3) use 48-byte
records. CBV and raw SRV use 16-byte vector lanes in the four-vector
layouts for a 64-byte stride. Structured SRV uses tightly packed matrix
elements plus explicit tail padding for its 64-byte records. The shader
build checks the structured strides in the compiler listing.

## Typed views and placed upload resources

The 22 additional cases include typed `Buffer<float4>` SRVs through a
descriptor table, using `R32G32B32A32_FLOAT` (16-byte elements) and
`R32G32B32_FLOAT` (12-byte elements). Both use the same shader. An adapter
without buffer shader loads for a format reports those cases as `SKIP`.

Placed cases use a buffer in an UPLOAD heap at a nonzero offset equal to
the allocation alignment reported by the device. The placed buffer stays
mapped from population until the draw completes. The cases pair with
committed structured, raw, typed and constant buffer variants, including
the structured SRV with `FirstElement=3`. Output includes the heap offset
for placed cases. The results below cover the original 65 cases only.

## Input assembler pair

The two IA cases use the measured seven elements and two vertex slots,
including `TEXCOORD12–15` at offsets 0, 16, 32 and 48 in slot 1,
per-instance with step rate 1. Slot 0 contains POSITION0, NORMAL0 and
an extra TEXCOORD0. Both cases issue a 26-instance indexed draw.

- `ia-slot1-matching` declares and consumes the four slot 1 semantics.
  Its 26 transforms should produce 26 distinct visible cells.
- `ia-slot1-unused` declares only POSITION0 and NORMAL0, matching the
  parsed signature in the Inventor diagnostic. All 26 instances
  intentionally overlap in cell 0. Exactly one visible cell is a pass.

The build checks both original shaders' TEXCOORD signatures. The pair
tests input matching and translation. It does not establish how the
application's original signature was produced.

## Build and signature checks

The test-run workflow builds a static x86_64 MinGW executable containing
all shaders. It uses Linux DXC release `v1.8.2505.1` from commit
`b106a961d09221b3c5bdb37be45b679257da08b8`. The workflow pins SHA-256
for both the Linux distribution and the upstream hash source file.
DXC validates and signs SM 6.0 DXIL using its Linux validator.
`check-dxil.cpp` links the open-source `ComputeHashRetail` routine and
recomputes the container signature for every shader. The build also
changes one signature byte in a scratch container and requires rejection.
The artifact contains the reported compiler version and verification
output. No Windows validator DLL is used.

See `.github/workflows/build-d3d12-instance-transforms.yml` for the
commands and hashes. The artifact also includes `SHA256SUMS`.

## Run

`--list` lists all 89 cases. Run with `--adapter warp --all` in the
offline Windows VM for a native D3D12 WARP reference. Run the same binary
with `--adapter hardware --all` under Wine with vkd3d-proton on RADV,
first with default extensions and then with
`VKD3D_DISABLE_EXTENSIONS=VK_EXT_descriptor_buffer`. Use
`--adapter hardware --case NAME` to repeat one case.

The output starts with the adapter, runtime, maximum shader model and
resource binding tier. Results show the number of white cell centers
observed, missing expected cells and unexpected occupied cells. The
bit masks use zero-based cell numbers. Exit status 0 means every
selected case passed, 1 means at least one failed, and 2 means the
run could not be completed, including an unsupported adapter or
shader model. Missing hardware capability is reported as `SKIP`.
Record the driver version and preserve the three text outputs.

## Maintainer results (2026-12-02)

Executable from [test-run build 46953036416](https://github.com/Harvi654/winum/actions/runs/46953036416).

| Run | Adapter and runtime | Max shader model | Resource binding tier | Pass / fail / skip |
| --- | --- | --- | --- | --- |
| Offline Windows WARP | Microsoft Basic Render Driver, native D3D12 6.2.19041.5794 | 6.2 | 3 | 65 / 0 / 0 |
| Linux, default | Radeon RX 9060 XT (RADV), Wine 11.22, vkd3d-proton 3.0.1-winum-1 test setup | 6.8 | 3 | 65 / 0 / 0 |
| Linux, descriptor buffer disabled via launch environment | Same RADV and Wine setup | 6.8 | 3 | 65 / 0 / 0 |

All 65 case lines match across the three reports. Every case drew
26 expected positions with zero missing and unexpected cell bits.
WARP executed all signed DXIL variants. The Linux stdout reports do
not independently record extension negotiation or the Mesa version.
The process exit codes were not included with the reports.

The standalone test did not reproduce the collapsed instance positions
from Inventor. Under these test conditions, structured and raw SRVs,
dynamic CBV indexing, root and descriptor-table bindings, matrix packing,
and nonzero SRV first element all produced the reference output.
The resource contents and addressing at Inventor's failing draw remain
unresolved. This test is a passing reference for issue #59.
