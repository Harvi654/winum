"""Synthetic cross-process pickup and nested send. Never emit trace payloads."""
from contextlib import redirect_stdout
from io import StringIO
from receiver import report

rows = [
    '1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE',
    '2.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0',
    '2.100:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0',
    '2.200:01:bb:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xdef wp 0 lp 0',
    '2.300:02:cc:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xddd wp 0 lp 0',
    '3.100:02:cc:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xdef wp 0 lp 0',
    '3.200:02:cc:trace:msg:send_inter_thread_message hwnd 0xaaa msg 10 (WM_CLOSE) wp 0 lp 0',
    '4.000:02:cc:trace:msg:retrieve_reply hwnd 0xaaa msg 10 (WM_CLOSE) wp 0 lp 0 got reply 0 (err=0)',
    '4.100:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)',
    '4.200:01:aa:trace:waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
for n in (0,1,2):
    out = StringIO()
    with redirect_stdout(out):
        report(rows[:5]+[rows[5]]*n+rows[6:],{0xdef:{('webview2','chrome')}})
    s = out.getvalue()
    assert f'owner=webview2/chrome after_close_ms=100 total_ms=2000 external_receives={n}' in s,s
    assert ('to_pickup_ms=1000 pickup_to_reply_ms=1000' in s) == (n==1)
    assert ('receiver_send_msg=0010 elapsed_ms=800' in s) == (n==1)
    assert '0xdef' not in s and 'PRIVATE' not in s

out = StringIO()
with redirect_stdout(out):
    report(rows[:7]+[
        '3.500:02:ff:trace:msg:peek_message PRIVATE',
        '3.560:01:aa:trace:msg:peek_message PRIVATE',
    ]+rows[7:],{})
s = out.getvalue()
assert 'gap_start_ms=100 after_event=2 peer_events=1 sender_events=1' in s,s
assert 'before=queue5_2,send_inter_thread_message_10 after=retrieve_reply_10,sender_reply' in s
assert 'PRIVATE' not in s
out = StringIO()
with redirect_stdout(out):
    report(rows[:6]+rows[8:],{})
assert 'before=queue5_2 after=sender_reply' in out.getvalue()
