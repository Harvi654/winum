# step16 on NVIDIA and Hyprland

[Guide](README.md) · [Review of step15, and step16](review-step15.md) · [Results on KDE and AMD](baseline.md)

step16 is right in Inventor 2027 and AutoCAD 2027 on KDE Plasma with an AMD card. NVIDIA, Hyprland, and scales other than 100 % were never run with it. It contains the patches of pull request 14, with a different presenter. This is what is asked of somebody who has such a machine. It is a trial build, not a release.

## Start it

Needs `gh` signed in to GitHub, the [Inventor project](https://github.com/Harvi654/Autodesk-Inventor-for-Linux) in `~/inventor-on-linux` (or `L4_PROJECT`), an installed prefix, and room for a copy of it. The prefix is only read. Close every other Wine program first.

    git clone https://github.com/Harvi654/winum winum-trial
    cd winum-trial
    git checkout topic/compatibility-guide
    mkdir -p ~/winum-builds
    export L4_PRODUCT=inventor
    export L4_SOURCE_PREFIX=$HOME/.wine-inventor2027
    bash docs/wine-repro/winewayland-inventor/l4.sh ~/winum-builds step16 wayland gl

`L4_DIRECTORY` puts the copies on another disk. AutoCAD: `L4_PRODUCT=autocad` and its own prefix. The script checks the build, starts the program and prints a summary when it is closed.

**NixOS:** the package is an ordinary x86_64 build and wasn't tried there **[?]**. step16 can't be named in `wineCandidates` as it is: it leaves one patch of patches/series out, and takes others from pull request 14. If the package doesn't run, say so, then we give you the assembled series.

## To be written down once

Scale of each monitor, one or two graphics cards, graphics driver of Inventor (DirectX 11 or 12). The script prints the build, the desktop, the card and its driver: `runtime=` has to be the same number for everybody with step16. If vulkaninfo isn't installed, write the card and the driver down.

If both the card and the compositor are other ones than AMD and KDE, one more run with only one of them different helps a lot, NVIDIA with KDE or AMD with Hyprland. Otherwise nobody can say which of the two makes a difference.

step17 exists too. It has one more correction and **isn't** for this comparison.

## What to look at

| | Do | Look for |
| --- | --- | --- |
| 1 | start, Home, a new part, Home and the part five times | black, scrambled or old pictures. This is the core: OpenGL images shared between processes, never seen with NVIDIA |
| 2 | sketch, rectangle, extrude, a dialog, the menu of the right button | the mouse isn't free, menus at the wrong place, a flash |
| 3 | a dialog open, click on the part | the dialog goes behind |
| 4 | the edge of the model tree, the edges of the window, maximize and back | it doesn't move, a white strip, graphics beside the window. A tiling compositor gives sizes the program didn't ask for |
| 5 | save, close, open again, end, start again | |
| 6 | with DirectX 12: GPU ray tracing on, wait, off | |
| 7 | AutoCAD, if there is one: menus of the status bar, DIM, Delete, Start and a drawing | menus in the middle, a stutter |
| 8 | hide the window and show it, end the program | it comes back, the program ends |
| 9 | after the first document has loaded, don't click | the mouse can be seen |
| 10 | a scale of 1.25 or 1.5, and a second monitor with another one | sizes, blurred, places |

## What to send

The summary the script prints, and a sentence for each row. **Not** the whole logs: they can have names and paths in them. If the program stands still, leave it and run

    sudo python3 docs/wine-repro/winewayland-inventor/hang-report.py FULL-REPORT.txt Inventor.exe

It prints a short report without names. The full one stays with you.

If something is wrong, the same steps with `control` (winum-11.23-2 without the trial) say whether it is new.
