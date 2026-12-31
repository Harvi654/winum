# Windows: the names of a cursor of another process

For [win32u-foreign-cursor-names](../../../patches/candidates/win32u-foreign-cursor-names/README.md). Takes a few seconds, shows no window, needs no network. Run `run-measure.bat` in the offline VM and send `result-names.txt`. Of a module only the file name is written.

[cursor-names.c](../winewayland-cursor-lost/cursor-names.c): a process asks with GetIconInfoEx() for cursors of another one: of the system, of ole32 and comctl32, one that was made and one that was copied.

## Results

Run 52882521384, offline VMs, everything came to its end. [Windows 10](result-windows10.txt) (10.0.19045.6466) and [Windows 11](result-windows11.txt) (10.0.26300.10251) have the same lines.

**The other process gets the same as the own one, in 24 of 24 cases on each,** 64 and 32 bit: image, hotspot, number of the resource and module. So that is what [win32u-foreign-cursor-names](../../../patches/candidates/win32u-foreign-cursor-names/README.md) has to do, and does.

Other differences to Wine, seen by the way. No program is known to need them, nothing is changed for them:

- The cursors of the system have the same handle in every process on Windows, and another one in each process in Wine.
- Their module is "USER32" without a path on Windows. Wine returns the path of user32.dll.
- IDC_WAIT and IDC_APPSTARTING have no number and no module on Windows. In Wine they have.
- The 64-bit GetIconInfoExA() returns one letter of the module only, the 32-bit one all of it. The program should have asked with GetIconInfoExW(). It is the same for both processes, so it doesn't change the result.
