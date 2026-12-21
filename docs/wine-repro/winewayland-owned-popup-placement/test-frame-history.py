"""Check the two maximize paths, gaps and filtering of unrelated windows."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
import tempfile

report = runpy.run_path(str(Path(__file__).with_name('frame-history.py')))['report']
events = [
    (1, 'wayland_configure_window hwnd=0xabc frame_trial=keep work=PRIVATE'),
    (2, 'WAYLAND_SysCommand cmd=f010 hwnd=0xabc, f012, 0'),
    (3, 'wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE'),
    (4, 'WAYLAND_WindowPosChanged hwnd 0xabc new_rects { window (0,0)-(1920,1040), client (0,0)-(1920,1038), visible (0,0)-(1920,1040) }'),
    (5, 'WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0'),
    (6, 'WAYLAND_SysCommand cmd=f060 hwnd=0xdef, f060, 0'),
    (82, 'WAYLAND_DestroyWindow 0xabc'),
    (83, 'WAYLAND_DestroyWindow 0xdef'),
]
with tempfile.TemporaryDirectory() as temp:
    path = Path(temp)/'test.log'
    path.write_text(''.join(f'{t}.000:0001:0002:trace:waylanddrv:{e}\n' for t,e in events))
    (Path(temp)/'leader-samples.txt').write_text('4000 12 R unknown\n5100 18 S ntsync_schedule.isra.0\n81000 19 S ntsync_schedule.isra.0\n')
    out = StringIO()
    with redirect_stdout(out):
        report(path)
    text = out.getvalue()
    assert 'keep' in text and 'align' in text and 'inset=0,0,0,2' in text
    assert 'close_to_destroy_ms=77000 destroy_to_last_driver_ms=1000' in text
    assert 'driver_gap_ms=76000' in text and 'PRIVATE' not in text and '0xabc' not in text
    assert 'close_leader_span_ms=75900' in text and 'S/ntsync_schedule.isra.0=2' in text
