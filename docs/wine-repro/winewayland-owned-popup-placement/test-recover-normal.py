# AI-assisted (Codex), LGPL-2.1-or-later.
from pathlib import Path
import os
import subprocess
import tempfile

here = Path(__file__).parent.resolve()
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    work = root / 'trial'
    log = work / 'repeat.123456/acad.abcdef'
    log.mkdir(parents=True)
    bindir = work / 'runtime.123456/winum-11.23-2-x86_64/bin'
    bindir.mkdir(parents=True)
    wine = bindir / 'wine'
    server = bindir / 'wineserver'
    server.write_text('#!/bin/bash\n[[ ! -e /proc/$$/fd/9 ]] || exit 9\nexit 0\n')
    wine.write_text('''#!/bin/bash
[[ ! -e /proc/$$/fd/9 ]] || exit 9
# The parent must still exclude a concurrent launcher.
if flock -n "$CLIP_WORK/auto-repeat.lock" true; then exit 10; fi
case $2 in
add) echo "$9" > "$CLIP_WORK/$5";;
delete) echo deleted > "$CLIP_WORK/$5";;
query)
    if [[ $5 == EmulateModeset ]]; then
        [[ $RESULT != denied ]] || { echo denied; exit 1; }
        if [[ $(cat "$CLIP_WORK/$5") == deleted ]]; then
            echo 'reg: Unable to find the specified registry value' >&2
            exit 1
        fi
    fi
    echo "$5 REG_SZ $(cat "$CLIP_WORK/$5")";;
*) exit 7;;
esac
''')
    for exe in (wine, server):
        exe.chmod(0o700)
    script = root / 'recover-normal.sh'
    script.write_text((here/'recover-normal.sh').read_text().replace('/mnt/nvme', tmp))
    (root/'restore-normal.sh').symlink_to(here/'restore-normal.sh')
    file = work / 'restore-registry.sh'
    saved = log / 'restored.sh'
    for result, initial, action, target in [('denied', 'n', 'delete', 'n'),
                                             ('ok', 'deleted', 'delete', 'deleted'),
                                             ('ok', 'n', 'delete', 'deleted'),
                                             ('ok', 'n', 'add', 'y')]:
        if saved.exists():
            saved.rename(root / ('saved-' + initial + action))
        env = dict(os.environ, CLIP_WORK=str(work), RESULT=result, WINEPREFIX=tmp+'/acad-wl',
                   WINESERVER=str(server), WINELOADER=str(wine), ACTION=action)
        (work/'EmulateModeset').write_text(initial)
        src = (here/'acad.sh').read_text()
        start = src.index('    {\n        printf \'#!/usr/bin/env bash')
        end = src.index('    trap restore_setting', start)
        setup = r"""
restore=$CLIP_WORK/restore-registry.sh
frame8=1
border=1
metrics='HKCU\Control Panel\Desktop\WindowMetrics'
key='HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11 Driver'
prior=''
modeset=n
restore_cmd=(delete "$key" /v EmulateModeset /f)
if [[ $ACTION == add ]]; then restore_cmd=(add "$key" /v EmulateModeset /t REG_SZ /d y /f); fi
"""
        subprocess.run(['bash','-ec',setup + src[start:end]],env=env,check=True)
        os.utime(file,(1,1))
        (log/'launcher.txt').touch()
        run = subprocess.run(['bash',script,log],env=env)
        subprocess.run(['flock', '-n', work/'auto-repeat.lock', 'true'], check=True)
        assert (run.returncode == 0) == (result == 'ok')
        assert file.exists() == (result == 'denied')
        assert (work/'BorderWidth').read_text().strip() == '1'
        assert (work/'EmulateModeset').read_text().strip() == target
        if result == 'ok':
            subprocess.run(['bash',script,log],env=env,check=True)
