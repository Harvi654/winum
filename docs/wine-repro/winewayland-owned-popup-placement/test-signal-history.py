"""Signal replay includes waits that started before the receiver blocked."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory

analyze = runpy.run_path(str(Path(__file__).with_name('signal-history.py')))['analyze']
rows = """1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE
1.500:02:ff:trace:sync:NtWaitForSingleObject handle 0xddd, alertable 0, timeout (infinite)
2.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0
2.100:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0
2.101:02:cc:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xdef wp 0 lp 0
2.102:02:cc:trace:sync:NtWaitForSingleObject handle 0xaaa, alertable 0, timeout (infinite)
2.150:03:ff:trace:sync:NtSetEvent handle 0xaaa, prev_state PRIVATE
3.000:02:ff:trace:sync:NtWaitForSingleObject -> 0
3.001:02:ff:trace:sync:PRIVATE secret
3.002:02:ff:trace:sync:NtSetEvent handle 0xaaa, prev_state PRIVATE
3.002:02:cc:trace:sync:NtWaitForSingleObject -> 0
3.005:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)
"""
with TemporaryDirectory() as folder:
    path = Path(folder)/'trace'
    for n in (1,2):
        path.write_text(rows.replace('03:ff','02:ff') if n==2 else rows)
        out = StringIO()
        with redirect_stdout(out):
            analyze(path,{0xdef:{('webview2','chrome')}})
        s = out.getvalue()
        assert 'PRIVATE' not in s and 'secret' not in s and '0x' not in s
        if n==1:
            assert 'start_vs_receiver_ms=-602 duration_ms=1500' in s,s
            assert 'quiet_ms=898' in s and 'events_before_signal=2' in s,s
        else:
            assert 'unique_signal=0' in s,s

with TemporaryDirectory() as folder:
    path = Path(folder)/'trace'
    path.write_text(rows.replace('NtWaitForSingleObject handle 0xddd, alertable 0, timeout (infinite)',
                                 'NtRemoveIoCompletion completion_begin ticks=-15000000 infinite=0')
                    .replace('ff:trace:sync:NtWaitForSingleObject -> 0',
                             'ff:trace:sync:NtRemoveIoCompletion completion_end status=102'))
    out = StringIO()
    with redirect_stdout(out):
        analyze(path,{0xdef:{('webview2','chrome')}})
    s = out.getvalue()
    assert 'gap_at_ms=0 length_ms=898 between=port_begin->port_end' in s,s
    assert 'port_pairs=1 overlap_ms=898 unmatched=0' in s,s
    assert 'port_at_ms=-602 duration_ms=1500 requested_ms=1500 status=0x102' in s,s
