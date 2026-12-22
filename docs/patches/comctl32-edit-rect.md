# v6 EDIT formatting width

[Boundary measurements](../wine-repro/user32-edit-wrap/README.md#boundary-results-bundle-51103577218)
show a second difference independent of forced line break counting.
An explicit formatting rectangle derived from EM_GETRECT already
accounts for margins. Wine can also reject it based on the previous
line width, preventing the reflow needed to fit that line.

The rect trial uses EDIT_AdjustFormatRect for EM_SETRECT and EM_SETRECTNP
when only the right edge is specified anew inside a borderless wrapping
multiline control. Keep the existing paths for automatic resizing, changed
origins or heights, borders, horizontal scrolling and widths below one
average character. The minimum width is a conservative scope limit,
not a measured Windows threshold. The two messages retain their separate
repaint behavior.

Any application using v6 EDIT in this configuration may see different
line indices, caret positions and scrolling. Check selection and scrolling
after narrowing and widening, including repeated calls and custom margins.
The embedded test checks immediate reflow and width preservation. Native
execution and review remain pending. No change to user32 or font mapping.
