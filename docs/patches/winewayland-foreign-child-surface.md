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
for layout and scope.

The package job built the full experimental series at `811f073`. The
paired X11 user32 and win32u jobs completed 56 units across i386 and
x86_64. The two archived JSON summaries were byte-identical. Running
the repository comparator on them reported zero regressions and zero
other changes. The CI comparison step failed its file-existence check
because both archives keep the JSON inside `out/`. Native Wayland L3,
Claude review and AutoCAD L4 remain pending. [Package and paired results](https://github.com/Harvi654/winum/actions/runs/48469781313)
