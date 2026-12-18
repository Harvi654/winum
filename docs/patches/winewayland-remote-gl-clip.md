# Remote GL ancestor clipping experiment

<!-- winum-test: l3-only: Wayland viewport and container mapping are host operations. The client-clip desktop reference measures local child pixels on Windows. -->

[Trial order and scope](../../patches/candidates/winewayland-client-subsurface-clipping/remote/README.md).
The Home drawable previously extended below the drawing in raw placement
traces. An intermediate ancestor could limit those pixels. This trial
tests that explanation. It does not clip to a higher sibling or change
Vulkan, the Inventor GDI destination or swapchain synchronization.

| Check | Evidence |
| --- | --- |
| Local GL | [Windows and KDE control](winewayland-client-subsurface-clipping.md) |
| Trial assembly | Four Wayland entries applied with zero fuzz to the affected Wine 11.23 sources |
| [Combined trial 50168231548](https://github.com/Harvi654/winum/actions/runs/50168231548) | Built ac9f5f3 over 144ea4e. Weston matched all eight local Windows phases on x86_64 and i686. |
| Paired checks | X11 unchanged. No new required win32u failures on KWin. Four advisory user32 msg/win runs were incomplete on both sides. |
| Vulkan controls | Stack A/B/B, 3361 presents, popup order 12/12. |
| Remote GL in AutoCAD and independent review | Pending |

Hold for resize, remapping and scaling checks. Prior local results cannot
establish remote tab behavior or the cause of the stale status bar.
