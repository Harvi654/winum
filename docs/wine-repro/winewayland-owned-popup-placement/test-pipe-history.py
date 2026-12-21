from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
from types import SimpleNamespace

timeline = runpy.run_path(str(Path(__file__).with_name('pipe-history.py')))['timeline']
peer = SimpleNamespace(matches=1, calls=[(2000,'NtSetEvent','ff',{})])
item = dict(slowest=('NtWaitForSingleObject',50,1,0,peer,2000),pickup=950,thread=('aa','ef'))
rows = [
    '1.999:aa:ff:trace:sync:NtRemoveIoCompletion packet_source=21 queue_ms=0 io_ms=997 code=c000014b',
    '2.000:bb:ff:trace:sync:NtRemoveIoCompletion packet_source=22 queue_ms=1 io_ms=12 code=c000014b',
    '2.001:bb:ff:trace:sync:NtSetEvent handle PRIVATE',
    '2.500:bb:ff:trace:msg:NtUserPostMessage PRIVATE',
]
out = StringIO()
with redirect_stdout(out):
    timeline(rows,item)
s = out.getvalue()
assert 'sync_processes=2 broken_packets=2' in s,s
assert 'broken=receiver signal_thread=1 side=server vs_signal_ms=-1' in s
assert 'signal_thread=0 side=client vs_signal_ms=0' in s
assert 'last_sync_vs_signal_ms=1 server/client=0/1' in s and 'PRIVATE' not in s

out = StringIO()
with redirect_stdout(out):
    timeline([
        '0.100:00bb:01:trace:loaddll:loader trial_role=renderer',
        '0.100:aa:01:trace:loaddll:loader trial_role=PRIVATE',
        '1.985:00bb:01:trace:loaddll:LdrShutdownProcess trial_shutdown=1',
        '1.999:aa:ff:trace:sync:NtRemoveIoCompletion pipe_creator=bb',
        '1.999:aa:ee:trace:sync:NtRemoveIoCompletion pipe_creator=aa',
        rows[0], rows[0],
        '1.999:aa:ff:trace:sync:NtRemoveIoCompletion pipe_creator=bb',
        '1.999:aa:ff:trace:sync:NtRemoveIoCompletion PRIVATE',
        rows[0].replace('c000014b','0'),
    ],item)
s = out.getvalue()
assert 'code=0xc000014b creator=P2 role=renderer shutdown_vs_signal_ms=-15' in s,s
assert s.count('creator=P2')==2 and s.count('creator=?')==3,s
assert 'PRIVATE' not in s and '00bb' not in s

out = StringIO()
with redirect_stdout(out):
    timeline([
        '0.100:cc:01:trace:loaddll:loader trial_role=gpu',
        '0.101:cc:01:trace:loaddll:build_module Loaded L"PRIVATE/winevulkan.dll" at 0x1234',
        '1.000:cc:02:trace:sync:NtWaitForSingleObject handle PRIVATE',
        '1.100:cc:03:trace:sync:PRIVATE secret',
        '1.985:cc:02:trace:sync:NtWaitForSingleObject -> 0x102',
        '2.003:dd:01:trace:loaddll:loader trial_role=gpu',
        '2.004:dd:02:trace:sync:PRIVATE secret',
    ],item)
s = out.getvalue()
assert 'gpu=P1 role_vs_signal_ms=-1900 modules=winevulkan' in s,s
assert 'threads=2 last_ms=-15' in s and 'NtWaitForSingleObject=2' in s,s
assert 'gpu=P2 role_vs_signal_ms=3 modules=- threads=0' in s,s
assert 'PRIVATE' not in s and 'secret' not in s
