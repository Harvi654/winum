# Dependency tree

Edges from the symptom identify alternatives. Subsequent edges identify
checks that can discriminate those alternatives.

```mermaid
flowchart TD
    S["Embedded WebView2 content is blank under native Wayland"] --> J["J Software frame production"]
    S --> K["K GPU frame production"]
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
    K --> I["I Composition and shared resources"]
    I --> E
    E --> L["L Input, resize and DPI"]
    H --> L
    L --> M["M Inventor Home"]
    L --> N["N AutoCAD Start"]
```

| ID | Contract and Wine implementation | Status and evidence | Gate and downstream relation, including z-order | Smallest check and discriminator | Complexity / risk / patch |
| --- | --- | --- | --- | --- | --- |
| A | HWND parent, owner, PID and visibility. User32, win32u and wineserver window tree. | UNKNOWN for current WebView2 host. | B/C and H depend on correct relationships. V3 reads HWND snapshots. | Compare parent/owner/PID and visible rect. Missing or unexpected HWND means inspect creation first. | Low to diagnose / high if common logic changes / only if an isolated mismatch. |
| B | Paint cycle and same-process clipping. DCE binds local window surface. | CONFIRMED on the baseline driver pair and Windows. | Control for C. V3 could matter only where other client surfaces overlap. | Green pixel count and WM_PAINT on both builds. | Low / high if common behavior changes / no current rationale. |
| C | Foreign child paints through parent top-level backing. DCE skips foreign top-level local lookup. | CONFIRMED on native Wayland baseline with identical paint counts. V3 pending. | A/B first, D/E next. Compare v3 to rule in or out a presentation interaction. | Same paint logs, green visible, missing blue after input on Wayland only. | High / high / justified if repeatable and isolated. |
| D | DC destination identity and lifetime. Process-local Wine surface and owner Wayland connection. | CONFIRMED lookup limitation in source. | C gates design, E/F consume a stable surface. Keep owner and client identities distinct. | Inspect bounded DCE binding and owner buffer during one blue paint. | High / high / possible with C. |
| E | Update region, sibling/child clipping and DC overrides. Server region, Wine dirty rects and Wayland attach/damage. | UNKNOWN for current anomaly. | D/F/G can each lead here. Candidate affects occlusion. | Sample clipped overlap and two alternating colors, compare owner buffer to capture. | Medium / high / only for an isolated mismatch. |
| F | Resize/reparent/destroy. Win32u refs and driver role/parent recreation. | CONFIRMED in candidate Vulkan churn scope. GDI interaction UNKNOWN. | D/E/G. Respect candidate identity and lock ordering. | Run existing churn control, then recreate parent after first visible GDI frame if warranted. Compare new generation and stale pixels/errors. | High / high / reuse candidate, separate fault only. |
| G | HWND stacking and visibility. V3 sorts Wayland client subsurfaces and checks generation. | CONFIRMED protocol results and v2 physical Vulkan result. V3 physical and GDI UNKNOWN. | F/G/E. | Existing stack test plus overlap removal if destination pixels exist. A/B/B reference for Vulkan. | Medium / high / covered by active candidate. |
| H | Owner relation and popup placement. Wayland owned subsurface bounds. | CONFIRMED v2 placement symptom in CAD. Relation to blank pages UNKNOWN. | A/F influence H, H affects L. Relative order and geometry need separate checks. | Move/open a popup, compare offset and visible overlap. | Medium / medium / separate if reproducible after v3. |
| I | Visual trees, surface commits and shared graphics handles. dcomp, DXGI, D3D11. | HYPOTHESIS for CAD. | K or visual host failure gates I. E consumes resulting frames. | Create target/visual/surface or open shared handle, record first failing HRESULT and visible refresh. | High / high / no current evidence for a patch. |
| J | Windowed WebView2, controller and navigation. Runtime plus window/DC path. | UNKNOWN for current runtimes. | If frames exist, follow A/C/E. If no frames, compare production across drivers. | Local HTML messages plus two visible color changes under software configuration. | Low to diagnose / high for a runtime-facing fix / conditional. |
| K | Render device and presentation. D3D11/DXGI and host backend. | UNKNOWN. | Software versus GPU divergence gates I. Candidate Vulkan success provides only driver control evidence. | Paired mode run with fixed runtime and supported options. | High / high / conditional. |
| L | Focus/input, bounds and DPI. User32 and host/controller callbacks. | UNKNOWN after visible render. | E/H first, then M/N. | Click, type, resize, move between scales. Compare focus and logical/physical bounds. | Medium / high / one independently reproduced mismatch at a time. |
| M | Inventor Home, hosted UI events. Wine path to identify. | HISTORICALLY CONFIRMED initial bridge response. | J/K and L. | Matched Home/Open/New, view switch, shutdown after synthetic tests. | Integration only / high / shared Wine fix conditional. |
| N | AutoCAD Start, hosted UI events. Wine path to identify. | CONFIRMED maintainer v2 white page observation. Cause UNKNOWN. | J/K and L. V2 Open dialog is an independent success. | Matched Start/Open/New and drawing transitions with graphics mode held fixed. | Integration only / high / shared Wine fix conditional. |

Critical path: complete the C comparison with v3 after the measured baseline and
Windows controls, then use D to locate the absent destination or E/G to
locate lost presentation. Once that path is characterized, J establishes
whether the WebView2 symptom crosses it. GPU sharing, popup geometry and
fractional DPI become patch candidates only after separate evidence.
