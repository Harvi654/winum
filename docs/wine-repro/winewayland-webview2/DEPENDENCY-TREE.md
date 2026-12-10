# Dependency tree

Edges from the symptom identify alternatives. Subsequent edges identify
checks that can discriminate those alternatives.

```mermaid
flowchart TD
    S["Embedded WebView2 content is blank under native Wayland"] --> J["J Software frame production"]
    S --> A["A HWND hierarchy"]
    S --> C["C Cross-process child surface (GDI and GPU)"]
    S --> G["G Client subsurface stacking"]
    A --> B["B Local GDI control"]
    A --> H["H Owned popup geometry"]
    B --> C
    C --> D["D Surface ownership"]
    D --> E["E Clip, damage and presentation"]
    D --> F["F Surface lifetime"]
    F --> G
    G --> E
    C --> Q["Q Inventor GDI window DC without backing"]
    Q --> M
    J --> C
    N -. "identify actual presenter" .-> K["K AutoCAD frame path"]
    K -. "test applicability" .-> C
    K -. "reopen if observed" .-> I["I DirectComposition"]
    I --> E
    P["Cursor disappears over Start Page"] --> O["O Foreign cursor lookup"]
    E --> L["L Input, resize and DPI"]
    H --> L
    L --> M["M Inventor Home"]
    L --> N["N AutoCAD Start"]
```

| ID | Contract and Wine implementation | Status and evidence | Gate and downstream relation, including z-order | Smallest check and discriminator | Complexity / risk / patch |
| --- | --- | --- | --- | --- | --- |
| A | HWND parent, owner, PID and visibility. User32, win32u and wineserver window tree. | Direct foreign parents identified for both measured WebView2 HWNDs. Inventor root unknown. | B/C and H depend on correct relationships. V3 reads HWND snapshots. | Compare parent/owner/PID and visible rect. Missing or unexpected HWND means inspect creation first. | Low to diagnose / high if common logic changes / only if an isolated mismatch. |
| B | Paint cycle and same-process clipping. DCE binds local window surface. | CONFIRMED on the baseline driver pair and Windows. | Control for C. V3 could matter only where other client surfaces overlap. | Green pixel count and WM_PAINT on both builds. | Low / high if common behavior changes / no current rationale. |
| C | Cross-process child surface. GDI uses a DCE backing target. Vulkan WSI uses a client surface and subsurface. | CONFIRMED visual deviation in both forms. Same failure on baseline and v3. | Both reach D through distinct paths. V3 alone cannot restore either control. | Compare successful Windows and XWayland controls with native Wayland protocol attachment and visible pixels. | High / high / independent of v3. |
| D | DC destination and GPU parent identity. Process-local Wine surfaces and Wayland connection ownership. | CONFIRMED protocol constraint and source lookup restrictions. CONFIRMED missing GPU attachment for the synthetic foreign child. | C gates D. E/F consume the resulting surfaces. | Trace confirms B never reconfigures as a subsurface. Next measure one owner-side buffer import and release. Defer the DCE/buffer trace. | High / high / design depends on first divergent boundary. |
| E | Update region, sibling/child clipping and DC overrides. Server region, Wine dirty rects and Wayland attach/damage. | UNKNOWN for current anomaly. | D/F/G can each lead here. Candidate affects occlusion. | Sample clipped overlap and two alternating colors, compare owner buffer to capture. | Medium / high / only for an isolated mismatch. |
| F | Resize/reparent/destroy. Win32u refs and driver role/parent recreation. | CONFIRMED in candidate Vulkan churn scope. GDI interaction UNKNOWN. | D/E/G. Respect candidate identity and lock ordering. | Run existing churn control, then recreate parent after first visible GDI frame if warranted. Compare new generation and stale pixels/errors. | High / high / reuse candidate, separate fault only. |
| G | HWND stacking and visibility. V3 sorts Wayland client subsurfaces and checks generation. | CONFIRMED protocol results and v2 physical Vulkan result. V3 physical Vulkan UNKNOWN. V3 GDI control still has zero blue pixels. | F/G/E. | Existing stack test plus overlap removal if destination pixels exist. A/B/B reference for Vulkan. | Medium / high / covered by active candidate. |
| H | Owner relation and popup placement. Wayland owned subsurface bounds. | CONFIRMED v2 placement symptom in CAD. Relation to blank pages UNKNOWN. | A/F influence H, H affects L. Relative order and geometry need separate checks. | Move/open a popup, compare offset and visible overlap. | Medium / medium / separate if reproducible after v3. |
| I | Visual trees and surface commits in dcomp. | NOT REQUIRED for the measured AutoCAD Start Page session. Inventor and other configurations remain UNKNOWN. | Reopen if a target run shows DComp calls or an isolated visual-host dependency. | If reopened, measure the first failing documented DComp call and visible refresh. | High / high / no current evidence for a patch. |
| J | Windowed WebView2, controller and navigation. Runtime plus window/DC path. | UNKNOWN for current runtimes. | If frames exist, follow A/C/E. If no frames, compare production across drivers. | Local HTML messages plus two visible color changes under software configuration. | Low to diagnose / high for a runtime-facing fix / conditional. |
| K | AutoCAD presenter API and HWND ownership. D3D11/DXGI, Vulkan WSI or another backend. | AutoCAD renderer created a Vulkan client surface for foreign HWND 301bc and updated it 663 times. | A and C establish whether the app reaches the same boundary. DLL loading alone cannot establish the presenter. | Prove visible B in the Vulkan control, then test Start Page on the same build. | Low to diagnose / backend change conditional. |
| L | Focus/input, bounds and DPI. User32 and host/controller callbacks. | UNKNOWN after visible render. | E/H first, then M/N. | Click, type, resize, move between scales. Compare focus and logical/physical bounds. | Medium / high / one independently reproduced mismatch at a time. |
| M | Inventor Home, hosted UI events and the foreign window DC in Q. | HISTORICALLY CONFIRMED initial bridge response. The current trace identifies a GDI path. | Q and L. | Matched Home/Open/New, view switch, shutdown after synthetic tests. | Integration only / high / shared Wine fix conditional. |
| N | AutoCAD Start, hosted UI events. Wine path to identify. | CONFIRMED maintainer v2 white page observation. Cause UNKNOWN. | J/K and L. V2 Open dialog is an independent success. | Matched Start/Open/New and drawing transitions with graphics mode held fixed. | Integration only / high / shared Wine fix conditional. |
| O | Cursor ownership and lifetime. GetIconInfo, win32u handle lookup and Wayland cursor buffer creation. | CONFIRMED AutoCAD trace signature matching the Neutron mechanism. CONFIRMED API deviation on both architectures. Windows resolves the live foreign cursor, Wine returns 1402. | Independent of pixels in C/K. Separate driver fallback from common API behavior. | Use the measured Windows success, hotspot and masks as L1 expectations. | Medium to high / high for common lifetime semantics / independent patch. |
| Q | Inventor GDI blits to a foreign window DC. | WebView2 PID 8b4 issued 153 window blits and 153 DC updates without a backing surface for HWND 4018e. PID 198 owns the HWND and Inventor PID 35c owns its parent 50158. | Separate future GDI candidate. Start after native Wayland shows B in the Vulkan foreign control. | Compare the blue child-paint pixels and the DC destination, then check Home. | High for clipping and raster operations. |

The December 10 trace for AutoCAD on v3 (48250110677) had no dcomp.dll
load or fixme:dcomp. It showed native D3D11/DXGI (DXVK), builtin DXGI and
OpenGL, and a builtin Vulkan loader loaded from the EdgeWebView directory.
During about five seconds over the page it logged 80 foreign icon-handle
warnings and 38 cursor buffer lookup failures. The counts summarize the
run and do not pair individual events. [AutoCAD measurement](https://github.com/Harvi654/winum/blob/4f4624d6bcadeb086d02725e86e22c92ea793f6c/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

The paired Vulkan control confirmed the Windows deviation. Foreign B was
visible on Windows and XWayland, and absent on baseline and v3 native
Wayland despite 44 and 52 reported presents. This joins the GDI result
under C. The shared ownership constraint is established. The application trace also identifies a foreign Vulkan client surface in AutoCAD.
Whether a delivered frame makes Start Page visible remains open.
[CAD record](https://github.com/Harvi654/winum/blob/dc5081cdfa3ff689ad925f2f6cb3a1c980e1d9f3/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

Critical path: baseline `nested` produced 36 updates and 38 reconfigures.
In `foreign`, A produced 8/9 and B produced 22/0. B has no parent
surface on its Wayland connection, so its frames go to a roleless
surface. Prioritize a parent-owned subsurface with buffer handoff.
Gate the AutoCAD run on visible B in the synthetic test. Q tracks the separate Inventor path. O remains independent.
[CAD attachment trace](https://github.com/Harvi654/winum/blob/e87f622/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)
