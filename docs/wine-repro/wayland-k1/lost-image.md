# An image that can't be given back (R169)

For [win32u-swapchain-lost-image](../../../patches/candidates/win32u-swapchain-lost-image/README.md). [cycles.c](cycles.c) starts a process that draws 12 frames into a window of the first one, which lives on. [fault.c](fault.c) refuses the mutex of the swapchain in the process of the window, as a server without memory does:

- `refuse`: once.
- `refuse3`: three times in a row, so none of the three images is left.
- `refuseall`: always from then on, also when the swapchain is destroyed.

    LD_PRELOAD=$PWD/fault.so WINEDEBUG=-all,+pid,trace+d3dkmt,warn+d3dkmt timeout 60 wine cycles.exe refuse3

2027-01-01, Weston 13 without a graphics card. Two processes come first that aren't disturbed, then the one that is:

| | step31 | with the patch, x86_64 and i686 |
| --- | --- | --- |
| refuse | all frames, one swapchain, 2 of 3 images used (x86_64) | the same (x86_64) |
| refuse3 | **6 of 12 frames, then the process that draws waits for ever.** Stopped after 15 s, exit code 21 (x86_64) | all frames, one new swapchain |
| refuseall | not run | all frames, two new swapchains |
| handles of the first process before and after | | the same |

What became of the images with refuse3 and the patch, by [images-report.py](../winewayland-inventor/images-report.py): 36 queued, 33 returned, 3 failed, 0 pending, 0 unknown.

The first run showed nothing: fault.c refused the creation of an image in place of the mutex, because both ends are armed in the same way. That is corrected in the file.
