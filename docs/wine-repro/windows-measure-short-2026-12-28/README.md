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

## What Windows 11 says, 2026-12-28

[All of it](result-windows11.txt). There is no result of this program from Windows 10, it seemed not to run. In the first package 10 and 11 had the same answers, and the test of the patch, below, passed on both.

These rules give each of the 1344 numbers of part 2 and the 312 of part 3, for all four builds:

- **Full size:** border and padding are taken as they are, a border of 0 becomes 1. An old program reads the sum and a padding of 0, so for 1/4 it leaves 5/0 if it sets what it read.
- **Short size:** N is the whole width. As much of the padding as possible is kept, and at least 1 is border: 9 from 5/7 is 2/7, 5 is 1/4, 1 is 1/0. Unicode and ANSI are the same.
- A new program that reads the short size gets the border only. If it sets that again unchanged, 1/4 becomes 1/0: the padding is lost **on Windows too**.
- **SPI_SETBORDER:** nothing happens if the border is that already. Else the other numbers come from the registry again: the scroll width of the session is gone, and the padding is 4. SPI_GETBORDER tells the border without the padding, to old programs too.
- **Real windows** with the usual 1/4: a caption without a sizing frame has 8 for new programs and 3 for old ones, tool windows too.
- SM_CXMIN was 136 at first and 178 after the same numbers had been set, with a caption button of 36 both times. So the button isn't the reason, as was thought. **[?]**

What it shows besides: the first package had changed numbers for the session only. The registry still had 4 and 17, and this run began with 1/4. A restart of Windows is enough to be rid of them.

## The test of the patch on Windows, 2026-12-28

[build-l1.sh](build-l1.sh) builds the function that the patch adds to user32/tests/sysparams.c. [Windows 10](l1-windows10.txt) (19045) and [Windows 11](l1-windows11.txt) (26300), subsystem 5.2 and 6.0, x86_64 and i686: **525 checks each, 0 failures**.

It took seconds on Windows 11 and about 15 minutes on Windows 10, where the windows moved now and then. On 11 they went on moving for a while after the end. Each of about 400 changes makes Windows lay out all windows again. Why 10 is so much slower wasn't measured **[?]**; a window that answers slowly could do it. short.c makes about eight times as many changes, so on Windows 10 it may only have been slow, not stopped **[?]**. A next program should change less.

## Here

- step6: Unicode keeps the padding whatever N is, ANSI in the short size sets it to 0, old programs can't set the padding at all.
- With [win32u-padded-border-v2](../../../patches/candidates/win32u-padded-border-v2/README.md) part 2 is **the same as Windows 11, all 1344 numbers**, four builds. Part 3 isn't: SPI_SETBORDER doesn't read the registry again.
