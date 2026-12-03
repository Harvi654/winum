# Input layout diagnostics for Inventor #59

The diagnostic workflow uses the corresponding source of
`vkd3d-proton-3.0.1-winum-1` and applies
`patches/debug/vkd3d-proton-301-input-layout.patch`. It builds release DLLs
with TRACE enabled. The ordinary package and Wine series are independent
of this branch.

The [maintainer report](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/59#issuecomment-7357930528)
compares a D3D12 IA call with two vertex buffer views against a Vulkan
capture with only binding 0. Binding a resource does not itself establish
that the pipeline declares or reads any attributes from its slot.

The trace prints legacy and stream entry points, the normalized D3D12
input layout, vertex signature metadata already parsed by vkd3d-proton,
Vulkan vertex attributes and binding rates/divisors, and the omission
reason for unmatched input semantics, limits and mesh pipelines. It adds
a PSO pointer to indexed draws with 26 instances so that the layout can
be matched to the actual draw. A pipeline rejected before translation
cannot have a resulting Vulkan layout.

Run with `VKD3D_DEBUG=trace` and `VKD3D_SHADER_DEBUG=none` in a cloned
prefix. Keep the full log local. When the main window is ready, record
the original log's line count, then reopen the assembly and close
Inventor. Filter with:

```bash
grep -nF 'winum-il:' "$log" |
  awk -v after="$marker" -f filter-input-layout.awk > input-layout-filtered.txt
```

The report includes the actual 1212-index draw's pipeline even if it has
only one slot, plus a bounded list of pipelines with multiple slots or
per-instance input. Only public API fields and signature metadata are
needed. Preserve the captures locally.

## Maintainer measurement (2026-12-03)

On the first 1212-index, 26-instance draw in the report, `firstInstance`
was 0 and the legacy graphics PSO declared seven input elements:

| Slot | Semantic | DXGI format | Offset | Class | Step |
| --- | --- | --- | ---: | --- | ---: |
| 0 | POSITION0 | R32G32B32_FLOAT | 0 | Per vertex | 0 |
| 0 | NORMAL0 | R32G32B32_FLOAT | 12 | Per vertex | 0 |
| 0 | TEXCOORD0 | R32G32_FLOAT | 24 | Per vertex | 0 |
| 1 | TEXCOORD12–15 | R32G32B32A32_FLOAT | 0, 16, 32, 48 | Per instance | 1 |

The VS input signature parsed by vkd3d-proton contained POSITION0 and
NORMAL0 at registers 0 and 1, each with mask `0x707`. It contained no
TEXCOORD entry. The translation logged `no-matching-vs-input` for all
five TEXCOORD elements and emitted two Vulkan attributes in binding 0.
The final buffer mask was `0x1`.

This confirms the omission and its immediate reason. The trace alone
does not determine whether the application supplied that signature or
the metadata parser lost the other entries. A standalone pair using
the same input layout and original shaders can distinguish matching
instance inputs from extra layout elements absent from a VS signature.
