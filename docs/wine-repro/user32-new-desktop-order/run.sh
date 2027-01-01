#!/bin/bash
# run.sh WINE OUT NAME : both programs in KWin's virtual backend, 1280x1024. new-desktop-order 15 times with one desktop
# and once with 30, on an idle machine and on a busy one. Original AI-assisted (Claude), LGPL-2.1-or-later.
set -u
wine=$(readlink -f "$1"); mkdir -p "$2"; out=$(cd "$2" && pwd); here=$(cd "$(dirname "$0")" && pwd); w=$(mktemp -d)
for a in x86_64 i686; do for p in new-desktop-order clip-after-mode; do $a-w64-mingw32-gcc -O2 -o "$w/$p-$a.exe" "$here/$p.c" -lpsapi || exit 1; done; done
cp "$(command -v kwin_wayland)" "$w/kwin_wayland"   # without its file capabilities
export XDG_RUNTIME_DIR=$w/run WINEPREFIX=$w/prefix WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml='; mkdir -m 700 "$w/run"
k=
start() {
  setsid dbus-run-session -- "$w/kwin_wayland" --virtual --socket order --width 1280 --height 1024 --no-lockscreen --no-global-shortcuts > "$w/kwin.log" 2>&1 & k=$!
  for _ in $(seq 150); do [ -S "$w/run/order" ] && { sleep .5; return 0; }; sleep .2; done
  echo "KWin didn't start"; if kill -0 $k 2>/dev/null; then echo "it still runs"; kill -- -$k; else wait $k; echo "exit $?"; fi; tail "$w/kwin.log"
  QT_LOGGING_RULES='*=true' timeout 5 dbus-run-session -- "$w/kwin_wayland" --virtual --socket order 2>&1 | tail -15 | cut -c1-200; ldd "$w/kwin_wayland" | grep "not found"; return 1
}
start || start || exit 1
export WAYLAND_DISPLAY=order; unset DISPLAY
"$wine" wineboot -i > /dev/null 2>&1; "$wine" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /d wayland /f > /dev/null 2>&1
for load in 0 8; do
  p=; for _ in $(seq $load); do (while :; do :; done) & p="$p $!"; done
  for a in x86_64 i686; do
    for _ in $(seq 15); do timeout 60 "$wine" "$w/new-desktop-order-$a.exe" 1; done > "$w/one"
    timeout 200 "$wine" "$w/new-desktop-order-$a.exe" 30 > "$w/many"
    for f in one many; do echo "== $3 $a load $load $f"; tr -d '\r' < "$w/$f" | sort | uniq -c; done
  done
  [ -n "$p" ] && kill $p
done | tee "$out/order-$3.txt"
echo "== $3 clip"; timeout 60 "$wine" "$w/clip-after-mode-x86_64.exe" | tr -d '\r' | tee "$out/clip-$3.txt"
kill -0 $k 2>/dev/null || echo "KWin ended"
"$(dirname "$wine")/wineserver" -k; kill -- -$k; rm -rf "$w"
