#!/usr/bin/env bash
# AI-assisted (Codex), original code; LGPL-2.1-or-later.
# Cross-build the candidate's exact test function for the offline Windows VM.
set -euo pipefail
[[ $# == 1 || $# == 2 ]] || { echo 'Usage: build-l1-d3dcompiler-root-signature.sh NEW_OUTPUT [WINE_TARBALL]' >&2; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
[[ ! -e "$1" && ! -L "$1" ]] || { echo 'Choose a new output directory' >&2; exit 2; }
out="$(realpath -m -- "$1")"
source "$repo/wine/version.env"
WINE_PINNED_VERSION="$WINE_VERSION"
source "$repo/scripts/lib/wine-source.sh"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
tarball="${2:-$work/wine-$WINE_VERSION.tar.xz}"
if [[ $# == 1 ]]; then
    curl -fL --retry 2 -o "$tarball"         "https://dl.winehq.org/wine/source/${WINE_VERSION%%.*}.x/wine-$WINE_VERSION.tar.xz"
fi
wine_verify_tarball "$tarball" "$WINE_VERSION"
src="$work/wine-$WINE_VERSION"
tar -xf "$tarball" -C "$work" "wine-$WINE_VERSION"/{COPYING.LIB,include/wine/debug.h,include/wine/test.h,dlls/d3dcompiler_43/tests/blob.c}
candidate="$repo/patches/candidates/d3dcompiler-blob-part-root-signature/d3dcompiler-blob-part-root-signature.patch"
awk '/^diff --git / { emit = $3 == "a/dlls/d3dcompiler_43/tests/blob.c" } emit' "$candidate" > "$work/test.patch"
test -s "$work/test.patch"
patch --batch --forward --fuzz=0 -p1 -d "$src" -i "$work/test.patch"
{
    printf '%s\n' '#define COBJMACROS' '#include <d3dcompiler.h>' '#include "wine/test.h"' '#define D3DERR_INVALIDCALL 0x8876086c'
    sed -n '/^static void test_get_root_signature_blob_part(void)$/,/^}$/p' "$src/dlls/d3dcompiler_43/tests/blob.c"
    printf '%s\n' 'START_TEST(blob) { test_get_root_signature_blob_part(); }'
} > "$work/blob-l1.c"
for arch in x86_64 i686; do
    "$arch-w64-mingw32-gcc" -O2 -Wall -Werror -static -DSTANDALONE -DDECLSPEC_EXPORT=         -I "$src/include" "$work/blob-l1.c" -o "$work/blob-l1-$arch.exe" -ld3dcompiler_47
done
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp -- "$work"/blob-l1-*.exe "$work/blob-l1.c" "$src/COPYING.LIB" "$out/"
