# AutoCAD remote OpenGL diagnostic

Trial base: `topic/winum-11.23-2` at `144ea4e5aedb584794ced4f9b818ab5baf76158a`.
The binary's BUILDINFO records this full base separately from the diagnostic
commit. The collection includes d3dcompiler, blank separator characters,
z-order v3 and foreign cursors. The diagnostic workflow overlays only
`patches/debug/remote-gl-owner/remote-gl-owner-trace.patch`.

The open question is which operation first stops completing, and whether the
owner's drawable follows the foreign child on a tab switch. A successful
texture import or swap is an API result. The maintainer observes the actual
desktop. The Windows 10 visible-child reference showed green at 300x187
and blue at 380x227 on both architectures.
