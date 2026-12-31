# Windows: a window of another process holds the mouse and is hidden, disabled or gone

Takes about a minute, needs no network. Run `run-measure.bat` in the offline VM, **leave the mouse alone meanwhile** (the program moves it and presses its button over its own window), and send `result-capture.txt`.

[capture-lost.c](../winewayland-cursor-lost/capture-lost.c): a child window of another process takes the mouse with SetCapture() when it is pressed and shows no cursor. Then one of twelve things happens, and the program tells who holds the mouse, which cursor there is, and how many mouse messages the parent got. This is how Home, a browser in Inventor's window, can be hidden while a button is still pressed. **[?]** That Inventor does this is not measured.

## Results

Run 52983655956, offline VMs, 2026-12-31. [Windows 10](result-windows10.txt) (10.0.19045.6466) and [Windows 11](result-windows11.txt) (10.0.26300.10251) came to their end. On Windows 11 the 64-bit and the 32-bit run have the same lines. On Windows 10 three of the 24 cases were late: the child hadn't answered the button after 60 ms, or never got it (case 9 of the 32-bit run, **not valid**). The cases where the button arrived agree with Windows 11.

Wine 11.23: vanilla and step19 the same, winewayland in Weston, x86_64.

| Case | Windows | Wine |
| --- | --- | --- |
| 1, 2, 7, 8, 10, 11: the child is hidden, gets a hidden parent, is covered, or a dialog opens | **the child keeps the mouse** until the button is released, the cursor stays none | the same |
| 3: the child is destroyed | the mouse is free, a move and WM_SETCURSOR come by themselves | the same |
| 4, 5: its process ends, it is disabled | the mouse is free, **a move and WM_SETCURSOR come by themselves**, so there is an arrow at once | the mouse is free, the arrow comes with the next real move |
| 6: the parent is disabled | the child keeps the mouse; after the button is released, the parent gets WM_SETCURSOR and there is an arrow | the parent gets no WM_SETCURSOR, the cursor stays none |
| 9: the top-level parent is hidden and shown again | **the mouse is free** | **the child keeps it** |

So a hidden child that keeps the mouse is right. In case 9 the program also lost the foreground, so it isn't known yet if it is the hiding or the foreground that frees the mouse **[?]**.
