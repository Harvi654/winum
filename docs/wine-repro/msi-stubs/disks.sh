#!/bin/sh
# Runs measure7.exe in Wine with volumes behind folders of a drive. Mounts small file systems and unmounts them
# again, so it needs root; Wine itself runs as the given user. Nothing of an existing prefix is changed except the
# drive letter V:, use a prefix made for tests.
#
#   disks.sh <user> <wine> <prefix> <measure7.exe> [tmpfs|ext4]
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
volume "$top/work/a" 24
volume "$top/work/b" 24
volume "$top/v" 32
volume "$top/v/m" 200
ln -s "$top/v" "$prefix/dosdevices/v:"
cp "$program" "$top/work/measure7.exe"; chmod a+rx "$top/work/measure7.exe" "$top"
cd "$top/work"
folder=$(su "$user" -c "WINEPREFIX='$prefix' WINEDEBUG=-all '$wine' winepath -w '$top/work'" | tr -d '\r')
su "$user" -c "WINEPREFIX='$prefix' WINEDEBUG=-all '$wine' measure7.exe volumes '$folder\\a' '$folder\\b' 'V:\\' 'V:\\m'"
