"""Exercise both handle formats and quiet intervals without actual CAD logs."""
from contextlib import redirect_stdout
from io import StringIO
from destinations import summarize

def trace(tid, text):
    return f'0001:{tid}:trace:waylanddrv:wayland_{text}'

rows = [
    'swap chain on 00000000000100AC: 480x240, 2 images, FIFO',
    trace('a', 'client_surface_update 0x100ac/0x123'),
    trace('a', 'surface_reconfigure_client hwnd=0x94 rect=(4,30)-(484,270)'),
    'phase=first hits=ARRR',
    'swap chain on 0x100be: 480x240, 2 images, FIFO',
    trace('a', 'client_surface_update 0x100ac/0x123'),
    trace('b', 'client_surface_update 0x100be/0x567'),
    trace('b', 'surface_reconfigure_client hwnd=0x94 rect=(95,57)-(575,297)'),
    trace('a', 'surface_reconfigure_client hwnd=0x94 rect=(4,30)-(484,270)'),
    'phase=back hits=ARRR',
    'phase=shrink-quiet hits=ARRR',
    trace('b', 'surface_reconfigure_client hwnd=0x94 rect=(91,27)-(480,200)'),
    'phase=shrink-draw hits=ARRR',
]
out = StringIO()
with redirect_stdout(out):
    summarize(rows)
text = out.getvalue()
assert 'B=91,27,571,267/new over_right,bottom=91,27' in text
assert 'phase=shrink-quiet A=0,0,480,240/prior over_right,bottom=0,40' in text
assert 'over_right,bottom=91,67 unpaired=1' in text
assert 'chains=2 paired_children=2' in text
assert 'phase=first A=0,0,480,240/new over_right,bottom=0,0' in text
