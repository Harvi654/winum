# Foreign child GL visibility and sibling order

The measurement extends visible-child.c from the win32u-remote-gl diagnostic.
Windows reference binaries: workflow 48696991498, commit 3fcbc15. In a new
folder on the offline Windows 10 desktop run run-measure.bat. Leave the test
uncovered for both architectures and return result-visible-child-x86_64.txt,
result-visible-child-i686.txt and exitcodes.txt. Colors are observations.
The original reference measured green then blue across a resize on both
architectures. The newly added phases require separate Windows measurements.

The owner's GL child swaps red once. A second process owns a sibling and
its GL context, and swaps green then blue after resize. It hides and shows
its own child with ShowWindow. The owner raises its red child with HWND_TOP
then lowers it with HWND_BOTTOM. Both renderers pump messages. Across those
four transitions neither application submits a frame. Each sample records
the center screen pixel, hit target, Win32 visibility, and cumulative child
swap successes/attempts. Finally the helper hides its child, attempts seven
swaps (more than three remote slots), shows it and submits one green frame.
Exit zero records a completed sequence. Check the RGB samples and swap counts
separately. An unavailable screen DC sample is inconclusive.

For Wine, copy each architecture's EXE into C:\order twice, as visible-child.exe
and order-helper.exe. Set EmulateModeset=y under the prefix's
HKCU\Software\Wine\AppDefaults\order-helper.exe\X11 Driver and launch
`C:\order\visible-child.exe --separate-helper`. This confines the framebuffer
override to the producer. The package job also runs both binaries on headless
Weston and records the local GL FBO errors and the count of hidden frame drops.
On KDE record the actual screen separately from the result of GetPixel.
