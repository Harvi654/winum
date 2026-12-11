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
| Windows 10, x86_64 and i686 | Original green/blue resize measured. Extended reference bundle 48696991498. Record the eight phase lines and exit status per architecture. |
| L0 and L2 | Trial workflow builds the release collection with the overlay, compares user32/win32u/opengl32 on X11, runs the v3 KWin controls and compares the Wayland units. |
| L3, GL | Compare quiet hide/show and sibling cover/uncover with offline Windows; verify progress after seven hidden swaps and a subsequent visible swap. Record desktop observations if GetPixel is unavailable. |
| L3, Vulkan controls | Compare present-stack-vk manual/plain, raise, nested and foreign and present-drag-vk child layered with the same EXEs and release base. The Vulkan foreign transport has its own existing baseline. |
| L4, AutoCAD | With ANGLE GL and app-specific EmulateModeset, Open exposes the drawing without mouse movement; selecting Start restores an interactive Home page while the drawing stays open. |
| Review | Maintainer cross-review pending. |

Open observations outside this candidate: cursor shape changed over active
buttons but not over What's New. Button hover highlighting remains unverified.
The separate Inventor Home GDI path and default Vulkan foreign-child transport
retain their own investigations.
