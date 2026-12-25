# Patches for the measurement of R04

Never in a normal build, and not proposed fixes. They remove three defects of
Wine 11.23 that hide finding R04. Each needs its own candidate with a Wine
test. What they are and what was measured is in
[win32u-vk-keyed-mutex-submit](../../../docs/wine-repro/win32u-vk-keyed-mutex-submit/README.md).

measure-2 changes the generated file vulkan_thunks.c. A real fix belongs into
the generator make_vulkan.
