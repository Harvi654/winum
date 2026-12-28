/* Is the graphics of a child window cut at the edges of its parents?
 *
 * ancestor-clip.exe [other] [stress]      other: another process draws, as a web view does
 *                                         stress: 12 seconds of changes at random while it draws, and nothing to look at. A part that is outside of the
 *                                         image ends the connection to the compositor, and the program with it
 *
 * A window without a frame, magenta with a yellow square in its corner, has a panel, cyan, and that has a child window which Direct3D 11 draws into.
 * The colour of each of its points tells the position in the child. ancestor-clip.py looks at the screen.
 * With "renderer"="gl" or "vulkan" in HKCU\Software\Wine\Direct3D it goes through OpenGL or Vulkan.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define COBJMACROS
#include <initguid.h>
#include <windows.h>
#include <d3d11.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HANDLE go, stop;
static HWND top, panel, child;

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rect = {0, 0, 12, 12};
        HBRUSH brush = CreateSolidBrush(RGB(250, 250, 0));
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/* draws into the window whenever "go" is set */
static DWORD WINAPI draw(void *arg)
{
    DXGI_SWAP_CHAIN_DESC desc = {{0}};
    ID3D11DeviceContext *context;
    IDXGISwapChain *swapchain;
    ID3D11Device *device;
    UINT width = 0, height = 0;
    DWORD *bits = NULL;
    HWND hwnd = arg;
    HRESULT hr;

    desc.BufferDesc.Width = desc.BufferDesc.Height = 16;
    desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 1;
    desc.OutputWindow = hwnd;
    desc.Windowed = TRUE;
    if (FAILED(hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &desc, &swapchain, &device, NULL, &context)))
    {
        printf("INVALID no Direct3D %#lx\n", hr);
        fflush(stdout);
        return 2;
    }
    for (;;)
    {
        HANDLE wait[2] = {stop, go};
        ID3D11Texture2D *texture;
        RECT rect;
        UINT x, y;

        if (WaitForMultipleObjects(2, wait, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) return 0;
        GetClientRect(hwnd, &rect);
        if (rect.right <= 0 || rect.bottom <= 0) { Sleep(10); continue; }
        if (rect.right != width || rect.bottom != height)
        {
            width = rect.right;
            height = rect.bottom;
            IDXGISwapChain_ResizeBuffers(swapchain, 0, width, height, DXGI_FORMAT_UNKNOWN, 0);
            bits = realloc(bits, width * height * 4);
            for (y = 0; y < height; y++) for (x = 0; x < width; x++)
                bits[y * width + x] = 0xff000000 | (x & 255) << 16 | (y & 255) << 8 | (100 + (x >> 8) * 8 + (y >> 8) * 32);
        }
        if (SUCCEEDED(IDXGISwapChain_GetBuffer(swapchain, 0, &IID_ID3D11Texture2D, (void **)&texture)))
        {
            ID3D11DeviceContext_UpdateSubresource(context, (ID3D11Resource *)texture, 0, NULL, bits, width * 4, 0);
            ID3D11Texture2D_Release(texture);
        }
        IDXGISwapChain_Present(swapchain, 0, 0);
        Sleep(10);
    }
}

static void pump(DWORD ms)
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        MsgWaitForMultipleObjects(0, NULL, FALSE, 10, QS_ALLINPUT);
    }
}

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
}

/* where the child is, and what may be seen of it, from the corner of the window */
static BOOL look(const char *name)
{
    static int number;
    RECT all, seen, rect;
    HANDLE thread;
    DWORD start = GetTickCount();

    pump(400);
    GetClientRect(child, &all);
    MapWindowPoints(child, top, (POINT *)&all, 2);
    GetClientRect(panel, &rect);
    MapWindowPoints(panel, top, (POINT *)&rect, 2);
    if (!IntersectRect(&seen, &all, &rect)) SetRectEmpty(&seen);
    GetClientRect(top, &rect);
    if (!IntersectRect(&seen, &seen, &rect)) SetRectEmpty(&seen);
    printf("CASE %d %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %s\n", ++number, rect.right, rect.bottom, all.left, all.top, all.right, all.bottom, seen.left, seen.top, seen.right, seen.bottom, name);
    fflush(stdout);
    thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
    while (WaitForSingleObject(thread, 0))
    {
        if (GetTickCount() - start > 15000) { printf("INVALID no answer\n"); return FALSE; }
        pump(20);
    }
    CloseHandle(thread);
    return TRUE;
}

static void size(HWND hwnd, int width, int height) { SetWindowPos(hwnd, 0, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); }
static void move(HWND hwnd, int x, int y) { SetWindowPos(hwnd, 0, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); }
static void quiet(BOOL quiet) { if (quiet) ResetEvent(go); else SetEvent(go); pump(200); }

int main(int argc, char **argv)
{
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), CreateSolidBrush(RGB(200, 0, 200)), 0, "ancestor-clip"};
    BOOL stress = argc > 1 && !strcmp(argv[argc - 1], "stress");
    int i, still;

    if (argc > 2 && !strcmp(argv[1], "draw"))
    {
        go = OpenEventA(SYNCHRONIZE, FALSE, "ancestor-clip go");
        stop = OpenEventA(SYNCHRONIZE, FALSE, "ancestor-clip stop");
        return draw((HWND)(ULONG_PTR)strtoul(argv[2], NULL, 16));
    }
    go = CreateEventA(NULL, TRUE, TRUE, "ancestor-clip go");
    stop = CreateEventA(NULL, TRUE, FALSE, "ancestor-clip stop");
    RegisterClassA(&wc);
    wc.lpfnWndProc = DefWindowProcA;
    wc.hbrBackground = CreateSolidBrush(RGB(0, 200, 200));
    wc.lpszClassName = "ancestor-clip panel";
    RegisterClassA(&wc);
    wc.hbrBackground = 0;
    wc.lpszClassName = "ancestor-clip child";
    RegisterClassA(&wc);
    top = CreateWindowA("ancestor-clip", "ancestor-clip", WS_POPUP | WS_CLIPCHILDREN | WS_VISIBLE, 100, 100, 700, 500, 0, 0, 0, 0);
    panel = CreateWindowA("ancestor-clip panel", "", WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE, 20, 20, 660, 460, top, 0, 0, 0);
    child = CreateWindowA("ancestor-clip child", "", WS_CHILD | WS_VISIBLE, 30, 30, 500, 350, panel, 0, 0, 0);
    pump(300);
    if (argc > 1 && !strcmp(argv[1], "other"))
    {
        STARTUPINFOA si = {sizeof(si)};
        PROCESS_INFORMATION pi;
        char command[MAX_PATH + 40];
        sprintf(command, "\"%s\" draw %lx", argv[0], (ULONG)(ULONG_PTR)child);
        if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) { printf("INVALID no process\n"); return 2; }
        pump(1500);
    }
    else CreateThread(NULL, 0, draw, child, 0, NULL);
    pump(1000);

    if (stress)
    {
        DWORD start = GetTickCount();
        printf("CASES 1\n");
        fflush(stdout);
        for (i = 0; GetTickCount() - start < 12000; i++)
        {
            switch (rand() % 5)
            {
            case 0: size(top, 100 + rand() % 700, 100 + rand() % 500); break;
            case 1: size(panel, 50 + rand() % 650, 50 + rand() % 450); break;
            case 2: size(child, 1 + rand() % 600, 1 + rand() % 400); break;
            case 3: move(child, rand() % 700 - 200, rand() % 500 - 200); break;
            case 4: if (rand() % 4) SetEvent(go); else ResetEvent(go); break;
            }
            pump(rand() % 12);
        }
        printf("RESULT 1 good %d changes, the program is still there\n", i);
        fflush(stdout);
        SetEvent(stop);
        pump(200);
        return 0;
    }

#define LOOK(name) if (!look(still ? name ", stands still" : name ", draws")) return 2
    printf("CASES 18\n");
    for (still = 0; still < 2; still++)
    {
        quiet(still);
        LOOK("all of it");
        size(panel, 300, 250);
        LOOK("the panel is smaller");
        size(panel, 660, 460);
        quiet(FALSE);
        quiet(still);
        size(top, 400, 300);
        LOOK("the window is smaller");
        size(top, 700, 500);
        quiet(FALSE);
        quiet(still);
        move(child, -70, -90);
        LOOK("over the left upper corner");
        move(child, 250, 200);
        LOOK("over the right lower corner");
        move(child, 700, 30);
        LOOK("outside");
        move(child, 30, 30);
        quiet(FALSE);
        quiet(still);
        for (i = 0; i <= 20; i++) { size(top, 700 - i * 15, 500 - i * 10); pump(20); }
        LOOK("the window is made smaller step by step");
        for (i = 20; i >= 0; i--) { size(top, 700 - i * 15, 500 - i * 10); pump(20); }
        quiet(FALSE);
        quiet(still);
        LOOK("all of it again");
    }
    quiet(FALSE);
    still = 0;
    move(child, 250, 200);
    for (i = 0; i <= 10; i++) { size(child, 500 - i * 20, 350 - i * 20); pump(20); }
    LOOK("the child is made smaller while cut");
    for (i = 0; i <= 10; i++) { size(child, 300 + i * 30, 150 + i * 30); pump(20); }
    LOOK("the child is made larger while cut");
    quiet(TRUE);
    SetEvent(stop);
    printf("18 cases measured\n");
    fflush(stdout);
    pump(200);
    return 0;
}
