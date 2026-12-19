# Owned popup placement v1

Experimental Wayland driver change based on 144ea4e, after the v3 client
stacking patch. Use scripts/popup-trial.sh NEW_DIR baseline or candidate
to reconstruct the combined 264edca overlay and optionally append this
one patch. Both variants include the same palette fix. Never append
the overlays to the release on the strength of this trial.

See the [measurements](../../../docs/wine-repro/winewayland-owned-popup-placement/README.md)
and [validation page](../../../docs/patches/winewayland-owned-popup-placement.md).
The X11 and virtual KWin comparison uses test-owned-popup.yml. Inspect
both popup logs as well as the comparator. A successful activation check
does not establish physical placement. Independent review is pending.
