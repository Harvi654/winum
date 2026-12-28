# cases.py

Counts the cases for the tests that look at the screen (Codex's twelfth review, R89). The program says how many cases there are and numbers them. A test is only **PASSED** if each of them was measured and is right. A missing case, one that comes twice, one that couldn't be measured, no output at all or a program that ends too early makes it **INVALID**, exit code 3, which is neither right nor wrong. **FAILED** is 1.

Used by ancestor-clip, frame-switch, edge-drag, on-screen, drag-release, dialog-owner, owner-circle and present-race. child-order and hit-paths still count in their own way.
