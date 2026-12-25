# R04: a failed queue submission and the keyed mutex

Status: confirmed on a real GPU (AMD, RADV) on 2026-12-25, x86_64 and i686, and
before that in a container with a software driver. This is a measurement only.
No production patch was changed.

## The suspicion

A Vulkan program can acquire and release a shared texture together with a
queue submission (VK_KHR_win32_keyed_mutex). win32u does both before it hands
the work to the driver. The release already names the fence value that the GPU
will signal later. If the submission then fails, nobody signals that value.
The next user gets the mutex, but waits for the fence forever.

## What was found

**R04 is real, but Wine 11.23 does not get that far.** Three defects of
unpatched Wine come first. They are not caused by winum or its candidates.

| | Defect | Seen in unpatched Wine | State upstream |
| --- | --- | --- | --- |
| 1 | The server cannot return the file descriptor of a shared fence. d3dkmt_sync_ops has no get_fd | The import of a texture with a keyed mutex fails in vkAllocateMemory | 11.22 and 11.23 have it, 12.0-rc1 does not |
| 2 | winevulkan converts the memory handles of the mutex list to host handles, but win32u expects client handles. make_vulkan always converts handles in an extension structure | Behind defect 1. Each submission with a mutex returns VK_ERROR_UNKNOWN | still in the generated code of 12.0-rc1 and master, read only |
| 3 | vkQueueSubmit adds to the semaphore count and then uses it as the start index of the fence values | Behind defects 1 and 2. The driver got 0 instead of 1, and the value was written behind the array. The control case ends with VK_ERROR_DEVICE_LOST | still in master, read only |

vkQueueSubmit2 does not have defect 3.

With the three measurement patches from
[patches/debug/vulkan-keyed-mutex](../../../patches/debug/vulkan-keyed-mutex/README.md)
both paths reach R04 and give the same result:

| Case | Use of the API | Submission | Mutex A afterwards | Next user |
| --- | --- | --- | --- | --- |
| control_one_batch | valid | success | fence 1, signaled | done |
| control_two_batches | valid | success | fence 1, signaled | done |
| control_timeout_first_batch | valid | VK_TIMEOUT | as before | done |
| **timeout_second_batch** | valid | VK_TIMEOUT | released, fence 1, **never signaled** | **stuck** |
| release_not_owned, with the owner patch | invalid | VK_ERROR_UNKNOWN | released, fence 1, never signaled | stuck |
| release_not_owned, winum without candidates | invalid | success | fine | done |
| control_one_batch, the driver refuses the work | injected | the driver's error | A and B released, never signaled | stuck |

- In **timeout_second_batch** one call has two batches. The first acquires
  and releases A. The second waits for B, which somebody else holds, until
  its timeout. Nothing is submitted, but A was released already.
- In control_timeout_first_batch A and B are in the same batch. The timeout
  comes before any release, and win32u gives A back correctly.
- The stuck user is a correct program. It continued as soon as the test
  signaled the fence from outside. So the missing signal is the cause.
- Without the candidates Wine lets any handle release the mutex, so the
  invalid case succeeds and takes B from its owner. The owner patch follows
  Windows here.

In the container the result is the same with and without the three candidates.

On the AMD card the build without candidates printed the same case lines as in
the container, for both architectures ([results](results/amd-radv.txt)). The
published winum 11.23-2 stopped at defect 1 in all 20 runs. Defects 2 and 3
were seen separately in the container only.

## What this does not show

- Only one real driver was used, Mesa's RADV.
- The injected failure was tried in the container only.
- i686 cannot be measured in the container. Wine offers no exported memory to
  a 32-bit program on the software driver, and submit.c reports setup_failed.
- Windows was not measured. The VM has no Vulkan driver with this extension.
  What Windows does with A in timeout_second_batch is unknown, so a fix must
  not claim to match it.
- It is a hypothesis that programs hit defect 1. Any program that enables the
  extension and imports a texture with a keyed mutex should.

## How it works

[submit.c](submit.c) needs no Direct3D. It exports a memory and a timeline
semaphore, creates a keyed mutex, and shares the three as one handle, as a
shared texture has them. Each case runs in a process of its own, which is
killed after 25 seconds. A wait for the GPU ends after 2 seconds.

[shim.c](shim.c) stands in for libvulkan.so.1 where the driver has no
VK_KHR_external_semaphore_fd. VK_SHIM_FAIL=1 lets the first submission fail,
VK_SHIM_TRACE=1 prints the semaphore values that the driver gets. It was used
in the container only.

On a machine with a GPU, [run.sh](run.sh) runs the program with the published
winum 11.23-2 and with the build of
[build-vulkan-keyed-mutex.yml](../../../.github/workflows/build-vulkan-keyed-mutex.yml).
The published one is expected to report setup_failed in vkAllocateMemory, and
the other one to give the table above.
