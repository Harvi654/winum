# Who owns which picture

[Guide](README.md) · [Rendering](rendering.md) · [Wine 11.23 source map](wine-11.23.md) · [One build from both sides](consolidation.md)

Which pictures exist while a program runs on Wayland, who owns them, which one is shown, and when one may be thrown away. Written on 2026-12-27 before the one solution for order and
visibility (step 3 of the consolidation), so that it has rules to follow. State: the build pr14-core-8. **Change this page with every patch that changes an owner or a rule.**

Each statement is marked: **[M]** measured, with a link; **[S]** read in the source of pr14-core-8; **[?]** a proposal or not known.

In plain words: a program's window is a stack of transparent sheets. Windows itself decides for each point which sheet is seen. On Wayland the compositor does it, and knows only the sheets and the order that
Wine tells it. Most of our problems are a wrong order, a sheet that should be hidden, or one that was thrown away before the next one was ready.

## The pictures

```mermaid
flowchart TB
  subgraph P["Producer process, for example the GPU process of a browser"]
    GLp["OpenGL context"] --> FBO["framebuffer drawable<br/>keeps the last frame"]
    FBO -->|copy, finish| IMG
  end
  subgraph H["Host process, owns the top-level window"]
    IMG["swapchain: 3 images,<br/>keyed mutex, fence"] -->|"PRESENT message"| PR["presenter thread"]
    PR -->|"glBlitFramebuffer, swap"| CSr["client surface of the foreign child"]
    GDI["GDI drawing, window_surface"] --> SHM["shm buffers"] --> WS["wl_surface of the window"]
    ULW["layered window"] --> SHM2["shm buffers with alpha"] --> WSo["wl_surface of an owned popup"]
    GL["OpenGL of the host itself"] --> CSl["client surface"]
    VK["Vulkan, DXVK, vkd3d-proton"] --> CSv["client surface"]
  end
  subgraph C["Compositor"]
    WS --- TOP["xdg_toplevel"]
    CSl -->|wl_subsurface| WS
    CSv -->|wl_subsurface| WS
    CSr -->|wl_subsurface| WS
    WSo -->|"wl_subsurface, or an xdg_toplevel of its own"| WS
  end
```

| Picture | Made by | Owned by | Released |
| --- | --- | --- | --- |
| `window_surface` and its shm buffers: everything drawn with GDI, with the shape and alpha of layered windows | win32u, one for each top-level window | the window (`WND.surface`), with references of those who draw | with the window, or when it gets another one. A buffer is used again when the compositor gives it back **[S]** |
| `wl_surface` of a window, role toplevel, subsurface or none | winewayland, `wayland_win_data` | the process of the window. An object of one Wayland connection can't be used by another process | with the window. A **change of the role needs a new surface**, everything attached to the old one is detached first **[S]** |
| `client_surface`: the place where OpenGL or Vulkan draws, a `wl_surface` and a `wl_subsurface` | the driver, asked by `get_unused_client_surface()` | counted: the drawable or the Vulkan surface. One that nobody uses at the moment is kept in a list of its own for the next one who asks, with the reference of that list | with the last reference. When the window goes, a used one is only detached and lives on without a place, an unused one is released **[S]** |
| `opengl_drawable` of a window: current and unused | win32u | the window (`WND.current_drawable`, `unused_drawable`), and each context that uses it | with the window and the last context |
| the same for a window of **another** process | win32u-gl-foreign-window | a list in the drawing process, under `foreign_windows_lock` | at the next swap or change of the window after it is gone. A process that does neither keeps it until it ends **[M]** [v2](../../patches/candidates/win32u-gl-foreign-window-v2/README.md) |
| the frame that the program is drawing | the framebuffer drawable of the producer | the producer | after a change of the size the old frame is carried over **[M]** [resize](../../patches/candidates/win32u-gl-resize-keeps-frame-v2/README.md) |
| the three images between producer and host, with a mutex and a fence | the **host**, in its presenter thread, on request | host: `opengl_swapchain`, in the list of the presenter window. Producer: handles of its own to the same objects | next section |

## Which one is shown

- **Several client surfaces of one window.** The one that presented last. The others lose their subsurface. That is B03, `wayland_client_surface_present()` **[S]**. An inner copy that will never be shown again must not count, or it hides the right one.
- **Several images of one swapchain.** The presenter shows them in the order of the messages. An image is given back after the swap. A given-back image is not proof that it was seen on the monitor.
- **GDI and GPU in the same window.** The client surface lies above the `wl_surface` with the GDI picture. So GDI drawn over the GPU area can't be seen, unless the subsurface is removed or cut **[S]**.
- **No current picture at all.** The host commits a transparent buffer, so that the subsurfaces above have a parent with contents: `wayland_surface_ensure_contents()` **[S]**.

## Who decides what is seen

| Question | Windows | Now | Who should **[?]** |
| --- | --- | --- | --- |
| Top-level against top-level | order of the windows; an owner is always below what it owns | the compositor, which is not told who owns whom. **A dialog goes behind its owner [M]** [dialog-owner](../wine-repro/winewayland-dialog-owner/README.md) | the compositor, told with `xdg_toplevel_set_parent()` |
| Owned popup, menu, shadow against the main window | above it | a subsurface of the nearest visible owner, above by the order of creation (B04) | one function that orders all children of a surface |
| Child against child, GPU against GPU | order of the siblings | **the order of the last update, not that of the windows**: each update puts the surface directly above its parent, so below its siblings. **Whichever drew last goes below [M]** [child-order](../wine-repro/winewayland-child-order/README.md). The released v3 and A01 are right in the same test, and are not in this build | the same function, now written: [client-surface-order](../../patches/candidates/winewayland-client-surface-order/README.md) |
| Fully covered | not seen | removed: `wayland_client_surface_is_shown()` looks whether the visible region is empty (B02) **[M]**. v3 doesn't do that **[M]** | the same function, in one step with the order |
| Partly covered by a panel | cut | **not cut**, the GPU area lies over the panel, with v3 too **[M]**. A02, A03, A10, A11 do it for AutoCAD | a clip, taken from the same visible region. On trial: [client-clip](../../patches/candidates/winewayland-client-clip/README.md), the box around the region |
| Hidden window | not drawn | removed at the change of the window. In another process after a message to the presenter **[S]** | as now |
| Window invisible by alpha or region | drawn accordingly, and the mouse goes through **[M]** [shape](../wine-repro/windows-measure-shape-2026-12-27/README.md) | input region of the `wl_surface` ([v2](../../patches/candidates/winewayland-window-shape-input-v2/README.md)). A client surface has an empty input region, its window takes the mouse | as now |

**Order has one more trap:** place, order and the birth of a subsurface take effect only with the next commit of the parent. A change without that commit is not lost, it comes late. Contents of a desynchronized subsurface come
at once. So a new frame can be seen in the old place.

## When an image may go

The images between two processes are the only ones with two owners. The rules that the core keeps:

1. **Host and producer each hold their own handles.** The memory lives until both have closed theirs, so neither can pull it away from under the other.
2. **An image is written only after the counters say that it was given back**, and shown only after the producer finished it (A18). The keyed mutex guards the counters, not the pixels, and the fence tells that they changed.
3. **Every wait asks every 100 ms whether the other side is still there.** Nobody waits forever. The side that is still there cleans up.
4. **A swapchain has a serial number.** A message about an old one with the same handle number is ignored.
5. **The old picture stays until there is a new one.** The host keeps the subsurface with its last contents when it frees a swapchain, unless the window is hidden or gone.

| What happens | Then | Known from |
| --- | --- | --- |
| The window is hidden or covered, and the program goes on drawing | its thread waited for the compositor forever. With [gl-hidden-swap](../../patches/candidates/winewayland-gl-hidden-swap/README.md) at most 100 ms. Vulkan: open | **[M]** order-race.c |
| No new frame comes | the last picture stays. The compositor owns it, Wine need not do anything. The exception is a window whose **size** changed: the picture is scaled to the new size until the next frame **[S]** | |
| The producer ends normally | DESTROY for each swapchain, the host frees it | **[M]** cycles.c, 22 ends |
| The producer is killed | the presenter waits for the processes themselves, and frees after a message that it posts to itself, so frames already sent are still shown | **[M]** `kill` and others in cycles.c |
| The producer gives up a request after 100 ms | CANCEL with the number of the request. The host frees what nobody took | **[M]** `late` |
| DESTROY can't be posted while window and process live | the swapchain stays until the window or the process goes. **Open defect**, rare **[S]** | |
| The host or its presenter ends | the producer sees it in its wait or in the next post, drops the swapchain and asks for a new one with the next frame. The frame in between is drawn into its own buffer and isn't shown | **[M]** cycles.c |
| An image can't be made | the whole swapchain fails, all parts are freed, the producer tries again with the next frame | **[M]** `export`, six failures in a row |
| The window moves to another top-level window, or its size changes | the host drops the swapchain, the producer sees it when it asks for an image and gets a new one. The drawn frame is carried over | **[M]** resize.c |
| The `wl_surface` below gets another role | detach all, new surface, attach again. Until the next commit nothing is seen | **[M]** `life` of [hit-paths.c](../wine-repro/winewayland-window-shape-input/README.md), only for the mouse |

**Not checked yet:** the host gives an image back when its swap has returned. The graphics card may still be reading then. With Mesa the kernel makes the producer's drawing wait for it (implicit synchronization). Whether the driver of
NVIDIA does the same for these images is not known, and no test looks for it. A torn or too new picture in a browser window would be the sign. **[?]**, to be looked at in step 7 with krokosik's computer.

## How they meet

| | above GDI of the window | above another GPU area | in a window of another process |
| --- | --- | --- | --- |
| **Local OpenGL** | always, not cut | by the last update | through the swapchain above |
| **Remote OpenGL** | always, not cut | the same | this is it |
| **Vulkan, Direct3D** | always, not cut | the same | **not shown**: the surface would have to be in the other connection, and win32u has the way through the swapchain only for OpenGL **[S]** |
| **GDI** | it is the bottom | never above it | `NtGdiBitBlt` into a foreign window has no way to the `wl_surface`: Home page with `normal` **[M]** [Inventor](../wine-repro/winewayland-inventor/README.md) |
| **Layered window** | its own `wl_surface`, above by the order of creation | above, as long as nobody puts a client surface over it: those go directly above the parent | the owner has to be in the same process, or it becomes a toplevel **[S]** |

## What Windows does, and where that was measured

| Behaviour | Measured |
| --- | --- |
| A frame that was drawn before the window grew is kept and shown. The new part is black, the frame stays at the left and at the bottom | [Windows 10 and 11](../wine-repro/windows-measure-gl-2026-12-26/README.md), without a graphics driver. Ours is at the top |
| A window keeps its frame when the context goes to another window, in the own and in another process | [the same](../wine-repro/windows-measure-foreign-2026-12-26/README.md) |
| Two GPU windows overlap and the lower one is raised **without drawing**: the old picture stays until the raised one draws again. After that it is on top | [K1](../wine-repro/wayland-k1/README.md), Windows 10 and 11, generic OpenGL |
| A GPU window is hidden: its pixels stay where a sibling should draw, until that one draws. Shown again: nothing comes back by itself | [K1-N2](../wine-repro/wayland-k1/README.md#k1-n2-observations) |
| An owned popup stays visible while its owner is hidden. With a minimized owner it is hidden | [owners.c](../wine-repro/windows-measure-2026-12-26/README.md) |
| The mouse goes through a region, alpha 0 and the color key | [shape-input.c](../wine-repro/windows-measure-shape-2026-12-27/README.md) |
| A dialog and a click on its owner; windows between a shape and its owner | **[M]** the dialog stays above. The window between gets the mouse, unless it is disabled or belongs to another thread behind HTTRANSPARENT: [results](../wine-repro/windows-measure-order-2026-12-27/README.md) |
| All of these with the driver of a graphics card | **not measured**, except where the K1 page says so. The desktop composition may differ |
| Overlapping OpenGL windows, a GDI panel, a popup and another process, after all have drawn | **[M]** the order of the windows, cut where a panel lies: [results](../wine-repro/windows-measure-order-2026-12-27/README.md) |

The two K1 rows matter: Windows with the generic OpenGL shows **left-over pixels** where Wayland shows the right order at once. Not every difference to that is a defect. The rule that is proposed: after both windows have drawn again, the
result must be that of Windows; before that, the order of the windows counts and nothing black or scrambled may appear.

## What the one solution has to decide **[?]**

**State on 2026-12-27:** points 1, 4 and 5 are written as a candidate, [winewayland-client-surface-order](../../patches/candidates/winewayland-client-surface-order/README.md), and measured in the container. The rule of the locks that it uses:
win32u's lock of the client surfaces first, then the driver's lock of the windows, and nothing is asked of win32u under the second. The list of client surfaces has no lock of its own any more. Points 2 (cut) and 3 are open.

For the review before it is written:

1. **One owner of the order.** One function gets the windows of a top-level window from win32u in their order, foreign children too, and puts all subsurfaces in that order: client surfaces and owned popups together. Nobody else calls `place_above()`.
2. **One answer for each GPU window**, from one visible region: hidden, whole, or cut to these rectangles. Order, visibility and clip are then of the same moment, and one commit of the parent brings them all.
3. **A surface with no picture yet is not put in front**, and an old picture goes only when the new one is there. A09 is about this; which of its cases the B03 rule already covers has to be measured with 0, 300, 499 and 501 ms.
4. **Locks.** The flush of a window holds the lock of its `window_surface`, then takes that of the driver data. Asking win32u for windows needs the user lock. So the order has to be asked for before, never under those two.
5. **Changes made by another process** reach the host as a message to the presenter. The host asks for the state then, it doesn't trust the one in the message.
6. **What it can't do is said**, in the log and in the test: a clip of more parts than a surface can have, two processes that draw into one window.
