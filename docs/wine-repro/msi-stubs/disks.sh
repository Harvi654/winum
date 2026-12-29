#!/bin/sh
# Runs measure7.exe or measure9.exe in Wine with volumes behind folders of a drive. Mounts small file systems and
# unmounts them again, so it needs root; Wine itself runs as the given user. Nothing of an existing prefix is changed
# except the drive letter V:, which has to be free. Use a prefix made for tests.
#
#   disks.sh <user> <wine> <prefix> <measure7.exe|measure9.exe> [tmpfs|ext4]
#
# Original code, AI-assisted (Claude). LGPL-2.1-or-later.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
. "$here/volumes.sh"

volume "$top/work/a" 24
volume "$top/work/b" 24
volume "$top/v" 32
volume "$top/v/m" 200
volume "$top/v/p" 24
volume "$top/v/q" 24
letter
cd "$top/work"
case $program in
*measure9*) run_wine "program.exe 'V:\\' 'V:\\p' 'V:\\q'" ;;
*)
    folder=$(run_wine "winepath -w '$top/work'" | tr -d '\r')
    run_wine "program.exe volumes '$folder\\a' '$folder\\b' 'V:\\' 'V:\\m'" ;;
esac
