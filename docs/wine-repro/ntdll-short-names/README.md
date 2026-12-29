# Which file a short name opens after its spelling has changed

For `patches/candidates/ntdll-short-name-extension/`. Original program, AI-assisted (Claude), LGPL-2.1-or-later.

| Call | What it does |
| --- | --- |
| `aliases.exe` | two files where the former short name of one is the present one of the other, in both orders of creation and alone. Also on Windows |
| `aliases.exe <folder>` | only looks at these two files in a folder of an existing prefix |
| `aliases.exe same` | two files that had the same short name before the patch |
| `aliases.exe same <folder>` | only looks at them. Run it with the Wine from before and with the patched one: the former name has to open the same file |

```sh
x86_64-w64-mingw32-gcc -O2 -s -static -o aliases.exe aliases.c
```

The return value is the number of failures. Results: `../msi-stubs/review-2026-12-29.md`, point 01, and `../msi-stubs/review-2026-12-29-2.md`, point D.
