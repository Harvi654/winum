/* Does the graphics of a child window stay in its place when the window is maximized and restored?
 *
 * The program draws the frame itself: the width of the frame of the system on each side while maximized, as the frame lies outside of the screen then, and 0 or 4 when restored.
 * A child window with OpenGL, green, covers the client area. The window below it is blue.
 * frame-switch.py looks at the screen: blue may be seen only where the frame of the restored window is.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>

static int side, zoomed;
static HWND child;
static BOOL draw = TRUE, follow = TRUE;

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCALCSIZE && wp)
    {
        RECT *rect = ((NCCALCSIZE_PARAMS *)lp)->rgrc;
        InflateRect(rect, IsZoomed(hwnd) ? -zoomed : -side, IsZoomed(hwnd) ? -zoomed : -side);
        return 0;
    }
    if (msg == WM_SIZE && child && follow) MoveWindow(child, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
    if (msg == WM_NCPAINT || msg == WM_NCACTIVATE)
    {
        HDC hdc = GetWindowDC(hwnd);
        HBRUSH brush = CreateSolidBrush(RGB(0, 0, 200));
        RECT rect;
        GetWindowRect(hwnd, &rect);
        OffsetRect(&rect, -rect.left, -rect.top);
        ExcludeClipRect(hdc, IsZoomed(hwnd) ? zoomed : side, IsZoomed(hwnd) ? zoomed : side, rect.right - (IsZoomed(hwnd) ? zoomed : side), rect.bottom - (IsZoomed(hwnd) ? zoomed : side));
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);
        ReleaseDC(hwnd, hdc);
        return 1;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static void frame(HDC hdc)
{
    RECT rect;
    GetClientRect(child, &rect);
    glViewport(0, 0, rect.right, rect.bottom);
    glClearColor(0, 200 / 255.0f, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    SwapBuffers(hdc);
}

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
}

static BOOL run(HDC hdc, int ms, HANDLE thread)
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        if (draw) frame(hdc);
        if (thread && !WaitForSingleObject(thread, 0)) return TRUE;
        MsgWaitForMultipleObjects(thread != 0, &thread, FALSE, 20, QS_ALLINPUT);
    }
    return FALSE;
}

int main(void)
{
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW | CS_OWNDC, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), CreateSolidBrush(RGB(0, 0, 200)), 0, "frame-switch"};
    PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24};
    int mode, i, number = 0;
    HGLRC context;
    HWND hwnd;
    HDC hdc;

    zoomed = GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
    printf("frame of the system %d\nCASES 20\n", zoomed);
    RegisterClassA(&wc);
    wc.lpfnWndProc = DefWindowProcA;
    wc.lpszClassName = "frame-switch child";
    RegisterClassA(&wc);
    hwnd = CreateWindowA("frame-switch", "frame-switch", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 100, 100, 600, 400, 0, 0, 0, 0);
    child = CreateWindowA("frame-switch child", "", WS_CHILD | WS_VISIBLE, 0, 0, 600, 400, hwnd, 0, 0, 0);
    hdc = GetDC(child);
    if (!SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd) || !(context = wglCreateContext(hdc)) || !wglMakeCurrent(hdc, context)) { printf("INVALID no OpenGL\n"); return 2; }

    /* mode 1: the child keeps its size and doesn't draw any more, as a page that has nothing new to show. Only its corner is looked at then. */
    for (mode = 0; mode < 2; mode++) for (side = 0; side <= 4; side += 4)
    {
        SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        for (i = 0; i < 5; i++)
        {
            HANDLE thread;

            draw = follow = !mode;
            ShowWindow(hwnd, i & 1 ? SW_MAXIMIZE : SW_RESTORE);
            run(hdc, 700, 0);
            printf("CASE %d %d %s, frame %d, %s\n", ++number, i & 1 ? 0 : side, i & 1 ? "maximized" : i ? "restored" : "at first", side, mode ? "stands still" : "draws");
            fflush(stdout);
            thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
            if (!run(hdc, 15000, thread)) { printf("INVALID no answer\n"); return 2; }
            CloseHandle(thread);
        }
    }
    printf("20 states measured\n");
    return 0;
}
