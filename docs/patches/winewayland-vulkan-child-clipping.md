# Partial Vulkan child clipping on Wayland

<!-- winum-test: l3-only: Wayland viewport state is private to the driver. Compare the visible margins of vk-clip with native Windows. -->

The [Windows and KDE measurements](../wine-repro/winewayland-vulkan-child-clipping/README.md)
cover two local swapchains. In AutoCAD the active drawing stopped at 1007
while an inactive Vulkan drawing reached 1034. A separate resize case
has a root client larger than the visible window. This trial targets only
the first case.

Use the GL ancestor intersection in one-to-one coordinates. Update the
viewport source and destination on parent geometry changes, including
without a present. Query ancestors before locking driver data. The optional
[extent callback](win32u-vulkan-swapchain-extent.md) records the current
host extent and the componentwise minimum over reported extents.
A smaller replacement clears an incompatible pending source before use.
The lifetime bound is conservative. After a small presented image a larger crop
may be skipped until the client surface is recreated. Full exclusion,
scaling and arbitrary regions remain outside v1. Review viewport commits
concurrent with WSI presentation, client reuse and teardown.

## Validation, 2026-12-20

* L0 and paired L2 [50632456684](https://github.com/Harvi654/winum/actions/runs/50632456684)
  passed at 272cbe3. X11 reported zero regressions in 58 units. KWin
  reported zero regressions in six units with four advisory units not
  comparable and one known flaky change.
* L3 vk-clip 50626976648 on native KDE matched Windows visually on
  v1. Both architectures exited 0 with no reported overhang in any phase,
  including shrink-quiet. First and second each had one unpaired request.
  Stack and drag controls remain open.
* L4 failed. The second drawing still had a damaged strip. At markers
  3 and 5 the interval included local requests ending at 1034 and the
  active drawing ending at 1007. Aggregates cannot tell which guard
  stopped clipping or what was on screen at the marker. Keep v1 out
  of the release series. Independent review remains open.

The [diagnostic package](https://github.com/Harvi654/winum/actions/runs/50639954068)
adds only vk-bounds to the v1 package. Run `bash "$POPUP_TEST" bounds bounds`
with Start, blank A, blank B and back to A, tapping left Shift once
after each. Keep the root maximized at 100%. The summary gives the last
large Vulkan request per updated HWND in each interval. The parent bottom
is the minimum mapped ancestor bottom in input coordinates. A question
mark indicates missing data. Compare clip, image, lifetime limit and
destination before considering a guard change.

## v2, 2026-12-20

In the v1 diagnostic 47d22d2, marks 3 and 7 showed parent bottom 1007,
a matching 1908x816 host image and a local clip of 1908x789. The 2x2
minimum alone prevented cropping. At mark 5 the parent reached 1034
and the entire image fit. This is a separate geometry state.

v2 reports the adjusted host extent at each presentation attempt instead
of at creation. Never submitted sizes cannot constrain later images.
Even unsuccessful attempts count conservatively. No timeout or assumption
that a successful return proves buffer replacement. The diagnostic did
not establish whether a tiny image was actually submitted. If the limit
persists, do not relax it without tracking buffer replacement. Review
per-present lock cost and resize races. The existing driver lock protects
the size fields. No external wait is added inside it.

The source ordering check test-extent.py fails on v1 and passes on the
locally patched v2 candidate and package. All three series applied with
zero fuzz. Build, paired comparison, KDE and application checks pending.

## v3, covered children

The v2 application test at accf346 still failed. V2 in the trace had
a real 2x2 presentation attempt. At marks 3, 6 and 8 the matching
1908x816 image needed a 1908x789 crop, still blocked by the lifetime
limit. Mark 5 had a different ancestor boundary. A present attempt is
not evidence that the earlier image has been replaced.

Keep the conservative source rule. For partially clipped local Vulkan
children, query the existing server visible region outside win_data_mutex.
Only a successful single empty rectangle confirms no visible pixels.
When the usual source crop is unsafe and the sizes match, constrain the
destination of that covered surface to its ancestor intersection. Restore
on an update that no longer qualifies. Commit changes even on a quiet
parent resize. This does not resolve visible partial crops after a tiny
attempt. No new server protocol. Review server round trips, sibling
clipping styles, overlap transitions and stale visibility during restacks.
A stale answer may temporarily scale exposed contents. Do not promote.

test-covered.py compiles the viewport decision from a patched source tree
and checks the blocked crop, covered transition, quiet resize, uncover,
ordinary crop and GL path. It passed on local package and candidate
sources. It does not simulate the server response or compositor.

### v3 validation, 2026-12-20

[Trial 50663240292](https://github.com/Harvi654/winum/actions/runs/50663240292)
at f660d13 on release base 144ea4e5aedb584794ced4f9b818ab5baf76158a.

| Level | Result |
| --- | --- |
| L0 | Package, baseline and candidate jobs passed. |
| L2 | X11 had zero regressions in 58 units. KWin had zero reported regressions in six units, four advisory units not comparable and two known flaky changes. Both comparator exits were 0. |
| L3 | The v1 visual comparison passed. On v3 both x86_64 and i686 completed five phases, exit 0, ARRR throughout, no protocol matches. Both paired destinations stayed within bounds, including the quiet shrink from 240 to 200 at unchanged frame counts 3/2. GetPixel was unavailable. The v3 trace establishes geometry only. |
| L4 | The maintainer confirmed the bottom panel rendered on every tested drawing on native KDE Wayland. The launcher exited 0 and the registry was restored. |

The trace counted 16 marks and 6389 decisions. The summary printed
the first eight marks. At 3, 4, 7 and 8 the rear client's input ended
at 1034. Its destination stopped at the parent bottom 1007 with the
source unset and the 2x2 safety limit intact. On return at 5 and 6
the same client used the full 1920x821 destination. Mark 8 included
three large clients. This resolves the reported 27-pixel overlap in the
tested tab sequence. Root resize, Delete, visible partial crops after
a tiny image and independent review remain separate checks.
