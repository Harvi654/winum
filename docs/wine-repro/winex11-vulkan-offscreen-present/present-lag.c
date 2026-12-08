/*
 * present-lag: does a D3D11 Present() reach the screen at once, or only
 * with the next one?
 *
 * Original, AI-assisted (Claude), LGPL-2.1-or-later.
 *
 * A window with a D3D11 flip-model swap chain, either on a child window
 * (default, "child") or on the top-level window itself ("top"). Each turn
 * of the mouse wheel or press of Space clears the swap chain to the next
 * colour of red, green, blue and presents once. Nothing else is drawn:
 * no title or text changes, so no other window update can carry a
 * delayed frame to the screen. Watch whether the colour follows each
 * notch at once, or shows the previous colour until the next event.
 *
 * "auto" (second argument) measures instead: 30 presents, 250 ms apart,
 * and after each one the pixel at the centre of the swap chain window is
 * read from the screen (GetDC(NULL), GetPixel) every millisecond for up to
 * a second. It prints the colour seen right after Present() returned and
 * how long it took until the screen showed the new colour. Keep the
 * window uncovered and do not move the mouse over it while it runs.
 *
 * Usage: present-lag.exe [child|top] [auto]
 */
#define COBJMACROS
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static IDXGISwapChain *swapchain;
static ID3D11Device *device;
static ID3D11DeviceContext *context;
static ID3D11RenderTargetView *rtv;
static HWND target;
static unsigned int frame;

static const float colours[3][4] =
{
    {0.8f, 0.1f, 0.1f, 1.0f}, /* red */
    {0.1f, 0.7f, 0.1f, 1.0f}, /* green */
    {0.1f, 0.2f, 0.9f, 1.0f}, /* blue */
};
static const char *names[3] = {"red", "green", "blue"};

static COLORREF expected_colour(unsigned int n)
{
    const float *c = colours[n % 3];
    return RGB((int)(c[0] * 255.0f + 0.5f), (int)(c[1] * 255.0f + 0.5f), (int)(c[2] * 255.0f + 0.5f));
}

static BOOL colour_close(COLORREF a, COLORREF b)
{
    return abs(GetRValue(a) - GetRValue(b)) <= 8 && abs(GetGValue(a) - GetGValue(b)) <= 8
            && abs(GetBValue(a) - GetBValue(b)) <= 8;
}

static void pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

static void present_next(const char *why)
{
    const float *c = colours[frame % 3];
    LARGE_INTEGER t, f;
    HRESULT hr;

    ID3D11DeviceContext_OMSetRenderTargets(context, 1, &rtv, NULL);
    ID3D11DeviceContext_ClearRenderTargetView(context, rtv, c);
    hr = IDXGISwapChain_Present(swapchain, 1, 0);
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    printf("frame %u %s (%s) presented hr %#lx t %.3f s\n", frame, names[frame % 3], why,
           (unsigned long)hr, (double)t.QuadPart / (double)f.QuadPart);
    fflush(stdout);
    frame++;
}

static LRESULT CALLBACK top_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_MOUSEWHEEL:
        present_next("wheel");
        return 0;
    case WM_KEYDOWN:
        if (wparam == VK_SPACE) present_next("space");
        else if (wparam == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK child_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static int fail(const char *what, HRESULT hr)
{
    printf("FAIL %s hr %#lx\n", what, (unsigned long)hr);
    return 1;
}

static int measure(void)
{
    unsigned int i, ms, seen = 0, late = 0, never = 0;
    COLORREF want, before, now = 0;
    LARGE_INTEGER f, t0, t1;
    POINT centre;
    RECT rc;
    HDC screen;

    GetClientRect(target, &rc);
    centre.x = rc.right / 2;
    centre.y = rc.bottom / 2;
    ClientToScreen(target, &centre);
    QueryPerformanceFrequency(&f);
    screen = GetDC(NULL);
    for (ms = 0; ms < 500; ms += 10) { pump(); Sleep(10); }
    printf("start pixel %06lx (expected %06lx)\n", (unsigned long)GetPixel(screen, centre.x, centre.y),
           (unsigned long)expected_colour(frame - 1));
    for (i = 0; i < 30; i++)
    {
        want = expected_colour(frame);
        present_next("auto");
        QueryPerformanceCounter(&t0);
        before = GetPixel(screen, centre.x, centre.y);
        for (;;)
        {
            now = GetPixel(screen, centre.x, centre.y);
            QueryPerformanceCounter(&t1);
            if (colour_close(now, want)) break;
            if ((t1.QuadPart - t0.QuadPart) * 1000 > f.QuadPart * 1000) break;
            pump();
            Sleep(1);
        }
        if (colour_close(now, want))
        {
            double lat = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
            printf("  pixel right after Present %06lx (%s), new colour after %.1f ms\n", (unsigned long)before,
                   colour_close(before, want) ? "new" : "old", lat);
            seen++;
            if (lat > 100.0) late++;
        }
        else
        {
            printf("  pixel right after Present %06lx, still %06lx after 1000 ms (expected %06lx)\n",
                   (unsigned long)before, (unsigned long)now, (unsigned long)want);
            never++;
        }
        for (ms = 0; ms < 250; ms += 10) { pump(); Sleep(10); }
    }
    ReleaseDC(NULL, screen);
    printf("summary: %u presents, %u reached the screen within 1000 ms (%u after more than 100 ms), %u did not\n",
           i, seen, late, never);
    return never ? 2 : 0;
}

int main(int argc, char **argv)
{
    BOOL use_child = !(argc > 1 && !strcmp(argv[1], "top"));
    BOOL use_auto = argc > 2 && !strcmp(argv[2], "auto");
    DXGI_SWAP_CHAIN_DESC desc;
    ID3D11Texture2D *backbuffer;
    WNDCLASSA wc;
    HWND top;
    RECT rc;
    MSG msg;
    HRESULT hr;

    SetProcessDPIAware();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = top_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = GetStockObject(GRAY_BRUSH);
    wc.lpszClassName = "present_lag_top";
    RegisterClassA(&wc);
    wc.lpfnWndProc = child_proc;
    wc.hbrBackground = NULL;
    wc.lpszClassName = "present_lag_child";
    RegisterClassA(&wc);

    top = CreateWindowA("present_lag_top", use_child ? "present-lag child" : "present-lag top",
                        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 100, 100, 640, 480,
                        NULL, NULL, wc.hInstance, NULL);
    if (!top) return fail("CreateWindow top", HRESULT_FROM_WIN32(GetLastError()));
    target = top;
    if (use_child)
    {
        GetClientRect(top, &rc);
        target = CreateWindowA("present_lag_child", NULL, WS_CHILD | WS_VISIBLE,
                               40, 40, rc.right - 80, rc.bottom - 80, top, NULL, wc.hInstance, NULL);
        if (!target) return fail("CreateWindow child", HRESULT_FROM_WIN32(GetLastError()));
    }
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);
    GetClientRect(target, &rc);

    memset(&desc, 0, sizeof(desc));
    desc.BufferDesc.Width = rc.right;
    desc.BufferDesc.Height = rc.bottom;
    desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.OutputWindow = target;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0,
                                       D3D11_SDK_VERSION, &desc, &swapchain, &device, NULL, &context);
    if (FAILED(hr))
    {
        printf("hardware device failed hr %#lx, trying WARP\n", (unsigned long)hr);
        hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_WARP, NULL, 0, NULL, 0,
                                           D3D11_SDK_VERSION, &desc, &swapchain, &device, NULL, &context);
    }
    if (FAILED(hr)) return fail("D3D11CreateDeviceAndSwapChain", hr);
    hr = IDXGISwapChain_GetBuffer(swapchain, 0, &IID_ID3D11Texture2D, (void **)&backbuffer);
    if (FAILED(hr)) return fail("GetBuffer", hr);
    hr = ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)backbuffer, NULL, &rtv);
    ID3D11Texture2D_Release(backbuffer);
    if (FAILED(hr)) return fail("CreateRenderTargetView", hr);

    printf("mode %s, swap chain on %s window; wheel or Space: next colour, Esc: quit\n",
           use_child ? "child" : "top", use_child ? "a child" : "the top-level");
    fflush(stdout);
    present_next("start");

    if (use_auto)
    {
        int ret = measure();
        DestroyWindow(top);
        pump();
        ID3D11RenderTargetView_Release(rtv);
        ID3D11DeviceContext_Release(context);
        IDXGISwapChain_Release(swapchain);
        ID3D11Device_Release(device);
        return ret;
    }

    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    ID3D11RenderTargetView_Release(rtv);
    ID3D11DeviceContext_Release(context);
    IDXGISwapChain_Release(swapchain);
    ID3D11Device_Release(device);
    return 0;
}
