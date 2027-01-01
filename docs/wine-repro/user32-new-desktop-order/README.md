# Who is between two new windows of a new desktop

user32 win, line 1791, makes two windows on a new desktop and expects one right below the other. In the [second paired run](../../compatibility/review-step26.md#l2-the-tests-of-wine) another window was between them, in both architectures, with the consolidated series only.

- `new-desktop-order.c` makes the same windows and says whose window is between. It also counts the windows that come in the next 0.4 s.
- `clip-after-mode.c` shows the clip rectangle of the cursor after a change to 640x480, for dxgi, line 7671.
- `run.sh WINE OUT NAME` runs both in KWin's virtual backend, `.github/workflows/test-new-desktop-order.yml` with the released build and step28 in KWin 6.

The results are in the review.
