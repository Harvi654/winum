/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Measure screen pixels independently from hit testing and GL swap success.
 */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>

static HWND root, parent, child;
static BOOL advance, closed;
static unsigned swaps;

static const struct
{
    const char *name;
    int x, y, w, h, dx, dy;
    BOOL draw;
} phases[] =
{
    {"full",          128, 112, 360, 280,   0,   0, TRUE},
    {"inset",         128, 112, 240, 160, -60, -60, TRUE},
    {"move-quiet",    240, 176, 240, 160, -60, -60, FALSE},
    {"shrink-quiet",  240, 176, 160, 120, -60, -60, FALSE},
    {"shrink-draw",   240, 176, 160, 120, -60, -60, TRUE},
    {"outside-quiet", 240, 176, 160, 120, 200, -60, FALSE},
    {"restore-quiet", 128, 112, 240, 160, -60, -60, FALSE},
    {"restore-draw",  128, 112, 240, 160, -60, -60, TRUE}
};

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLOSE || (msg == WM_KEYDOWN && wp == VK_ESCAPE))
    {
        closed = TRUE;
        return 0;
    }
    if (msg == WM_KEYDOWN && wp == VK_SPACE && !(lp & (1L << 30)))
    {
        advance = TRUE;
        return 0;
    }
    if (msg == WM_PAINT && hwnd == root)
    {
        PAINTSTRUCT ps;
        RECT marker = {12, 12, 36, 36};
        HDC dc = BeginPaint(hwnd, &ps);
        SetDCBrushColor(dc, RGB(255, 0, 255));
        FillRect(dc, &marker, GetStockObject(DC_BRUSH));
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static BOOL pump(DWORD duration, BOOL step)
{
    DWORD start = GetTickCount(), elapsed;
    MSG msg;

    advance = FALSE;
    for (;;)
    {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (closed) return FALSE;
        if (step && advance) return TRUE;
        elapsed = GetTickCount() - start;
        if (elapsed >= duration) return !step;
        MsgWaitForMultipleObjects(0, NULL, FALSE, duration - elapsed, QS_ALLINPUT);
    }
}

static HGLRC setup_gl(HDC dc)
{
    const DWORD flags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    PIXELFORMATDESCRIPTOR pfd;
    int i, count = DescribePixelFormat(dc, 0, 0, NULL);

    for (i = 1; i <= count; ++i)
    {
        if (!DescribePixelFormat(dc, i, sizeof(pfd), &pfd)) continue;
        if ((pfd.dwFlags & flags) != flags || (pfd.dwFlags & PFD_STEREO) ||
            pfd.iPixelType != PFD_TYPE_RGBA || pfd.iLayerType != PFD_MAIN_PLANE ||
            pfd.cRedBits != 8 || pfd.cGreenBits != 8 || pfd.cBlueBits != 8 || pfd.cAlphaBits != 8)
            continue;
        if (!SetPixelFormat(dc, i, &pfd)) return NULL;
        printf("rgba=8/8/8/8 depth=%u stencil=%u\n", pfd.cDepthBits, pfd.cStencilBits);
        return wglCreateContext(dc);
    }
    puts("rgba8=unavailable");
    return NULL;
}

/* Source coordinates are relative to the upper left of the 360x280 child. */
static void fill(int x, int y, int w, int h, int r, int g, int b)
{
    glScissor(x, 280 - y - h, w, h);
    glClearColor(r, g, b, 1);
    glClear(GL_COLOR_BUFFER_BIT);
}

static BOOL render(HDC dc)
{
    GLenum error;
    glEnable(GL_SCISSOR_TEST);
    fill(0, 0, 360, 280, 1, 0, 0);
    fill(80, 0, 40, 280, 0, 1, 1);
    fill(0, 80, 360, 40, 1, 1, 0);
    fill(80, 80, 40, 40, 1, 1, 1);
    glDisable(GL_SCISSOR_TEST);
    glFinish();
    if ((error = glGetError()))
    {
        printf("gl_error=%#x\n", error);
        return FALSE;
    }
    if (!SwapBuffers(dc)) return FALSE;
    ++swaps;
    return TRUE;
}

static BOOL measure(unsigned int i)
{
    int w = phases[i].w, h = phases[i].h;
    POINT pts[] = {{12,12}, {40,12}, {12,40}, {40,40}, {100,100},
                   {-16,72}, {w+16,72}, {72,-16}, {72,h+16}, {w-12,h-12}, {228,72}};
    POINT origin = {0,0}, offset = {0,0};
    RECT rc;
    HDC screen;
    char hits[ARRAYSIZE(pts) + 1] = {0};
    unsigned int j;

    if (!GetClientRect(parent, &rc) || rc.right != w || rc.bottom != h ||
        !GetClientRect(child, &rc) || rc.right != 360 || rc.bottom != 280) return FALSE;
    MapWindowPoints(parent, root, &origin, 1);
    MapWindowPoints(child, parent, &offset, 1);
    if (origin.x != phases[i].x || origin.y != phases[i].y ||
        offset.x != phases[i].dx || offset.y != phases[i].dy) return FALSE;

    screen = GetDC(NULL);
    printf("phase=%s box=%ld,%ld,%d,%d offset=%ld,%ld swaps=%u rgb=",
           phases[i].name, origin.x, origin.y, w, h, offset.x, offset.y, swaps);
    for (j = 0; j < ARRAYSIZE(pts); ++j)
    {
        COLORREF rgb;
        HWND hit;
        POINT pt = pts[j];
        if (!ClientToScreen(parent, &pt)) return FALSE;
        hit = WindowFromPoint(pt);
        hits[j] = hit == child ? 'C' : hit == parent ? 'P' : hit == root ? 'R' : '?';
        rgb = screen ? GetPixel(screen, pt.x, pt.y) : CLR_INVALID;
        if (j) putchar(',');
        if (rgb == CLR_INVALID) putchar('-');
        else printf("%02x%02x%02x", GetRValue(rgb), GetGValue(rgb), GetBValue(rgb));
    }
    if (screen) ReleaseDC(NULL, screen);
    printf(" hits=%s\n", hits);
    fflush(stdout);
    return TRUE;
}

int main(int argc, char **argv)
{
    WNDCLASSA wc = {0};
    BOOL step = argc == 2 && !strcmp(argv[1], "--step");
    HGLRC context = NULL;
    HDC dc = NULL;
    unsigned int i = 0;
    int ret = 2;

    if (argc != 1 && !step) return 2;
    SetProcessDPIAware();
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hbrBackground = GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "ClipFrame";
    if (!RegisterClassA(&wc)) goto done;
    wc.style = CS_OWNDC;
    wc.hbrBackground = NULL;
    wc.lpszClassName = "ClipGL";
    if (!RegisterClassA(&wc)) goto done;
    root = CreateWindowA("ClipFrame", "Client clipping", WS_POPUP | WS_CLIPCHILDREN,
                         40, 40, 600, 440, NULL, NULL, wc.hInstance, NULL);
    if (!root) goto done;
    parent = CreateWindowA("ClipFrame", "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                           128, 112, 360, 280, root, NULL, wc.hInstance, NULL);
    if (!parent) goto done;
    child = CreateWindowA("ClipGL", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                          0, 0, 360, 280, parent, NULL, wc.hInstance, NULL);
    if (!child) goto done;
    ShowWindow(root, SW_SHOW);
    if (!pump(400, FALSE) || !(dc = GetDC(child)) || !(context = setup_gl(dc)) ||
        !wglMakeCurrent(dc, context)) goto done;
    for (i = 0; i < ARRAYSIZE(phases); ++i)
    {
        if (!i || phases[i].x != phases[i-1].x || phases[i].y != phases[i-1].y ||
            phases[i].w != phases[i-1].w || phases[i].h != phases[i-1].h)
            if (!SetWindowPos(parent, NULL, phases[i].x, phases[i].y, phases[i].w, phases[i].h,
                              SWP_NOACTIVATE | SWP_NOZORDER)) goto done;
        if (!i || phases[i].dx != phases[i-1].dx || phases[i].dy != phases[i-1].dy)
            if (!SetWindowPos(child, NULL, phases[i].dx, phases[i].dy, 0, 0,
                              SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER)) goto done;
        if (!pump(150, FALSE) || (phases[i].draw && !render(dc)) ||
            !pump(600, FALSE) || !measure(i)) goto done;
        if (step && !pump(60000, TRUE)) goto done;
    }
    printf("measurement=complete samples=%u swaps=%u\n", i, swaps);
    ret = 0;
done:
    if (ret) printf("measurement=incomplete phase=%u last_error=%lu\n", i, GetLastError());
    if (context)
    {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(context);
    }
    if (dc) ReleaseDC(child, dc);
    if (root) DestroyWindow(root);
    return ret;
}
