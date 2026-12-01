# Hidden ancestor paint measurement

Inventor 2027's ISO 4162 dialog paints Table View rows over Select after
choosing a different size. The maintainer reproduced it at Wine
8bc4cedf with the PR #5 series. Its direct parent 7c722302 draws correctly.
The regression persists on Wine 11.23 with the original 80 patches, on
the same prefix that draws correctly with winum-11.22-3.

The bisected server change replaces a visibility test that walked the
ancestor chain with a local WS_VISIBLE test at several call sites.
`get_window_update_flags()` is a candidate for explicit updates rooted at
a visible-style control below a hidden tab. The public server helper
`is_window_visible()` also now returns false when its walk reaches the
null parent, even for an all-visible chain. This measurement focuses on
the paint symptom. The reported longer splash waits on 930d6bc5 and
7c722302 occurred on the good side of the paint bisect. Their cause has
not been measured.

The program draws a green Select pane and a red Table leaf. After
validating visible red and hidden green controls, it measures direct
invalidation, UpdateWindow and an explicit WM_PAINT on the Table leaf
while its ancestor stays hidden. It prints local and effective styles,
update regions, DC clip bounds, paint and erase counts, and screen
pixels, with regular and parent DC classes and one or two parent levels.
The explicit message is a control for application-directed painting.
Exit 2 marks setup or pixel controls as inconclusive. An exit 0 does
not enforce an expected result on the measured operations.

Use the supplied CI executables or build locally:

```sh
x86_64-w64-mingw32-gcc -Wall -Wextra -Werror measure.c -o measure-x86_64.exe -lgdi32
i686-w64-mingw32-gcc -Wall -Wextra -Werror measure.c -o measure-i686.exe -lgdi32
```

On an interactive Windows 10 desktop, run both executables and retain
only their text outputs. Wine CI compares the confirmed adjacent
runtimes in an isolated Xvfb session. Expected Windows values will be
taken from the offline VM measurement before adding a Wine test.
