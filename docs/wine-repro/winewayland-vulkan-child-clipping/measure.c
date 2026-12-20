/* Vulkan children below a smaller parent. Original probe, AI-assisted
 * (Codex), LGPL-2.1-or-later. Reuse winum's pinned present-stack-vk
 * renderer without changing its original measurement or entry point. */
#define main stack_probe_main
#include "present-stack-vk.c"
#undef main

static unsigned int samples;

static void sample(const char *phase, int height)
{
    POINT origin = {0, 0};
    DWORD start = GetTickCount();
    HDC dc;
    COLORREF center, left, band, edge;
    unsigned int i;
    POINT pts[] = {{240, 120}, {48, height + 12}, {240, height + 12}, {490, 120}};
    char hits[5] = {0};

    printf("watch=%s parent_height=%d\n", phase, height);
    fflush(stdout);
    while (GetTickCount() - start < 2000)
    {
        pump();
        if (!IsWindow(top)) exit(2);
        Sleep(10);
    }
    ClientToScreen(top, &origin);
    for (i = 0; i < ARRAYSIZE(pts); ++i)
    {
        HWND hit;
        pts[i].x += origin.x;
        pts[i].y += origin.y;
        hit = WindowFromPoint(pts[i]);
        hits[i] = hit == a.hwnd ? 'A' : hit && hit == b.hwnd ? 'B' : hit == top ? 'R' : '?';
    }
    dc = GetDC(NULL);
    center = GetPixel(dc, pts[0].x, pts[0].y);
    left = GetPixel(dc, pts[1].x, pts[1].y);
    band = GetPixel(dc, pts[2].x, pts[2].y);
    edge = GetPixel(dc, pts[3].x, pts[3].y);
    ReleaseDC(NULL, dc);
    printf("phase=%s hits=%s center/left/band/right_bgr=%08lx,%08lx,%08lx,%08lx frames=%u/%u\n",
           phase, hits, center, left, band, edge, (unsigned)a.frames, (unsigned)b.frames);
    fflush(stdout);
    ++samples;
}

int main(void)
{
    WNDCLASSA wc = {0};
    HWND parent, first, second;
    DWORD style = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

    SetProcessDPIAware();
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hbrBackground = GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "vk_clip_root";
    if (!RegisterClassA(&wc)) return fail("root class", GetLastError());
    top = CreateWindowA(wc.lpszClassName, "Vulkan clipping", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                        40, 40, 620, 420, NULL, NULL, wc.hInstance, NULL);
    if (!top) return fail("root", GetLastError());
    parent = CreateWindowA(wc.lpszClassName, "", style, 0, 0, 480, 240, top, NULL, wc.hInstance, NULL);
    if (!parent) return fail("parent", GetLastError());
    wc.hbrBackground = NULL;
    wc.lpszClassName = "vk_clip_child";
    if (!RegisterClassA(&wc)) return fail("child class", GetLastError());
    first = CreateWindowA(wc.lpszClassName, "", style, 0, 0, 480, 240, parent, NULL, wc.hInstance, NULL);
    if (!first) return fail("first", GetLastError());
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);
    if (init_instance() || chain_create(&a, first)) return 1;
    chain_present(&a, red);
    sample("first", 240);

    if (!SetWindowPos(first, NULL, 91, 27, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE))
        return fail("offset", GetLastError());
    second = CreateWindowA(wc.lpszClassName, "", style, 0, 0, 480, 240, parent, NULL, wc.hInstance, NULL);
    if (!second) return fail("second", GetLastError());
    if (chain_create(&b, second)) return 1;
    chain_present(&a, red);
    chain_present(&b, green);
    sample("second", 240);
    if (!SetWindowPos(first, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE) ||
        !SetWindowPos(second, HWND_BOTTOM, 91, 27, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE))
        return fail("switch", GetLastError());
    chain_present(&b, green);
    chain_present(&a, red);
    sample("back", 240);
    if (!MoveWindow(parent, 0, 0, 480, 200, TRUE)) return fail("shrink", GetLastError());
    sample("shrink-quiet", 200);
    chain_present(&b, green);
    chain_present(&a, red);
    sample("shrink-draw", 200);
    chain_destroy(&b);
    chain_destroy(&a);
    pvkDestroyDevice(device, NULL);
    pvkDestroyInstance(instance, NULL);
    DestroyWindow(top);
    printf("measurement=complete samples=%u\n", samples);
    return 0;
}
