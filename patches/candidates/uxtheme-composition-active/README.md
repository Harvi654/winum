# One answer about the composition of the desktop

Status: candidate, trial, reviewed on 2026-12-28 (R91). Not in patches/series. In step3-frame and step3-fit.

In step6 and builds before it, as a part of the whole. That was right in AutoCAD and Inventor on KDE with step5 (2026-12-28). That says that nothing got worse, not that this patch was tested by itself.

In plain words: there are two ways to ask whether the desktop puts the windows together. Wine said yes to one and no to the other.

IsCompositionActive() in uxtheme is a stub, FALSE. DwmIsCompositionEnabled() gives TRUE for Windows 8.1 and later. The patch lets the first ask the second.

- Measured in the container: both say yes.
- [Windows 10 and 11](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md): TRUE, and the last error stays as it was.
- **AutoCAD, 2026-12-27, KDE: no difference to be seen between step3-bar and step3-frame.** The hypothesis was that the edges depend on it. They still can't be dragged. The patch stays, as the answer was wrong.
- **Risk:** a program that hears yes may draw into a frame of glass, which Wine doesn't have. Nothing of that was reported in AutoCAD. Inventor and Vault are open.
- Open: a test in uxtheme/tests/system.c.
- **Why it is a candidate at all** (R91): Windows 10 and 11 say TRUE, [measured](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md). It gets no credit for the edges of AutoCAD, that was the padding. It needs a decision of its own before patches/series.
