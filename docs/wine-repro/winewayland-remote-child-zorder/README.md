# Foreign child GL visibility and sibling order

**On hold.** In trial `e01445d`, AutoCAD switched between drawings and
Start with forced GL. The lower strip and stalls remain open. See
[paired controls](#paired-rgba8-results), [physical observations](#physical-rgba8-and-acquire-completion)
and [other presentation paths](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md).

The measurement extends visible-child.c from the win32u-remote-gl diagnostic.
Windows reference binaries: workflow 48734295768, commit 11d28ae. In a new
folder on the offline Windows 10 desktop run run-measure.bat. Leave the test
uncovered for both architectures and return result-visible-child-x86_64.txt,
result-visible-child-i686.txt and exitcodes.txt. Colors are observations.
The initial extended bundle (48696991498) skipped SwapBuffers when glGetError was nonzero. The corrected probe always attempts the swap and reports GL errors separately. A prior Windows run with all swaps successful remains usable. The original reference measured green then blue across a resize on both
architectures. The extended Windows measurements are recorded below.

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

Candidate package `remote-child-order-wine` from run 48698137703, commit e01445d. Full release baseline package is in
run 48474661274 at 144ea4e. Pair measurements on the same display and scale.
Use Bash on the KDE desktop:

```bash
export ORDER_WORK="$(mktemp -d /mnt/nvme/remote-child-order.XXXXXX)"
git clone -q --depth 1 -b topic/winewayland-remote-child-zorder https://github.com/Harvi654/winum.git "$ORDER_WORK/src"
export ORDER_TEST="$ORDER_WORK/src/docs/wine-repro/winewayland-remote-child-zorder/trial.sh"
bash "$ORDER_TEST" prepare
bash "$ORDER_TEST" gl-rgba8
bash "$ORDER_TEST" vk
bash "$ORDER_TEST" acad
```

Use `gl` in place of `gl-rgba8` to replay the original default-format
test. The Vulkan step uses the original bundle from 48439517925, before
the [message-pumping teardown change](https://github.com/Harvi654/winum/commit/9c5e863).
A helper timeout in that bundle and error 1400 on creation are distinct.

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

## Results from 2026-12-16

The two Windows 10 offline VM result files have identical phase output.
Both executables exited 0 with eight samples, ten successful child swaps,
one owner swap and zero GL errors. The test records the screen center.
A phase name describes an operation requested by the program.

| Phase | Child visible | Hit | Child swaps | Windows center RGB |
| --- | --- | --- | --- | --- |
| green | 1 | child | 1/1 | 255,0,0 |
| resize-blue | 1 | child | 2/2 | 0,0,255 |
| hide-quiet | 0 | sibling | 2/2 | 0,0,255 |
| show-quiet | 1 | child | 2/2 | 0,0,255 |
| cover-quiet | 1 | sibling | 2/2 | 0,0,255 |
| uncover-quiet | 1 | child | 2/2 | 0,0,255 |
| hidden-swaps | 0 | sibling | 9/9 | 0,0,255 |
| show-redraw | 1 | child | 10/10 | 0,255,0 |

The child was 300x187 then 380x227 on Windows. The owner's only swap
precedes the helper. In particular, changing the hit target without a new
swap did not expose a red center in these Windows samples. A red result on
hide or cover cannot be used as a Windows assertion. The earlier two-color
probe had no overlapping red sibling.

Physical KDE Plasma 6 on native Wayland, candidate e01445d, both architectures:
308x192 then 388x232. Visibility, hit target and child swap counts matched
every row. Both completed all eight samples with exit 0. Seven hidden drops
followed by a successful tenth swap show progress beyond the three-slot
pool. Each draw reported 0x506 (GL_INVALID_FRAMEBUFFER_OPERATION), three
incomplete FBOs were logged per architecture and all screen reads were
unavailable. The hidden path ran on this machine. A color comparison remains
open. The repeated console transcript is counted once.

Vulkan plain, raise, nested and layered returned 0. The filtered layered
output had no popup update count. One foreign child reported 21 presents
before shutdown. Code 99 is the probe's termination fallback after waiting
for the helper. The next helper failed CreateWindow with 1400
(ERROR_INVALID_WINDOW_HANDLE) and exited 1 despite the parent's exit 0.
The manual loop can destroy the parent on Esc while a helper is starting.
The log does not establish that timing. Keep the foreign control open.

## Follow-up with the existing package

From the same ORDER_WORK, use `bash "$ORDER_TEST" inspect` to read existing
GL and Vulkan logs locally. The FBO check site separates allocation or
resize of the producer's own framebuffer from the blit destination on the
imported image. The hidden slot counts are observations of the discard path.

For one short run use `bash "$ORDER_TEST" acad-trace` with acad-wl closed.
Open one drawing, observe the bottom bar, start a green crossing selection
and press Esc during the drag. Wait for recovery, switch to Start and back,
then close the drawing and exit. Keep the same graphics settings. Return
only the printed summary and observations. Window tracing adds overhead.

The summary counts acad.exe NtUserSetWindowPos entries, client updates,
restacks and the number of HWNDs in those lists. The peaks are per clock
second. The rectangles are the latest raw client bounds in painter order
and can include hidden windows. They describe potential overlap. Read
`paired` as owner PRESENT entries matched to a RELEASE entry on the same
thread, global swapchain and slot. The interval ends on entry to release.
Only completed acquire calls with both trace lines contribute a duration.
The busiest three tree walks by second and up to five seconds containing
a long interval are shown relative to the first tracked event.

## AutoCAD control with both overrides off

[Same trial and prefix](https://github.com/Harvi654/winum/commit/8553e495c071b011921a7cfc6743b27cffd6b35b), without ANGLE GL and without WebView2
EmulateModeset. Start stayed blank. Drawings opened and closed normally,
the bottom panel repainted and cancelling selection with Esc did not hang.
This disables both remote GL and remote order refresh. To isolate the
refresh cost, compare `144ea4e` with `e01445d` with forced GL enabled on
both, using the same logging and workload.

## KDE follow-up, 2026-12-17

The physical run on e01445d completed (launcher exit 0, 37 Wayland loads,
zero X11 loads, zero incomplete AutoCAD FBOs). The bottom panel was present
on the initial open, then stale after switching to Home and back. Recent
took about 35 s for the first drawing. Opening a single drawing again took
about 25 s even with a different file. Closing took about 9 s. Esc during
a green crossing selection blocked interaction for about 8 s. The traced
run took longer than the earlier light-logging run. Keep the two sets of
timings separate.

| Trace point | Total | Peak in a one-second bucket |
| --- | ---: | ---: |
| NtUserSetWindowPos | 7556 | 842 |
| Applied painter lists | 2675 | 261 |
| HWNDs across those lists | 71348 | 8091 |
| Wayland client updates | 13777 | 728 |
| Remote CREATE requests | 93 | 7 |
| Owner creations | 67 | 7 |
| Paired PRESENT and RELEASE entries | 436 | 38 |
| Hidden discards | 34 | 18 |

Of the completed acquires, seven took at least 100 ms and the longest took
7342 ms. The longest matched owner PRESENT to RELEASE entry took 2 ms.
The first summary printed only five slow seconds and bucketed them by
completion time. The trace has no explicit Esc marker. A matching duration
alone cannot identify which operation was on the UI thread's critical path.
The busiest one-second bucket had 842 position calls and 261 restacks.
Counts alone give no duration for building those lists.

In 812 placements the last recorded remote bounds were (4,216)-(1916,1222)
and a higher local client had (0,186)-(1920,1007). In another 32 the local
bottom was 1040. The difference between those two local edges is 33 pixels.
The raw 215-pixel remote overhang in the first case includes any portion
beyond the root. The trace cannot establish mapping, ancestor clipping or
the final visible region. A future clip must follow actual Win32 visibility
and ancestor bounds. Clamping to the higher sibling's bottom would break
valid partial overlaps.

The saved Vulkan logs show two helper launches, one creation, one missing
child at cleanup and one error 1400. Layered recorded zero drag frames and
zero popup summaries. The earlier paired compositor drag remains the
available positive control.

### Reuse existing logs

Run `bash "$ORDER_TEST" timing` to select the newest AutoCAD log with
completed acquires. To analyze one specific file, pass its path directly
to `python3 "$(dirname "$ORDER_TEST")/timing.py"`. Neither operation starts
Wine. The output contains counters, timings, status and trace function names. For each of the longest twelve
acquires of at least 100 ms, the reducer reports the following.

- `t` gives the start in milliseconds from the first parsed trace line.
- `wait_to_retry_ms` accumulates intervals between CPU fence wait entries
  and the following keyed mutex retries on the acquiring thread.
- `max_queue_ms` measures producer queue entry to owner PRESENT entry,
  matched by global swapchain and image slot, for overlapping frames.
  This includes time before dispatch. `releases` counts entries on that
  chain during the acquire.
- `owner_gap_ms` measures the overlap with gaps of at least 100 ms between
  trace lines on the matching presentation thread. Idle time and untraced
  work can both create gaps. The window and restack counts cover acad.exe
  across threads. An unmapped handle or missing frame pair is inconclusive.

### Producer format check

On both KDE architectures, the helper selected 10/10/10/0 with 32-bit
depth and no stencil. FBO status 0x8cd6 occurred once in create_framebuffer
and twice in resize_framebuffer. Both runs created two external chains,
logged thirteen imports and seven drops of slot zero. Wine 11.23
color_format_from_pfd handles RGB10 with two alpha bits and returns zero
for this ten-bit layout without alpha. The first failing check is in the
producer's own framebuffer setup. The owner-side import count cannot
establish valid contents.

Run `bash "$ORDER_TEST" gl-rgba8` in the same trial directory. It verifies
[measurement bundle 50106415672](https://github.com/Harvi654/winum/actions/runs/50106415672)
and uses a fresh prefix with the existing Wine build. Only the producer
selects 8/8/8/8, preferring the original depth and stencil sizes. Record
the format, per-phase GL errors, visible colors, hidden drops and incomplete
FBO count. The original default mode remains available for comparison.

### Saved trace timing results

The first timing pass measured 567 acquires with return traces, seven
at least 100 ms. All seven entered a CPU fence wait once and overlapped
three queued frames each. Of 519 queue entries, all had a mapped chain,
507 matched a presentation entry, and the maximum queue-to-entry interval
was 8828 ms. The 436 earlier pairs cover a different interval, from the
owner's presentation entry to release entry.

The longest acquire started 452334 ms from the first parsed trace line.
Of 7342 ms total, 7341 ms elapsed between wait entry and retry. The longest
overlapping queue-to-presentation interval was 8472 ms. The presenting
thread had a 7331 ms trace gap. Four position calls and four restacks
occurred during the acquire. Zero releases on that chain were seen inside
the interval. These observations locate backpressure before presentation
dispatch. They do not prove which action blocked the owning thread or
identify the Esc event.

The extended timing filter prints the return status and same-chain
destroy count. Wine 11.23 d3dkmt_swapchain_destroy sets free_mask to -1
and signals the fence. An acquire observing that state returns
STATUS_GRAPHICS_ALLOCATION_CONTENT_LOST (0xc01e0116). The edges field
identifies the neighboring trace functions for the longest overlapping
owner gap. A function adjacent to the gap need not be the blocking call.

### Paired RGBA8 results

[Weston run 50106719707](https://github.com/Harvi654/winum/actions/runs/50106719707)
verified both EXE checksums and selected 8/8/8/8 with depth 32, stencil 0
on both builds and architectures. The first draw returned zero GL errors
and all four runs had zero incomplete FBO messages. The headless probe
still stopped after one sample with exit 1 and zero external swapchains.
Vulkan center samples with
B matched (red, blue, blue, red in plain, raise, nested and foreign).
Layered changed colors with 38 baseline and 32 candidate popup updates.

### Physical RGBA8 and acquire completion

The maintainer ran bundle 50106415672 on KDE Plasma 6 with e01445d.
Both architectures selected RGBA 8/8/8/8, depth 32, stencil 0. Both
completed eight samples with exit 0, ten successful child swaps, seven
hidden drops, zero GL errors and zero incomplete FBO messages. GetPixel
returned unavailable throughout. There is still no per-phase desktop RGB
comparison for this mode.

The red client visibly extended outside the frame. It is the owner's
local GL sibling, created at (0,0) with a fixed size of 420x290. The
initial outer window measures 340x250. The helper's child is inset by
12 pixels on each side. The oversized local client exposes a clipping
problem independently of the remote producer. The AutoCAD strip may
have a related cause, but raw placement bounds alone cannot confirm it.

The extended timing pass on the same AutoCAD log identified one
same-chain destroy and no release during the 7342 ms acquire. It returned
0xc01e0116 (STATUS_GRAPHICS_ALLOCATION_CONTENT_LOST). The other six slow
acquires succeeded. The 7331 ms owner trace gap was bounded by
create_opengl_swapchain and nc_paint. Neither the duration of a specific
call nor the time of Esc can be inferred from those two trace lines.

For the next clipping check, compare the 144ea4e collection and candidate
using an oversized local child inside a smaller intermediate parent. Sample
both sides of the parent edge in compositor output, then resize and move
the parent without a child swap. A pattern with distinct edge markers can
distinguish cropping from rescaling. Repeat with a foreign producer on a
system with working cross-process GL transport. For the stall, capture
the owner's thread state during the selection cancellation and align it
with the key event before changing synchronization.
