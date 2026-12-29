# Why is a window managed, and what does a program give to UpdateLayeredWindow()?

For R103 and R110 of the [review of step10](../../../docs/compatibility/review-step10.md). TEST ONLY, in the build step11-trace, never in a normal one.

- `managed-reason` (channel waylanddrv): one line for each change of a window's place, with its own handle: style, ex_style, flags, the active window, the owner, the popup that made it managed, the role before, and the reason. place-report.py reads it.
- `ulw-call`, `ulw-return` (channel win): is a size given and which, the size of the bitmap, is there a dirty rectangle, the window before and after, the result. layer-report.py reads it.

No titles, names or contents are written.
