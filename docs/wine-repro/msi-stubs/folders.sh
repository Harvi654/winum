#!/bin/sh
# Runs folders.exe in Wine with a small drive V: that has thirteen volumes behind its folders. Mounts small file
# systems and unmounts them again, so it needs root; Wine itself runs as the given user. Nothing of an existing prefix
# is changed except the drive letter V:, use a prefix made for tests.
#
#   folders.sh <user> <wine> <prefix> <folders.exe> [tmpfs|ext4]
#
# Original code, AI-assisted (Claude). LGPL-2.1-or-later.
set -eu
user=$1 wine=$2 prefix=$3 program=$4 kind=${5:-tmpfs}
top=$(su "$user" -c 'mktemp -d /tmp/msi-disks-XXXXXX')
mounted=

cleanup()
{
    cd /
    su "$user" -c "WINEPREFIX='$prefix' '${wine%/*}/wineserver' -k" || true
    rm -f "$prefix/dosdevices/v:"
    for m in $mounted; do umount "$m"; done
    rm -rf --one-file-system "$top"
}
trap cleanup EXIT

volume() # folder, size in MB
{
    mkdir -p "$1"
    if [ "$kind" = ext4 ]; then
        image=$top/$(echo "$1" | tr / _).img
        truncate -s "$2M" "$image"
        mkfs.ext4 -q -m 0 -O ^has_journal "$image"
        mount -o loop "$image" "$1"
    else
        mount -t tmpfs -o "size=$2m" none "$1"
    fi
    mounted="$1 $mounted"
    chown "$user" "$1"
}

mkdir "$top/work"; chown "$user" "$top/work"
volume "$top/v" 16
volume "$top/v/e1" 64
volume "$top/v/e2" 64
volume "$top/v/f1" 48
volume "$top/v/f2" 48
for i in 0 1 2 3 4 5 6 7 8; do volume "$top/v/n$i" $((20 + i)); done
su "$user" -c "head -c 45M /dev/zero > '$top/v/e2/filled'"
ln -s "$top/v" "$prefix/dosdevices/v:"
cp "$program" "$top/work/folders.exe"; chmod a+rx "$top/work/folders.exe" "$top"
cd "$top/work"
su "$user" -c "WINEPREFIX='$prefix' WINEDEBUG=-all '$wine' folders.exe"
