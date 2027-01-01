# Refuse a message about the state of a window

For [owner-refused](../../../docs/wine-repro/winewayland-lock-stress/README.md). **TEST ONLY**, never in a normal build.

`WINUM_POST_TEST` names a file. If it is there, the next WM_WINE_UPDATEWINDOWSTATE message waits for the number of milliseconds in the file, and is then refused as if the server had no memory. The file is removed, so it happens once.

| | on top of |
| --- | --- |
| win32u-post-test.patch | win32u-one-state-update, step26 |
| win32u-post-test-v2.patch | win32u-one-state-update-v2 |
| win32u-post-test-v3.patch | the same. The file may have a second number: so many messages in a row are refused, -1 for each as long as the file is there |
