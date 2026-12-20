"""Compile the diagnostic frame predicate and exercise measured screen edges."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import subprocess
import sys
import tempfile

source = Path(sys.argv[1]).read_text()
start = source.index('static BOOL keep_maximized_frame(')
end = source.index('\n}', start) + 2
test = """
#include <assert.h>
typedef int BOOL, LONG;
typedef struct { int left, top, right, bottom; } RECT;
""" + source[start:end] + """
int main(void)
{
    RECT work = {0,0,1920,1040}, win = {-4,-4,1924,1044};
    assert(keep_maximized_frame(&win,&work));
    win = (RECT){-8,-8,1928,1048};
    assert(keep_maximized_frame(&win,&work));
    win = (RECT){-4,-4,1916,1036};
    assert(!keep_maximized_frame(&win,&work));
    win = (RECT){-4,-4,1924,1084};
    assert(!keep_maximized_frame(&win,&work));
    win = (RECT){0,0,1149,1040};
    assert(!keep_maximized_frame(&win,&work));
    assert(!keep_maximized_frame(&work,&work));
    work = (RECT){-1920,20,0,1080};
    win = (RECT){-1926,14,6,1086};
    assert(keep_maximized_frame(&win,&work));
}
"""
with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / 'frame'
    subprocess.run(['cc', '-Wall', '-Werror', '-x', 'c', '-', '-o', exe], input=test, text=True, check=True)
    subprocess.run([exe], check=True)
