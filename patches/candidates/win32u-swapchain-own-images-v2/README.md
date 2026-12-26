# The three images of a remote swapchain are one, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-6 instead of
[v1](../win32u-swapchain-own-images/README.md), which was approved for experiments and stays as it is. The cause and the measurements are there. On top of
[win32u-gl-foreign-window-v2](../win32u-gl-foreign-window-v2/README.md).

## What is new (R62)

If an image could not be exported, v1 and vanilla Wine left at once: the images before it stayed, and the internal context stayed current in
place of that of the application. Now the images are freed and the context comes back, whichever of the three fails.

That was not enough for the test to pass. Between them is a defect of vanilla Wine, see
[win32u-d3dkmt-failed-create](../win32u-d3dkmt-failed-create/README.md): the failure did not even arrive here.

## Measured

The end `export` of [cycles.c](../../../docs/wine-repro/wayland-k1/README.md): the first, the second and the third image fail, twice each. Results are in
[win32u-d3dkmt-failed-create](../win32u-d3dkmt-failed-create/README.md), with both patches.

<!-- winum-test: l3-only: images between Wine processes, no Windows counterpart -->
