# Windows: what is kept when the padding isn't mentioned

For [win32u-padded-border](../../../patches/candidates/win32u-padded-border/README.md), R81. The [first package](../windows-measure-metrics-2026-12-28/README.md) answered most of it, and had a fault in its order. Built by `measure-windows.yml` as the artifact `windows-measure-short`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM, from a **clean snapshot**.
2. Run `run-measure.bat`.
3. Send back `result.txt`.
4. Go back to the snapshot.

Each case starts from numbers that the program sets itself, and what comes out is read with SystemParametersInfoForDpi(), which tells the real numbers to old programs too. If a start can't be set, the line says so and the run ends as INVALID.

## The questions

- A program sets a border of N in the short size. Known: 2 from 5/7 gives 1/1, and 5 from 5/0 gives 5/0. **Two rules fit both:** the padding is kept as far as N allows, or N is split into 1 and the rest unless it is the same as before. 9 from 5/7 tells them apart: 2/7 or 1/8.
- What happens to the usual 1/4 if a new program reads the short size and sets it again unchanged? It reads 1 there.
- SPI_SETBORDER: does it take the other numbers from the registry? The scroll width of the session is made another one first, to see it.
- The width of a caption button and of the caption font, for SM_CXMIN, before anything was set and after it.
- The frames of real windows with the usual 1/4, for new and old programs.

## Here, build step6

New programs: Unicode keeps the padding whatever N is, ANSI in the short size sets it to 0. **Old programs can't set the padding at all**, so their runs are INVALID here. On Windows they can.
