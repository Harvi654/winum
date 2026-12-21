"""Fast and slow receiver waits. Keep port values and payloads local."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory

analyze = runpy.run_path(str(Path(__file__).with_name('port-history.py')))['analyze']
rows = """1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE
2.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0
2.100:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0
2.101:02:cc:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xdef wp 0 lp 0
2.102:02:cc:trace:sync:NtWaitForSingleObject handle 0xaaa, alertable 0, timeout (infinite)
2.103:02:ff:trace:sync:NtRemoveIoCompletion (0xfab, PRIVATE)
2.104:02:ff:trace:sync:NtRemoveIoCompletion completion_begin ticks=-15000000 infinite=0
2.105:02:dd:trace:sync:NtRemoveIoCompletion (0xfab, PRIVATE)
2.106:02:dd:trace:sync:NtRemoveIoCompletion completion_begin ticks=-10000 infinite=0
2.107:02:dd:trace:sync:NtRemoveIoCompletion completion_end status=0
2.109:02:ab:trace:sync:NtSetIoCompletionEx (0x000fab, PRIVATE)
2.110:03:cc:trace:sync:NtSetIoCompletion (0xfab, PRIVATE)
2.111:02:cc:trace:sync:NtSetIoCompletion (0xbbb, PRIVATE)
2.120:02:ff:trace:sync:NtRemoveIoCompletion completion_end status=0
2.121:02:ff:trace:sync:NtSetEvent handle 0xaaa, prev_state PRIVATE
2.121:02:cc:trace:sync:NtWaitForSingleObject -> 0
2.125:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)
"""
with TemporaryDirectory() as folder:
    path = Path(folder)/'trace'
    for n in (0,1):
        path.write_text(rows.replace('2.12','3.12') if n else rows)
        out = StringIO()
        with redirect_stdout(out):
            analyze(path,{0xdef:{('webview2','chrome')}})
        s = out.getvalue()
        assert 'PRIVATE' not in s and '0xfab' not in s and '0xaaa' not in s
        assert f'receiver_ms={19+1000*n} pairs=1 ports=1' in s,s
        assert 'P1 removes=1 posts_ui/worker/peer=0/0/1' in s,s
        assert 'to_signal_ms=1 posts_in_wait=1 other_removes/returns_ok=1/1' in s,s
        assert f'last_post_age_ms_ui/worker/peer=?/?/{11+1000*n}' in s,s

with TemporaryDirectory() as folder:
    path = Path(folder)/'trace'
    path.write_text(rows.replace('2.121:02:ff:trace:sync:NtSetEvent', '''2.120:02:ff:trace:sync:NtRemoveIoCompletion packet_source=22 queue_ms=0 io_ms=989 code=c000014b
2.120:02:ff:trace:sync:NtRemoveIoCompletion (0xfab, PRIVATE)
2.120:02:ff:trace:sync:NtRemoveIoCompletion packet_source=107 queue_ms=3 io_ms=0 code=0
2.120:02:ff:trace:sync:NtRemoveIoCompletion packet_source=1 queue_ms=0 io_ms=0 code=0 PRIVATE
2.121:02:ff:trace:sync:NtSetEvent'''))
    out = StringIO()
    with redirect_stdout(out):
        analyze(path,{0xdef:{('webview2','chrome')}},True)
    s = out.getvalue()
    assert 'packets=2 shown=2' in s,s
    assert 'P1 packet_at_ms=18 waited_ms=16 to_signal_ms=1 source=async_pipe_client queue_ms=0 io_ms=989 code=0xc000014b' in s,s
    assert 'waited_ms=- to_signal_ms=1 source=job_exit queue_ms=3 io_ms=-' in s,s
    assert 'PRIVATE' not in s and '0xfab' not in s
