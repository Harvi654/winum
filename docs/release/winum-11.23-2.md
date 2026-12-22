# winum-11.23-2

Wine 11.23 with 90 patches. This update adds four fixes to winum-11.23-1.

- [D3DCompiler](../patches/d3dcompiler-blob-part-root-signature.md) extracts the root signature from shader containers for DirectX 12 applications including AutoCAD 2027.
- [Text separators](../patches/win32u-blank-separator-chars.md) remove the extra boxes after labels such as Pan and Orbit in Inventor 2027 Application Options.
- [Wayland child surface ordering](../patches/winewayland-client-subsurface-zorder.md) restores intermediate frames during orbit in AutoCAD.
- [Cross-process cursors](../patches/win32u-cursor-foreign-process.md) keep the pointer visible over embedded browser windows such as Inventor Home and AutoCAD Start.

## Scope and compatibility

The default driver selection in the installer is unchanged by this package.
The combined Wayland trials, WebView presenter and DIM performance work
remain separate. Close applications using the prefix before switching
builds. The cursor change updates the Wine server protocol.

## Validation

The [collection build](https://github.com/Harvi654/winum/actions/runs/48474661274)
passed at 144ea4e. The series check accounts for all 90 patches.
See the linked patch pages for individual validation and limitations.
