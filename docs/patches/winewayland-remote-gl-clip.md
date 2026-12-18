# Remote GL ancestor clipping experiment

<!-- winum-test: l3-only: Wayland viewport and container mapping are host operations. The client-clip desktop reference measures local child pixels on Windows. -->

[Trial order and scope](../../patches/candidates/winewayland-client-subsurface-clipping/remote/README.md).
The Home drawable previously extended below the drawing in raw placement
traces. An intermediate ancestor could limit those pixels. This trial
tests that explanation. It does not clip to a higher sibling or change
Vulkan, the Inventor GDI destination or swapchain synchronization.

| Check | Evidence |
| --- | --- |
| Local GL | [Windows and KDE control](winewayland-client-subsurface-clipping.md) |
| Trial assembly | Four Wayland entries applied with zero fuzz to the affected Wine 11.23 sources |
| [Combined trial 50168231548](https://github.com/Harvi654/winum/actions/runs/50168231548) | Built ac9f5f3 over 144ea4e. Weston matched all eight local Windows phases on x86_64 and i686. |
| Paired checks | X11 unchanged. No new required win32u failures on KWin. Four advisory user32 msg/win runs were incomplete on both sides. |
| Vulkan controls | Stack A/B/B, 3361 presents, popup order 12/12. |
| AutoCAD on Plasma 6 Wayland | Partial improvement on ac9f5f3. The lower strip repainted after returning from Start. Some later opens still showed a delay. |
| Independent review, resize, remapping and scaling checks | Pending |

## Physical AutoCAD run

The first drawing showed the status bar immediately. On later opens the
bar sometimes appeared only after a delay. The previous persistent stale
strip did not recur in this session. The maintainer timed drawing open at
roughly 25 seconds or more, drawing close at about 9 seconds and application
shutdown at about 105 seconds. Slow shutdown also occurred in earlier runs.
KDE scale was 100%. The maintainer also reproduced the pause with a
single Esc while idle and reported clicking the AutoCAD command line as
a trigger. No crossing selection is required. Neither trigger was timed
separately. The earlier 7342 ms acquire had no Esc marker, so it cannot
be assigned to either action.

The runner restored the registry and returned launcher exit 0. It counted
42 Wayland and zero X11 driver loads, zero incomplete FBO messages and
zero protocol error matches. Remote bounds checks returned 5570 nonempty,
46 empty and zero unavailable results. The viewport source changed to a
crop 137 times and reset 40 times. These counts establish that the remote
path ran. They cannot identify which changes affected the strip or time
the repaint. Investigate long waits separately before attributing them
to the swapchain or the launcher.

## Idle input follow-up on ac9f5f3

Both idle Esc and a separate command line click caused about eight seconds
of unresponsiveness. In the ten seconds after each input the Linux process
leader was sampled in ntsync_schedule 98/100 and 93/99 times respectively.
It accumulated 520 and 670 ms of CPU time. Neither window contained an
owner destroy entry or overlapped a completed acquire of at least 100 ms
or a matched queue-to-present interval. The whole run recorded 155 completed
acquires, five slow ones and 136 matched frames. Unfinished operations and
other threads remain possible. A wait channel cannot identify the object
or distinguish a message loop from a blocked call.

The launcher returned 1302 ms after the last leader sample. There was no
close input marker identified for measuring application shutdown. The
registry was restored and the launcher exited successfully.

The saved trace comparison found zero remote create requests, GL owner
creates, queues, presents, releases or remote bounds checks in the first
eight seconds after either input. With Esc, 80/80 samples were in ntsync
and 22 sampling intervals gained CPU ticks (310 ms total). With the click
the counts were 75/79 and 29 (510 ms total). Even before the click 40/40
samples were in ntsync. From +8 to +12 seconds after the click there was
one create request, one owner create, two queues, two presents, two
releases and six bounds checks. These bins cannot order recovery relative
to those events. The leader accumulated CPU time throughout both pauses.
Check individual waits and restacks before changing synchronization.

## Verbose sync trace on ac9f5f3

Idle Esc paused AutoCAD for about 25 seconds with sync and Wayland tracing
enabled. This run took longer than the earlier eight-second observation.
The initial report covered only the first 12 seconds. The startup, GL
owner and restack heuristics selected the same thread. Across the three
four-second bins its paired waits covered 3959, 3998 and 3975 ms, with a
maximum slice of 2000 ms in each. The dominant multi-object waits returned
zero. None of the 56 completed waits returned STATUS_TIMEOUT. Restack
counts were 13, 0 and 13. One wait was open at the analysis cutoff.

A bin slice can truncate a call. Check whole intervals before inferring
a two-second cadence. In Wine 11.23 win32u/message.c wait_message_reply
can wait indefinitely on a single server queue handle while the server
enforces a separate message deadline. A successful wait alone cannot
identify a message, hook or timeout. No synchronization change is justified
by these counts alone.

Reprocessing the same trace through +32 s identified 12 completed waits
of exactly 2000 ms each. They used WaitAny with the same single numeric
handle and an infinite deadline. All returned success. The first started
at +44 ms and the last ended at +24124 ms. Their combined 24000 ms cover
all but 80 ms of that span. No matching same-process signal was traced.
The same argument group had 1122 returns in the preceding four seconds.
The longest wait slice fell to 124 ms in the +24 to +28 s bin.

This pattern fits a thread waiting for message replies. Wine 11.23
server/queue.c result_timeout stores STATUS_TIMEOUT, which can be
distinguished from a successful queue wake via win32u retrieve_reply.
The sync trace did not enable msg. The responsible operation is still
unknown.

## Message trace on ac9f5f3

On the separate messages run the startup thread sent WM_PALETTEISCHANGING
(0x310) to four distinct window handles. Each returned STATUS_TIMEOUT
(0x102) after 2000 ms. Replies arrived 2035, 4035, 6036 and 8039 ms after
idle Esc. The four waits account for 8000 ms of the 8004 ms span. A later
WM_KILLFOCUS failure (STATUS_ACCESS_DENIED, 4 ms at +35847 ms) was outside
the pause. Drawing and application close were quick in this run. Opening
still felt slow. The effect of logging on those timings is unknown.

Wine 11.23 dlls/win32u/input.c set_active_window broadcasts this message
after a nonzero WM_QUERYNEWPALETTE result. dlls/win32u/message.c
broadcast_message iterates eligible windows with a separate 2000 ms
SMTO_ABORTIFHUNG deadline for each in this path. This fits the observed
sequence. The log does not prove which caller initiated the broadcast or
which processes owned the four windows. The earlier twelve sync waits
were from a different run without message IDs.

Before changing behavior, identify the recipients and check Windows
activation with a controlled WM_QUERYNEWPALETTE return value and a
responsive observer on a true-color desktop. Keep the palette issue
separate from viewport clipping and preserve existing timeouts for now.

Whole-run analysis of that messages log found 14 timeouts among 134
inter-thread palette replies before Esc (28001 ms summed on the startup
thread). The four handle aliases had 3, 3, 4 and 4 timeouts respectively.
Each timed out once among 34 replies in the first ten seconds from Esc
(8000 ms total). No later palette replies were recorded. No ordinary
dequeue identified any of the four recipients. No inter-thread palette
query reply was seen, which leaves same-thread queries unobserved.
The 36001 ms total spans the session. The pre-Esc period includes startup
and cannot be assigned to document loading alone. This run provides no
evidence of a palette stall during its quick shutdown.

The second saved session also contained an Esc marker. It had 15 palette
timeouts before the marker (30000 ms), four in the next ten seconds
(8001 ms), then eight more (16002 ms). The last 12 formed a single burst
from 54773 to 78857 ms. The final clicks came at 80735, 81332 and 84425
ms and a close request at 84557 ms. Both drawing close and application
exit were quick according to the maintainer. The last timeout preceded
the close marker by 5700 ms. Close markers alone cannot identify the
document or application. These sessions do not explain earlier slow exits.

One timed-out handle in the second session also appeared in a WebView2
dequeue. The other three remain unknown. Aliases do not carry across
sessions. Follow-up measurement lives on topic/win32u-palette-broadcast,
commit bdd51d6. No Wine behavior changed here.
