# AI-assisted (Codex), LGPL-2.1-or-later.
from pathlib import Path
import runpy
import tempfile

api = runpy.run_path(str(Path(__file__).with_name('dim-hang.py')))
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    proc = root / '123'
    task = proc / 'task/123'
    task.mkdir(parents=True)
    (proc / 'comm').write_text('acad.exe\n')
    (proc / 'environ').write_bytes(b'WINEPREFIX=/mnt/nvme/acad-wl-other\0')
    assert api['find_acad'](root) == []
    (proc / 'environ').write_bytes(b'WINEPREFIX=/mnt/nvme/acad-wl\0')
    assert api['find_acad'](root) == [proc]
    (task / 'stat').write_text('123 (a)b) S ' + ' '.join(map(str, range(4, 53))))
    (task / 'wchan').write_text('ntsync_schedule.isra.0')
    assert api['snapshot'](proc) == {('123', b'22'): (29, 'S/ntsync_schedule.isra.0')}
    (task / 'wchan').write_text('0')
    assert api['snapshot'](proc)[('123', b'22')][1] == 'S/unknown'
