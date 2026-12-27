# One answer about the composition of the desktop

Status: candidate, trial. Not in patches/series. In step3-frame and step3-fit.

In plain words: there are two ways to ask whether the desktop puts the windows together. Wine said yes to one and no to the other.

IsCompositionActive() in uxtheme is a stub, FALSE. DwmIsCompositionEnabled() gives TRUE for Windows 8.1 and later. The patch lets the first ask the second.

- Measured in the container: both say yes.
- [Windows 10 and 11](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md): TRUE, and the last error stays as it was.
- **AutoCAD, 2026-12-27, KDE: no difference to be seen between step3-bar and step3-frame.** The hypothesis was that the edges depend on it. They still can't be dragged. The patch stays, as the answer was wrong.
- **Risk:** a program that hears yes may draw into a frame of glass, which Wine doesn't have. Nothing of that was reported in AutoCAD. Inventor and Vault are open.
- Open: a test in uxtheme/tests/system.c.
