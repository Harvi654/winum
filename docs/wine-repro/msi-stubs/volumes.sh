# Small file systems and a drive letter for the tests, read by disks.sh and folders.sh:
#
#   . volumes.sh <user> <wine> <prefix> <program> [tmpfs|ext4]
#
# Only what this run has made is removed at the end: its mounts, its folder below /tmp, and the drive letter only
# while it is still the link to that folder. A letter that is in use, also by a link to nothing, stops the script
# before anything is made.
#
# Original code, AI-assisted (Claude). LGPL-2.1-or-later.
user=$1 wine=$2 prefix=$3 program=$4 kind=${5:-tmpfs}
top= mounted= started=

free_letter() # path of the link
{
    if [ -e "$1" ] || [ -L "$1" ]; then echo "$1 is in use, nothing was changed" >&2; exit 1; fi
}

cleanup()
{
    status=$?
    cd /
    [ -z "$started" ] || su "$user" -c "WINEPREFIX='$prefix' '${wine%/*}/wineserver' -k" || true
    if [ -n "$top" ]; then
        if [ "$(readlink "$prefix/dosdevices/v:")" = "$top/v" ]; then rm "$prefix/dosdevices/v:"; fi
        for m in $mounted; do umount "$m" || echo "$m is still mounted" >&2; done
        rm -rf --one-file-system "$top"
    fi
    exit $status
}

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

letter() # makes V: the folder v; -T: never inside a folder that a link of this name leads to
{
    ln -sT "$top/v" "$prefix/dosdevices/v:"
}

run_wine() # command line
{
    started=1
    su "$user" -c "WINEPREFIX='$prefix' WINEDEBUG=-all '$wine' $1"
}

[ -d "$prefix/dosdevices" ] || { echo "$prefix is not a prefix" >&2; exit 1; }
free_letter "$prefix/dosdevices/v:"
trap cleanup EXIT
trap 'exit 130' INT TERM
top=$(su "$user" -c 'mktemp -d /tmp/msi-disks-XXXXXX')
mkdir "$top/work"; chown "$user" "$top/work"
cp "$program" "$top/work/program.exe"; chmod a+rx "$top/work/program.exe" "$top"
