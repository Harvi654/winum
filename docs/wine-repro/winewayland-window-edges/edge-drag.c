/* Can a window be made larger by dragging each of its edges and corners?
 *
 * edge-drag.exe [standard | own | asked] [X Y]    X Y: where the window is for the program, 200 200 without
 *                                           standard: frame of the system. own: the program draws its frame, 4 points left, right and bottom, none on top
 *                                           asked: the same, with iPaddedBorderWidth of the system in the place of 4, and the system finds the edges. Only three can be dragged
 *
 * edge-drag.py holds the mouse. For each edge the program prints where to press, waits, and prints how the size has changed.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static BOOL own, asked;
static int side = 4;
static int sizing, hittest;

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    RECT r;
    int x, y;

    switch (msg)
    {
    case WM_NCCALCSIZE:
        if (!own || !wp || IsZoomed(hwnd)) break;
        ((NCCALCSIZE_PARAMS *)lp)->rgrc[0].left += side;
        ((NCCALCSIZE_PARAMS *)lp)->rgrc[0].right -= side;
        ((NCCALCSIZE_PARAMS *)lp)->rgrc[0].bottom -= side;
        return 0;
    case WM_NCHITTEST:
        if (!own || asked || IsZoomed(hwnd)) break;
        GetWindowRect(hwnd, &r);
        x = (short)LOWORD(lp) < r.left + 4 ? 0 : (short)LOWORD(lp) >= r.right - 4 ? 2 : 1;
        y = (short)HIWORD(lp) < r.top + 4 ? 0 : (short)HIWORD(lp) >= r.bottom - 4 ? 2 : 1;
        if (x == 1 && y == 1) return HTCLIENT;
        return y == 0 ? HTTOP + (x == 0) + 2 * (x == 2) : y == 2 ? HTBOTTOM + (x == 0) + 2 * (x == 2) : x ? HTRIGHT : HTLEFT;
    case WM_NCLBUTTONDOWN:
        hittest = wp;
        break;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) == SC_SIZE) sizing = wp & 0xf;
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
}

static BOOL wait_answer(void)
{
    HANDLE thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
    DWORD code = 0;
    MSG msg;

    while (MsgWaitForMultipleObjects(1, &thread, FALSE, 15000, QS_ALLINPUT) == WAIT_OBJECT_0 + 1)
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
    GetExitCodeThread(thread, &code);
    CloseHandle(thread);
    return code == 1;
}

int main(int argc, char **argv)
{
    static const char *names[] = {"left", "top", "right", "bottom", "top left", "top right", "bottom left", "bottom right"};
    static const int dirs[][2] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), CreateSolidBrush(RGB(0, 0, 200)), 0, "edge-drag"};
    int i, bad = 0, x = argc > 3 ? atoi(argv[2]) : 200, y = argc > 3 ? atoi(argv[3]) : 200;
    HWND hwnd;

    asked = argc > 1 && !strcmp(argv[1], "asked");
    own = asked || (argc > 1 && !strcmp(argv[1], "own"));
    if (asked)
    {
        NONCLIENTMETRICSW ncm = {sizeof(ncm)};
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
        side = ncm.iPaddedBorderWidth;
        printf("iBorderWidth=%d iPaddedBorderWidth=%d SM_CXFRAME=%d SM_CXPADDEDBORDER=%d\n", ncm.iBorderWidth, side, GetSystemMetrics(SM_CXFRAME), GetSystemMetrics(92));
    }
    RegisterClassA(&wc);
    hwnd = CreateWindowA("edge-drag", "edge-drag", WS_OVERLAPPEDWINDOW | WS_VISIBLE, x, y, 400, 300, 0, 0, 0, 0);
    for (i = 0; i < 8; i++)
    {
        RECT before, after, client;

        SetWindowPos(hwnd, 0, x, y, 400, 300, SWP_NOZORDER | SWP_FRAMECHANGED);
        GetWindowRect(hwnd, &before);
        GetClientRect(hwnd, &client);
        MapWindowPoints(hwnd, 0, (POINT *)&client, 2);
        sizing = hittest = 0;
        /* direction, and how far the edge of the window is outside of the blue client area */
        printf("DRAG %d %d %ld %ld %ld %ld\n", dirs[i][0], dirs[i][1], client.left - before.left, client.top - before.top, before.right - client.right, before.bottom - client.bottom);
        fflush(stdout);
        if (!wait_answer()) { printf("INVALID no answer\n"); return 2; }
        GetWindowRect(hwnd, &after);
        printf("%-13s hit=%d size=%d  %+ld x %+ld%s\n", names[i], hittest, sizing, after.right - after.left - (before.right - before.left),
               after.bottom - after.top - (before.bottom - before.top),
               !!dirs[i][0] == (after.right - after.left > before.right - before.left) && !!dirs[i][1] == (after.bottom - after.top > before.bottom - before.top) ? "" : "  BAD");
        if (!!dirs[i][0] != (after.right - after.left > before.right - before.left) || !!dirs[i][1] != (after.bottom - after.top > before.bottom - before.top)) bad++;
        fflush(stdout);
    }
    printf("8 edges measured, %d bad\n", bad);
    return !!bad;
}
