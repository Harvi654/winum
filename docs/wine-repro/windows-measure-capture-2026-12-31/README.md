# Windows: a window of another process holds the mouse and is hidden, disabled or gone

Takes about a minute, needs no network. Run `run-measure.bat` in the offline VM, **leave the mouse alone meanwhile** (the program moves it and presses its button over its own window), and send `result-capture.txt`.

[capture-lost.c](../winewayland-cursor-lost/capture-lost.c): a child window of another process takes the mouse with SetCapture() when it is pressed and shows no cursor. Then one of twelve things happens, and the program tells who holds the mouse, which cursor there is, and how many mouse messages the parent got. This is how Home, a browser in Inventor's window, can be hidden while a button is still pressed. **[?]** That Inventor does this is not measured.

## Results

Windows: not run. The package is `windows-measure-capture` of run 52983655956.

Wine 11.23 (vanilla and step19 the same, winewayland in Weston, x86_64, 2026-12-31): the child keeps the mouse when it is hidden, by itself or by its parent, and also when the parent is disabled, hidden or opens a dialog. The cursor stays none until the button is released. When the child is destroyed, disabled or its process ends, the mouse is free.
