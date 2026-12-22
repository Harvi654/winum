# winum-11.23-2

Release candidate based on Wine 11.23. It retains the 86 patches from
[winum-11.23-1](winum-11.23-1.md) and adds four, bringing the total to 90.

## Changes

- [D3DCompiler v2](../patches/d3dcompiler-blob-part-root-signature.md)
  lets the builtin d3dcompiler_47 extract the root signature from a
  compiled shader. This fixed a DirectX 12 orbit failure in AutoCAD
  2027.1.1 with vkd3d-proton. The tested setup also used native concrt140.
- [Blank separator handling v3](../patches/win32u-blank-separator-chars.md)
  removes boxes after labels such as Pan and Orbit in Inventor 2027
  Application Options. The GDI fix preserves character advances.
- [Wayland child surface ordering v3](../patches/winewayland-client-subsurface-zorder.md)
  keeps raised and nested drawing surfaces in the correct stacking order.
  Orbit showed intermediate frames in AutoCAD 2027.1.1 and Inventor 2027.
- [Cross-process cursor lookup v4](../patches/win32u-cursor-foreign-process.md)
  lets Wine read a live static cursor owned by another process on the
  same desktop. The pointer remained visible over Inventor Home and
  AutoCAD Start in the Wayland trials.

## Compatibility

Close all applications using the prefix before switching builds.
The cursor patch advances the Wine server protocol from 989 to 990.
Use the loader and wineserver from the same package.

Driver selection in the installer is unchanged. The cursor fix does
not address blank embedded pages. The later Wayland integration,
WebView presenter, DIM performance and EDIT wrapping trials remain
separate. The application results above come from the individual
trials linked on each patch page.

## Validation

The [collection build](https://github.com/Harvi654/winum/actions/runs/48474661274)
passed at `144ea4e`. The [candidate build](https://github.com/Harvi654/winum/actions/runs/51137880009)
at `6a17f03` produced both the binary and the source archive.
All 90 entries have a recorded validation category.
Of these four additions, three have Windows 10 L1 tests. The Wayland
driver uses the documented L3 exception and a Windows 10 Vulkan reference.

The [paired regression run](https://github.com/Harvi654/winum/actions/runs/51100586984)
compared 580 units across six groups at `ddfe011`. The comparison flagged
one new failure location in `urlmon.x86_64.url` (`url.c:3535`, three
occurrences). [The previous release](winum-11.23-1.md) also records
intermittent failures at this line. The [g3 repeat](https://github.com/Harvi654/winum/actions/runs/51126233209)
compared 238 units at the same commit and reported no regressions.
This time `url.c:3535` failed only on vanilla Wine. The reversal is
consistent with the earlier intermittent results. The patch series
and patch files at `ddfe011` and `6a17f03` are identical.

The individual D3DCompiler and native Wayland comparisons are separate
from this six-group suite.
