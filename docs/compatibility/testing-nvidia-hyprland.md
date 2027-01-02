# step24 on NVIDIA and Hyprland

[Guide](README.md) · [What of pull request 14 is in it](pr14-used.md) · [Review of step21, and step24](review-step21.md) · [Results on KDE and AMD](baseline.md)

step24 is the newest build. It is right in Inventor 2027 (DirectX 12) and AutoCAD 2027 on KDE Plasma with an AMD card at 100 %. Known and corrected for the next build: the menu of the right mouse button in Inventor [flies in](../../patches/candidates/winewayland-initial-state/README.md). NVIDIA, Hyprland, and other scales were never run with any of them. It contains eleven patches of pull request 14 as they are, and another presenter. This is what is asked of somebody who has such a machine. It is a trial build, not a release.

## Start it

Needs `gh` signed in to GitHub, the [Inventor project](https://github.com/Harvi654/Autodesk-Inventor-for-Linux) in `~/inventor-on-linux` (or `L4_PROJECT`), an installed prefix, and room for a copy of it. The prefix is only read. Close every other Wine program first.

    git clone https://github.com/Harvi654/winum winum-trial
    cd winum-trial
    git checkout topic/compatibility-guide
    mkdir -p ~/winum-builds
    export L4_PRODUCT=inventor
    export L4_SOURCE_PREFIX=$HOME/.wine-inventor2027
    bash docs/wine-repro/winewayland-inventor/l4.sh ~/winum-builds step24 wayland gl

`L4_DIRECTORY` puts the copies on another disk. AutoCAD: `L4_PRODUCT=autocad` and its own prefix. The script checks the build, starts the program and prints a summary when it is closed.

**NixOS:** the package is an ordinary x86_64 build and wasn't tried there **[?]**. step24 can't be named in `wineCandidates`: it leaves one patch of patches/series out, and takes others from pull request 14. This writes a winum tree whose patches/series is the one of step24, 160 patches that apply to Wine 11.23 with --fuzz=0:

    bash docs/compatibility/trial-tree.sh ~/winum-step24

Give it to the flake of the Inventor project as **both** of its Wines:

    --override-input winum path:$HOME/winum-step24 --override-input winum-install path:$HOME/winum-step24

`winum` alone is refused as long as the flake names winum-11.22-3, because step24 is 11.23 and `prefixCompatibility` compares the release. With `winum-install` the layers are built again, and **Inventor is installed again, which takes hours.** If your layers are made with winum-11.23-2 already, `winum` alone is enough: no patch of step24 changes what is in a prefix. The tree was checked, a build with Nix wasn't tried **[?]**. Its version still says 11.23-2. Use a copy of the prefix.

## To be written down once

Scale of each monitor, one or two graphics cards, graphics driver of Inventor (DirectX 11 or 12). The script prints the build, the desktop, the card and its driver: `runtime=` has to be the same number for everybody with the package of step24. If vulkaninfo isn't installed, write the card and the driver down.

If both the card and the compositor are other ones than AMD and KDE, one more run with only one of them different helps a lot, NVIDIA with KDE or AMD with Hyprland. Otherwise nobody can say which of the two makes a difference.

step16 is the reference that everything else is compared with. It is only needed if something is wrong, see the end.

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
| 9 | open a part with a **double click** in the Open dialog, then move the mouse without a click | the mouse can be seen, and nothing is dragged or marked. A button could stay pressed here, and how Hyprland tells of the release was never measured |
| 10 | drag the edge of a window or a panel and let go over another window | one click works at once afterwards |
| 11 | a scale of 1.25 or 1.5, and a second monitor with another one | sizes, blurred, places |
| 12 | the menu of the right button in Inventor, and a click beside it | black all over behind the menu, and it only closes with Escape. [So it is in GNOME](review-step35.md#step35-in-gnome), [why](../wine-repro/winewayland-clear-fullscreen/README.md) |

## What to send

The summary the script prints, and a sentence for each row. **Not** the whole logs: they can have names and paths in them. If the program stands still, leave it and run

    sudo python3 docs/wine-repro/winewayland-inventor/hang-report.py FULL-REPORT.txt Inventor.exe

It prints a short report without names. The full one stays with you.

If something is wrong, the same steps with `step16` say whether it came with the last corrections, and with `control` (winum-11.23-2 without the trial) whether it is new at all.

If the mouse isn't seen in row 9, once more with `export L4_TRACE=cursor`, and send what is printed.
