# When does a button begin a new row?

A toolbar with TBSTYLE_WRAPABLE begins a new row when a button doesn't fit. Wine 11.23 does that as soon as the button would end beyond the toolbar. Windows lets it reach over the end a little.

## What is known

[Measured on Windows 10 and 11](../windows-l1-names5-toolbar-2027-01-01/README.md#results), 2027-01-01, common controls 5, x86_64 and i686 all the same, buttons of 23 with images of 16 and a padding of 7:

| Button | Its place in the row | Windows keeps it in the row from a width of | Wine 11.23 |
| --- | --- | --- | --- |
| 31 | 644 to 667 | 651 | 667 |
| 32 | 667 to 690 | 674 | 690 |

So 16 points may be missing. That one measurement fits several rules: the width of the image, the width of the button without its padding, or a fixed 16. **[?]** Which one it is can't be told from it, so nothing is corrected yet.

## wrap-width.c

31 toolbars with other images, buttons, paddings, separators, hidden buttons, texts and arrows. For each the width goes from 150 down to 30, and a line is a range of widths with the same rows:

    CASE v5 bbbbbb bitmap 0 button 0 padding 0 indent 0 style 0: button 23x22, padding 7x6, client 150
      138 to 150: | 138
      115 to 137: 4 | 115 23

Here a row ends after button 4 if the width is 115 to 137, and the last buttons of the rows end at 115 and 23. These are values of Wine. The same program runs in Wine afterwards, so the two outputs can be compared line by line.

Not measured: vertical toolbars, they have rules of their own, see [comctl32-toolbar-setrows](../comctl32-toolbar-setrows/README.md), and some of them don't come back on Windows.

## Why it matters

The fault is in Wine 11.23 too. It was hidden in Wine's own test, because the frame of a window was thinner than on Windows: the client area of its window of 680 points had 672 instead of 664. [win32u-padded-border-v2](../../../patches/candidates/win32u-padded-border-v2/README.md) has the width of Windows, so the test sees it now.

Windows: [to be run](../windows-measure-toolbar-modes-2027-01-01/README.md).
