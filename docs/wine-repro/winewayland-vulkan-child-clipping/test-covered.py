"""Exercise the actual viewport decision with synthetic geometry and no compositor."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import sys

source = (Path(sys.argv[1]) / 'dlls/winewayland.drv/wayland_surface.c').read_text()
start = source.index('    RECT rect = client_rect ? *client_rect : client->rect;', source.index('static void wayland_surface_reconfigure_client('))
end = source.index('    if (changed)', start)
code = source[start:end]
assert 'vk_constrained' in code, 'no path for a covered child with a small lifetime limit'
prelude = r"""
#include <assert.h>
#include <string.h>
typedef int BOOL;
typedef struct { int left,top,right,bottom; } RECT;
typedef struct { int cx,cy; } SIZE;
struct client { SIZE vk_size,gl_size,vk_limit; RECT gl_clip,gl_source,rect; BOOL vk_covered; RECT vk_constrained; };
#define IsRectEmpty(p) ((p)->right <= (p)->left || (p)->bottom <= (p)->top)
#define EqualRect(a,b) (!memcmp(a,b,sizeof(RECT)))
#define SetRectEmpty(a) memset(a,0,sizeof(RECT))
#define TRACE_(x) discard
#define discard(...)
static void OffsetRect(RECT *r,int x,int y){ r->left+=x;r->right+=x;r->top+=y;r->bottom+=y; }
static int check(struct client *client, int bottom, int crop) {
    RECT *client_rect=&client->rect;
"""
test = """
    assert(rect.bottom == bottom && rect.left == 6 && rect.top == 218);
    assert((!IsRectEmpty(&src)) == crop);
    client->gl_source = src;
    return changed;
}
int main(void) {
    struct client c={.rect={6,218,1914,1034},.vk_size={1908,816},
                     .vk_limit={2,2},.gl_clip={0,0,1908,789}};
    assert(!check(&c,1034,0));
    c.vk_covered=1;
    assert(check(&c,1007,0));
    assert(!check(&c,1007,0));
    c.gl_clip.bottom=780;
    assert(check(&c,998,0));
    c.vk_covered=0;
    assert(check(&c,1034,0));
    c.vk_limit=c.vk_size;
    assert(check(&c,998,1));
    c.vk_size=(SIZE){0,0};
    c.gl_size=(SIZE){1908,816};
    assert(!check(&c,998,1));
}
"""
with TemporaryDirectory() as tmp:
    exe = str(Path(tmp) / 'covered')
    subprocess.run(['cc','-std=c11','-Wall','-Werror','-x','c','-o',exe,'-'],
                   input=prelude+code+test, text=True, check=True)
    subprocess.run([exe], check=True)
