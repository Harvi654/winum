# win32u remote swapchain host exit (trial v2)

**Reviewed 2026-12-25, not approved.** The patch is frozen for comparison
and replaced by [v3](../win32u-swapchain-host-exit-v3/README.md).
Teardown must tell an abandoned lock from other failures (R05). See the
[findings](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v2.md).

Status: ready for independent review, outside the release series. Replaces
[v1](../win32u-swapchain-host-exit/README.md), which stays as the record of
its run. Needs server-keyed-mutex-handle-owner before it.

v1 ends the wait for a free image. A host that exits between signaling the
fence and releasing the chain mutex left the producer in the mutex wait
instead ([H1](../../../docs/wine-repro/wayland-k1/n4.md#h1-host-exit-with-the-chain-mutex-held)).
The server patch ends that wait with STATUS_ABANDONED. v2 stops ignoring it:

- acquire_image returns the invalid window status, as after a cancelled
  image wait. The OpenGL caller drops the chain.
- release_image in the presenter returns without signaling. It would
  otherwise use a state it never received.
- destroy frees the chain without signaling. This is the reverse case, a
  producer that exits while holding the mutex. It has no reproducer yet.

Each chain is used by one thread per process, so two threads never compete
through one handle, which would now fail instead of wait.

## Open

- Independent review. The [KDE run](../../../docs/wine-repro/wayland-k1/n4.md#v2-result-on-kde)
  passed all five isolated scenarios on both architectures.
- M2: a host in ExitProcess whose presenter is already gone, but whose
  process still runs its DLL detach code. The mutex stays held until the
  process ends, as on Windows.
- M3: only the presenter thread ends. Nothing is abandoned then, again as on
  Windows, so the swapchain needs its own answer.
- Reverse case, a slow live presenter, repeated cycles with handle counts,
  two hosts, with and without ntsync.
