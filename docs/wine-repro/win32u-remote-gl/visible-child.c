/* AI-assisted (Codex), original code; LGPL-2.1-or-later.
 * Measure the displayed centre of a GL child owned by a second process.
 * Windows supplies the reference. On Wayland also record the visible colours.
 */
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define FRAME_READY (WM_APP + 1)
#define NEXT_FRAME  (WM_APP + 2)

static HWND renderer;
static unsigned phase;
static unsigned samples;

static LRESULT CALLBACK owner_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == FRAME_READY)
    {
        renderer = (HWND)lp;
        phase = wp;
        if (!SetTimer(hwnd, 1, 1500, NULL)) PostQuitMessage(1);
        return 0;
    }
    if (msg == WM_TIMER && wp == 1)
    {
        RECT rect;
        POINT pt;
        HDC screen;
        COLORREF color;
        KillTimer(hwnd, 1);
        if (!GetClientRect(renderer, &rect)) { PostQuitMessage(1); return 0; }
        pt.x = rect.right / 2;
        pt.y = rect.bottom / 2;
        if (!ClientToScreen(renderer, &pt)) { PostQuitMessage(1); return 0; }
        screen = GetDC(NULL);
        color = GetPixel(screen, pt.x, pt.y);
        ReleaseDC(NULL, screen);
        if (color == CLR_INVALID)
            printf("screen phase=%u expected=%s unavailable\n", phase, phase == 1 ? "green" : "blue");
        else
            printf("screen phase=%u expected=%s rgb=%u,%u,%u size=%ldx%ld\n", phase,
                   phase == 1 ? "green" : "blue", GetRValue(color), GetGValue(color),
                   GetBValue(color), rect.right, rect.bottom);
        fflush(stdout);
        samples++;
        if (phase == 1)
            SetWindowPos(hwnd, NULL, 0, 0, 420, 290, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (!PostMessageW(renderer, NEXT_FRAME, 0, 0)) PostQuitMessage(1);
        return 0;
    }
    if (msg == WM_CLOSE) { PostQuitMessage(1); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int render_child(HWND owner)
{
    PIXELFORMATDESCRIPTOR pfd = {0};
    WNDCLASSW cls = {0};
    HGLRC rc;
    HWND child;
    HDC dc;
    MSG msg;
    RECT rect;
    int format, n;
    cls.lpszClassName = L"RemoteGLChild";
    cls.hInstance = GetModuleHandleW(NULL);
    cls.style = CS_OWNDC;
    cls.lpfnWndProc = DefWindowProcW;
    if (!RegisterClassW(&cls)) return 1;
    child = CreateWindowW(cls.lpszClassName, NULL, WS_CHILD | WS_VISIBLE, 12, 12, 100, 100,
                          owner, NULL, cls.hInstance, NULL);
    if (!child || !(dc = GetDC(child))) return 1;
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    format = ChoosePixelFormat(dc, &pfd);
    if (!format || !SetPixelFormat(dc, format, &pfd) || !(rc = wglCreateContext(dc)) ||
        !wglMakeCurrent(dc, rc)) return 1;
    for (n = 1; n <= 2; ++n)
    {
        if (!GetClientRect(owner, &rect) ||
            !MoveWindow(child, 12, 12, rect.right - 24, rect.bottom - 24, TRUE)) return 1;
        glClearColor(0, n == 1, n == 2, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        if (glGetError() || !SwapBuffers(dc) || !PostMessageW(owner, FRAME_READY, n, (LPARAM)child)) return 1;
        while (GetMessageW(&msg, NULL, 0, 0) > 0)
        {
            if (msg.hwnd == child && msg.message == NEXT_FRAME) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (msg.message != NEXT_FRAME) return 1;
    }
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(rc);
    ReleaseDC(child, dc);
    DestroyWindow(child);
    return 0;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    PROCESS_INFORMATION pi;
    STARTUPINFOW si = {0};
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 80];
    HWND owner;
    DWORD start, wait, status = 1, len;
    MSG msg;
    int ret = 1;
    SetProcessDPIAware();
    if (argc == 3 && !strcmp(argv[1], "child"))
        return render_child((HWND)(uintptr_t)strtoull(argv[2], NULL, 16));
    cls.lpfnWndProc = owner_proc;
    cls.lpszClassName = L"RemoteGLOwner";
    cls.hInstance = GetModuleHandleW(NULL);
    cls.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassW(&cls)) return 1;
    owner = CreateWindowW(cls.lpszClassName, L"Remote GL: green, then blue", WS_OVERLAPPEDWINDOW |
                          WS_VISIBLE | WS_CLIPCHILDREN, 60, 60, 340, 250, NULL, NULL, cls.hInstance, NULL);
    if (!owner) return 1;
    len = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!len || len >= MAX_PATH) return 1;
    swprintf(cmd, sizeof(cmd) / sizeof(*cmd), L"\"%ls\" child %llx", exe, (unsigned long long)(uintptr_t)owner);
    si.cb = sizeof(si);
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 1;
    CloseHandle(pi.hThread);
    start = GetTickCount();
    do
    {
        wait = MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, 100, QS_ALLINPUT);
        if (wait == WAIT_OBJECT_0)
        {
            if (GetExitCodeProcess(pi.hProcess, &status) && !status && samples == 2) ret = 0;
            break;
        }
        if (wait == WAIT_FAILED) break;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) goto done;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    } while (GetTickCount() - start < 30000);
done:
    if (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 2);
    CloseHandle(pi.hProcess);
    DestroyWindow(owner);
    printf("measurement=%s samples=%u\n", ret ? "incomplete" : "complete", samples);
    return ret;
}
