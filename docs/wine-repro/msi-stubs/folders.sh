#!/bin/sh
# Runs folders.exe in Wine with a small drive V: that has thirteen volumes behind its folders. Mounts small file
# systems and unmounts them again, so it needs root; Wine itself runs as the given user. Nothing of an existing prefix
# is changed except the drive letter V:, which has to be free. Use a prefix made for tests.
#
#   folders.sh <user> <wine> <prefix> <folders.exe> [tmpfs|ext4]
#
# Original code, AI-assisted (Claude). LGPL-2.1-or-later.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
. "$here/volumes.sh"

volume "$top/v" 16
volume "$top/v/e1" 64
volume "$top/v/e2" 64
volume "$top/v/f1" 48
volume "$top/v/f2" 48
for i in 0 1 2 3 4 5 6 7 8; do volume "$top/v/n$i" $((20 + i)); done
su "$user" -c "head -c 45M /dev/zero > '$top/v/e2/filled'"
letter
cd "$top/work"
run_wine program.exe
