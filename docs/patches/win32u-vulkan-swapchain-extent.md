# Host Vulkan extent notification

<!-- winum-test: l3-only: Internal Unix driver callback with no standalone Windows API. Measure its visible effect using vk-clip. -->

The host extent can differ from the requested extent when win32u applies
the host minimum. Notify the driver only after successful creation and
before publishing the handle. No wait, server protocol or new Windows API.
Rebuild all drivers together for internal GDI version 112. Other drivers
leave the optional entry unset. Keep this patch paired with the
[Wayland trial and its validation](winewayland-vulkan-child-clipping.md).
