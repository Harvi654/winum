#!/bin/sh
# Checks that folders.sh and disks.sh leave a prefix alone when V: is in use, also by a link to nothing, and when a
# mount fails. Works on a copy of the prefix, needs root like the scripts.
#
#   check-volumes.sh <user> <wine> <prefix> <folders.exe>
#
# Original code, AI-assisted (Claude). LGPL-2.1-or-later.
set -u
user=$1 wine=$2 program=$4 failed=0
here=$(cd "$(dirname "$0")" && pwd)
work=$(su "$user" -c 'mktemp -d /tmp/check-volumes-XXXXXX')
trap 'rm -rf --one-file-system "$work"' EXIT
prefix=$work/prefix
su "$user" -c "cp -a '$3' '$prefix'; mkdir '$work/other'; echo keep > '$work/other/keep'"
mkdir "$work/bin"
printf '#!/bin/sh\necho "mount: refused" >&2\nexit 32\n' > "$work/bin/mount"; chmod +x "$work/bin/mount"
letter=$prefix/dosdevices/v:

state() { ls -l "$letter" 2>/dev/null | sed 's/.* v:/v:/;s/.*dosdevices/dosdevices/'; ls "$work/other"; ls -d /tmp/msi-disks-* 2>/dev/null; grep msi-disks /proc/mounts; }

try() # title, script, path
{
    before=$(state)
    PATH=$3 sh "$here/$2" "$user" "$wine" "$prefix" "$program" > "$work/out" 2>&1
    result=$?
    if [ "$(state)" = "$before" ] && [ $result != 0 ]; then echo "ok: $1, $2 ($result): $(tail -1 "$work/out" | sed "s,$work,<work>,")"
    else echo "FAIL: $1, $2 ($result)"; failed=1; fi
}

for script in folders.sh disks.sh; do
    su "$user" -c "ln -sfn '$work/other' '$letter'"; try "V: is another folder" $script "$PATH"
    su "$user" -c "ln -sfn '$work/nothing' '$letter'"; try "V: leads to nothing" $script "$PATH"
    rm -f "$letter"; try "a mount fails" $script "$work/bin:$PATH"
done
exit $failed
