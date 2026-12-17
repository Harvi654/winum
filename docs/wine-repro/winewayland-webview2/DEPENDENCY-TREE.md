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
    N -. "default Vulkan or forced GL" .-> K["K AutoCAD frame path"]
    K -. "check delivery" .-> C
    K -. "reopen if observed" .-> I["I DirectComposition"]
    I --> E
    P["Cursor disappears over Start Page"] --> O["O Foreign cursor lookup"]
    E --> L["L Input, resize and DPI"]
    H --> L
    L --> M["M Inventor Home"]
    L --> N["N AutoCAD Start"]
```

| ID | Boundary | Evidence and remaining discriminator |
| --- | --- | --- |
| A | HWND hierarchy | Both embedded children have foreign parents. The Inventor root was unresolved. Record ancestors and client bounds before comparing output. |
| B | Local GDI control | Green panel paints once and remains visible on both Wine drivers. |
| C | Cross-process child surface | [GDI and Vulkan controls](TEST-PLAN.md) diverge from Windows on native Wayland with and without local z-order v3. They require different delivery paths. |
| D | Ownership | The foreign Vulkan helper had 22 updates and zero reconfigures. Its parent lives on another Wayland connection. Wine 11.23 can instead present forced GL in the owner. |
| E | Clip, damage and presentation | The oversized local red GL client crossed the frame on KDE. Compare ancestor bounds to compositor pixels. An AutoCAD connection is still a hypothesis. |
| F | Lifetime | Local churn passed v3. In the remote trial seven hidden swaps were dropped and a later swap succeeded on each architecture. A separate 7342 ms acquire ended on destruction. |
| G | Stacking | [V3](https://github.com/Harvi654/winum/blob/topic/winewayland-client-subsurface-zorder/docs/patches/winewayland-client-subsurface-zorder.md) matches Windows A/B/B locally. Its lookup missed the remote Home HWND in all 34 lists. [Owner tracking](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) restored tab switching. |
| H | Owned popups | Misplaced command-line and menu windows are separate from client ordering. Check geometry independently. |
| I | DirectComposition | No dcomp.dll or fixme:dcomp in the measured AutoCAD v3 session. Reopen for a configuration with evidence of a dependency. |
| J | Frame production | AutoCAD rendered content under forced GL. Use a standalone host only for a remaining production or input ambiguity. |
| K | AutoCAD presenter | [Trace](RESEARCH.md#application-presentation-trace-2026-12-10) found 663 Vulkan client updates for 301bc. Forcing ANGLE GL and EmulateModeset selects a different path. |
| L | Input, resize and DPI | Open and Search received input. Hover highlighting, What's New cursor shape and mixed-scale behavior remain separate checks. |
| M | Inventor Home | The historical software bridge showed Home but was slow. Current evidence leads to Q. |
| N | AutoCAD Start | Visible with forced GL. Owner ordering improves transitions. Hold for the strip and pauses. The [comparison](https://github.com/Harvi654/winum/commit/8553e495c071b011921a7cfc6743b27cffd6b35b) disables both remote GL and its order refresh. |
| O | Foreign cursor | [V4](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) fixes the measured live static cursor lookup. Failed Wayland icon queries fell from 38 to zero on Start. Some warnings remain. |
| Q | Inventor GDI destination | PID 8b4 made 153 window blits and 153 DC updates without a backing surface for 4018e. PID 198 owns it, Inventor 35c owns parent 50158. Follow the [deferred DC probe](TEST-PLAN.md#b2-deferred-gdi-diagnostics) separately. |

The December 10 trace for AutoCAD on v3 (48250110677) had no dcomp.dll
load or fixme:dcomp. It showed native D3D11/DXGI (DXVK), builtin DXGI and
OpenGL, and a builtin Vulkan loader loaded from the EdgeWebView directory.
During about five seconds over the page it logged 80 foreign icon-handle
warnings and 38 cursor buffer lookup failures. The counts summarize the
run and do not pair individual events. [AutoCAD measurement](https://github.com/Harvi654/winum/blob/4f4624d6bcadeb086d02725e86e22c92ea793f6c/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)
