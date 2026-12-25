# Answers to the fourth review

Codex reviewed commit 467b503. It approved
[server-keyed-mutex-handle-owner-v4](../../../patches/candidates/server-keyed-mutex-handle-owner-v4/README.md)
as a candidate and asked to freeze it. No candidate was changed for this
answer, and none is in patches/series. Each finding was checked first.

| Finding | Verdict | What was done |
| --- | --- | --- |
| R13, R14, R15 | closed by the review | nothing |
| R16, R17 | closed, continued as R18 to R20 | see below |
| R18 | defect of the observer | negative test, then fixed |
| R19 | defect of the observer | negative tests, then fixed |
| R20 | defect of the test program | fixed, needs a new Windows run |
| R21 | correct. submit.c is not fully valid Vulkan | wording corrected, second reproducer still to do |
| R22 | correct. The claim went too far | wording corrected |
| R23 | defect of unpatched Wine, seen at run time in the container | regression added, no fix yet |

## R18: a new chain from another host

If another process did everything with the new chain (create, release and
destroy it), the old observer said "recovered". A first negative test, in
which it only created the chain, was refused by the old observer too, so it
proved nothing and the stronger one was added. Now all chains must come from
one host process.

## R19: a release that was only tried

win32u writes the trace of a release before it takes the mutex. If that
fails, it returns without another trace line. So the trace alone shows an
attempt. The observer now reports

- `cN_release` when the same thread then acquires the mutex and hands it back,
- `cN_refused` when it does not,
- `cN_pending` for an acquire without a result at the end,
- `cN_unfinished` for a chain that is destroyed with an image still in use.

The new chain must have none of the last three. In lock-owned the old chain
may only have refused releases, because the host itself holds the mutex. The
stored container logs show just that: three refused, then the new chain with
one real release. The old observer accepted a refused release and a pending
acquire as "recovered".

Limit: `cN_release` means that the calls were made in this order. win32u does
not trace their results, and ignores the result of the last one.

Replay of 38 stored container logs: the old and the new observer give the
same outcome for each, 11 recovered and 27 incomplete (mostly starts with two
chains). The KDE logs have to be replayed on the machine that has them.

## R20: registered.c

Only success of the newcomer now counts as overtaken. Any other status but the
timeout is an error of its own, and so are SuspendThread and ResumeThread with
an unexpected count. A round in which the waiter was not seen waiting lets no
newcomer in and is counted separately.

Wine with v4, both architectures: 200 of 200 rounds kept, running and
suspended, everything else 0. **The Windows result of 2026-12-25 comes from
the old version.** It reported no newcomer error and nobody
overtaken, but it did not check that the waiter was really suspended. The new
version still has to run there.

On Windows the thread state says that the thread waits, not for what. It
supports the result and does not prove it.

## R21 and R22: what submit.c may claim

submit.c builds the shared object by hand. It imports memory as a D3D11
texture without a dedicated image and with a size of its own choice, which
these rules do not allow:
VUID-VkMemoryAllocateInfo-pNext-00639,
VUID-VkImportMemoryWin32HandleInfoKHR-handleType-00661 and
VUID-VkMemoryAllocateInfo-memoryTypeIndex-00645. So it is a synthetic
reproducer of what win32u does, not a valid program. Its output now says
usage=ordinary instead of usage=valid. Stored results keep the old word.

vk.xml lists no VK_TIMEOUT for vkQueueSubmit and vkQueueSubmit2. The
specification therefore does not promise that an earlier batch is undone. What
stays: a mutex was handed on with a fence value that nobody will signal, and
the next user hangs.

A second reproducer needs a real shared D3D11 texture with a keyed mutex, a
dedicated image and the validation layers. Wine 11.23's own d3d11 and wined3d
contain no IDXGIKeyedMutex, so it needs DXVK and a GPU. **Not started.**

## R23: out of memory after the mutex was taken

See [the R04 page](../win32u-vk-keyed-mutex-submit/README.md#r23-out-of-memory).
With one failed allocation vkQueueSubmit returned VK_SUCCESS and submitted
nothing. Both paths can also fail with the correct error after earlier batches
already released the mutex, which is R04 with another trigger.

## Heap corruption at the exit of the host

In the container the paired trial is **inconclusive**. 80 runs of lock-resume,
40 per build: only 7 reached the end, 5 without and 2 with the candidates. All
7 ended with exit code 0, and no run printed a heap error. With the malloc
checks none of 40 runs reached the end. The rest stopped at the start because
two chains were created. That is too few to compare the builds.

[run-heap.sh](../wayland-k1/run-heap.sh) repeats one scenario in turn with and
without the candidates, plain and with the malloc checks of glibc, and records
the exit code after "K1N4 done". It is meant for KDE, where the scenario starts
reliably. The cause is still **unknown**.

## Still open

The Windows run of registered.c, the replay of the KDE logs, the heap runs on
KDE, the second Vulkan reproducer. Separate patches with tests for the three
defects before R04, for R04 and for R23. For the first one, upstream has
b58c81c3f6 (get_fd) and 82ed136ab4 (closes the descriptor in
d3dkmt_sync_destroy); both belong together. The other points at the end of
[review-v4.md](review-v4.md) are unchanged.
