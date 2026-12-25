# win32u remote swapchain host exit (trial v1)

Status: superseded by [v2](../win32u-swapchain-host-exit-v2/README.md), outside
the release series. Test only after the clean
A19 presenter. The [K1-N4a controls](../../../docs/wine-repro/wayland-k1/n4.md#a19-host-loss-results)
show the fourth draw waiting after abrupt host loss on both architectures.

The producer opens a SYNCHRONIZE handle to the top-level process before
sending CREATE and checks the final target PID before accepting its chain.
A successful open transfers ownership to the producer's local chain.
Creation failure or local chain teardown closes the handle. The host copy
has a zero-initialized field. A denied process open retains the old wait
and logs a warning. This leaves coverage for restricted producers open.

Only a pending remote acquire with this handle waits on two objects.
Host exit wins a simultaneous wake. A fence wake repeats the server check.
Cancellation sends the error and original wait handle to d3dkmt_sync_wait
so the server releases the keyed wait and the client closes its handle.
The OpenGL caller drops the local chain on invalid window without the
content-loss retry. No slot is freed speculatively. There is no timer.
A successful GL return alone cannot establish that the image was shown.

## Rebuild and review

The test-k1-host-exit workflow assembles the pinned K1-N3 A09+A19 stack
and this series in a disposable directory. Compare against run 51661323775
with the same N4a executable. Require presenter resume, balanced slots
and no cancellation in the live control. On loss require confirmed waiting,
host exit, cancellation and a draw outcome before the deadline. Reject
new queues on the dead chain. Check both architectures and repeat.
No native Windows result for this Wine-internal branch is claimed.

Review against wine-11.23 dlls/win32u/d3dkmt.c, opengl.c and
server/d3dkmt.c. Check process and HWND reuse during CREATE, handle
ownership on failed open, simultaneous wake, release of server wait
references, and public wait semantics. Inspect the remaining races after
a successful acquire, failed PRESENT posting, presenter thread loss with
a live host, access denial and a producer already inside a keyed mutex
wait. These are outside the demonstrated case. Measure before expanding
scope. L0 through L5 and independent review remain open.
