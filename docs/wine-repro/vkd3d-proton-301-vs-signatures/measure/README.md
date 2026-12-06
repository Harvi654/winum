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
