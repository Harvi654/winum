# Which installed products does FindRelatedProducts find?

The Wine test of `patches/candidates/msi-related-products/` as a small program of its own, to run it on Windows without the whole suite of
msi. Original harness, AI-assisted (Claude); the tables and helpers come from Wine's own tests. LGPL-2.1-or-later.

- `test-body.h` is the block of `dlls/msi/tests/action.c` from `create_related_product` to the end of `test_related_products`, with the three patches
  applied, unchanged. Take it from there again when a patch changes.
- `l1.c` runs it.

```sh
x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -s -static -o l1-x86_64.exe l1.c -lmsi
i686-w64-mingw32-gcc -O2 -Wall -Wextra -s -static -o l1-i686.exe l1.c -lmsi
```

Run it as administrator in a VM: it installs six small packages and removes them again. The end is `SUMMARY checks=1147 failures=0 skipped=0`.

| Where | Result |
| --- | --- |
| Windows 11, online clone, 10.0.26300.10251, 2026-12-29, compiled there with Zig 0.17.1 | 0 failures, 64 and 32 bits |
| winum-11.23-2 | 21 failures |
| winum-11.23-2 with the three patches | 0 failures |
| Windows 10, offline (L1) | not run yet |
