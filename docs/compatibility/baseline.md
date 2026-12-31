# Both programs on both references

[Guide](README.md) · [One build from both sides](consolidation.md)

Step 1 of the agreed order. Before patches are combined, each program runs once with each reference, always with the same steps. So it is known which side solves what, and later nobody has to remember how it was.

| Build in l4.sh | What it is | Run |
| --- | --- | --- |
| `acad` | reference of AutoCAD, A01 to A20, 9b6b87c | 51082554554 |
| `acad-edit` | the same with A21 and A22, 8190ece. Only AutoCAD, only the part with text | 51106205670 |
| `pr14-core-7` | reference of Inventor | 52124942200 |

Later the same lists are for step3 and what follows.

**pr14-core-7 can hang** when windows change their role while they draw, and a thread that draws into a covered window stops ([order-race](../wine-repro/winewayland-child-order/README.md)). Not seen in Inventor. If a program stands still with it, that may be the reason: write down when, and go on with the next build.

    export L4_SOURCE_PREFIX=...          the prefix of the program, it is only read
    export L4_PRODUCT=autocad            or inventor
    export FRAME_WORK_RECT=0,0,1920,1040 the screen without the panel
    bash docs/wine-repro/winewayland-inventor/l4.sh WORK_DIRECTORY BUILD wayland gl

**What is the same in both runs of a program:** the copy of the same prefix, the graphics (AutoCAD: Wine's Direct3D, Inventor: its driver from the options, to be written down), the arguments of WebView2, 96 DPI for AutoCAD. AutoCAD gets `BorderWidth=5` with
every build, as in its trials. **What is not:** `acad` and `acad-edit` contain experiments that work only at 96 DPI and with `FRAME_WORK_RECT` (A12, A14), and for Inventor they get `BorderWidth=5` and `UseEGL=Y`, which
pr14-core-7 doesn't need. A fault of Inventor with `acad` can come from that.

Expected to be bad, and still worth a look: AutoCAD with pr14-core-7, which has 3 of its 22 patches; the Home page of Inventor with `acad`.

## AutoCAD, 15 minutes

Only a blank drawing, close without saving. For each line: **ok**, or what was wrong. The first line of a part is also a time.

| Minutes | Do | Look for |
| --- | --- | --- |
| 0–2 | start, Start page, new drawing, switch between Start and the drawing 3 times | black or old pictures |
| 2–4 | menu A, ribbon tabs, a dropdown, the context menu, move a floating panel | goes behind, flashes, wrong place |
| 4–6 | Open and Cancel 5 times, Options and Cancel | grey flash, window hangs, main window not active |
| 6–8 | second drawing, change tabs, zoom, pan, change the size of the window | drawing over the panels |
| 8–10 | Restore, drag all four edges and a corner, maximize with the button and by dragging to the top, tile | white strip, edge doesn't move |
| 10–11 | select a line, Delete, Undo, Delete, edit a text | nothing deleted, a character typed |
| 11–13 | DYNMODE 3, DYNPROMPT 1, DIM over a line, a circle, an angle | the cursor stutters |
| 13–14 | a long text, let it wrap, change its width | the text jumps, wrong line breaks |
| 14–15 | close without saving | the time until the window is gone |

## Inventor, 10 minutes

DirectX 12, then the same as in the runs before.

| Minutes | Do | Look for |
| --- | --- | --- |
| 0–2 | start, Home, new part, Home and part 5 times | scrambled, black |
| 2–4 | sketch, rectangle, second point, Finish Sketch with one click | the rectangle stands still |
| 4–5 | Extrude, OK, Hole, Cancel | a cross in the middle |
| 5–6 | a ribbon dropdown, the context menu | goes behind, wrong place |
| 6–8 | an assembly, the dialog Constrain, click on a part | the dialog goes behind |
| 8–10 | Restore, drag the edges, maximize, close | white strip |

## Results

| Program | Build | Date | Result |
| --- | --- | --- | --- |
| AutoCAD | acad | 2026-12-27 | all ok, closing normal. The window can be dragged by the right and lower edge, not by the left and upper one |
| AutoCAD | acad-edit | | not run with this list |
| AutoCAD | pr14-core-7 | 2026-12-27 | Start, drawings, switching and the floating panel right, switching felt better than with acad. **Stands still** for a while: menu A when it is used or closed, Esc, Delete, typing into the command line. A new drawing opens slowly, DIM stutters. White strip, no edge to drag. Closing: "long" and "normal" were both reported |
| AutoCAD | **step3** | 2026-12-27 | **all right**: DIM, Delete, Esc, menus, windows, Start and switching. Left: white strip at the bottom, the window can't be resized |
| AutoCAD | step3-bar, step3-frame | 2026-12-27 | the strip at the bottom is **gone**, the rest as step3. Both the same. For the first minutes a white strip at the right at times, or the Start page beside its place. White for a moment when maximized. The edges can't be dragged, the cursor changed at a few places |
| Inventor | acad | | not run |
| Inventor | pr14-core-7 | 2026-12-27 | sessions before this list, DirectX 12: Home, rectangle, Finish Sketch, menus right. Dialogs go behind, white strip, edges don't move, the first click after New only wakes the window |
| AutoCAD | step3-edge | 2026-12-28 | the right and the lower edge and three corners can be dragged. **The left edge, the left upper corner and the upper edge can't.** While dragging, the drawing and the Start page stand out of the window. Maximize, restore, Home and drawing, and the rest: ok. The graphics driver wasn't written down |
| AutoCAD | **step4** | 2026-12-28 | **all right, "like Windows"**: every edge and corner can be dragged, nothing stands out of the window, only its inside is drawn again. Start page right. Its options show DirectX 12, the maintainer can't change that there |
| Inventor | **step3** | 2026-12-27 | ok, DirectX 12 |
| AutoCAD | **step5** | 2026-12-28 | **all right**, nothing left for the maintainer. Exit code 0. 1455 lines d3d12_command_allocator_Release of vkd3d-proton |
| Inventor | **step5** | 2026-12-28 | **all right**, two runs, DirectX 12 and 11, exit code 0. Dialogs stay in front, no click needed after dragging. Left, small: one click in the first document of a session, white areas while the window is resized, the border of the model tree follows the mouse slowly |
| Inventor | **step4** | 2026-12-28 | all right, DirectX 12. Home right, also after a change from the dark to the light theme. Left: one click near an edge before the cursor for dragging appears, as after New |
| Inventor | **step16** | 2026-12-31 | **all right**, copy of the prefix with Vault and ray tracing, three runs of 410, 214 and 42 s, DirectX 12 and 11, exit code 0. Dragging and Vault right, nothing worse than step15. Left: the pointer is sometimes not seen after the first document has loaded, until a click. With DirectX 11 ray tracing starts and draws nothing. In the second run 456 of 457 images came back to the host and 86 of 87 were opened, no warning |
| Inventor | **step16** | 2026-12-31 | **all right**, the copy with Nastran, 786 s, exit code 0, 149 of 149 images back. The graphics driver wasn't written down |
| AutoCAD | **step16** | 2026-12-31 | **all right**, two runs of 288 and 89 s, exit code 0 and then 96, not explained: windows, the scale and the other menus at their place. 1076 of 1076 and 732 of 732 images back. In the first run 10053 lines d3d12_command_allocator_Release of vkd3d-proton |
| Inventor | **step24** | 2026-12-31 | **all right**, copy of the prefix with Vault and ray tracing, two runs of 399 and 120 s, DirectX 12, exit code 0. 1148 of 1148 and 187 of 187 images back. The pointer was never away for longer than 0.2 s, and no button was seen to stay down. Left, small: the menu of the right mouse button [flies in from the lower right](../../patches/candidates/winewayland-initial-state/README.md) |
| AutoCAD | **step24** | 2026-12-31 | **all right**, 176 s, 617 of 617 images back. Exit code **96** again, not explained. 1112 lines d3d12_command_allocator_Release of vkd3d-proton |

Both programs on step16: a file can be saved, closed and opened again, the maintainer, 2026-12-31.

What step3 has over pr14-core-7 is the order, the wait with a limit, A04, A15, A16, A20, A21 and A22. Which of them ends the standing still wasn't separated. menu A and the command line are covered windows that draw, so the wait is the first suspect **[?]**.

To be explained: AutoCAD ended with code 96 twice and with 0 once, closing looked normal each time. The first run of step3-frame had 4480 lines with an error, the others 63 to 76. 4413 of them are d3d12_command_allocator_Release of vkd3d-proton.
