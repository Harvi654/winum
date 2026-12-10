# Dependency tree

Edges from the symptom identify alternatives. Subsequent edges identify
checks that can discriminate those alternatives.

```mermaid
flowchart TD
    S["Embedded WebView2 content is blank under native Wayland"] --> J["J Software frame production"]
    S --> K["K Foreign HWND GPU presentation"]
    S --> A["A HWND hierarchy"]
    S --> C["C Foreign GDI transfer"]
    S --> G["G Client subsurface stacking"]
    A --> B["B Local GDI control"]
    A --> H["H Owned popup geometry"]
    B --> C
    C --> D["D Surface ownership"]
    D --> E["E Clip, damage and presentation"]
    D --> F["F Surface lifetime"]
    F --> G
    G --> E
    J --> C
    K --> D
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
| A | HWND parent, owner, PID and visibility. User32, win32u and wineserver window tree. | UNKNOWN for current WebView2 host. | B/C and H depend on correct relationships. V3 reads HWND snapshots. | Compare parent/owner/PID and visible rect. Missing or unexpected HWND means inspect creation first. | Low to diagnose / high if common logic changes / only if an isolated mismatch. |
| B | Paint cycle and same-process clipping. DCE binds local window surface. | CONFIRMED on the baseline driver pair and Windows. | Control for C. V3 could matter only where other client surfaces overlap. | Green pixel count and WM_PAINT on both builds. | Low / high if common behavior changes / no current rationale. |
| C | Foreign child paints through parent top-level backing. DCE skips foreign top-level local lookup. | CONFIRMED on native Wayland baseline and v3 with identical paint and pixel counts. | A/B first, D/E next. V3 leaves this GDI symptom unchanged. | Same paint logs, green visible, missing blue after input on Wayland only. | High / high / justified if repeatable and isolated. |
| D | DC destination and GPU parent identity. Process-local Wine surfaces and Wayland connection ownership. | CONFIRMED GDI lookup restriction. GPU manifestation is a HYPOTHESIS. | C/K may reach the same ownership boundary through distinct code paths. E/F consume the resulting surfaces. | Compare GPU child attachment by process ownership first. Revisit the DCE/buffer trace if needed. | High / high / possible with C. |
| E | Update region, sibling/child clipping and DC overrides. Server region, Wine dirty rects and Wayland attach/damage. | UNKNOWN for current anomaly. | D/F/G can each lead here. Candidate affects occlusion. | Sample clipped overlap and two alternating colors, compare owner buffer to capture. | Medium / high / only for an isolated mismatch. |
| F | Resize/reparent/destroy. Win32u refs and driver role/parent recreation. | CONFIRMED in candidate Vulkan churn scope. GDI interaction UNKNOWN. | D/E/G. Respect candidate identity and lock ordering. | Run existing churn control, then recreate parent after first visible GDI frame if warranted. Compare new generation and stale pixels/errors. | High / high / reuse candidate, separate fault only. |
| G | HWND stacking and visibility. V3 sorts Wayland client subsurfaces and checks generation. | CONFIRMED protocol results and v2 physical Vulkan result. V3 physical Vulkan UNKNOWN. V3 GDI control still has zero blue pixels. | F/G/E. | Existing stack test plus overlap removal if destination pixels exist. A/B/B reference for Vulkan. | Medium / high / covered by active candidate. |
| H | Owner relation and popup placement. Wayland owned subsurface bounds. | CONFIRMED v2 placement symptom in CAD. Relation to blank pages UNKNOWN. | A/F influence H, H affects L. Relative order and geometry need separate checks. | Move/open a popup, compare offset and visible overlap. | Medium / medium / separate if reproducible after v3. |
| I | Visual trees and surface commits in dcomp. | NOT REQUIRED for the measured AutoCAD Start Page session. Inventor and other configurations remain UNKNOWN. | Reopen if a target run shows DComp calls or an isolated visual-host dependency. | If reopened, measure the first failing documented DComp call and visible refresh. | High / high / no current evidence for a patch. |
| J | Windowed WebView2, controller and navigation. Runtime plus window/DC path. | UNKNOWN for current runtimes. | If frames exist, follow A/C/E. If no frames, compare production across drivers. | Local HTML messages plus two visible color changes under software configuration. | Low to diagnose / high for a runtime-facing fix / conditional. |
| K | HWND swapchain. Wine Vulkan WSI or DXGI through the selected backend. | HYPOTHESIS for AutoCAD. DLL loads leave the active presenter unknown. | A and D gate K. Compare the same-process control before considering G or backend-specific work. | Same- versus foreign-process Vulkan child, with visible color and WSI result at each step. | High / high / conditional. |
| L | Focus/input, bounds and DPI. User32 and host/controller callbacks. | UNKNOWN after visible render. | E/H first, then M/N. | Click, type, resize, move between scales. Compare focus and logical/physical bounds. | Medium / high / one independently reproduced mismatch at a time. |
| M | Inventor Home, hosted UI events. Wine path to identify. | HISTORICALLY CONFIRMED initial bridge response. | J/K and L. | Matched Home/Open/New, view switch, shutdown after synthetic tests. | Integration only / high / shared Wine fix conditional. |
| N | AutoCAD Start, hosted UI events. Wine path to identify. | CONFIRMED maintainer v2 white page observation. Cause UNKNOWN. | J/K and L. V2 Open dialog is an independent success. | Matched Start/Open/New and drawing transitions with graphics mode held fixed. | Integration only / high / shared Wine fix conditional. |
| O | Cursor ownership and lifetime. GetIconInfo, win32u handle lookup and Wayland cursor buffer creation. | CONFIRMED AutoCAD trace signature matching the Neutron mechanism. Windows foreign-handle API result awaits L1 measurement. | Independent of pixels in C/K. Separate driver fallback from common API behavior. | Process A creates a private cursor. B queries the live handle with GetIconInfo and compares with A and B's local control. | Medium to high / high for common lifetime semantics / independent patch. |

The December 10 trace for AutoCAD on v3 (48250110677) had no dcomp.dll
load or fixme:dcomp. It showed native D3D11/DXGI (DXVK), builtin DXGI and
OpenGL, and a builtin Vulkan loader loaded from the EdgeWebView directory.
During about five seconds over the page it logged 80 foreign icon-handle
warnings and 38 cursor buffer lookup failures. The counts summarize the
run and do not pair individual events. [AutoCAD measurement](https://github.com/Harvi654/winum/blob/4f4624d6bcadeb086d02725e86e22c92ea793f6c/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

Critical path: measure A/K with the [GPU child test](TEST-PLAN.md#b1-gpu-child-ownership-control),
then distinguish D (parent or attachment) from E/G (visible presentation)
if the GPU control fails. The GDI tracing patch stays deferred pending
that result. O proceeds independently. The [cursor test](TEST-PLAN.md#e-foreign-cursor-l1)
supplies Windows reference values.
