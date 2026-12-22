# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from runpy import run_path

summarize = run_path(str(Path(__file__).with_name('dim-text.py')))['summarize']


def row(t, text):
    return f'{t/1000:.3f}:ac:10:trace:{text}'


def call(t, n, name, duration):
    action = 'dispatched' if n == '0200' else 'sent from self'
    label = f'(0xdead) private [{n}] {name}'
    return [row(t, f'message:spy_enter_message {label} {action} wp=0'),
            row(t+duration, f'message:spy_exit_message {label} returned 1')]


mark = 'key:keyboard_handle_key hwnd=0xdead key=42 scan=0x2a state=0x1'
rows = [call(0,'0001','WM_CREATE',1)[0],
        row(1,'message:SPY_DumpStructure L"private" L"Edit" ex=00000000 style=40000004 0,0 1x1 parent=0xbeef menu=0'),
        call(1,'0005','WM_SIZE',0)[0], row(1,'message:SPY_DumpStructure cx=0 cy=19'),
        row(2,mark), *call(3,'0200','WM_MOUSEMOVE',0), *call(4,'000c','WM_SETTEXT',42),
        *call(47,'00c4','EM_GETLINE',0), *call(48,'00c4','EM_GETLINE',0), row(50,mark),
        row(60,mark), *call(65,'0200','WM_MOUSEMOVE',1), row(70,mark)]
out = StringIO()
with redirect_stdout(out):
    assert summarize(rows)
    assert not summarize(rows[:-1])
s = out.getvalue()
assert 'T1 kind=edit parent=? multiline=1' in s and 'calls=1 self=1 sum_ms=42' in s
assert 'ge16=1 getline=2 followed_by_getline=1' in s and 'pair=2 targets=0' in s
assert 'dead' not in s and 'private' not in s and 'beef' not in s
assert 'created=1x1 last_client=0x19 auto_hscroll=0' in s
assert 'set_ms=ge16 n=1 with_returns=1 reads_p50/p95/max=2/2/2' in s
assert 'read_units=2/2/2' in s
out = StringIO()
extra = [*call(49,'00b4','EM_SETRECTNP',0), *call(49,'000c','WM_SETTEXT',0)]
extra.extend(line.replace('wp=0','wp=00000001 lp=dead').replace('returned 1','returned 0000002a')
             for line in call(49,'00c4','EM_GETLINE',0))
with redirect_stdout(out):
    assert summarize(rows[:13]+extra+rows[13:])
s = out.getvalue()
assert 'setrect=1' in s and 'set_ms=lt16 n=1' in s
assert 'distinct_indices=1/1/1 read_units=42/42/42' in s
assert 'dead' not in s and 'private' not in s
assert 'seven_reads_and_indices=0/1' in s
read_report = run_path(str(Path(__file__).with_name('dim-text.py')))['read_report']
from collections import Counter
from types import SimpleNamespace
seven = SimpleNamespace(indices=set(range(7)), lengths=[81]*6+[71])
six = SimpleNamespace(indices=set(range(6)), lengths=[81]*6)
out = StringIO()
with redirect_stdout(out):
    read_report([seven, six, seven], [41, 18, 1], Counter())
assert 'seven_reads_and_indices=1/2 units557=1 units622=0' in out.getvalue()
assert 'line_units=81,81,81,81,81,81,71 occurrences=1' in out.getvalue()
