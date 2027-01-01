#!/bin/sh
# Builds mutex-init.c with a wayland_pointer.c and runs it. AI-assisted (Claude), LGPL-2.1-or-later.
#
#   mutex-init.sh WINE-SOURCE WINE-BUILD DRIVER-SOURCE OUTPUT       as sequences.sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$4"
cc -g -O1 -I"$3" -I"$2/dlls/winewayland.drv" -I"$1/dlls/winewayland.drv" -I"$2/include" -I"$1/include" -D__WINESRC__ -DWINE_UNIX_LIB -fno-strict-aliasing \
    -no-pie -o "$4/mutex-init" "$here/mutex-init.c" -lm -lpthread -Wl,--unresolved-symbols=ignore-all
"$4/mutex-init"
