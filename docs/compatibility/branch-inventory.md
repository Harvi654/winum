# Which winum branches can be retired?

Snapshot of Harvi654/winum on 2026-12-28, before this document. [Cleanup plan, phase C](review-step5.md) · [Repository rules](../../AGENTS.md)

**155 branches. Keep three in the working set.** The 22 redundant names can go after a final check. Another 43 topics need preservation and a decision about their content. The remaining 87 are test records. Reaching three on GitHub requires a maintainer decision about how those records are kept. This review changes no refs other than adding this document to the integration branch.

## Where to work

| Branch | Reviewed tip | Purpose |
| --- | --- | --- |
| `main` | `07518453d4fee732db0b5c94b9ec7f8e9610bd0f` | Protected release history. Keep release tags intact. |
| `topic/compatibility-guide` | `a0ad8347361eb9ab31816bccdfcc8a440dde80c1` | Current Wayland integration including PR #14 work, CAD validation through the step9 build instructions, review, cleanup and Wine 12.0 preparation. Use this branch for the current work. |
| `topic/winex11-unmanaged-before-map` | `3278f18d4818a8926a641f96af95ad49b4bfa78a` | Hold while [PR #11](https://github.com/Harvi654/winum/pull/11) is open. Decide its disposition with the related [PR #3](https://github.com/Harvi654/winum/pull/3), then archive if retired. No new X11 development proposed. |

At the snapshot the integration tip had 157 commits outside main. Main had two outside integration, including the repository name update in PR #16. Reconcile that change before publishing. The third slot can go away after #11 is resolved. For the next release use a short-lived topic only when needed. SOLIDWORKS testing remains experimental in its own project until the [validation plan](../../AGENTS.md#programs-and-their-validation-maintainer-2026-12-28) advances.

**PR boundaries.** All four open PRs target main. #3, [#13](https://github.com/Harvi654/winum/pull/13) and [#14](https://github.com/Harvi654/winum/pull/14) come from forks. Their branches are outside this inventory. In particular #3 and #11 use the same short branch name in different repositories. Preserve the pinned PR #14 revision, attribution and [integration decisions](consolidation.md) independently of branch cleanup.

## 1. Retire first — 22 redundant names

Each tip is an ancestor of main and none is the head or base of an open PR in this repository. This includes the old Claude experiment. Its last change concerns RichEdit. Current work is on the integration branch above. Deleting these names would leave 133 branches. Check live CI, external references and the exact tip again first. A branch named in a historical workflow filter may be needed for rerunning that workflow under the same name.

| Branch | Tip | Last change |
| --- | --- | --- |
| `claude/determined-meitner-hv50wb` | [`ee6165c617`](https://github.com/Harvi654/winum/commit/ee6165c61708a2362bce298329c184f94221fc07) | Measure ITextFont::Reset(tomApplyTmp) sequences on Windows |
| `topic/ci-annotated-tags` | [`a0980c920f`](https://github.com/Harvi654/winum/commit/a0980c920ffcff3c8f3bc1986fca15b8d77c813e) | CI: fetch the annotated tags before verifying the release tag |
| `topic/combase-per-user-classes-measure` | [`b70dc0b1d0`](https://github.com/Harvi654/winum/commit/b70dc0b1d0752eb80ef078bc2438e6504b594f3b) | Record normal and High combase L1 results |
| `topic/d3dcompiler-blob-part-root-signature` | [`f832986181`](https://github.com/Harvi654/winum/commit/f83298618133753bc3d818e1f2014bac61f4e39d) | d3dcompiler root signature: record the v2 L4 in AutoCAD and Inventor |
| `topic/gdi32-control-char-glyphs` | [`fb09e94e98`](https://github.com/Harvi654/winum/commit/fb09e94e9822d78ad6b419bf44e7ef395673bec3) | Control characters in GDI text: the nine characters Windows leaves blank |
| `topic/kernelbase-hkcr-read-measure` | [`d29ad38c9b`](https://github.com/Harvi654/winum/commit/d29ad38c9b6a2aefe8c82dffd02db40f906e3cd2) | Record elevated HKCR class read behavior |
| `topic/l4-graphics-driver` | [`6a910c3f4f`](https://github.com/Harvi654/winum/commit/6a910c3f4fc8dc8dced19e67a83c8de0a02acbb1) | L4: record the program's graphics setup and compare like with like |
| `topic/msado15-stream-charset-measure` | [`71cd531ef9`](https://github.com/Harvi654/winum/commit/71cd531ef9c3631419a5e6000ac9b6cf1cd6c013) | Record the msado15 charset v2 Windows L1 pass |
| `topic/next-release` | [`3785565d29`](https://github.com/Harvi654/winum/commit/3785565d29f93aa11d8d38073d260c5fa819b38a) | Add Lukas10999's msxml3 same-node fix to the next release |
| `topic/readme-status-11.23` | [`d86dae17ea`](https://github.com/Harvi654/winum/commit/d86dae17ea13cf6c6839b9208444ed088ce46c5b) | README: status of winum-11.23-1 and the plan for Wine 12.0 |
| `topic/release-11.22-2` | [`0371d155e7`](https://github.com/Harvi654/winum/commit/0371d155e7ba07ddcca5e64ad1edbc8a4dd94d53) | Promote the AutoCAD timer and UCRT fixes; release notes for 11.22-2 |
| `topic/release-11.22-3` | [`144049983f`](https://github.com/Harvi654/winum/commit/144049983fc2d76cb2406fea5033540ffc64293f) | Record L1 of the combase v4 test on Windows 10 |
| `topic/release-11.23-1` | [`efcdac9f2c`](https://github.com/Harvi654/winum/commit/efcdac9f2c07e73217d12cbd76778fdf5c228b67) | Record the remaining L4 for Wine 11.23: Inventor, AutoCAD, Revit |
| `topic/release-11.23-2` | [`a2b06f9e6a`](https://github.com/Harvi654/winum/commit/a2b06f9e6a70a9285a7b6ebf5c9c54b0f81f1419) | Record the 11.23-2 build and paired urlmon rerun |
| `topic/release-tag-signature` | [`3a979f211c`](https://github.com/Harvi654/winum/commit/3a979f211ce6409900cbd240cae8748e4e309326) | Check the release tag's signature before building a release |
| `topic/token-integrity-level` | [`ce4d904408`](https://github.com/Harvi654/winum/commit/ce4d904408df8320bf7343a5bda664484f13dc19) | Record the per-user class repro under Wine with and without the candidate |
| `topic/vkd3d-release` | [`ad5a5206ab`](https://github.com/Harvi654/winum/commit/ad5a5206ab1f0838959e295821a7909134fc0203) | Release patched vkd3d-proton from a signed tag |
| `topic/wbemdisp-method-invoke-measure` | [`01cb713538`](https://github.com/Harvi654/winum/commit/01cb71353873a22619bbd3b4bb06d1d97aeb8785) | Record the combined Nastran validation |
| `topic/win32u-blank-separator-chars` | [`ce45080afe`](https://github.com/Harvi654/winum/commit/ce45080afe162a3442833512fbf12d6153c7f222) | Record L4 of win32u blank separators v3 |
| `topic/win32u-cleartype-measure` | [`9c44f125ac`](https://github.com/Harvi654/winum/commit/9c44f125ac2a2c4f723366733aafd9039b1b73b2) | Record expanded ClearType L1 on Windows 10 |
| `topic/wine-11.22` | [`17a29c4b7f`](https://github.com/Harvi654/winum/commit/17a29c4b7fb8c5baf55065a556411956ef289c9e) | Record the validation of winum-11.22-1 |
| `topic/winum-11.23-2` | [`144ea4e5ae`](https://github.com/Harvi654/winum/commit/144ea4e5aedb584794ced4f9b818ab5baf76158a) | Include the reviewed foreign cursor fix in the 11.23-2 collection |

## 2. Preserve before retiring — 43 topics

These tips are outside both main and integration. **Outside both** counts commits unreachable from either, including shared history between topics. Do not sum the counts. **Paths** counts changed paths whose final entry matches neither reference, over all paths changed since the branch's merge base with main. The comparison uses the same path, mode and Git object, including deletions. A later rewrite, rename or squash can implement the same fix. These numbers measure history and file differences, not missing fixes.

### Wayland, remote graphics and input (11)

Keep until the reference builds, measurement tools and candidate patches have been mapped to their successors. Start with `topic/winewayland-vulkan-child-clipping`. Its history contains `topic/winewayland-owned-popup-placement` and its last commits also cover the Revit launcher. Check the original AutoCAD reproduction scripts before retiring either. Keep the mapping and reusable tests in the integration branch. Move superseded project material to `docs/archive/` with provenance. Avoid merging an entire historical patch series.

| Branch | Tip | Outside both | Paths | Last change |
| --- | --- | ---: | ---: | --- |
| `topic/win32u-palette-broadcast` | [`540644ebb4`](https://github.com/Harvi654/winum/commit/540644ebb450bed43db185097681221f7468ce65) | 7 | 8/11 | Record paired palette results and the AutoCAD Esc check |
| `topic/win32u-remote-gl-owner-trace` | [`071688bf2d`](https://github.com/Harvi654/winum/commit/071688bf2d3a4889b1439c69f596450eb819e23d) | 4 | 6/6 | Replace the proposed owner lookup probe with its measured outcome |
| `topic/win32u-remote-swapchain-dmabuf` | [`6cfceff3b1`](https://github.com/Harvi654/winum/commit/6cfceff3b18600df15bcc0c5f1012e49224801e3) | 5 | 8/12 | Document the scope of the first Wine 11.23 GL diagnostic |
| `topic/winewayland-cad` | [`78dcf4b3b6`](https://github.com/Harvi654/winum/commit/78dcf4b3b6612909b87a3234c1b40290b9c1a413) | 43 | 12/12 | Reconcile the Wayland CAD timeline with the desktop measurements |
| `topic/winewayland-client-subsurface-clipping` | [`6153cbbfdd`](https://github.com/Harvi654/winum/commit/6153cbbfdd0cbe38f20609663fdb51f68086fe7f) | 24 | 29/29 | Keep activation requests visible across repeated owned popup moves |
| `topic/winewayland-client-subsurface-zorder` | [`f425d1dfa6`](https://github.com/Harvi654/winum/commit/f425d1dfa62e16947699febbc847db7137b2c3b8) | 1 | 2/2 | Align the local Wayland stacking notes with KDE v3 validation |
| `topic/winewayland-foreign-child-surface` | [`07a1e48689`](https://github.com/Harvi654/winum/commit/07a1e4868961271a5519ca86143cc8352db1d0dd) | 6 | 5/5 | Close the obsolete Vulkan copy retest instructions |
| `topic/winewayland-owned-popup-placement` | [`c6c6cd51b3`](https://github.com/Harvi654/winum/commit/c6c6cd51b37eac536543f0b222e22b7fc9375262) | 43 | 63/63 | Record Windows Vulkan child clipping after a parent-only shrink |
| `topic/winewayland-remote-child-zorder` | [`7e9a28f2cb`](https://github.com/Harvi654/winum/commit/7e9a28f2cb1f88e3f8c54b17233b7eb21c0aa192) | 15 | 16/16 | Separate the remote GL control from the clipping and latency evidence |
| `topic/winewayland-vulkan-child-clipping` | [`f86074c9aa`](https://github.com/Harvi654/winum/commit/f86074c9aa4645b622d63f5fd9e6e9b06f1f348d) | 147 | 183/211 | Select Wayland persistently for the Revit trial prefix |
| `topic/winewayland-webview2-research` | [`821187d115`](https://github.com/Harvi654/winum/commit/821187d115415b50146e5816ecdbfc28cfbab603) | 12 | 12/12 | Map Wayland WebView2 findings to the builds that produced them |

### Other investigations, release work and experiments (32)

Compare the remaining paths with shipped patches and tests. Preserve Windows measurements, open work and attribution. Decide the backport policy proposal separately. Keep the offscreen Vulkan experiments available for comparison even if X11 work stops. Review any binary or private material against AGENTS.md before moving files. A commit subject below describes the last change only.

| Branch | Tip | Outside both | Paths | Last change |
| --- | --- | ---: | ---: | --- |
| `topic/autocad-dwg-failfast` | [`a5c0ec0c87`](https://github.com/Harvi654/winum/commit/a5c0ec0c87252c059b4085ac98087eed6f5ba7c7) | 100 | 39/52 | Record the paired UCRT test results |
| `topic/autocad-scm-session` | [`2ae948fd96`](https://github.com/Harvi654/winum/commit/2ae948fd9672d6b3a9579c31a615d8d5e1967c2e) | 118 | 58/75 | Record AutoCAD timer candidate validation |
| `topic/combo-hasstrings-experiment` | [`d35d04110f`](https://github.com/Harvi654/winum/commit/d35d04110ffb0e47fa1e84d27819cb306a8f5607) | 2 | 5/5 | Experiment result: CBS_HASSTRINGS is not the Content Center crash |
| `topic/frame-analysis-dx12-note` | [`3fc4d564d7`](https://github.com/Harvi654/winum/commit/3fc4d564d77a66fd5aa4abd671d5782cf356e52c) | 1 | 1/1 | Record the Frame Analysis browser analysis: DirectX 12 only, not 11.23 |
| `topic/gpu-rt` | [`5edf431cf6`](https://github.com/Harvi654/winum/commit/5edf431cf6bc6f4010af5fad0922847d81e05629) | 1 | 2/2 | Test build: winum series plus PR #3's opengl32 alpha patch |
| `topic/gpu-rt-colorbits` | [`8a37627c4e`](https://github.com/Harvi654/winum/commit/8a37627c4e67d8b72b214c44f1a7193277a9bb13) | 3 | 1/2 | Test build: colour bits candidate v3 |
| `topic/inventor-reference-model` | [`4bc167967a`](https://github.com/Harvi654/winum/commit/4bc167967a49d0d13bd74e76af114c21bc3dbbbf) | 3 | 12/23 | Test build of the series with candidate inventor-reference-model |
| `topic/inventor-wpf-details-measure` | [`10d7b120bf`](https://github.com/Harvi654/winum/commit/10d7b120bffacc88da6628c9a186688ff788f1f1) | 3 | 5/5 | Record the Inventor Details investigation |
| `topic/iphlpapi-adapters` | [`9f8d66a059`](https://github.com/Harvi654/winum/commit/9f8d66a0596998897e241f646ad58a64a0a390a2) | 11 | 41/41 | iphlpapi candidates: record the paired CI run and L4 |
| `topic/msxml3-content-center-stream-measure` | [`5c736d854e`](https://github.com/Harvi654/winum/commit/5c736d854ec3b70d4784480b352becc30cc07705) | 9 | 16/16 | Link and validate the MSXML diagnostic overlay |
| `topic/msxml3-same-node-measure` | [`62fb3dc613`](https://github.com/Harvi654/winum/commit/62fb3dc613a87622214d2f4096d05d3a48a60da3) | 8 | 2/5 | Record MSXML3 same-node L1 and AutoCAD XML checks |
| `topic/msxml3-selection-removeall` | [`9d1c7d94a1`](https://github.com/Harvi654/winum/commit/9d1c7d94a122683d912110f53530d1980d9107b3) | 9 | 10/14 | Record the cross review of msxml3-selection-removeall |
| `topic/ole32-api-measure` | [`75e374cd63`](https://github.com/Harvi654/winum/commit/75e374cd63677a6143fa007dc9b92fa4d7b1fb71) | 3 | 4/4 | Record the three-runtime Ole32 pilot results |
| `topic/ole32-revokedragdrop-cross-process` | [`f923a1da55`](https://github.com/Harvi654/winum/commit/f923a1da55f34c3ec3a4f845813458daef380baf) | 14 | 7/15 | ole32-revokedragdrop-cross-process: record the combined L4 |
| `topic/riched20-default-tab-stop` | [`8a77adbb5b`](https://github.com/Harvi654/winum/commit/8a77adbb5b755c46f1994858444d384ffa51ef03) | 12 | 7/14 | riched20-default-tab-stop: record the combined L4 |
| `topic/riched20-target-device-measure` | [`9707b4d3e3`](https://github.com/Harvi654/winum/commit/9707b4d3e35c4cbf1b8b33204cea17985ead84e5) | 5 | 1/7 | Record the focus round of the target device measurement |
| `topic/riched20-target-device-scroll` | [`04717ba11a`](https://github.com/Harvi654/winum/commit/04717ba11a80eceb96e36ae535e7c6d790362804) | 10 | 8/8 | riched20-target-device-scroll: record the combined L4 |
| `topic/riched20-textrange-expand-paragraph` | [`5ad91f4a20`](https://github.com/Harvi654/winum/commit/5ad91f4a2022184f3dcb014e4c8ad7688ba6dbe2) | 19 | 7/13 | riched20-textrange-expand-paragraph: record the combined L4 |
| `topic/server-hidden-ancestor-paint-measure` | [`db524522e2`](https://github.com/Harvi654/winum/commit/db524522e2ca68de582ddca99ee91d5658669810) | 2 | 3/3 | Create Wine probe prefixes outside the checkout |
| `topic/shell32-autocomplete-measure` | [`efb12ce5d7`](https://github.com/Harvi654/winum/commit/efb12ce5d71ad1de314c24ea12c58da6082069b8) | 25 | 10/18 | Cross review of shell32 autocomplete v2 by a second model |
| `topic/shell32-background-menu` | [`262577057f`](https://github.com/Harvi654/winum/commit/262577057fe9ee490549ed1b56b4a62ce6d8a324) | 18 | 12/21 | Record the Windows L1 results for the New submenu |
| `topic/shell32-label-edit-enter` | [`43693a2f77`](https://github.com/Harvi654/winum/commit/43693a2f7732b089d8d6188e49b84af76944f9ec) | 29 | 21/37 | Cross review of the three shell32 Open-dialog patches by a second model |
| `topic/shell32-parentrelativeforui` | [`2ddfc4d379`](https://github.com/Harvi654/winum/commit/2ddfc4d379019104636a8ea27bfa715c21f04122) | 10 | 7/11 | Promote the Inventor breadcrumb fix to the winum series |
| `topic/user32-enddialog-measure` | [`bd94e56609`](https://github.com/Harvi654/winum/commit/bd94e566091fdd1ce4653410089bf46f818ac794) | 3 | 11/11 | Add a window tree tool for the Content Center comparison |
| `topic/user32-stale-bits-measure` | [`a8469ff3f5`](https://github.com/Harvi654/winum/commit/a8469ff3f517f378e373893da64257badc59d0e0) | 9 | 20/20 | Complete the three-runtime comparison for the frame repaint |
| `topic/vkd3d-rt` | [`0688fe5655`](https://github.com/Harvi654/winum/commit/0688fe565596fc3dd81261b298e8b199a645b811) | 1 | 3/15 | Test build: vkd3d-proton 3.0.1 with long-vector ray payloads as arrays |
| `topic/win32u-cursor-foreign-process` | [`b73a6655a4`](https://github.com/Harvi654/winum/commit/b73a6655a41dbf96252922da57f049f5052a69f1) | 8 | 4/5 | Close the cursor validation handoff with the corrected paired result |
| `topic/wine-backport-policy` | [`630bed1b83`](https://github.com/Harvi654/winum/commit/630bed1b832f65648e45cddb70a44361328400dd) | 1 | 1/1 | Propose attribution rules for Wine backports |
| `topic/winex11-vulkan-offscreen-present` | [`8bae910862`](https://github.com/Harvi654/winum/commit/8bae910862ba32ade7b91f790293883d5aa8603e) | 37 | 30/30 | Review the v7 offscreen Vulkan present candidate |
| `topic/wldap32-winsock-cleanup` | [`7ddf7a0c57`](https://github.com/Harvi654/winum/commit/7ddf7a0c57f4dd1de269d54cda4754460d122bed) | 4 | 6/6 | wldap32-winsock-cleanup: the AutoCAD notes moved to the autocad branch |
| `topic/ws2_32-af-unix` | [`7f6d316fb7`](https://github.com/Harvi654/winum/commit/7f6d316fb70028807cc5b128d582622e68a03711) | 22 | 39/39 | AF_UNIX: record the combined test run and RobotStudio's use of the socket |
| `topic/ws2_32-af-unix-v4` | [`69ccf06f5c`](https://github.com/Harvi654/winum/commit/69ccf06f5cff681000c3200120171121ee62c902) | 34 | 58/58 | Record the revised AF_UNIX v4 CI results |

## 3. Keep as test records — 87 branches

[AGENTS.md](../../AGENTS.md) keeps these as run records and excludes them from merges. Ten tips are already reachable from main. The other 77 are outside both main and integration. Removing the 22 redundant names and eventually retiring the 43 topics still leaves **90 branches** under current policy.

To reach three, the maintainer could explicitly allow archived test refs in a durable, accessible Git archive with a run-to-tip index. Keep existing test refs until the archive has been independently restored, links have been updated and that policy is agreed. Avoid turning test runs into release tags. A Git archive preserves source history. Actions logs, artifacts and PR discussions require separate retention decisions. Preserve only permitted summaries and provenance in the repository.

<details>
<summary>All 87 test records by name, commit and purpose</summary>

| Branch | Tip | In main | Last change |
| --- | --- | --- | --- |
| `test-run/all-1` | [`b68741791a`](https://github.com/Harvi654/winum/commit/b68741791a7e3b55f2b0038294264a02bc5c089a) | No | Test run: the series with every current candidate |
| `test-run/all-2` | [`04ae708057`](https://github.com/Harvi654/winum/commit/04ae7080574a734b63f3870764f5f80d89afe6dd) | No | Test run: the series with every current candidate, second round |
| `test-run/all-3` | [`a9468776f5`](https://github.com/Harvi654/winum/commit/a9468776f5b212c54e0265c14e1f59c0a1d632a8) | No | Test run: every current candidate, third round |
| `test-run/all-4` | [`ef76d8a61e`](https://github.com/Harvi654/winum/commit/ef76d8a61e31e5dace10debd80149ef314cc80fc) | No | Test run: every current candidate, fourth round |
| `test-run/all-5` | [`f5b939778a`](https://github.com/Harvi654/winum/commit/f5b939778abef19c96bd733e6c7a1d821cc995cb) | No | Test run: every current candidate, fifth round |
| `test-run/all-6` | [`e9ba167129`](https://github.com/Harvi654/winum/commit/e9ba167129b80f663e65c35d44152c0ad4d47791) | No | Test run: every current candidate, sixth round |
| `test-run/autocad-dwg-no-combase-1` | [`53ac6932fc`](https://github.com/Harvi654/winum/commit/53ac6932fc470972b80221b4e00fa910c823e895) | No | Build a DWG comparison without the COM stub patch |
| `test-run/autocad-dwg-no-typelib-cache-1` | [`d3d7826d17`](https://github.com/Harvi654/winum/commit/d3d7826d172e9dd42d9019404b4f9224bc9b6182) | No | Build a DWG comparison without the type library cache |
| `test-run/autocad-dwg-startup-patches-1` | [`c5ddcfe12b`](https://github.com/Harvi654/winum/commit/c5ddcfe12b2b518b7fa397970b3f2caa54bdbfed) | No | Build a DWG control with only AutoCAD startup fixes |
| `test-run/batch1-1` | [`56bb9eecaa`](https://github.com/Harvi654/winum/commit/56bb9eecaaa1c76b87249a7400e73e83154459fd) | No | Test run: series with the six batch 1 v2 candidates |
| `test-run/batch1-2` | [`2980aa795b`](https://github.com/Harvi654/winum/commit/2980aa795b4294f4d39e3f7d56c5bd6373960989) | No | Test run: batch 1 candidates with the SCF_WORD v3 candidate |
| `test-run/batch1-3` | [`805372ebda`](https://github.com/Harvi654/winum/commit/805372ebdaa76b9aeefa6bfde86d2720a14a0f85) | No | Test run: batch 1 candidates after cross review |
| `test-run/batch1-4` | [`3e089b219b`](https://github.com/Harvi654/winum/commit/3e089b219b5d826c9f2a41739fb65463dcf0bd0b) | No | Test run: batch 1 candidates with the class flag initialised |
| `test-run/batch1-5` | [`efabe26d5a`](https://github.com/Harvi654/winum/commit/efabe26d5a469b4f024a19ba9ca0f5cf301133fe) | No | Test run: batch 1 candidates with toolbar v4 and textfont v5 |
| `test-run/batch1-6` | [`9262481caf`](https://github.com/Harvi654/winum/commit/9262481caf3f189e9c5849a4a458206c146a7336) | No | Test run: batch 1 candidates with toolbar v5 and textfont v6 |
| `test-run/batch4-1` | [`36b639ef73`](https://github.com/Harvi654/winum/commit/36b639ef7348ff5b55d0c0f8e71e4b75240e26bf) | No | Pair the input components v2 implementation with identical tests |
| `test-run/batch4-2` | [`83d702508d`](https://github.com/Harvi654/winum/commit/83d702508d1c7d6cf340634a961405cf9cfb9ccd) | No | Pair the v3 foreground setup test with explicit coverage gates |
| `test-run/batch4-3` | [`2d2fc9d736`](https://github.com/Harvi654/winum/commit/2d2fc9d7360382b08e5f206f03112af66e6cb256) | No | Pair the v4 component test and report both observation scopes |
| `test-run/batch4-4` | [`ee0773582e`](https://github.com/Harvi654/winum/commit/ee0773582e02308f8368a444b4f909de2c2eab15) | No | Pair the final attachment test adjustment with contextual failure reporting |
| `test-run/candidates-1` | [`d45c5e787e`](https://github.com/Harvi654/winum/commit/d45c5e787e44df287d9e15e087c6ada8935dcbcd) | No | test-run: series with three v2 candidates |
| `test-run/candidates-2` | [`b8d22e647c`](https://github.com/Harvi654/winum/commit/b8d22e647cee2513ab5d744054c1fb121442b6e4) | No | Test run: series with toolbar, parseerror and mouse move v2 candidates |
| `test-run/candidates-3` | [`138490da97`](https://github.com/Harvi654/winum/commit/138490da973bdcf8de93647ae0d2497e874496db) | No | Test run: add actctx and z-offsets v2 candidates |
| `test-run/candidates-4` | [`f5c736a6d1`](https://github.com/Harvi654/winum/commit/f5c736a6d15dade4aef9eae6ecf3575ac59a7aeb) | No | Test run: series with all reviewed v2 candidates |
| `test-run/d3d12-instance-transforms` | [`765f486de9`](https://github.com/Harvi654/winum/commit/765f486de93f8f26eb627fd2bcd7344e00940046) | No | Measure the observed two-slot D3D12 input layout |
| `test-run/d3dcompiler-blob-part-root-signature` | [`f688b14c66`](https://github.com/Harvi654/winum/commit/f688b14c668a2a6c00be47a6a01ed359041ba19c) | No | Pair the d3dcompiler suites again for root signature v2 |
| `test-run/inventor-reference-model-1` | [`8fbc7a7c38`](https://github.com/Harvi654/winum/commit/8fbc7a7c38b8f219c8e853ec9f3c06a76a9d8714) | No | Test run: the series with candidate inventor-reference-model |
| `test-run/inventor-reference-model-2` | [`2ea152370a`](https://github.com/Harvi654/winum/commit/2ea152370a0d16bdd1864a0f594cae2a8dbdd771) | No | Test run: L2 of packager and ole32 for candidate inventor-reference-model |
| `test-run/kernelbase-hkcr-class-reads` | [`fad63d98ce`](https://github.com/Harvi654/winum/commit/fad63d98ce22968f8f2c48caeaef2eb56db72fe4) | Yes | Fold the passing HKCR registry tests into v2 |
| `test-run/l3-shared-20261111` | [`bffbf7920d`](https://github.com/Harvi654/winum/commit/bffbf7920d7446561b82c8fd81be046f565311a1) | Yes | Build shared L3 runtime comparisons in CI and collect desktop results |
| `test-run/msxml3-replacechild-same-node-1` | [`aeb7a59084`](https://github.com/Harvi654/winum/commit/aeb7a59084c3fd84fa6aeaa1f0f16a551abafcb0) | No | Validate the proposed MSXML3 same-node fix on Wine 11.22 |
| `test-run/msxml3-replacechild-same-node-2` | [`e2b2162877`](https://github.com/Harvi654/winum/commit/e2b2162877050b3f061397b93e7f76ba8d2df5cd) | No | Test MSXML3 same-node operations on independent trees |
| `test-run/next-release-1` | [`fa02886cb0`](https://github.com/Harvi654/winum/commit/fa02886cb02b16310d965796ef6e1f52e70d601f) | No | Record the first L4 results of next-release-1 |
| `test-run/release-1` | [`a9c84546fc`](https://github.com/Harvi654/winum/commit/a9c84546fc1f6a3a2cb049053af57ee1085a22aa) | Yes | Promote the 21 validated candidates into the series for winum-11.20-1 |
| `test-run/release-11.22-2` | [`6d82da44d2`](https://github.com/Harvi654/winum/commit/6d82da44d2c2ac8d071f70e57f2c5fd210dde857) | No | Build the 11.22-2 candidates and Windows validation bundles |
| `test-run/release-11.22-3` | [`3331b11ac3`](https://github.com/Harvi654/winum/commit/3331b11ac39014c18896c9025f8b7e7422dbef37) | No | Merge combase test v4 into the release test run |
| `test-run/release-11.23-1` | [`c13ce0935a`](https://github.com/Harvi654/winum/commit/c13ce0935ac5031125d2b1b74ff84765d9c6e2a2) | No | Restore transparent XWayland HUD backgrounds for Wine 11.23 |
| `test-run/release-11.23-1-a` | [`62f4656796`](https://github.com/Harvi654/winum/commit/62f4656796412569e6e5ab8019c2458d453e8284) | No | Keep the confirmation patch in the corresponding source archive |
| `test-run/release-11.23-1-ancestor-visibility-v2` | [`f7f7fa6fb8`](https://github.com/Harvi654/winum/commit/f7f7fa6fb845290116dba079ce950f3da15355d1) | No | Describe the related hardware mouse routing regression |
| `test-run/release-11.23-1-b` | [`93a3c4ec3e`](https://github.com/Harvi654/winum/commit/93a3c4ec3e8c1e3567bd7afc2a7c96e477368f8e) | No | Keep depth-32 X windows transparent before the first paint |
| `test-run/release-11.23-1-bisect-29f5c420` | [`2e486322fd`](https://github.com/Harvi654/winum/commit/2e486322fde1513f7e631611f5128cb79759ff0f) | No | Bisect the ISO 4162 repaint at Wine 29f5c420 |
| `test-run/release-11.23-1-bisect-48bbc671` | [`6219734a3d`](https://github.com/Harvi654/winum/commit/6219734a3dc3f518353689a554056675afde2ced) | No | Bisect the ISO 4162 repaint at Wine 48bbc671 |
| `test-run/release-11.23-1-bisect-69ec7062` | [`12eb9fbf0e`](https://github.com/Harvi654/winum/commit/12eb9fbf0e3c3698e5c5dff5aeff16389c65879f) | No | Bisect the ISO 4162 repaint at Wine 69ec7062 |
| `test-run/release-11.23-1-bisect-7c722302` | [`b3cae5b9cf`](https://github.com/Harvi654/winum/commit/b3cae5b9cfa01b83e32484e87680d602aa7cdc37) | No | Bisect the ISO 4162 repaint at Wine 7c722302 |
| `test-run/release-11.23-1-bisect-8bc4cedf` | [`1a02c9962a`](https://github.com/Harvi654/winum/commit/1a02c9962a9ae94f8f3ffda6fea428878faf0958) | No | Bisect the ISO 4162 repaint at Wine 8bc4cedf |
| `test-run/release-11.23-1-bisect-930d6bc5` | [`29f8dd7bab`](https://github.com/Harvi654/winum/commit/29f8dd7babe86613a3820d8b08e74d460cc95b56) | No | Bisect the ISO 4162 repaint at Wine 930d6bc5 |
| `test-run/release-11.23-1-hidden-ancestor-clip` | [`b5f7ef8f24`](https://github.com/Harvi654/winum/commit/b5f7ef8f24dfa9b742339ba8c6c6f2de71a6dc53) | No | Restore ancestor visibility checks for window DC clips |
| `test-run/release-11.23-1-hud-l3` | [`5e96696797`](https://github.com/Harvi654/winum/commit/5e966967979827105c2b7678e334081de7211f5d) | No | Provide fullscreen window management to the CI desktop |
| `test-run/release-11.23-1-old-series` | [`88cb65396b`](https://github.com/Harvi654/winum/commit/88cb65396b3a075d28c9025f8b62ea4ef1d4e656) | No | Build Wine 11.23 with the original 80-patch series |
| `test-run/release-11.23-1-revert-94caeaf7` | [`3408a9475d`](https://github.com/Harvi654/winum/commit/3408a9475d678178d0c253abed1adb8ee5f7c1f9) | No | Build a diagnostic Wine runtime reverting 94caeaf7 |
| `test-run/release-11.23-1-revert-c9afae15` | [`3cf18c3b74`](https://github.com/Harvi654/winum/commit/3cf18c3b74fd896d637b1c09a2078b7f91962d48) | No | Build a diagnostic Wine runtime reverting c9afae15 |
| `test-run/release-11.23-1-revert-d1958477` | [`05db2abc74`](https://github.com/Harvi654/winum/commit/05db2abc7472a526b92a74756d4f52de8dc17b6d) | No | Build a diagnostic Wine runtime reverting d1958477 |
| `test-run/release-11.23-1-xstate` | [`74efcdc57f`](https://github.com/Harvi654/winum/commit/74efcdc57fc0f0d9b1495690840f314220e03004) | No | Compare Wine 11.23 exception tests on the same runner |
| `test-run/release-11.23-2` | [`ddfe011b1a`](https://github.com/Harvi654/winum/commit/ddfe011b1a1d4c7723d51a022c6d6f1ed74d7a8f) | No | Run the paired regression suite for the 90-patch collection |
| `test-run/robotstudio-codemeter` | [`1cbd224a72`](https://github.com/Harvi654/winum/commit/1cbd224a722cafa95649cd423e2903ed92a7698c) | No | Test run for RobotStudio: AF_UNIX and iphlpapi candidates together |
| `test-run/series-1` | [`64a7d68fb0`](https://github.com/Harvi654/winum/commit/64a7d68fb0633e8427434e5d025840dc1cc27d48) | Yes | CI: paired L2 of the whole series and an L1 bundle for Windows |
| `test-run/series-2` | [`55671f0c81`](https://github.com/Harvi654/winum/commit/55671f0c81e68fa84782e59690c1d329f6be3790) | Yes | test-series: one job per variant and test group |
| `test-run/series-3` | [`d920b73445`](https://github.com/Harvi654/winum/commit/d920b73445760f199880ef509fb77f8b2d1b1752) | Yes | L2 of the whole series: first complete run, read |
| `test-run/series-4` | [`793018985d`](https://github.com/Harvi654/winum/commit/793018985df1b5eb713b45b40ab2e49cd7842db2) | Yes | compare-tests: show the failure message of each new failure |
| `test-run/server-cross-thread-killtimer-1` | [`bab5ef9726`](https://github.com/Harvi654/winum/commit/bab5ef9726c1138ffbe95f0272a35a571c130d4f) | No | Run paired KillTimer regression suites on the release staging base |
| `test-run/shell32-autocomplete-responsive-1` | [`dca2338717`](https://github.com/Harvi654/winum/commit/dca233871717cb53f1edbcef48f5f0db76c514be) | No | Isolate filesystem test state in the shell32 pairing |
| `test-run/shell32-autocomplete-responsive-2` | [`48bc33ef77`](https://github.com/Harvi654/winum/commit/48bc33ef770fdae3a0b7e9aabb99207de4e7c45d) | No | Build shell32 autocomplete v2 with the full winum series |
| `test-run/shell32-background-menu-1` | [`5ef7578227`](https://github.com/Harvi654/winum/commit/5ef7578227182aa80cca9e0e9bd7932d5522594c) | No | Build and validate the shell32 background menu candidate |
| `test-run/shell32-background-menu-2` | [`aa3632d8eb`](https://github.com/Harvi654/winum/commit/aa3632d8eb2fd58fc939176c6894a88a22816e57) | No | Build and validate the filesystem background menu restriction |
| `test-run/shell32-label-edit-enter-1` | [`c440f0e598`](https://github.com/Harvi654/winum/commit/c440f0e598979c68119e73056d9e6f38ee4af4e9) | No | Build and validate the New Folder Enter candidate |
| `test-run/shell32-parentrelativeforui-1` | [`02542127c2`](https://github.com/Harvi654/winum/commit/02542127c2e5ce5e854018da35371f492067611e) | No | Declare the shell32 validation job steps |
| `test-run/tests-first-1` | [`dce0adec61`](https://github.com/Harvi654/winum/commit/dce0adec6103cd3f83c4316ab009101956ea966c) | Yes | urlmon zones measured on Windows; tests-first for test runs |
| `test-run/tests-first-2` | [`7727d18e7d`](https://github.com/Harvi654/winum/commit/7727d18e7d6aeac770387b357e752f23c2f6f102) | Yes | test-series: print the tests-first failures of each side |
| `test-run/token-integrity-level-1` | [`c2057d8d53`](https://github.com/Harvi654/winum/commit/c2057d8d5389aa7bd9fb703556a4177d1b61408d) | No | Run paired suites for the token integrity candidate |
| `test-run/toolbar-v2` | [`9576713b2b`](https://github.com/Harvi654/winum/commit/9576713b2bcf4cc5fc93841f24f32b95bdfca869) | No | test-run: series with the toolbar setrows v2 candidate in place of v1 |
| `test-run/vkd3d-proton-3.0.1-winum-1-trace` | [`aef46ab384`](https://github.com/Harvi654/winum/commit/aef46ab384a0ed5e5eb48b198a94ee06933623d6) | No | Handle lazy D3D12 initialization in the trace instructions |
| `test-run/vkd3d-proton-301-d3d12-replies` | [`6525efbc96`](https://github.com/Harvi654/winum/commit/6525efbc96d5f337fc23da757c059e378b6dca48) | No | d3d12-replies: all capability overrides leave one bolt |
| `test-run/vkd3d-proton-301-input-layout` | [`6b3cd70996`](https://github.com/Harvi654/winum/commit/6b3cd709961a71f1e94b83d039dddb856fb57249) | No | Record the bolt pipeline layout and parsed VS signature |
| `test-run/vkd3d-proton-301-vs-signatures` | [`ad1ad422a5`](https://github.com/Harvi654/winum/commit/ad1ad422a558a55b0d014a0b85adeed5a5aaa032) | No | vs-signatures: format support answers on Windows and under Wine |
| `test-run/vkd3d-proton-master-55a2e43b` | [`5a9e9f4e36`](https://github.com/Harvi654/winum/commit/5a9e9f4e3609a0047a8d98b900060359ab37b55a) | No | Record the final DX12 bolt memory checks |
| `test-run/win32u-blank-separator-chars` | [`181d23ecde`](https://github.com/Harvi654/winum/commit/181d23ecde95d812ae3fc8b1b205f830dd6b0041) | No | Accept spaces in START_TEST when listing the declared units |
| `test-run/win32u-font-smoothing-1` | [`b0c37dd380`](https://github.com/Harvi654/winum/commit/b0c37dd3809784a1f6e9cd089471801ec8a2d6ea) | No | Pair the ClearType candidate with the release baseline |
| `test-run/win32u-font-smoothing-2` | [`d25fb9e7e4`](https://github.com/Harvi654/winum/commit/d25fb9e7e41ff28ca86adcd137e2d159855ed392) | No | Pair the v2 font candidate against the release baseline |
| `test-run/win32u-vulkan-offscreen-present-wait` | [`75e1fe3e5a`](https://github.com/Harvi654/winum/commit/75e1fe3e5ad472500d7c4ebbc0aa40d69bb2b387) | No | Present wait v7 on this test run |
| `test-run/wine-11.22-1` | [`3c54dbd59f`](https://github.com/Harvi654/winum/commit/3c54dbd59faf77822fef97298f887eef78ce3909) | Yes | Move to Wine 11.22 (test build, winum-11.22-1) |
| `test-run/winex11-unmanaged-before-map-1` | [`38144906f6`](https://github.com/Harvi654/winum/commit/38144906f6da9a54b2534838377673f2c51c2d60) | No | Test run: series plus winex11-unmanaged-before-map |
| `test-run/winum-11.23-2-cursor-foreign-process` | [`9b01d21330`](https://github.com/Harvi654/winum/commit/9b01d213307cfbadc63f0d2097c8000a6861ea18) | No | Apply the shared cursor test before the trial series |
| `test-run/winum-11.23-2-trial` | [`07e6450c9f`](https://github.com/Harvi654/winum/commit/07e6450c9fef05b81bbb79f2da3d9dc62d820ebb) | No | Trial build of winum-11.23-2 for the win32u L4 |
| `test-run/winum-11.23-2-vkwait-trial` | [`85c9b06e97`](https://github.com/Harvi654/winum/commit/85c9b06e9760219887fb467744cd3af49888866b) | No | Present wait v7 on this test run |
| `test-run/winum-11.23-2-wayland-zorder-trial` | [`b53a2d860d`](https://github.com/Harvi654/winum/commit/b53a2d860d4e3035aca21a4b5e706bc3008d9a86) | No | Take the main-process exit check of the z-order gate from the candidate topic |
| `test-run/wldap32-winsock-cleanup-1` | [`731d3956ca`](https://github.com/Harvi654/winum/commit/731d3956caa6358e8ed7e6a7d266a26dc456f301) | No | Test run: L2 of ws2_32 and wldap32, L1 bundle of ws2_32:sock |
| `test-run/ws2_32-af-unix-v4-1` | [`c3fc0290fb`](https://github.com/Harvi654/winum/commit/c3fc0290fb4a768fe3af6dfdf57276341d6d1874) | No | Stage AF_UNIX v4 address and file metadata fixes |
| `test-run/ws2_32-af-unix-v4-2` | [`36b088f1e2`](https://github.com/Harvi654/winum/commit/36b088f1e2fde75ad42e4599b5693ca851b52337) | No | Preserve the connected state during deferred AF_UNIX completion |

</details>

## How to verify and preserve the history

The inventory covers remote heads only. It excludes local branches, fork heads, tags and GitHub's synthetic PR refs. I checked the full commit graph, branch tips, open PRs, differing paths and branch references in workflows and scripts. External consumers and local checkouts may still use the names. The snapshot does not certify any patch for release.

Before cleanup, run the following in a fresh private directory. Keep the bundle, checksum and source manifest in durable storage with a second copy. This creates no remote changes.

```bash
set -eu
git clone --bare https://github.com/Harvi654/winum.git source.git
git -C source.git bundle create "$PWD/winum.bundle" --branches --tags
git -C source.git bundle verify "$PWD/winum.bundle"
sha256sum winum.bundle > winum.bundle.sha256
sha256sum -c winum.bundle.sha256
git clone --bare winum.bundle restored.git
git -C restored.git fsck --full --no-dangling
for repo in source restored; do
    git -C "$repo.git" for-each-ref --format='%(refname) %(objectname)' refs/heads refs/tags > "$repo.refs"
done
diff -u source.refs restored.refs
```

A rehearsal restored all 155 branch tips and eight tags exactly and passed Git's integrity check. The rehearsal was temporary and predates this document. Make a fresh archive at cleanup time. Keep a separate record of the pinned fork revision if it is outside those heads and tags.

For each proposed retirement, compare the live remote SHA with the linked tip. Stop on any change. Check open PRs again, including their head repository, then inspect active runs and any scripts that fetch by name. In a fresh bare clone, the following read-only checks take a branch name without the remote prefix.

```bash
branch=topic/ci-annotated-tags
git -C source.git rev-parse "refs/heads/$branch"
git -C source.git rev-list --count "refs/heads/$branch" ^refs/heads/main
git -C source.git log --oneline "refs/heads/$branch" ^refs/heads/main ^refs/heads/topic/compatibility-guide
git -C source.git diff --stat "main...$branch"
gh pr list --repo Harvi654/winum --state open --json number,headRepositoryOwner,headRefName,baseRefName
```

For section 1 the count against main must still be zero. For section 2 record the disposition of each outstanding change before removing a name. For section 3 keep the run record under the agreed policy. Only the maintainer retires branches, with an exact expected tip for each operation. Never apply a wildcard deletion.
