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

out = StringIO()
with redirect_stdout(out):
    report(rows[:1]+[
        '1.001:01:aa:trace:msg:peek_message delete_stage=keyboard remove=1',
        '1.002:01:aa:trace:msg:NtUserPostMessage hwnd 0xabc msg 100 (WM_KEYDOWN) wp 2e lp 1530001',
        '1.003:01:aa:trace:msg:peek_message delete_stage=hardware remove=1 same_hwnd=1 same_msg=0 same_vk=1 same_lp=1',
        '1.004:02:ff:trace:msg:peek_message delete_stage=posted remove=1',
    ]+rows[1:6]+[
        '3.101:02:cc:trace:msg:peek_message reply_phase=enter hwnd=0xdef',
        '3.102:02:ff:trace:msg:reply_message reply_phase=submit hwnd=0xdef',
        '4.098:02:cc:trace:msg:reply_message reply_phase=submit hwnd=0xdef',
        '4.099:01:aa:trace:msg:send_inter_thread_message reply_phase=ready hwnd=0xdef',
    ]+rows[8:]+[
        '4.201:02:cc:trace:msg:reply_message reply_phase=submitted hwnd=0xdef',
    ],{})
s = out.getvalue()
assert 'enter=1 submit=998 submitted=1101 leave=? ready=999' in s,s
assert 'delete_ms=1 same_thread=1 stage=post_call' in s
assert 'same_hwnd/msg/vk/lp=1011' in s and 'stage=posted' not in s and '0xdef' not in s

out = StringIO()
with redirect_stdout(out):
    report(rows[:1]+[
        '1.000:01:aa:trace:imm:ImmProcessKey hwnd 0xabc, hkl 0xe0010409, vkey 0x2e, lparam 0x1530001, unknown 0',
        '1.000:01:aa:trace:imm:ImeProcessKey delete_ime direct=1 up=0',
        '1.000:01:aa:trace:imm:ImeProcessKey delete_ime direct=1 up=0 PRIVATE',
    ]+rows[1:6]+[
        '3.101:02:cc:trace:sync:NtWaitForSingleObject handle PRIVATE, alertable 0, timeout (infinite)',
        '3.103:02:ff:trace:sync:NtWaitForSingleObject -> 0x102',
        '3.901:02:cc:trace:sync:NtWaitForSingleObject -> 0',
    ]+rows[8:],{})
s = out.getvalue()
assert 'stage=ImmProcessKey synthetic=1' in s and s.count('stage=delete_ime direct=1 up=0')==1,s
assert 'receiver_waits=1 timeouts=0 longest_ms=800 unfinished=0' in s,s
assert 'from_pickup_ms=1 infinite=1 result=0x0' in s and 'PRIVATE' not in s

out = StringIO()
with redirect_stdout(out):
    report(rows[:6]+[
        '3.101:02:cc:trace:sync:NtWaitForSingleObject handle 0xaaa, alertable 0, timeout (infinite)',
        '3.102:03:dd:trace:sync:NtSetEvent handle 0xaaa, prev_state PRIVATE',
        '3.103:02:bb:trace:sync:NtSetEvent handle 0xbbb, prev_state PRIVATE',
        '3.104:02:ff:trace:sync:NtWaitForMultipleObjects type 1, alertable 0, handles {PRIVATE}',
        '3.897:02:ff:trace:sync:NtWaitForMultipleObjects -> 0x102',
        '3.899:02:ff:trace:sync:NtSetEvent handle 0x000aaa, prev_state PRIVATE',
        '3.901:02:cc:trace:sync:NtWaitForSingleObject -> 0',
        '3.902:02:ff:trace:sync:NtSetEvent handle 0xaaa, prev_state PRIVATE',
    ]+rows[8:],{})
s = out.getvalue()
assert 'peer_signal_candidates=1 peer_wait_threads=1 peer_timeouts=1' in s,s
assert 'signal=NtSetEvent before_return_ms=2 prior_waits=1 timeouts=1 longest_ms=793 last_to_signal_ms=2' in s,s
assert 'PRIVATE' not in s and '0xaaa' not in s

out = StringIO()
with redirect_stdout(out):
    report(rows[:1]+[rows[1].replace('2.000','1.200')]+rows[1:],{})
assert 'root_close_count=2 first_to_last_ms=800 offsets_ms=0,800' in out.getvalue()

out = StringIO()
with redirect_stdout(out):
    report(rows[:1]+[
        '1.001:01:de:trace:presentprobe:run_swapchain_presenter presenter_ready=1',
        '1.002:01:de:trace:presentprobe:create_opengl_swapchain create_on_presenter',
        '1.004:03:cd:trace:loaddll:loader trial_role=gpu',
        '1.005:03:cd:trace:presentprobe:d3dkmt_swapchain_acquire_image slot_begin',
    ]+rows[1:6]+[
        '3.101:03:dd:trace:presentprobe:d3dkmt_swapchain_acquire_image slot_begin',
        '3.102:03:cd:trace:presentprobe:d3dkmt_swapchain_acquire_image slot_end',
        '3.105:03:cd:trace:presentprobe:d3dkmt_swapchain_acquire_image PRIVATE',
    ]+rows[6:],{})
s = out.getvalue()
assert 'presenter_ready=1 failed=0 creates=1' in s,s
assert 'gpu_slot_waits=2 completed=1 pending=1 max_overlap_ms=1102' in s,s
assert 'PRIVATE' not in s
