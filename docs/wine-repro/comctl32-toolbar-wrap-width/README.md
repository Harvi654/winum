# When does a button begin a new row?

A toolbar with TBSTYLE_WRAPABLE begins a new row when a button doesn't fit. Wine's own test of the toolbar fails in lines 1550 and 1552 since windows have the frame of Windows, see [the paired tests](../../compatibility/review-step26.md#l2-the-tests-of-wine), and it passes on Windows 10 and 11.

## The first idea was wrong

[The first measurement](../windows-l1-names5-toolbar-2027-01-01/README.md#results) had a window of 680 with a client area of 664. Windows kept a button in its row that ended at 667. It looked as if a button may reach 16 points over the end, perhaps by the width of its image.

`wrap-width.c` measured 31 toolbars with other images, buttons, paddings, separators, hidden buttons, texts and arrows, in parents **without a frame.** [Windows 10 and 11](../windows-measure-toolbar-modes-2027-01-01/README.md#results), 2027-01-01, common controls 5 and 6, x86_64 and i686, all the same: **no button reaches over the end, by no point, and Wine wraps at the same widths** where the buttons have the same size.

## What fits

16 is also the width of the frame: 680 - 664. If the width of **the window of the parent** counts, all 112 lines with another width of the first measurement come out right, on both Windows. That was a conclusion from one kind of parent and one way to add the buttons, so it was measured further.

## wrap-parent.c

Parents without a frame, with one, with a client edge, with a scroll bar, with 30 and 10 points taken away by WM_NCCALCSIZE, and a child window with a border. Toolbars that size themselves and toolbars that don't. The buttons of the first row are counted after each of ten steps: added, TB_AUTOSIZE, one more, WM_SIZE, TB_SETSTYLE, one removed, TB_SETBUTTONSIZE, made narrower, one more, TB_AUTOSIZE.

    overlapped wrapable 0 created, 12 buttons: client 184, toolbar 184, its client 184 | 6 from 170 7 from 177 8 from 200

In Wine 8 buttons of 23, that is 184, need a window of 200, because its client area counts. If the window counts, the line says `8 from 184`.

## The result

[Windows 10 and 11](../windows-measure-toolbar-parent-2027-01-01/README.md#results), 2027-01-01, common controls 5 and 6, x86_64 and i686: eight outputs with 420 lines each, **all the same.** For a window of 200:

| The toolbar | Client area of the parent | Wraps as if it were |
| --- | --- | --- |
| sizes itself, with or without a border of its own, style set before or after | 200, 184, 196, 183, 160, 198 | **200, always,** after each of the ten steps |
| CCS_NORESIZE, with or without CCS_NOPARENTALIGN | the same | as wide as its own client area, also after it was made narrower |
| CCS_NOPARENTALIGN | the same | as wide as its own client area. Its width stays what the program gave it, Wine changes it |
| CCS_VERT | the same | 200. Its own width is 48, then 26, then 64, in Wine that of the client area |

Corrected for the horizontal ones by [comctl32-toolbar-wrap-width](../../../patches/candidates/comctl32-toolbar-wrap-width/README.md).

## Other differences that wrap-width.c showed

Recorded, not corrected, all in Wine 11.23's toolbar. None was reported by a user.

- TBSTYLE_LIST without texts: a button is 43 wide on Windows and 24 in Wine.
- A separator at the end of a row: TB_GETITEMRECT has it at the left, 0 to 8, on Windows, and behind the last button in Wine.
- If the toolbar is narrower than one button, Windows doesn't mark the last button with TBSTATE_WRAP, Wine does.

Not measured: vertical toolbars with separators, see [comctl32-toolbar-setrows](../comctl32-toolbar-setrows/README.md), some of them don't come back on Windows.
