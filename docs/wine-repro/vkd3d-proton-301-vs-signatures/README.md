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
signature used by the pipeline. ISGN/ISG1 report one register per row.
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
