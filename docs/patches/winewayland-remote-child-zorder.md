# Remote child surface order on Wayland

<!-- winum-test: l3-only: Wayland subsurface mapping and stacking are host operations; visible-child measures the corresponding desktop behavior on Windows. -->

**On hold.** The trial restores tab switching with forced GL. The bottom
strip and input pauses remain unresolved.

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
| Windows 10, x86_64 and i686 | Original green/blue resize measured. [Eight-phase reference](../wine-repro/winewayland-remote-child-zorder/README.md#results-from-2026-12-16) from [bundle 48734295768](https://github.com/Harvi654/winum/actions/runs/48734295768) matched across architectures. Hiding or covering changed the hit target to the sibling. The center stayed blue during both quiet transitions. Both runs completed with 10/10 child swaps and zero GL errors. |
| L0, 2026-12-11 | Both architectures built on release 144ea4e. The candidate package is `remote-child-order-wine`, commit e01445d. [Build and paired comparison](https://github.com/Harvi654/winum/actions/runs/48698137703) |
| L2, X11 | All 58 paired user32/win32u/opengl32 units compared, zero changes. |
| L2, native Wayland | KWin reported zero new failures. The two win32u units had baseline-only failures at known flaky locations. The four advisory user32 win/msg units did not finish on either side. |
| L3, KWin v3 controls | Both builds gave A/B/B in the plain, raise and nested stack controls. Twelve reordering rounds completed on each. Churn produced 3357 baseline and 3369 candidate presents with zero acquire/present errors. |
| L3, remote GL | In [paired Weston replay 48734426716](https://github.com/Harvi654/winum/actions/runs/48734426716), release and candidate on both architectures stopped after the first sample (exit 1). The first swap returned success, the draw reported GL_INVALID_FRAMEBUFFER_OPERATION (0x506), GetPixel was unavailable and the log counted three incomplete FBOs. Zero external swapchains were created. This CI run stopped before hide and cover. |
| L3, Vulkan controls | The same Weston replay sampled compositor pixels. On both runtimes, the center with B present was red (plain), blue (raise), green (nested), red (foreign). All four were red again 300 ms and 2 s after removal without mouse motion. The layered drag changed color on each runtime, with 176 baseline and 175 candidate popup updates. Strip/popup appearance on physical KDE remains a visual check. |
| L3, physical KDE, 2026-12-16 | On both architectures all eight visibility and hit results matched Windows. Seven drops and a successful final swap on each. All ten draws reported 0x506, with three incomplete FBOs and no RGB readback. Vulkan foreign helper exit 99 then 1400 on a second creation. Layered update count unavailable. [Details](../wine-repro/winewayland-remote-child-zorder/README.md#results-from-2026-12-16) |
| L4, AutoCAD, 2026-12-16 | e01445d, KDE Plasma 6 Wayland, ANGLE GL and WebView2 EmulateModeset. Open brings the drawing in front without mouse motion. Returning to Start with a drawing open and switching drawings work. Hold for the bottom strip and reproducible stalls below. |
| KDE follow-up, 2026-12-17 | On e01445d the initial drawing showed its panel. Home and back left it stale. Seven acquires took at least 100 ms (max 7342 ms), matched owner PRESENT to RELEASE entry took at most 2 ms. Peak 842 SetWindowPos calls and 261 restacks in one second. [Measured bounds, timings and producer FBO diagnosis](../wine-repro/winewayland-remote-child-zorder/README.md#kde-follow-up-2026-12-17). |
| L3, RGBA8 on Weston | [50106719707](https://github.com/Harvi654/winum/actions/runs/50106719707) removed the FBO errors on both builds and architectures. All four stopped after one sample with no external swapchain. Remote visibility remains untested there. |
| L3, physical RGBA8 on KDE | Both architectures completed 8 samples and 10 swaps with 7 hidden drops, 0 GL errors and 0 incomplete FBOs. The local red sibling crossed the window frame. Desktop RGB readback was unavailable. [Measurement and outstanding checks](../wine-repro/winewayland-remote-child-zorder/README.md#physical-rgba8-and-acquire-completion) |
| Control on e01445d | [Both overrides off](https://github.com/Harvi654/winum/commit/8553e495c071b011921a7cfc6743b27cffd6b35b) in the same prefix. Start stayed blank, drawing speed and strip repaint were normal, and Esc did not stall. Remote GL and remote refresh were both inactive. |
| Review | [Claude, e36183e](../../patches/candidates/winewayland-remote-child-zorder/cross-review-claude-2026-12-16.md), no P1. Windows P2 measured. The physical run exercises hidden discards, with the synthetic GL pixel check still open. |

## Physical desktop follow-up

The lower strip did not repaint after minimizing, restoring or maximizing.
One screenshot shows “What's new” in that strip below a drawing. A remote
surface extending below a higher drawing client could leave the strip
exposed. The follow-up found 812 placements with the remote bottom at 1222 and a
higher local client ending at 1007. Ancestor clipping and whether that
client was mapped still require verification.

Opening the first drawing took about 10 seconds, with or without mouse
movement. A second drawing opened quickly. Closing each took 3–4 seconds.
After all drawings closed the first-open delay returned. Pressing Esc while
dragging a green crossing selection reproducibly stopped input. A few
refreshes occurred before the application recovered. No crash was reported.
The longest acquire ended on swapchain destruction with 0xc01e0116.
The trace lacks an Esc timestamp. Attribution of the selection stall
requires a time-aligned observation of the owner thread.

The owner receives foreign position changes through win32u swapchain
invalidation. The Wayland driver owns the surfaces. The optional callback
in the shared client_surface layout (driver version 111) identifies the
remote drawable and connects these two paths. On a local position change,
apply_window_pos already updates client surfaces after invalidation. The
remote callback can repeat that walk and advance the stacking generation
again. The [follow-up trace](../wine-repro/winewayland-remote-child-zorder/README.md#kde-follow-up-2026-12-17)
counted 2675 applied lists. It cannot attribute a duration to duplicate
work. Compare `144ea4e` and `e01445d` with the same forced GL settings,
logging and action timing before changing refresh or synchronization.
Retain the review's header and callback comment items for revision.

Open observations outside this candidate: cursor shape changed over active
buttons but not over What's New. Button hover highlighting remains unverified.
The separate Inventor Home GDI path and default Vulkan foreign-child transport
retain their own investigations.
