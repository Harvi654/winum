# Remote child surface order on Wayland

<!-- winum-test: l3-only: Wayland subsurface mapping and stacking are host operations; visible-child measures the corresponding desktop behavior on Windows. -->

On KDE the AutoCAD Start page rendered after an initial white page. Open
loaded a drawing behind the now inactive Home page. Closing the drawing
made Home usable again. AutoCAD did not freeze during that run.
Trial 48676761292, based on release collection 144ea4e, recorded 738 posted
presents, 708 complete owner read FBOs/swaps/releases and 30 missing
swapchains, all associated with chains destroyed by the end of capture.
Nine CREATE calls timed out; all eleven observed fence waits returned.
Of 34 applied painter lists containing the Home HWND, none found local
win_data or placed its subsurface. This identifies the missing lookup.
The trace alone does not distinguish an actual hide from sibling coverage.

Candidate base: 144ea4e5aedb584794ced4f9b818ab5baf76158a.
The owner tracks the actual Wayland surface, puts it in the v3 order, and
handles an idle producer during a visibility or sibling-order change.
Further details and reproduction are in the [candidate](../../patches/candidates/winewayland-remote-child-zorder/README.md).

| Check | Evidence or acceptance condition |
| --- | --- |
| Windows 10, x86_64 and i686 | Original green/blue resize measured. The eight-phase reference is pending. [Bundle 48734295768](https://github.com/Harvi654/winum/actions/runs/48734295768) counts GL errors and successful swaps independently. Record the eight phase lines and exit status per architecture. |
| L0, 2026-12-11 | Both architectures built on release 144ea4e. The candidate package is `remote-child-order-wine`, commit e01445d. [Build and paired comparison](https://github.com/Harvi654/winum/actions/runs/48698137703) |
| L2, X11 | All 58 paired user32/win32u/opengl32 units compared, zero changes. |
| L2, native Wayland | KWin reported zero new failures. The two win32u units had baseline-only failures at known flaky locations. The four advisory user32 win/msg units did not finish on either side. |
| L3, KWin v3 controls | Both builds gave A/B/B in the plain, raise and nested stack controls. Twelve reordering rounds completed on each. Churn produced 3357 baseline and 3369 candidate presents with zero acquire/present errors. |
| L3, remote GL | In [paired Weston replay 48734426716](https://github.com/Harvi654/winum/actions/runs/48734426716), release and candidate on both architectures stopped after the first sample (exit 1). The first swap returned success, the draw reported GL_INVALID_FRAMEBUFFER_OPERATION (0x506), GetPixel was unavailable and the log counted three incomplete FBOs. Zero external swapchains were created. The hide, cover and slot-release phases remain unverified. |
| L3, Vulkan controls | The same Weston replay sampled compositor pixels. On both runtimes, the center with B present was red (plain), blue (raise), green (nested), red (foreign). All four were red again 300 ms and 2 s after removal without mouse motion. The layered drag changed color on each runtime, with 176 baseline and 175 candidate popup updates. Strip/popup appearance on physical KDE remains a visual check. |
| L4, AutoCAD | With ANGLE GL and app-specific EmulateModeset, Open exposes the drawing without mouse movement; selecting Start restores an interactive Home page while the drawing stays open. |
| Review | Maintainer cross-review pending. |

Open observations outside this candidate: cursor shape changed over active
buttons but not over What's New. Button hover highlighting remains unverified.
The separate Inventor Home GDI path and default Vulkan foreign-child transport
retain their own investigations.
