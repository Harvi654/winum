# Wayland client subsurface ordering

The release tree contains the Vulkan probes and protocol checker used by
[the z-order test script](../../../scripts/test-wayland-zorder.sh).
The [trial tree](https://github.com/Harvi654/winum/tree/b53a2d860d4e3035aca21a4b5e706bc3008d9a86/docs/wine-repro/winewayland-cad)
supplies the probe sources. Only the introductory stacking comment in
present-stack-vk.c has been corrected here. The broader [investigation](https://github.com/Harvi654/winum/tree/78dcf4b3b6612909b87a3234c1b40290b9c1a413/docs/wine-repro/winewayland-cad)
includes the orbit analysis, present-gaps.py and HANDOFF-zorder.md.

Run the stack probe three times with `auto`, `auto raise` and `auto nested`.
On Windows 10 the visible child was A, B and B respectively. Under
Wayland the desktop pixel readback is unreliable. Use the protocol
checker or observe the colours in manual mode. For the release fix,
test history and remaining limitations see the
[patch page](../../patches/winewayland-client-subsurface-zorder.md).
