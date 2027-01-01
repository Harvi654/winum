# Hold an image back, or let it fail

For [present-race and present-overlap](../../../docs/wine-repro/winewayland-present-race/README.md), on top of build step6. winewayland-present-test-v2.patch is the same for build step26. TEST ONLY.

`WINUM_PRESENT_TEST` names a file. `fail`: no image is given to the host, and win32u and the driver believe it has failed. `before 500` and `after 500`: the thread waits 500 ms before or after the host gets the image, once each time the file changes. For eglSwapBuffers() in the driver and vkQueuePresentKHR() in win32u.
