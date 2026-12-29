/* When is a window that lies partly outside of the screen moved on it?
 *
 * A Wayland compositor doesn't tell where a window is shown. If the pointer is over a part that is outside of the
 * screen for Windows, the position is wrong, and winewayland moves the window. It asks the thread of the window to
 * do it. The pointer, the button and the window may have changed when that thread gets to it.
 *
 * on-screen.py holds the mouse. The window is 60 points outside on the left. There is no counterpart on Windows,
 * where the pointer can't get there.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static BOOL refuse;
static int asked, moved;

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    WINDOWPOS *pos = (WINDOWPOS *)lp;

    switch (msg)
    {
    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;
    case WM_NCHITTEST:
        return HTCLIENT;
    case WM_WINDOWPOSCHANGING:
        if (pos->flags & SWP_NOMOVE) break;
        asked++;
        if (refuse) pos->flags |= SWP_NOMOVE;
        break;
    case WM_MOVE:
        moved++;
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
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

/* Tells on-screen.py what to do. The thread handles no messages in the meantime if it is to be busy. */
static BOOL mouse(const char *what, BOOL busy)
{
    HANDLE thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
    DWORD code = 0, end = GetTickCount() + 15000;

    printf("MOUSE %s\n", what);
    fflush(stdout);
    while (WaitForSingleObject(thread, 0) && (int)(end - GetTickCount()) > 0)
    {
        if (busy) Sleep(10);
        else pump(20);
    }
    GetExitCodeThread(thread, &code);
    CloseHandle(thread);
    return code == 1;
}

int main(void)
{
    static const struct
    {
        const char *name, *mouse;
        BOOL busy, refuse;
        int left, asked;
    } cases[] =
    {
        {"the pointer stays over the outer part", "outer", FALSE, FALSE, 0, 1},
        {"the pointer stays there, the program is busy", "outer", TRUE, FALSE, 0, 1},
        {"the pointer goes to the inner part, the program is busy", "outer inner", TRUE, FALSE, -60, 0},
        {"the pointer leaves the window, the program is busy", "outer away", TRUE, FALSE, -60, 0},
        {"a button is pressed, the program is busy", "outer press", TRUE, FALSE, -60, 0},
        {"the button is released again and the pointer moved", "outer press release outer", TRUE, FALSE, 0, 1},
        {"two buttons are pressed and one of them released", "outer press right-press right-release outer", TRUE, FALSE, -60, 0},
        {"the program doesn't let the window be moved", "outer wave", FALSE, TRUE, -60, 1},
        {"it doesn't, and the pointer comes a second time", "outer wave inner outer wave", FALSE, TRUE, -60, 2},
    };
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW),
                    CreateSolidBrush(RGB(0, 0, 200)), 0, "on-screen"};
    int i, bad = 0;
    HWND hwnd;
    RECT r;

    RegisterClassA(&wc);
    hwnd = CreateWindowA("on-screen", "on-screen", WS_OVERLAPPEDWINDOW | WS_VISIBLE, -60, 200, 400, 300, 0, 0, 0, 0);
    SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    printf("CASES %d\n", (int)ARRAYSIZE(cases));
    pump(500);
    for (i = 0; i < ARRAYSIZE(cases); i++)
    {
        BOOL good;

        if (!mouse("away", FALSE)) break;
        refuse = FALSE;
        SetWindowPos(hwnd, 0, -60, 200, 400, 300, SWP_NOZORDER | SWP_FRAMECHANGED);
        pump(200);
        refuse = cases[i].refuse;
        asked = moved = 0;
        if (!mouse(cases[i].mouse, cases[i].busy)) break;
        pump(400);
        GetWindowRect(hwnd, &r);
        good = r.left == cases[i].left && r.top == 200 && asked == cases[i].asked;
        printf("RESULT %d %s %s: left %ld (%d), asked %d times (%d), moved %d times\n", i + 1, good ? "good" : "bad",
               cases[i].name, r.left, cases[i].left, asked, cases[i].asked, moved);
        fflush(stdout);
        if (!good) bad++;
        if (strstr(cases[i].mouse, "press") && !mouse("release", FALSE)) break;
    }
    if (i < ARRAYSIZE(cases)) { printf("INVALID no answer\n"); return 2; }
    return !!bad;
}
