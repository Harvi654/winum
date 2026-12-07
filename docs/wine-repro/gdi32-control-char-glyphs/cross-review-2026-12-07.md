# Cross-review of win32u blank separator characters

Date: 2026-12-07. Reviewer: Codex. Candidate author: Claude. Reviewed
`topic/win32u-blank-separator-chars` at `b0772c5`, patch SHA-256
`93d481655ddab10e70329ad5a9fbd9171902c7c9f3cc4f5673bb125f5e4960f4`.
Reviewed test-run commit `532cb79`. Source references below use the
Wine 11.23 upstream line numbers unless they refer to a winum file.

**Verdict:** no P1. The ordinary DIB path addresses the reported box and
the implementation preserves the cell advances. Fix the fallback-cache
key and the test's error handling, and require the advertised suite
coverage before using the paired run as L2 evidence. L0/L2 and Inventor
L4 remain pending. Keep the candidate outside `patches/series`.

## Material reviewed

Read in full: the candidate patch (header, gdi32 test and three win32u
hunks), candidate README, patch page, reproducer README (all three
Windows measurement rounds), `control-char-measure.c`, the L1 build
script, the dedicated test-run workflow and the exclusion diff in
`test-series.yml`. Read `AGENTS.md` and the relevant series hunks for
negative MAT2 and font smoothing. Inspected full text-rendering and
cache functions around the affected win32u paths. Skimmed other callers
and driver paths only where they establish routing or layout, and
inspected test enumeration and comparison. Did not examine Microsoft
binaries or internals.

## Findings

1. **P2 — A fallback can cache a separator's blank bitmap under another
   character.** The new predicate uses the request (`indices[0]`), but
   the fallback loop changes `index` before insertion. If an outline
   request fails and character 0 or space succeeds, the code tries to put
   the blank result in that fallback's character slot. A future direct
   request for the fallback can then read the blank entry. Conversely,
   if that slot is populated already, `add_cached_glyph` returns the old
   entry and this separator can draw its ink. Ordinary missing Tahoma
   characters resolve to glyph 0 inside the font backend, without
   requiring an outer retry. The edge is inferred from the source,
   conditional on the explicit `GDI_ERROR` fallback. Cache the
   separator's empty result under its original character, while retaining
   the successful fallback metrics. Test the fallback path first if it
   can be forced deterministically. Sources: candidate patch lines
   130–135, `dibdrv/graphics.c:624–657,745–807`, `font.c:3758–3803`.
2. **P2 — A failed draw can count as a successful blank case.**
   `text_out_ink` clears the DIB and ignores the `ExtTextOutW` return
   value. A rejected separator draw produces zero ink, so the positive
   controls do not establish that the blank calls succeeded. The test
   also proceeds after a failed `CreateDIBSection`, can write via an
   invalid `bits` pointer and can pass an uninitialized face buffer to
   `strcmp` after a failed `GetTextFaceA`. Check creation, selection and
   face-query success before using the outputs, retain the substitution
   skip and assert the draw status separately from ink. Repeat L1 and
   paired L2 for the revised test. Sources: candidate patch lines 33–42,
   59–83 and 95–105.
3. **P2 — Paired CI can certify partial coverage.** The comparison
   requires both font units and equal key sets. The enumeration script
   silently skips a missing executable or failed enumeration. If both
   jobs omit the same neighboring suite or architecture, comparison can
   still go green. Require a completed, identified unit set for each
   requested suite and architecture (or fail at enumeration), in
   addition to the current checks. The `-10` delta is a sensible
   candidate discriminator once coverage is established. Sources:
   `.github/workflows/test-win32u-blank-separator-chars.yml:21,83–102`
   on `532cb79`, `scripts/test-series.sh:130–164`.
4. **P3 — Qualify the conformance claim and name the actual workflow.**
   The measurements establish the ink result for the selected faces
   in these DIB calls on Windows 10. U+2028 is a useful contrast with
   U+2029. CR advances are supported by the reported extent
   measurements, but the ink test does not measure the position of a
   following character for all nine. Windows advance widths varied
   across runs. Describe the Wine behavior as preserving its existing
   advance, and scope the Windows observation to the measured fonts
   and path. Round 1 already records a selected Segoe UI glyph for CR,
   so missing-glyph language must allow mapped characters. The
   candidate README names the generic workflow and group g2, whereas
   the branch exclusion routes new pushes to the dedicated workflow.
   Sources: candidate patch lines 8–25, patch page lines 16–29 and
   55–60, reproducer README rounds 1–3, candidate README lines 51–55.

## Source assessment

- **Drawing dispatch (inferred).** `NtGdiExtTextOutW` dispatches via
  `pExtTextOut` (`font.c:5829,6060`). DIB DCs enter
  `dibdrv_ExtTextOut`, then `render_string`. A cache miss invokes
  `cache_glyph_bitmap` and a hit reuses the result
  (`dibdrv/graphics.c:833–861,897–938`). A window surface has a DIB
  driver below `windrv`, which locks the surface and forwards the
  call (`dibdrv/dc.c:681–698,734–744`). The null driver's mono and
  fallback paths use `get_glyph_bitmap` and draw only when it supplies
  image bits. Its AA path uses the same helper for the image extents
  and delegates bitmap drawing to `render_aa_text_bitmapinfo` →
  `render_string` (`font.c:5523–5557,5640–5745`,
  `dibdrv/graphics.c:865–891`).
- **Other output backends (inferred).** XRender has its own outline
  lookup and renderer for X drawable DCs
  (`winex11.drv/xrender.c:1032–1055,1303–1350`). X11 windows using DIB
  surfaces take the window route above. BeginPath uses native outlines
  rather than either bitmap helper (`win32u/path.c:1523–1549`). WMF/EMF recording
  captures text, with EMF playback dispatched to its target DC
  (`gdi32/text.c:964–968`, `win32u/emfdrv.c:356`,
  `gdi32/enhmetafile.c:1257–1283`). PostScript has its own renderer
  (`wineps.drv/text.c:132`). These are outside the measured DIB scope.
- **Metrics, clipping and layout (inferred).** The new empty
  rectangles contribute no ink bounds because `add_bounds_rect`
  discards them (`ntgdi_private.h:606–614`). The null driver's AA
  scratch rectangle can shrink or become empty. Background fills,
  text alignment, decorations and public metric paths remain in
  their existing code. DIB and null driver loops still use supplied
  `dx`, both `ETO_PDY` components or cell increments. Clipping is
  applied to the remaining ink. The listbox's normal text path calls
  `ExtTextOutW`, as do `DrawTextW` and tabbed runs. Plain text paths
  in comctl32, such as listview labels and treeview text, inherit the
  bitmap behavior. Their layout still uses public extents or explicit
  tab stops. The edit control also has a shaped `ScriptStringOut`
  path. No callers of the two private bitmap helpers outside these
  drawing paths were found. Sources: `win32u/font.c:5523–5557,
  5613–5745,5796–6060`, `user32/listbox.c:700–713`,
  `user32/text.c:1019,1320–1408`, `user32/edit.c:2183,2266`,
  `comctl32/listview.c:4767`, `comctl32/treeview.c:2744`.
- **Glyph-index isolation (inferred).** Cache lookup and insertion use
  distinct `GLYPH_WCHAR` and `GLYPH_INDEX` tables. A character
  result cannot populate a glyph-index entry, even with numeric index
  0. Font keys include normalized LOGFONT, world-to-viewport
  transform and AA format, so changing those selects a different
  entry. The patch adds no cross-font state. A matching LOGFONT with
  a newly resolved physical face has the pre-existing font-cache
  lifetime behavior. Plain LTR bypasses shaping; RTL and complex
  text can reach win32u as glyph indices, which are outside the
  separator rule. Uniscribe's `ScriptTextOut` sends glyph indices for
  sfnt glyph output and `ETO_IGNORELANGUAGE | ETO_PDY`; character
  output, when requested, keeps the normal character behavior. GCP
  reordering and shaping code are untouched. Sources:
  `dibdrv/graphics.c:520–657`, `gdi32/text.c:407–444,956–997,
  1165–1250`, `gdi32/uniscribe/usp10.c:3564–3612`.

## Test and rules assessment

- The standalone Windows count is 18: one DIB check, six positive
  glyph/character ink checks, nine blank checks and two Pan checks.
  The source uses strict `ok()`, asserts ink only and avoids the
  varying widths. A clean face substitution skips before drawing.
  It leaves default quality in place. Zero-versus-nonzero ink and
  the paired Pan comparison avoid exact cross-machine pixel counts.
  The L1 result directly covers the reported VM settings. The
  font-smoothing series patch selects the underlying AA flags and
  tests its own matrix. That matrix does not run this new case
  across all smoothing settings. DIB blanking happens before bitmap
  conversion, independently of format (inferred). The negative MAT2
  series patch in this revision adds a separate gdi32 test; its test
  invokes the public outline API. The candidate invokes the existing
  outline API and modifies only its local drawing metrics.
- The L1 AWK selects the added test bodies and stops before the
  surrounding font test. The standalone wrapper calls the same
  function as `START_TEST(font)` in Wine. The paired workflow keeps
  the same gdi32 test hunk in both jobs and strips the three win32u
  hunks from baseline. The test-run patch is byte-identical to the
  topic candidate. The generic push exclusion applies only to this
  test-run branch. The candidate changes one implementation DLL
  with its API test in gdi32. Header attribution, license, local
  scope and Windows-versus-Wine rationale are present. No copied
  Microsoft text was identified in the reviewed sources. These
  findings do not establish code provenance beyond the supplied
  source and the measurement record.

## Validation recorded by this review

- **VERIFIED (maintainer's Windows evidence):** the reported standalone
  L1 run on Windows 10 19045.6466 has 18 checks per architecture, zero
  failures, todos and skips. The VM was not run by this reviewer.
- **VERIFIED (local apply and cross-build):** full topic series and
  both forms of the candidate apply with `--fuzz=0` to the official
  SHA-256-verified Wine 11.23 tarball. Built both standalone L1 test
  executables with MinGW and checked the L1 script with `bash -n`.
- **VERIFIED (local published baseline):** the extracted standalone
  x86-64 test on published winum-11.23-1 reported 18 checks, ten
  failures (the nine separators and the Pan comparison), zero skips.
- **VERIFIED (local paired x86-64):** built both Unix `win32u.so`
  variants and both architecture builds of Wine's complete
  `gdi32_test.exe` from the official 11.23 source with the topic
  series. The baseline included the candidate test hunk. The
  candidate added only the win32u hunks. Ran the identical test
  executable in two copies of the published winum-11.23-1 runtime
  with each respective rebuilt `win32u.so`, using separate prefixes.
  The `font` unit reported 75,620 checks on each side, 49 todo and 76
  skips on each, with failures **10 → 0**. All ten baseline failures
  were the nine separator checks and the Pan comparison. The
  standalone test on the same pair also went **10 → 0**, with 18
  checks and zero skips per side. The local build enabled FreeType
  and disabled X11, Wayland and Vulkan, with fontconfig headers
  unavailable. This is a targeted comparison and does not stand in
  for the CI build or the full L2 matrix.
- **UNVERIFIED (local i386):** the 32-bit test executable did not
  start in either runtime's default prefix. Retrying in new
  `WINEARCH=wow64` prefixes ended with exit 139 on both sides before
  the test summary. No local i386 test result.
- **PENDING:** paired CI [47902792427](https://github.com/Harvi654/winum/actions/runs/47902792427)
  was in progress when checked. L4 is pending for Inventor 2027
  Application Options on DirectX 11 and 12. In particular the
  Inventor result and non-DIB paths cannot be inferred from L1.

## v2 cross-review (2026-12-07)

Reviewer: Codex. Reviewed the full diffs from v1 to topic `b03cd1a`
and test-run `0423e4d`, plus the subsequent topic status updates
through `a1cd3ac`. **Verdict: no P1. The cache issue is fixed. Test
setup and CI coverage still have the gaps below.**

1. **P2 cache key — fixed (source review).** The DIB branch restores
   `index = indices[0]` only when blanking a character. The empty
   glyph keeps metrics from the successful outline lookup and reaches
   `add_cached_glyph` under the requested character. Other characters
   and glyph-index draws keep the v1 lookup and insertion behavior.
   The fallback corner was checked by tracing the source.
   Candidate patch lines 145–161, Wine `dibdrv/graphics.c:745–807`.
2. **P2 test calls — partial.** A failed `ExtTextOutW` now fails an
   assertion, even if the buffer stays blank. DIB creation failure
   returns before using the bits. Font creation and face query now
   also have assertions, and the face buffer is initialized. Both
   `SelectObject` returns remain unchecked. A failed bitmap selection
   leaves drawing on the previous bitmap while the test reads the
   DIB it allocated. A failed font selection may use the previous
   font. Check both selections and unwind before drawing, and keep the
   unavailable-Tahoma skip for a successful face query reporting a
   different face. Candidate patch lines 43–54 and 71–101.
3. **P2 paired coverage — partial.** The compare job now rejects a
   missing suite/architecture and requires seven named gdi32/user32
   units per architecture. The identical test hunk and exact ten-failure
   delta are retained. The runner can still silently omit a unit on
   both sides, and the compare job accepts it if it is outside those
   seven and another unit of its suite ran. Confirmed with synthetic
   comparison inputs: removing all i386 comctl32 results or the
   required i386 gdi32 `dib` unit is rejected, but removing only
   i386 comctl32 `listview` from both sides passes. Require the complete
   expected unit set or validate enumeration against the built test
   manifest. If the intended gate is a targeted subset, name that
   scope explicitly and do not claim full-suite L2. Workflow lines
   87–112 at `0423e4d` and `scripts/test-series.sh:130–164`.
4. **P3 wording — partial.** The patch header now scopes the
   measurement to the seven fonts on a 32-bit DIB, distinguishes CR
   extent from ink and names mapped CR in Segoe UI. The candidate
   README now points to the dedicated workflow. The patch page still
   says fonts lack a CR glyph, then names the Segoe UI exception, and
   still uses “in every font” and “in any font.” Scope both paragraphs
   to the measured faces. The candidate README's v2 section should
   also identify its 75,620-check local comparison as v1 evidence.
   Patch page lines 17–27 and 57–64, candidate README lines 66–77.

The patch changes only the cache key, test assertions/setup and
header wording. The null-driver and private-header hunks, L1 builder,
production series and generic workflow exclusion are unchanged from
their respective v1 branches. The test-run copy matches the topic
patch byte for byte. Cross-built the v2 standalone test on both
architectures and checked the L1 script syntax. The topic records
the maintainer's v2 Windows L1 result (37 checks each, no failures or
skips). This review did not rerun Wine or Windows. Paired L0/L2
[47911144946](https://github.com/Harvi654/winum/actions/runs/47911144946)
was in progress when checked. Inventor L4 is pending.

## v3 cross-review (2026-12-07)

Reviewer: Codex. Read the full revision diffs for topic `4021906`,
test-run `aa2f5cd` and the L1 status update `9b701bd`.
**Verdict: both remaining P2 issues are resolved. No new P1 or P2.**

- **P2 SelectObject checks — fixed.** Both bitmap and font selection
  now have a strict `ok(old_* != NULL)`. A failed selection fails the
  test even if the subsequent ink checks happen to pass. The test
  continues after a selection failure, so it can also emit secondary
  ink diagnostics. Early cleanup would make those failures easier to
  read (P3). Candidate patch lines 89–103.
- **P2 unit coverage — fixed.** Each job records the `START_TEST`
  units from its patched Wine source. The compare job requires both
  manifests to agree and both result sets to match the manifest for
  both architectures. Existing completion and failure checks remain.
  I ran the workflow's manifest and comparison code locally. The
  manifest matched the test units from the four Wine 11.23 test
  makefiles (69 units, 138 architecture/unit pairs). The comparison
  accepted complete synthetic reports and rejected reports that both
  omitted `comctl32.i386.listview`. Workflow lines 61–79 and 101–136.
- **P3 wording — mostly fixed.** The symptom analysis and bug report
  draft now limit the Windows ink claim to the seven measured fonts
  on a 32-bit DIB. The patch page still opens with a blanket statement
  that fonts lack a CR glyph, then correctly describes the Segoe UI
  exception. The candidate README also still leaves the 75,620-check
  local result ambiguous in its v2 section. Label that result as v1
  evidence. Patch page lines 17–26 and 57–65, candidate README lines
  66–77.

The win32u implementation hunks are byte-identical to v2. The patch
changes only the two assertions and their revision note. The topic and
test-run patch files match exactly. The L1 builder, production series
and generic workflow exclusion are unchanged. Both v3 standalone L1
executables cross-built locally. The topic records 39 passing Windows
10 checks per architecture, with no todos or skips. This review did not
rerun Wine or Windows. Paired L0/L2
[47917877985](https://github.com/Harvi654/winum/actions/runs/47917877985)
was in progress when checked. Inventor L4 is pending.
