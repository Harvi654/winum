# Foreign child GL visibility and sibling order

The measurement extends visible-child.c from the win32u-remote-gl diagnostic.
Windows reference binaries: workflow 48734295768, commit 11d28ae. In a new
folder on the offline Windows 10 desktop run run-measure.bat. Leave the test
uncovered for both architectures and return result-visible-child-x86_64.txt,
result-visible-child-i686.txt and exitcodes.txt. Colors are observations.
The initial extended bundle (48696991498) skipped SwapBuffers when glGetError was nonzero. The corrected probe always attempts the swap and reports GL errors separately. A prior Windows run with all swaps successful remains usable. The original reference measured green then blue across a resize on both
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

## Physical Wayland validation

Candidate package job in run 48698137703, commit e01445d. Fetch after that
job uploads remote-child-order-wine. Full release baseline package is in
run 48474661274 at 144ea4e. Pair measurements on the same display and scale.
Use Bash on the KDE desktop:

```bash
export ORDER_WORK="$(mktemp -d /mnt/nvme/remote-child-order.XXXXXX)"
git clone -q --depth 1 -b topic/winewayland-remote-child-zorder https://github.com/Harvi654/winum.git "$ORDER_WORK/src"
export ORDER_TEST="$ORDER_WORK/src/docs/wine-repro/winewayland-remote-child-zorder/trial.sh"
bash "$ORDER_TEST" prepare
bash "$ORDER_TEST" gl
bash "$ORDER_TEST" vk
bash "$ORDER_TEST" acad
```

GL and Vulkan use separate disposable prefixes on NVMe and start EXEs
through C:\\. Compare GL sample lines and the actual desktop with Windows.
For each manual stack placement (plain, raise, nested, foreign), press
Space, wait, Space, then Esc. Note which color is visible at each step and
whether A returns before moving the mouse. In the layered test drag for
three seconds, release and press Esc. Compare the moving content, strip
and popup with the same EXE on the release collection. For Vulkan foreign
compare against native Wayland on that collection; Windows/XWayland remain
the independent reference.

Close other acad-wl sessions before the AutoCAD run. It uses
/mnt/nvme/acad-wl with ANGLE GL, WebView2-specific EmulateModeset and the
trial Wine. Open a drawing, leave the mouse still and observe the drawing
area, then select Start while keeping that drawing open. Report visible and
interactive Home, visible drawing and any freeze separately. The runner
restores the original registry value on normal exit or a handled signal.
If the wrapper itself is killed, use the generated restore-registry.sh in
its acad.* log directory after AutoCAD exits. Return phase lines, filtered
counts and physical observations.
