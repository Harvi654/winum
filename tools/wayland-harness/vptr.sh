#!/usr/bin/env bash
# vptr.sh start|stop - a pointer device for the nested Hyprland.
# Hyprland nested in another compositor has no pointer of its own, so no
# application in it gets wl_pointer events and hover cannot be tested.
# vptr (vptr.c) is a virtual pointer that stays connected; it reads
# commands ("move X Y" in layout pixels, "click") from $WLT_STATE/vptr/in.
source "$(dirname "$0")/env.sh"
D=$WLT_STATE/vptr
case $1 in
start)
  mkdir -p "$D"
  if [ ! -x "$D/vptr" ]; then
    wl=$(nix build --no-link --print-out-paths nixpkgs#wayland.dev)
    wlib=$(nix build --no-link --print-out-paths nixpkgs#wayland.out)
    proto=$(nix build --no-link --print-out-paths nixpkgs#wlr-protocols)/share/wlr-protocols/unstable/wlr-virtual-pointer-unstable-v1.xml
    nix shell nixpkgs#wayland-scanner nixpkgs#gcc --command bash -c "
      wayland-scanner client-header '$proto' '$D/wlr-virtual-pointer-unstable-v1-client-protocol.h' &&
      wayland-scanner private-code '$proto' '$D/proto.c' &&
      gcc -O1 -I'$D' -I'$wl/include' '$WLT_DIR/vptr.c' '$D/proto.c' -L'$wlib/lib' -Wl,-rpath,'$wlib/lib' -lwayland-client -o '$D/vptr'" || exit 1
  fi
  [ -p "$D/in" ] || { rm -f "$D/in"; mkfifo "$D/in"; }
  # layout size: the output's logical size
  size=$("$WLT_DIR/hc.sh" hyprctl monitors -j | jq -r '.[0] | "\((.width / .scale) | floor) \((.height / .scale) | floor)"')
  setsid bash -c "exec 3<>'$D/in'; exec '$WLT_DIR/hc.sh' '$D/vptr' $size <&3 > '$D/out' 2>&1" < /dev/null > /dev/null 2>&1 &
  echo $! > "$D/pid"
  for i in $(seq 20); do grep -q ready "$D/out" 2>/dev/null && break; sleep 0.2; done
  cat "$D/out" ;;
stop)
  [ -f "$D/pid" ] && kill "$(cat "$D/pid")" 2>/dev/null; rm -f "$D/pid" ;;
*) echo "usage: $0 start|stop" >&2; exit 1 ;;
esac
