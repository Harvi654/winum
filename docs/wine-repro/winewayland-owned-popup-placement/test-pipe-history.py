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
