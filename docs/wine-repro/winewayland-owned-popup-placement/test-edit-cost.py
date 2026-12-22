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

out = StringIO()
with redirect_stdout(out):
    assert summarize([row, row.replace('editcost', 'editv6'),
                      ':trace:editv6:EDIT_WM_SetText notify_us=21000',
                      ':trace:editcost:EDIT_WM_SetText active=1',
                      ':trace:editv6:EDIT_WM_SetText private',
                      ':trace:loaddll:module USER32.dll'])
s = out.getvalue()
assert 'user32=1 comctl32=0 editcost=2 editv6=3 unmatched=1' in s
assert 'notify_n=1 ge16ms=1 sum_us=21000' in s and 'private' not in s
assert 'edit_samples=2 groups=2' in s

shape = (':trace:shapeprobe:ScriptStringAnalyse len=557 ctrl=1 high=0 run=4 height=-12 weight=400 '
         'items=10 fallback=1 selected=1 total=800 item=20 check=40 switch=80 shape=60 place=500')
out = StringIO()
with redirect_stdout(out):
    assert not summarize([row], require_shape=True)
    assert summarize([row, shape, shape, shape+' private'], require_shape=True)
s = out.getvalue()
assert 'shape_samples=2 groups=1 unmatched=1' in s and 'private' not in s
assert 'shape_sum_us total=1600 item=40 check=80 switch=160 shape=120 place=1000 other=200' in s
assert 'median_us total=800' in s
