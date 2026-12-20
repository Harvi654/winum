from bounds import summarize
from io import StringIO
from contextlib import redirect_stdout

prefix = '  1.123:0001:0002:trace:clientclip:fn '
mark = '1.123:0001:0003:trace:key:keyboard_handle_key hwnd=0x123 key=42 scan=0x2a state=0x1'
row = ('vk child=0x123 input=(6,218)-(1914,1034) buffer=1920x821 limit=1200x700 '
       'clip=(0,0)-(1908,789) src=(0,0)-(0,0) dest=(6,218)-(1914,1034)')
out = StringIO()
with redirect_stdout(out):
    summarize([prefix+row.replace('1920x821','2x2').replace('1914,1034','8,220'), prefix+'ancestor child=0x123 depth=1 bounds=(-6,-32)-(1914,789)',
               prefix+row, mark, mark, prefix+row.replace('1920x821 limit=1200x700','1908x816 limit=1908x816')
               .replace('src=(0,0)-(0,0)','src=(0,0)-(1908,789)'), mark, 'private'])
text = out.getvalue()
assert 'parent_bottom=1007' in text and 'checks=size,limit' in text
assert 'mark=2 updated=0' in text and 'checks=crop' in text
assert '0x123' not in text and 'private' not in text
assert 'saw_2x2=1' in text

out = StringIO()
with redirect_stdout(out):
    summarize([prefix+row.replace('1920x821','1908x816')
               .replace('dest=(6,218)-(1914,1034)', 'dest=(6,218)-(1914,1007)'), mark])
assert 'checks=limit,covered' in out.getvalue()
