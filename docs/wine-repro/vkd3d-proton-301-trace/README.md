# vkd3d-proton 3.0.1-winum-1 TRACE build

The Actions workflow rebuilds the published corresponding source (including
its existing ray-payload patch) and invokes the release packaging script
with Meson `-Denable_trace=true`. No vkd3d-proton code is edited. This
option also compiles breadcrumb support in upstream 3.0.1.

Use a separate Inventor prefix and switch both `d3d12.dll` and
`d3d12core.dll` for the two architectures. Run with
`VKD3D_DEBUG=trace`, `VKD3D_SHADER_DEBUG=none` and a Windows path for
`VKD3D_LOG_FILE` on a local disk with room outside the temporary directory.
Keep the full trace local. Record the line count before opening the
assembly if the file already exists. Otherwise record zero and open the
assembly, since D3D12 may only initialize at that point. Wait for the
missing bolts, close Inventor, and check that the trace is nonempty
before running the filter.

If the dedicated file is still absent after rendering, use the Inventor
launcher's own log in a fresh `INV_LOGDIR`. Unset `VKD3D_LOG_FILE`, keep
`VKD3D_DEBUG=trace` and `VKD3D_SHADER_DEBUG=none`, and use
`WINEDEBUG=-all,+loaddll,+vkd3d-proton` for that run. Use the same filter
with the launcher log as input. The loader messages identify the loaded
D3D12 DLLs if no draw records appear.

```bash
awk -v after="$(cat open-after.line)" -f filter-d3d12.awk trace.log trace.log trace.log
```

The filter selects the first logged indexed draw with `instance_count 26`
after the marker. `-v indices='1212|168|252'` can restrict a repeat analysis
to the index counts measured in the failing frame. It keeps roots, vertex
bindings and PSO operations from the same command list since the latest
logged reset. It caps command state at 140 lines and explicit handle/VA
candidates at 80. The reported copy source CPU handles can be queried by
exact slot in the full log. GPU and CPU handles need not share a value
and a descriptor table base does not identify every accessed slot.

Stock TRACE reports pointers rather than the SRV/CBV description fields.
Resource creation reports a description pointer and output-parameter
address. Placed creation also reports the heap and offset. The returned
resource pointer, buffer size and base VA are not present in the creation
records. Vertex-buffer views and bulk root constants similarly appear as
pointers. Exact linkage and the omitted values would need separate
instrumentation or a capture that exposes those values.
Inspect public API parameters only and do not send shader code or raw
logs.
