"""Compile the diagnostic rectangle helper in isolation with mocked USER state."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import subprocess
import tempfile

patch = Path(__file__).resolve().parents[3] / 'patches/debug/max-frame/client-frame.patch'
added = '\n'.join(line[1:] for line in patch.read_text().splitlines() if line.startswith('+'))
helper = added[added.index('static void *trial_frame_hwnd;'):].split('\n}', 1)[0] + '\n}'
source = """
#include <stdlib.h>
#include <string.h>
#include <assert.h>
typedef void *HWND;
typedef unsigned DWORD;
typedef int BOOL;
typedef struct { int left, top, right, bottom; } RECT;
enum { FALSE, TRUE, WS_THICKFRAME=2, WS_MAXIMIZE=4, WS_MINIMIZE=8, WS_CHILD=16 };
static DWORD style_value;
static int owned;
#define get_window_long(h,i) style_value
#define get_window_relative(h,i) owned
#define EqualRect(a,b) (!memcmp(a,b,sizeof(RECT)))
static void *InterlockedCompareExchangePointer(void **p, void *v, void *expected)
{
    void *old = *p;
    if (old == expected) *p = v;
    return old;
}
""" + helper + """
int main(void)
{
    RECT m = {-8,-8,1928,1048}, c = {0,0,1920,1038}, r = {20,10,980,550}, a = r;
    HWND h = &m;
    style_value = WS_THICKFRAME | WS_MAXIMIZE;
    unsetenv("WINUM_CLIENT_FRAME");
    assert(!trial_client_rect(h,&m,&c));
    setenv("WINUM_CLIENT_FRAME","8,8,8,10",1);
    owned = 1;
    assert(!trial_client_rect(h,&m,&c));
    owned = 0;
    style_value |= WS_CHILD;
    assert(!trial_client_rect(h,&m,&c));
    style_value &= ~WS_CHILD;
    assert(trial_client_rect(h,&m,&c) && c.bottom == 1040);
    assert(!trial_client_rect(h,&m,&c));
    style_value = WS_THICKFRAME;
    assert(!trial_client_rect(&r,&r,&a));
    assert(trial_client_rect(h,&r,&a));
    assert(a.left == 24 && a.top == 10 && a.right == 976 && a.bottom == 546);
    assert(!trial_client_rect(h,&r,&a));
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp) / 'test')
    subprocess.run(['cc', '-Wall', '-Werror', '-x', 'c', '-', '-o', exe], input=source, text=True, check=True)
    subprocess.run([exe], check=True)
