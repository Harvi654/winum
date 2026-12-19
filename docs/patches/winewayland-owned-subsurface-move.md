# Move a suggestion list without another paint

<!-- winum-test: l3-only: winewayland.drv parent commits have no Windows API equivalent. Measure Win32 geometry and pixels separately. -->

On KDE Plasma 6 at 100%, AutoCAD suggestions overlap the edit until
pointer movement. The Windows screenshot shows the list above the edit.
On 0f42b82 the A menu and Esc already work. This is a separate issue.

In the second desktop log the 214-pixel list initially extended 146 pixels
below the strip's top. At +30 ms Win32 already aligned its bottom with the
strip. The driver traced the matching relative position at +1713 ms.
Two other matched moves took 666 and 1865 ms. The trace precedes the
Wayland request and parent commit. It cannot establish presentation time
or which input event prompted a subsequent flush.

A move can leave a pending configuration without new content to flush.
For a move with unchanged size and an existing subsurface on the same
owner, apply its position before the existing display flush. Reuse the
owner identity check and scale conversion. No round trip or new wait.
Mapping, resize, role selection and client clipping remain separate.

| Check | State |
| --- | --- |
| [MEASURE 83f958c](https://github.com/Harvi654/winum/actions/runs/50504957504) | Windows 10 offline VM, x86_64 and i686, both exit 0. Identical samples. Green moved from below to above without another upload. |
| [CI 50505100670](https://github.com/Harvi654/winum/actions/runs/50505100670) | Package and comparison passed. Both KWin move checks passed. Candidate job failed popup activation checks, including application-menu active=root. |
| KDE baseline 0f42b82 | Both widths exit 0. No green in any phase. Final position request missing. Pixel validation blocked. |
| [Alpha control f200e72](https://github.com/Harvi654/winum/actions/runs/50505905218) | Both widths. Windows showed both halves immediately and moved the rectangle. KDE 0f42b82 showed one half, then both, then no motion. Check the last transition for movement. Alpha and activation remain separate. |
| AutoCAD 2b0f1e5 | Maintainer confirmed suggestion alignment and A menu. Suggestion bottom and strip top both 977. Separate issue with the centered command strip behind some file dialogs. |
| Review | Pending. Also check non-layered owned windows, scaling and moves across monitors. |
