"""Compile the diagnostic rectangle helper in isolation with mocked USER state."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import subprocess
import tempfile

patch = Path(__file__).resolve().parents[3] / 'patches/debug/frame-metrics/metric-client.patch'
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
typedef void *HMONITOR;
typedef struct { int cbSize; RECT rcWork; int dwFlags; } MONITORINFO;
static RECT work = {0,0,1920,1040};
static int dpi = 96;
static int primary = 1;
enum { MONITORINFOF_PRIMARY=1, SM_CXFRAME, SM_CYFRAME, SM_CYEDGE };
#define get_dpi_for_window(h) dpi
#define NtUserMonitorFromWindow(h,f) h
#define NtUserGetMonitorInfo(h,m) ((m)->rcWork=work,(m)->dwFlags=primary,1)
#define get_system_metrics(i) ((i)==SM_CYEDGE ? 2 : 8)
static void InflateRect(RECT *r,int x,int y)
{
    r->left-=x; r->right+=x; r->top-=y; r->bottom+=y;
}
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
    unsetenv("WINUM_WORK_RECT");
    assert(!trial_client_rect(h,&m,&c));
    setenv("WINUM_WORK_RECT","0,0,1920,1040",1);
    dpi = 144;
    assert(!trial_client_rect(h,&m,&c));
    dpi = 96;
    primary = 0;
    assert(!trial_client_rect(h,&m,&c));
    primary = 1;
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
    style_value |= WS_MAXIMIZE;
    work = (RECT){0,48,2560,1440};
    m = (RECT){-8,40,2568,1448};
    c = (RECT){0,48,2560,1438};
    assert(trial_client_rect(h,&m,&c) && EqualRect(&c,&work));
    c.bottom -= 3;
    assert(!trial_client_rect(h,&m,&c));
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp) / 'test')
    subprocess.run(['cc', '-Wall', '-Werror', '-x', 'c', '-', '-o', exe], input=source, text=True, check=True)
    subprocess.run([exe], check=True)
