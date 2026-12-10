<div align="center">

<img src="docs/brand/winum_wordmark2.png" alt="winum - Fortified Wine for engineering software" width="100%">

<br>

[![Release](https://img.shields.io/github/v/release/Harvi654/winum?label=release&color=A3263C)](https://github.com/Harvi654/winum/releases)
[![Build](https://img.shields.io/github/actions/workflow/status/Harvi654/winum/build-wine.yml?branch=main&label=build)](https://github.com/Harvi654/winum/actions/workflows/build-wine.yml)
![Base](https://img.shields.io/badge/base-vanilla_Wine-A3263C)
[![Tested on Windows](https://img.shields.io/badge/patch_tests-checked_on_Windows_10-2BB673)](docs/patches/README.md)
[![Signed releases](https://img.shields.io/badge/releases-signed_tag_%C2%B7_attestation-8A2BE2)](#checking-a-download)
[![AI-assisted](https://img.shields.io/badge/AI--assisted-disclosed-informational)](#about-ai)
![Used by](https://img.shields.io/badge/used_by-Inventor_%C2%B7_AutoCAD_%C2%B7_SOLIDWORKS-E6A23C)
[![License](https://img.shields.io/badge/license-LGPL--2.1+-blue)](LICENSE)

</div>

<div align="justify">

**winum** is a build of [Wine](https://www.winehq.org/) with fixes for
engineering software: CAD, CAE and the installers and add-ins around them.
It is vanilla Wine plus a small, documented set of patches, built in public
and published as versioned releases.

</div>

*Winum* is how the Romans pronounced *vinum*, wine.

> [!NOTE]
> <div align="justify">
>
> **Status (6 December 2026).** Current release:
> [`winum-11.23-1`](docs/release/winum-11.23-1.md) - Wine 11.23 with 86
> patches: the 80 of [`winum-11.22-3`](docs/release/winum-11.22-3.md)
> plus RichEdit and TOM fixes for Revit's text engine (default tab stop,
> paragraph navigation) and Inventor's text box (target-device
> scrolling), OLE `RevokeDragDrop` across processes (Revit's Home page),
> MSXML `removeAll` (Inventor Content Center filter, Inventor #45), and a
> fix for a Wine 11.23 regression in wineserver's window visibility
> (hidden child windows). Validation: L0 both architectures with
> `--fuzz=0`; L1 and paired L2; L4 in Inventor 2027, AutoCAD 2027 and
> Revit 2027 (2026-12-03); SOLIDWORKS L4 deferred. Every patch in
> `patches/series` has a Wine test that passed on Windows 10 (L1) or a
> recorded reason why not; `scripts/check-series.sh` checks it.
>
> **In progress:** Wayland for AutoCAD and Inventor, the candidate `winex11-unmanaged-before-map`
> (@Lukas10999, PR #11): dark-theme menus of the Vault client.
>
> **Next: Wine 12.0.** Wine 12.0-rc1 (5 December 2026) starts Wine's
> yearly code freeze; the final 12.0 usually follows in January. winum
> does not follow the release candidates: the next release,
> `winum-12.0-1`, is built on the final Wine 12.0. Until then a
> candidate can at most get an apply check on a `test-run/` branch.
> Planned for the move:
>
> - Rebase all patches with `--fuzz=0`; L0 and paired L2 as for every
>   release.
> - `server-restore-ancestor-visibility` is probably no longer needed:
>   12.0-rc1 restores `is_window_visible` in wineserver upstream. If its
>   `user32:dce` test passes on vanilla 12.0, the patch moves to
>   `docs/archive/`.
> - 12.0-rc1 changes how MSI checks whether a patch's transform applies
>   (`check_transform_applicable`): Autodesk's updates (`*_Update.exe`,
>   MSP patches) are installed again on 12.0 - Inventor 2027 and AutoCAD
>   2027.1.1.
> - Upstream fixes in wined3d (AutoCAD and Revit draw with it) and in the
>   common file dialog (comdlg32) are checked in the L4 runs.
> - L4 in Inventor 2027 (DirectX 11 and 12), AutoCAD 2027 and Revit 2027,
>   each compared with 11.23-1 on the same graphics setup.
>
> </div>

## Releases

| Release | Wine | Date | Patches | What it added |
| --- | --- | --- | --- | --- |
| [winum-11.23-1](docs/release/winum-11.23-1.md) | 11.23 | 2026-12-03 | 86 | Revit's text engine and Home page (riched20 TOM, ole32 RevokeDragDrop), Inventor's text box scrolling and Content Center filter (#45), Wine 11.23 regressions: XWayland sketch HUD, hidden child windows (wineserver) |
| [winum-11.22-3](docs/release/winum-11.22-3.md) | 11.22 | 2026-11-25 | 80 | Inventor Nastran 2027 (token integrity, per-user COM classes, HKCR reads, WMI methods, ADODB.Stream text), ClearType font smoothing (@krokosik) |
| [winum-11.22-2](docs/release/winum-11.22-2.md) | 11.22 | 2026-11-23 | 73 | Inventor's Open/Save dialogs (shell32), msxml3 same node (@Lukas10999), AutoCAD Save As crash (ucrtbase) and "Connection Lost" (wineserver) |
| [winum-11.22-1](docs/release/winum-11.22-1.md) | 11.22 | 2026-11-16 | 66 | the 66 patches moved to Wine 11.22 |
| [winum-11.20-2](docs/release/winum-11.20-2.md) | 11.20 | 2026-11-12 | 66 | Import CAD Reference Model (ole32, packager), contributed by @krokosik |
| [winum-11.20-1](docs/release/winum-11.20-1.md) | 11.20 | 2026-11-11 | 62 | the first winum: the Inventor project's series, SOLIDWORKS and MSI fixes |

Every patch of the current series, with the release it came in and the
validation it reached (L0-L5, cross review), is listed in
[docs/patches/README.md](docs/patches/README.md); each has its own page
next to it.

## Who uses it

- [Autodesk Inventor on Linux](https://github.com/Harvi654/Autodesk-Inventor-for-Linux) (2026, 2027)
- [Autodesk AutoCAD](https://github.com/Harvi654/Autodesk-AutoCAD-on-Linux) (2027)
- Autodesk Revit (2027) (not public yet, currently in development, public release planned)
- SOLIDWORKS 2026 on Linux (not public yet, currently in development, public release planned)

The projects download a pinned winum release and check its SHA-256. One
Wine for all of them: a patch that changes a DLL several of them use is
tested in each before it is released (or its test there is recorded as
deferred, see AGENTS.md).

winum is not affiliated with WineHQ, Autodesk or Dassault Systèmes. Wine is
a trademark of the Wine project; Autodesk, Inventor and SOLIDWORKS are
trademarks of their owners and are named here only to say what the build
was tested with. No program of theirs is part of this repository.

## What is in a release

- vanilla Wine `WINE_VERSION` (see `wine/version.env`) with the patches in
  `patches/series`, applied in that order;
- the complete source of exactly that build (`winum-<version>-<build>-source.tar.xz`);
- SHA-256 sums.

Release names are `winum-<Wine version>-<build>`, for example
`winum-11.20-1`. The build number goes up whenever the patches change; a
published release is never replaced.

Every push to `main` builds the series in public (GitHub Actions, "Build
Wine") as a check. A release is made only when the maintainer pushes a
signed tag `winum-<version>-<build>` that matches `wine/version.env`; the
workflow checks the tag's SSH signature against `scripts/allowed_signers`
(to check a tag yourself:
`git -c gpg.ssh.allowedSignersFile=scripts/allowed_signers verify-tag <tag>`),
then builds from the tag and publishes the binary, the source and
a signed provenance attestation. To build it yourself:
`bash scripts/build-wine.sh` (Wine's build dependencies and mingw-w64,
about 10 GB and 1-2 hours).

## Checking a download

Three independent checks, all with standard tools:

```sh
# 1. the file is the one that was published
sha256sum -c winum-11.22-3-x86_64.tar.xz.sha256

# 2. it was built by this repository's public workflow, from the tagged source
gh attestation verify winum-11.22-3-x86_64.tar.xz -R Harvi654/winum

# 3. the tag was signed by the maintainer (in a clone of this repository)
git -c gpg.ssh.allowedSignersFile=scripts/allowed_signers verify-tag winum-11.22-3
```

The projects that use winum pin the release and its SHA-256, so they do not
pick up a new build until it has been tested in them.

## How a patch gets in

Every patch:

1. fixes one problem a real program shows, in one DLL, in the style of
   the surrounding Wine code;
2. comes with a test in Wine's own test suite that fails on vanilla Wine
   and passes with the patch, and whose expected values were measured on
   real Windows;
3. is read in full by a second AI assistant that did not write it (cross
   review) before it goes into `patches/series`;
4. has a short plain-language write-up in `docs/patches/`, with the
   validation level it reached (L0 build … L5 a week of real use); the
   overview of all of them is [docs/patches/README.md](docs/patches/README.md).

Rules for contributors and AI assistants are in [AGENTS.md](AGENTS.md).

## About AI

Most patches here are written with AI assistance (Claude, Codex) and are
marked so. Wine does not accept AI-generated code, so these patches are
**not** sent to Wine. What goes to Wine is bug reports written in words,
with a public test anyone can run.

## License

The patches change Wine, which is LGPL, so they are
**LGPL-2.1-or-later** ([LICENSE](LICENSE)), as is everything else in this
repository unless a file says otherwise. The logo uses outlines of the
fonts Fraunces and IBM Plex Mono (SIL Open Font License 1.1), see
[docs/brand](docs/brand/README.md).
