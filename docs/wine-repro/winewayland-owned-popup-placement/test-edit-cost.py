# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from runpy import run_path

summarize = run_path(str(Path(__file__).with_name('edit-cost.py')))['summarize']
row = ('2.100:ac:01:trace:editcost:EDIT_WM_SetText len=557 tabs=0 lf=6 spaces=23 high=0 '
       'width=992 avg=8 lines=7 calls=7 units=557 total=40000 replace=39800 layout=39000 '
       'setup=200 analyse=38000')
out = StringIO()
with redirect_stdout(out):
    assert summarize([row, row.replace('40000','42000'), row+' private', row.replace('557','111').replace('40000','10')])
    assert not summarize(['private'])
s = out.getvalue()
assert 'edit_samples=3 groups=2' in s and 'n=2 ge16ms=2' in s
assert 'total=40000' in s and 'total_p95_us=42000' in s and 'private' not in s
