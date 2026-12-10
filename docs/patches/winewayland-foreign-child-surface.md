# Foreign Vulkan child surface diagnostic

<!-- winum-test: l3-only: native Wayland presentation uses the present-stack-vk reproducer and its Windows reference -->

The Windows 10 `auto foreign` mode displays B in its parent's window
and the native Wayland Wine 11.23 baseline does not. XWayland displays B.
The native helper recorded 22 client updates and zero reconfigures.
[Windows result](https://github.com/Harvi654/winum/commit/dc5081c) ·
[Attachment trace](https://github.com/Harvi654/winum/commit/e87f622)

V1 is an original opt-in one-frame experiment on top of z-order v3.
It does not cover the separate GDI path seen in Inventor Home. See the
[candidate README](../../patches/candidates/winewayland-foreign-child-surface/README.md)
for layout, scope and validation. No runtime, L0, L2, L3 or L4 result
is claimed yet.
