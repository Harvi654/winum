# Windows: the names of a cursor of another process

For [win32u-foreign-cursor-names](../../../patches/candidates/win32u-foreign-cursor-names/README.md). Takes a few seconds, shows no window, needs no network. Run `run-measure.bat` in the offline VM and send `result-names.txt`. Of a module only the file name is written.

[cursor-names.c](../winewayland-cursor-lost/cursor-names.c): a process asks with GetIconInfoEx() for cursors of another one: of the system, of ole32 and comctl32, one that was made and one that was copied.

## Results

Not run yet.
