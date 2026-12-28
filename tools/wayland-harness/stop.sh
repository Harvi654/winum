#!/usr/bin/env bash
# Stop the nested Hyprland started by start.sh (its own session, nothing else).
# start.sh runs it under setsid, so the recorded pid is also its process
# group: Hyprland 0.57 forks a second process into it, and did not always
# exit on SIGTERM, so the group gets SIGKILL after 5 s.
source "$(dirname "$0")/env.sh"
[ -f "$WLT_STATE/hyprland.pid" ] || exit 0
pgid=$(cat "$WLT_STATE/hyprland.pid")
kill -- "-$pgid" 2>/dev/null
for i in $(seq 25); do kill -0 -- "-$pgid" 2>/dev/null || break; sleep 0.2; done
kill -0 -- "-$pgid" 2>/dev/null && kill -KILL -- "-$pgid"
rm "$WLT_STATE/hyprland.pid"
