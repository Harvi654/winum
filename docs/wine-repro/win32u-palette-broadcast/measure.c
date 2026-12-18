/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Measure palette notifications during activation without sending a broadcast.
 */
#include <windows.h>
#include <stdio.h>

static HWND target, peer;
static HANDLE ready;
static int answer, queries, local_count, self_count;
static LONG remote_count, sent_count, armed;
static const char name[] = "WinumPaletteProbe";

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_QUERYNEWPALETTE && hwnd == target && target)
    {
        queries++;
        if (answer >= 0) return answer;
    }
    if (msg == WM_PALETTEISCHANGING && target && (HWND)wp == target &&
        InterlockedCompareExchange(&armed, 0, 0))
    {
        if (GetWindowLongPtrA(hwnd, GWLP_USERDATA))
        {
            InterlockedIncrement(&remote_count);
            if (InSendMessageEx(NULL) & ISMEX_SEND) InterlockedIncrement(&sent_count);
        }
        else if (hwnd == target) self_count++;
        else local_count++;
    }
    if (msg == WM_DESTROY && GetWindowLongPtrA(hwnd, GWLP_USERDATA)) PostQuitMessage(0);
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static HWND window(int x)
{
    return CreateWindowA(name, name, WS_OVERLAPPEDWINDOW, x, 80, 200, 125,
                         NULL, NULL, GetModuleHandleA(NULL), NULL);
}

static DWORD WINAPI observe(void *unused)
{
    MSG msg;
    peer = window(500);
    if (peer)
    {
        SetWindowLongPtrA(peer, GWLP_USERDATA, 1);
        ShowWindow(peer, SW_SHOWNOACTIVATE);
    }
    SetEvent(ready);
    if (!peer) return 1;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) DispatchMessageA(&msg);
    return 0;
}

static void pump(void)
{
    DWORD start = GetTickCount();
    MSG msg;
    while (GetTickCount() - start < 300)
    {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        MsgWaitForMultipleObjects(0, NULL, FALSE, 10, QS_ALLINPUT);
    }
}

int main(void)
{
    WNDCLASSA wc = {0};
    HWND base;
    HDC dc;
    HANDLE thread;
    int i, valid = 1;
    const int replies[] = {-1, 0, 1, 0, 1};

    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpfnWndProc = proc;
    wc.lpszClassName = name;
    if (!RegisterClassA(&wc)) return 2;
    base = window(40);
    target = window(270);
    ready = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!base || !target || !ready) return 3;
    ShowWindow(base, SW_SHOW);
    ShowWindow(target, SW_SHOWNOACTIVATE);
    thread = CreateThread(NULL, 0, observe, NULL, 0, NULL);
    if (!thread || WaitForSingleObject(ready, 5000) != WAIT_OBJECT_0 || !peer) return 4;
    dc = GetDC(NULL);
    if (!dc) return 5;
    printf("bits=%u display_bpp=%d rc_palette=%d\n", (unsigned)(8*sizeof(void *)),
           GetDeviceCaps(dc, BITSPIXEL)*GetDeviceCaps(dc, PLANES),
           !!(GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE));
    ReleaseDC(NULL, dc);
    pump();

    InterlockedExchange(&armed, 1);
    SendMessageA(base, WM_PALETTEISCHANGING, (WPARAM)target, 0);
    SendMessageA(peer, WM_PALETTEISCHANGING, (WPARAM)target, 0);
    InterlockedExchange(&armed, 0);
    printf("direct local=%d peer=%ld sent=%ld\n", local_count, remote_count, sent_count);
    if (local_count != 1 || remote_count != 1) valid = 0;

    for (i = 0; i < 5; i++)
    {
        DWORD start, elapsed;
        int from_base, active, foreground;
        SetActiveWindow(base);
        pump();
        from_base = GetActiveWindow() == base;
        queries = local_count = self_count = 0;
        InterlockedExchange(&remote_count, 0);
        InterlockedExchange(&sent_count, 0);
        answer = replies[i];
        InterlockedExchange(&armed, 1);
        start = GetTickCount();
        SetActiveWindow(target);
        elapsed = GetTickCount() - start;
        pump();
        InterlockedExchange(&armed, 0);
        active = GetActiveWindow() == target;
        foreground = GetForegroundWindow() == target;
        if (!from_base || !active) valid = 0;
        printf("answer=%d from_base=%d active=%d foreground=%d query=%d self=%d local=%d peer=%ld sent=%ld ms=%lu\n",
               answer, from_base, active, foreground, queries, self_count, local_count,
               remote_count, sent_count, elapsed);
    }
    PostMessageA(peer, WM_CLOSE, 0, 0);
    if (WaitForSingleObject(thread, 5000) != WAIT_OBJECT_0) return 6;
    CloseHandle(thread);
    CloseHandle(ready);
    DestroyWindow(target);
    DestroyWindow(base);
    printf("measurement=complete controls=%d\n", valid);
    return valid ? 0 : 7;
}
