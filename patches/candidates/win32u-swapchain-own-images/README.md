# The three images of a remote swapchain are one

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-5, on top of
[win32u-gl-foreign-window](../win32u-gl-foreign-window/README.md); it does not need it.

In plain words: there should be three sheets, so one can be drawn while another is shown. There was only one, with three names.

## Cause

create_opengl_swapchain() makes one texture and calls glTexStorage2D() for it three times. That storage can't be changed any more after the first
call (GL_ARB_texture_storage). So vanilla Wine 11.23 exports the same memory three times.

## Measured, 2026-12-26

- A small EGL program, Mesa: the second and the third call give GL_INVALID_OPERATION (0x502), the size of the texture stays that of the first.
- In the test build of [win32u-gl-foreign-window](../win32u-gl-foreign-window/README.md) with Chromium: 86 images had the memory of another one in one run
  before, none after.

What a user sees of it is not measured. The host copies an image while the producer may already draw the next frame into it, so parts of two frames can
be mixed. The synchronization of the core was right all the time, but for three images that did not exist. Its tests could not
notice that, because images are not shared in the container.

## Open

- If one of the images can't be exported, the ones before it are not freed. Vanilla Wine has that too.
- Three times the memory, about 8 MB for each image of 1920x1000.

<!-- winum-test: l3-only: images between Wine processes, no Windows counterpart -->
