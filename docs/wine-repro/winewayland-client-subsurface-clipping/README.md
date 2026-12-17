# Wayland client subsurface clipping

Base `topic/winum-11.23-2` at `144ea4e5aedb584794ced4f9b818ab5baf76158a`
includes local z-order v3 and cursor v4. This is a measurement branch.
The [red sibling on KDE](https://github.com/Harvi654/winum/blob/7e9a28f/docs/wine-repro/winewayland-remote-child-zorder/README.md#physical-rgba8-and-acquire-completion)
extended past its frame. Whether the AutoCAD bottom strip has the same
cause is open. No remote swapchain or CAD installation is needed here.

## Reference

Use `build-measure-bundle.yml` with
`list=docs/wine-repro/winewayland-client-subsurface-clipping/measure.list`.
Verify SHA256SUMS. In a fresh directory on the offline Windows 10 desktop
start `run-measure.bat`. Keep the test uncovered and leave input alone.
Return the two result-client-clip text files and exitcodes.txt.
The regular run advances automatically. With `--step`, press Space after
each printed phase, including the last. Esc or a 60 s step timeout ends
the run as incomplete.

## Geometry and samples

One process creates a black 600×440 popup, a smaller intermediate parent
and an RGBA8 GL child. The child stays 360×280. A magenta 24×24 square at
(12,12) locates the root in compositor captures. On red, a cyan vertical
stripe and a yellow horizontal stripe span source coordinates [80,120).
Their intersection is white. This pattern distinguishes a crop from
scaling the entire image into a smaller destination.

| Phase | Parent x,y / size | Child origin | Swap count |
| --- | --- | --- | --- |
| full | 128,112 / 360×280 | 0,0 | 1 |
| inset | 128,112 / 240×160 | −60,−60 | 2 |
| move-quiet | 240,176 / 240×160 | −60,−60 | 2 |
| shrink-quiet | 240,176 / 160×120 | −60,−60 | 2 |
| shrink-draw | unchanged | unchanged | 3 |
| outside-quiet | unchanged | 200,−60 | 3 |
| restore-quiet | 128,112 / 240×160 | −60,−60 | 3 |
| restore-draw | unchanged | unchanged | 4 |

Read each RGB triplet as RRGGBB. The hit string uses C for the GL child,
P for the intermediate parent, R for the root and ? for other windows.
Both fields use these parent-relative positions with width w and height h:

1. (12,12), (40,12), (12,40), (40,40), (100,100) sample the pattern.
2. (−16,72), (w+16,72), (72,−16), (72,h+16) straddle the four edges
   from outside. (w−12,h−12) is inside the lower right corner.
3. (228,72) probes the displaced child in outside-quiet.

An exit of zero records completion only. Quiet phases request no swap.
Distinguish the old pixels left after a move from the result after redraw.
A dash means unavailable desktop readback. On Wayland use compositor
output independently of GetPixel and hit testing. Windows observations
will supply the reference before any driver change.
