#!/usr/bin/env bash
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
set -euo pipefail
unit=docs/wine-repro/win32u-palette-broadcast
patch=patches/candidates/win32u-palette-broadcast/win32u-palette-broadcast.patch
mkdir -p "$unit/generated/wine"
sed -n '/^+++ b\/dlls\/user32\/tests\/palette.c$/,/^diff --git a\/dlls\/win32u\//s/^+\([^+].*\|\)$/\1/p' "$patch" > "$unit/generated/palette.c"
grep -Fx 'START_TEST(palette)' "$unit/generated/palette.c"
cat > "$unit/generated/wine/test.h" <<'HEADER'
#include <stdio.h>
static int failures;
#define ok(condition, ...) do { if (!(condition)) { failures++; printf("FAIL "); printf(__VA_ARGS__); } } while (0)
#define trace(...) printf(__VA_ARGS__)
#define skip(...) do { failures++; printf("SKIP "); printf(__VA_ARGS__); } while (0)
#define START_TEST(name) static void test_##name(void)
HEADER
cat >> "$unit/generated/palette.c" <<'MAIN'
int main(void)
{
    test_palette();
    printf("failures=%d\n", failures);
    return failures != 0;
}
MAIN
echo "palette-l1 | $unit/generated/palette.c | -luser32 -lgdi32" > "$unit/generated/list"
bash scripts/build-measure-bundle.sh out "$unit/generated/list"
cp "$unit/generated/palette.c" LICENSE out/
cp -r "$unit/generated/wine" out/
(cd out && sha256sum ./*.exe ./*.c wine/test.h LICENSE README.txt measure.manifest run-measure.bat > SHA256SUMS && sha256sum -c SHA256SUMS)
