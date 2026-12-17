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
because both archives keep the JSON inside `out/`. The corrected comparison job subsequently passed. [Corrected CI](https://github.com/Harvi654/winum/actions/runs/48481825294) [Package and paired results](https://github.com/Harvi654/winum/actions/runs/48469781313)

## Native Wayland, KDE Plasma 6, 2026-12-10

With v1 from build 48469781313 and the x86_64 reproducer from 48439517925,
manual foreign showed red A, then green B after Space. The owner logged
eight attachments in eight activations, with sender times of 7–40 ms.
With the option off the owner logged zero. Auto foreign logged one
attachment in 10 ms with the option on and zero with it off. Its centre
pixel read white in both cases. Both plain sibling controls visibly
stayed red. This establishes that a copied Vulkan frame reaches the
physical output. Continued animation and CAD rendering remain untested.

After the second Space, green persisted until pointer motion, with a
reported delay of roughly two to three seconds. The helper exited with
code 99. The reproducer waits up to five seconds on the parent UI thread
before presenting red again. Its “destroyed after” message precedes
swapchain and HWND destruction. V1 also flushed the display before the
timer dropped its temporary reference, which normally queued the actual
Wayland destruction after the flush. V2 moves the flush to final
destruction. The planned idle-removal retest
was withdrawn. V2 (`430321f`) remains unverified and the experiment is
shelved. See the [subsequent GL investigation](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md).
