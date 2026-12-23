# Fixed-point RGB10 framebuffer trial

Experimental only, outside the release series. Apply after winum-11.23-2.
[K1](../../../docs/wine-repro/wayland-k1/) exposed an incomplete framebuffer
before the first remote swap on both architectures. Windows completed the
scene with a different pixel format. It supplies no RGB10 precision oracle.

Only the internal color texture selection changes. The path is shared by
drivers and applications. Check actual component widths, alpha reads, sRGB
and multisample behavior on more drivers before promotion. RGB10 storage
and framebuffer renderability can vary. Check RGB10_A2 and 8-bit controls
as well. No fallback to a different precision. Cross-review, conformance
and regression testing remain open. No stacking change is intended.
