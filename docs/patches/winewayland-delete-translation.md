# Delete activates command input instead of erasing a selection

<!-- winum-test: l3-only: The driver generates character tables from the compositor XKB keymap. Use the native delete-key probe and a real Wayland session. -->

On Windows 10 and 11, x86_64 and i686, MEASURE 307ee07 reported zero
mapping and length for Delete, Shift+Delete and keypad Delete. Neither
unmodified Delete message posted a character. Ctrl+Backspace produced
U+007F. Decimal produced a comma or period. All runs used language 0409.

On metrics c225d00 both architectures posted U+007F for both Delete
messages. Only x86_64 returned U+007F from the direct APIs too. The
i686 discrepancy remains unexplained. In AutoCAD five physical presses
yielded five procedure releases and no observed procedure presses or
translated DEL characters. Focus moved to command input. This does
not identify which API the application uses to classify a key.

Filter only U+007F on VK_DELETE while building normal and Caps Lock
tables. Keep virtual keys, scan codes, other characters and the separate
Num Lock decimal entry intact. No application detection.

Run the delete-key probe from docs/wine-repro/winewayland-delete-translation
on the trial. Then verify selection deletion, typing and editing in
command input on a disposable drawing. Pending validation and review.

## Trial 75d330e, run 50797231003

Both Wayland architectures passed all seven probe controls. AutoCAD
2027 still focused command input and left the selected line intact.
One dedicated press and release produced four down and three up queue
observations, no observed procedure down, one procedure up and no DEL
character. Keep this out of the release series. The translation
difference alone does not explain the application failure.
