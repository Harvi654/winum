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
