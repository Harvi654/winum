#!/bin/sh
# Builds sequences.c with a wayland_pointer.o and runs it for every compositor. AI-assisted (Claude), LGPL-2.1-or-later.
#
#   sequences.sh WINE-SOURCE WINE-BUILD DRIVER-SOURCE OUTPUT [COUNT]
#
# DRIVER-SOURCE has the wayland_pointer.c and the waylanddrv.h that are tested. WINE-BUILD has the headers that the build of the driver makes.
set -e
here=$(cd "$(dirname "$0")" && pwd); count=${5:-100000}
mkdir -p "$4"
flags="-g -O1 -I$3 -I$2/dlls/winewayland.drv -I$1/dlls/winewayland.drv -I$2/include -I$1/include -D__WINESRC__ -DWINE_UNIX_LIB -fno-strict-aliasing"
cc -c $flags -o "$4/pointer.o" "$3/wayland_pointer.c"
cc -c $flags -Wall -o "$4/sequences.o" "$here/sequences.c"
cc -no-pie -o "$4/sequences" "$4/sequences.o" "$4/pointer.o" -lm -lpthread -Wl,--unresolved-symbols=ignore-all
list() {
    for kind in kwin weston sway labwc labwc-told; do for with in "$@"; do echo "$kind$with"; done; done
}
jobs=${JOBS:-2}; bad=0
list "" ,keyboard ,wrap ,props ,send ,between ,between,keyboard ,stall ,stall,keyboard ,stall,send ,stall,wrap ,mutex,stall ,mutex,stall,send |
    xargs -P "$jobs" -I{} "$4/sequences" {} "$count" || bad=1
echo "known to fail, see README.md:"
list ,stall,props | xargs -P "$jobs" -I{} "$4/sequences" {} "$count" || true
exit $bad
