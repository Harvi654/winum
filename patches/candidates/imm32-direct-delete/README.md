# Delete reaches the program directly, outside of a composition

A16 of [the consolidation](../../../docs/compatibility/consolidation.md), written by Codex. The patch is the same file as in `wayland-presenter-clean` at
[9b6b87c](https://github.com/Harvi654/winum/tree/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/wayland-presenter-clean), it only has a directory of its own now.
Not in `patches/series`.

With it Delete erases a selection in AutoCAD on Wayland. [A15](../winewayland-delete-translation/README.md) alone did not do that. The trial build step1-a16 has A16 without
A15, to see whether A15 is needed for more than the character that Windows does not make.

## Read before it is taken (Claude, 2026-12-27)

- The marker 0xe001 is what winewayland gives a layout that is not that of a real keyboard: the compositor's input method. So the patch changes only that case, as it says.
- Delete is not special there. ImeProcessKey() says "taken" for every key but Shift, Ctrl, Alt and Caps Lock, and the driver has no ImeToAsciiEx(), so each key is
  posted again as an ordinary message. The program sees VK_PROCESSKEY from GetMessage() for all of them. On Wayland a key that reaches the program was not taken by the input method: that one sits in the
  compositor and keeps its keys. So the general form may be: outside of a composition no key is "taken". **From the source, not measured.** To be measured before that is written: what GetMessage()
  gives on Windows with an input method that is open and has no composition, and the order of keys and committed text on Wayland.
- Open as before: a real input method with an active composition.

<!-- winum-test: l3-only: Needs the input method of a Wayland compositor. -->
