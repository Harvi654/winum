#!/usr/bin/env bash
# shape-rects.sh WINE_SOURCE: test get_shape_rects() of this source, see shape-rects.c. AI-assisted (Claude), LGPL-2.1-or-later.
set -euo pipefail
source=${1:?WINE_SOURCE is missing}/dlls/winewayland.drv/window_surface.c
here=$(dirname "$(realpath "$0")")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
sed -n -e '/^#define MAX_SHAPE_RECTS/p' -e '/^static inline BOOL shape_has_pixel/,/^}/p' -e '/^static RECT \*get_shape_rects/,/^}/p' "$source" > "$work/function.h"
grep -q '^static RECT' "$work/function.h" || { echo "STOP: the function is not in this source." >&2; exit 1; }
gcc -O2 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined -I"$work" -o "$work/test" "$here/shape-rects.c" -lm
"$work/test"
