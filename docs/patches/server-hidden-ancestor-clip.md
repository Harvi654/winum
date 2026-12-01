# Hidden ancestor DC clipping

Diagnostic candidate on top of PR #5. Inventor 2027's ISO 4162 Table View
painted over Select starting with Wine 8bc4cedf. Its direct parent
7c722302 drew correctly in L4. The bisect build reuses the release series.

| Runtime | Effective child visibility | Hidden child GetClipBox |
| --- | --- | --- |
| Windows 10 offline VM, 2026-12-01, x86_64 and i686 | false | NULLREGION, empty rectangle |
| Wine 7c722302, both architectures | false | NULLREGION, empty rectangle |
| Wine 8bc4cedf, both architectures | false | SIMPLEREGION, 242 × 156 |

The four measured cases agree (ordinary DC and CS_PARENTDC, one and two
ancestor levels). The synthetic screen pixel stayed green on both Wine
snapshots. The maintainer compared the [good build 46704633499](https://github.com/Harvi654/winum/actions/runs/46704633499)
with the [bad build 46554885468](https://github.com/Harvi654/winum/actions/runs/46554885468)
in Inventor. The Wine API results are in [run 46717126355](https://github.com/Harvi654/winum/actions/runs/46717126355).

The fix restores the ancestor walk at the entry to the server's
get_visible_region(), including the old minimized-parent check. The
strict user32:dce test is in patches/tests-first. L0, Windows L1 of that
test, paired L2 and Inventor L4 are pending.
