# Let the import of a shared OpenGL image fail

For [import-failed](../../../docs/wine-repro/win32u-gl-import-failed/README.md). **TEST ONLY**, never in a normal build. Applies to the consolidated series of step31.

`WINUM_IMPORT_TEST` names a file. With `producer` in it egldrv_texture_import() fails in a process that has `produce` in its command line, with `host` in all others, and with anything else nowhere.

It applies and compiles. The results on the page of the test were made with the same lines in a local stand-in for a machine without a graphics card.
