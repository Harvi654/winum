# One answer about the composition of the desktop

Status: candidate, trial. Not in patches/series. In step3-frame.

In plain words: there are two ways to ask whether the desktop puts the windows together. Wine said yes to one and no to the other.

IsCompositionActive() in uxtheme is a stub, FALSE. DwmIsCompositionEnabled() gives TRUE for Windows 8.1 and later. The patch lets the first ask the second.

- Measured in the container: both say yes.
- **Hypothesis:** AutoCAD leaves room for the edges only with composition. [Why](../../../docs/wine-repro/winewayland-window-edges/README.md).
- **Risk:** a program that hears yes may draw into a frame of glass, which Wine doesn't have. Look for black places in captions, in both programs and in Vault. That is why step3-bar is built without it.
- Open: Windows ([package](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md)), and a test in uxtheme/tests/system.c.
