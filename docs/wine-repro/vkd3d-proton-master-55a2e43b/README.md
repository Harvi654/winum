# Inventor 2027 on vkd3d-proton master 55a2e43b

The clean upstream build used vkd3d-proton
[`55a2e43b`](https://github.com/HansKristian-Work/vkd3d-proton/commit/55a2e43b6048304aa3f4ef0f8b71c46762a926b6)
and dxil-spirv `93ab44c5c735a410f1454b233e56d0a37fbc4378`, with no winum
patches. The x64 and x86 DLLs and their checksums are in the
[build artifact](https://github.com/Harvi654/winum/actions/runs/46765134485/artifacts/15550915171)
from run 46765134485.

## Maintainer results (2026-12-02)

Inventor 2027, Radeon RX 9060 XT, Mesa RADV, DirectX 12 + Quality.

| Check | Clean upstream master | Comparison with vkd3d-proton-3.0.1-winum-1 |
| --- | --- | --- |
| Assembly with repeated Content Center bolts | Some bolt bodies still disappear while their shadows remain. | Same symptom. |
| Enable GPU ray tracing | Access violation `0xc0000005` in the Unix call to `vkCreateRayTracingPipelinesKHR`, followed by `check_noexcept`, a C++ error from `msvcp140`, and exit code 3. | GPU ray tracing works with the array-based ray-payload patch. |

The failure was observed with the upstream build that implements long
vectors through
[`SPV_EXT_long_vector`](https://github.com/HansKristian-Work/dxil-spirv/commit/bc26afcb39daacf086a08e78dae7a1467cf0d11e).
The pipeline creation error alone does not identify which part of RADV or
which shader construct caused the crash. Keep the existing ray-payload
patch and use [vkd3d-proton-3.0.1-winum-1](https://github.com/Harvi654/winum/releases/tag/vkd3d-proton-3.0.1-winum-1)
for Inventor and further DX12 bolt tests.

## DX12 bolt diagnostics

The maintainer restored the `3.0.1-winum-1` DLLs in the test prefix and
repeated the assembly test on the RX 9060 XT with RADV and DirectX 12 + Quality.

| Run | Result |
| --- | --- |
| Baseline with no diagnostic flags | Reproduced the missing bolt bodies. |
| `VKD3D_DISABLE_EXTENSIONS=VK_EXT_device_generated_commands` | The same bolt bodies were missing with the Vulkan DGC path disabled. |
| `VKD3D_DISABLE_EXTENSIONS=VK_EXT_conditional_rendering` | The same bolt bodies were missing with Vulkan conditional rendering disabled. vkd3d-proton falls back to its own predication path. |

The clean master and the two extension tests made no progress. The
investigation is paused under the three-round rule. The leading hypothesis
is that Inventor's DX12 visibility pass gets an occluded result for visible
parts, either through GPU query resolve or through its own compute culling.
The results so far do not distinguish a RADV-specific issue from one in
vkd3d-proton. The next comparison is krokosik's test on NVIDIA. Until that
result arrives, keep using `3.0.1-winum-1` and prioritize winum 11.23-1.

## RADV driver flags (2026-12-02)

For [Inventor issue #59](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59),
the maintainer tested each flag separately with `3.0.1-winum-1` on the same
RX 9060 XT and DirectX 12 + Quality setup.

| Flag | Result |
| --- | --- |
| `RADV_DEBUG=nohiz` | Bolt bodies still missing. |
| `RADV_DEBUG=nodcc` | Bolt bodies still missing. |
| `RADV_PERFTEST=cswave32` | Bolt bodies still missing. |
| `RADV_PERFTEST=gewave32` | Bolt bodies still missing. |
| `RADV_PERFTEST=pswave32` | Bolt bodies still missing. |
| `RADV_PERFTEST=rtwave64` | Bolt bodies still missing. |

The maintainer recalls seeing the bolt bodies briefly while the assembly
was loading, apparently in all six runs. They disappeared as soon as the
file had finished loading. The timing is a visual observation and has
yet to be confirmed in a frame capture.

These runs establish that the flags did not change the symptom. In Mesa
26.3.1, the [image allocation check for disabling DCC](https://github.com/chaotic-cx/mesa-mirror/blob/mesa-26.3.1/src/amd/vulkan/radv_image.c#L649-L654)
only applies below GFX12, so this run does not rule out DCC on RDNA 4.
The wave flags change driver preferences, and the actual subgroup sizes
of Inventor's shaders were not measured.

## Reopen reproducer (2026-12-02)

The maintainer used DirectX 12 and `3.0.1-winum-1` in the test prefix
with no diagnostic flags.

1. Insert 26 identical Content Center bolts one at a time into a new
   assembly. All bolts are visible while the assembly stays open,
   including after saving.
2. Close and reopen the same assembly. Only one of the identical bolts
   remains visible in shaded rendering. More bolts inserted after reopening
   appear in the assembly tree but are missing from the shaded view.
3. Select the missing bolts in the tree or with a box selection. The
   highlights appear at the expected positions.

The highlights show that the positions are available to selection.

## Vulkan capture after reopening

RenderDoc showed three indexed draws (events 139, 144 and 154) with
1212, 168 and 252 indices respectively. Each draw had 26 instances,
with `firstInstance`, `firstIndex` and `vertexOffset` all zero.
Instances 0 and 1 had identical VS Out values, including position.
Vertex input bound only per-vertex position and normal attributes.
The transform source and the outputs of the remaining instances have
yet to be identified.

With DirectX 12 + Quality and
`VKD3D_DISABLE_EXTENSIONS=VK_EXT_descriptor_buffer`, the maintainer
reopened the same assembly without RenderDoc. Only one bolt was visible
again. The symptom reproduces with the Vulkan descriptor buffer path
disabled. The underlying descriptor contents and instance indexing
remain open.

## Vulkan capture before the first close (2026-12-02)

In a new assembly with 26 identical GB/T 5785-2000 M20x2x110 bolts,
saved and still open in DirectX 12 with `3.0.1-winum-1`, the main pass
(events 128–150) had four indexed draws with 4140, 31740, 756 and 5796
indices. Each used one instance. At event 135, the 31740-index draw,
VS Input POSITION was already in assembly coordinates and VS Out
showed all the bolts at their distinct positions. The working frame
uses pretransformed meshes. The reopened frame uses three instanced
draws with 26 instances each. Both sets of draws account for 42432
index references.

After reopening, the vertex input has no per-instance attributes and
the inspected root addresses contain scene data and one model matrix.
The descriptor table is the likely transform source. The target binding
and index calculation are still unverified. The comparison narrows the
failure to per-instance transform delivery or selection on the instanced
path used after reopening. The two captures were inspected through API
state and buffer data. Both remain with the maintainer; the Inventor
shader code was not inspected.

See the [Inventor issue #59 comparison](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59#issuecomment-7356078141).
The next step after winum 11.23-1 is a standalone D3D12 test with a
known transform buffer and pixel readback, varying the SRV binding and
the use of root constants in the instance index. The NVIDIA comparison
is pending.

## Final memory checks before pausing (2026-12-02)

The failing frame showed no compute dispatches or buffer copies. The
maintainer observed CPU writes to persistently mapped `ID3D12Heap`s.
`VKD3D_CONFIG=no_upload_hvv` and `VKD3D_CONFIG=force_host_cached` each
left the symptom unchanged. The log confirmed their application and
reported a split device heap layout (small BAR assumption). These tests
did not produce a change from either upload memory option.

Investigation is paused. The test prefix is retained. The next comparison
is to save, close and reopen the same assembly on NVIDIA.
See [Inventor issue #59](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59#issuecomment-7357187178)
for the maintainer's report.
