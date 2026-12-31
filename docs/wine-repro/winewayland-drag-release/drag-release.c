/* Is the left button released for a program after its window was dragged?
 *
 * drag-release.exe [self | other | again | two]     self: moves the mouse with SendInput(), for Windows. Without: edge-drag.py holds it, for Wayland
 *                                     other: as without, and a window of another process lies below. The window can't grow, so the pointer
 *                                     is over the other one at the end. Presses and releases are counted with a hook, whoever gets them
 *                                     again: as other without the caption, and the program is busy when the drag ends, until the button is pressed again over the
 *                                     other window and held for 1.5 seconds. That one must not end with the old drag
 *                                     two: as other without the caption, and the right button is pressed before the left one and released 0.6 seconds
 *                                     after it. It only shows what comes, nothing is judged
 *
 * The window is dragged at its right edge, its left edge, its right lower corner and its caption. For each: what
 * GetAsyncKeyState() and GetKeyState() say at the messages of the drag and 0.4 seconds after the release, and which
 * messages of the button the window gets.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static BOOL dragging, other, again, two;
static int hook_down, hook_up, events;
static struct { char what; DWORD time; } event[16];
static int buttonup, nc_buttonup, moves_down, moves_up;
static char enter[8], during[8], leave[8], returned[8];

/* the first letter is GetAsyncKeyState(), the second GetKeyState() */
static void get_state(char *str)
{
    sprintf(str, "%c%c", GetAsyncKeyState(VK_LBUTTON) & 0x8000 ? 'D' : 'u', GetKeyState(VK_LBUTTON) & 0x8000 ? 'D' : 'u');
}

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    LRESULT ret;

    switch (msg)
    {
    case WM_GETMINMAXINFO:
        if (!other) break;
        ((MINMAXINFO *)lp)->ptMaxTrackSize.x = 400;
        ((MINMAXINFO *)lp)->ptMaxTrackSize.y = 300;
        return 0;
    case WM_ENTERSIZEMOVE:
        get_state(enter);
        dragging = TRUE;
        /* what tells of the end waits until the button is pressed again */
        if (again) Sleep(1700);
        break;
    case WM_EXITSIZEMOVE: get_state(leave); dragging = FALSE; break;
    case WM_SIZE:
    case WM_MOVE: if (dragging) get_state(during); break;
    case WM_LBUTTONUP: buttonup++; break;
    case WM_NCLBUTTONUP: nc_buttonup++; break;
    case WM_MOUSEMOVE: if (wp & MK_LBUTTON) moves_down++; else moves_up++; break;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) != SC_SIZE && (wp & 0xfff0) != SC_MOVE) break;
        ret = DefWindowProcA(hwnd, msg, wp, lp);
        get_state(returned);
        return ret;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK mouse_hook(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && wp == WM_LBUTTONDOWN) hook_down++;
    if (code == HC_ACTION && wp == WM_LBUTTONUP) hook_up++;
    if (code == HC_ACTION && (wp == WM_LBUTTONDOWN || wp == WM_LBUTTONUP || wp == WM_RBUTTONDOWN || wp == WM_RBUTTONUP) && events < 16)
    {
        event[events].what = wp == WM_LBUTTONDOWN ? 'D' : wp == WM_LBUTTONUP ? 'u' : wp == WM_RBUTTONDOWN ? 'R' : 'r';
        event[events++].time = GetTickCount();
    }
    return CallNextHookEx(0, code, wp, lp);
}

/* of its own, so that the busy thread doesn't hold the mouse up */
static DWORD WINAPI hook_thread(void *arg)
{
    MSG msg;
    SetWindowsHookExA(WH_MOUSE_LL, mouse_hook, GetModuleHandleA(NULL), 0);
    while (GetMessageA(&msg, 0, 0, 0)) DispatchMessageA(&msg);
    return 0;
}

static POINT start;
static int dir_x, dir_y;

static void mouse(DWORD flags)
{
    INPUT input = {INPUT_MOUSE};
    input.mi.dwFlags = flags;
    SendInput(1, &input, sizeof(input));
    Sleep(150);
}

static DWORD WINAPI drag(void *arg)
{
    int i;

    Sleep(300);
    SetCursorPos(start.x, start.y);
    Sleep(100);
    mouse(MOUSEEVENTF_LEFTDOWN);
    for (i = 1; i <= 6; i++) { SetCursorPos(start.x + 3 * i * dir_x, start.y + 3 * i * dir_y); Sleep(50); }
    mouse(MOUSEEVENTF_LEFTUP);
    Sleep(400);
    /* and once more without the button */
    SetCursorPos(start.x - 40, start.y + 60);
    Sleep(100);
    return 1;
}

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
}

static BOOL wait_end(BOOL self)
{
    HANDLE thread = CreateThread(NULL, 0, self ? drag : read_line, NULL, 0, NULL);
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
    static const char *names[] = {"right", "left", "bottom right", "caption"};
    static const int dirs[][2] = {{1, 0}, {-1, 0}, {1, 1}, {0, 1}};
    WNDCLASSA wc = {CS_HREDRAW | CS_VREDRAW, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), CreateSolidBrush(RGB(0, 0, 200)), 0, "drag-release"};
    BOOL self = argc > 1 && !strcmp(argv[1], "self");
    int i, down = 0, invalid = 0, count = 4;
    PROCESS_INFORMATION pi = {0};
    HWND hwnd;

    again = argc > 1 && !strcmp(argv[1], "again");
    two = argc > 1 && !strcmp(argv[1], "two");
    if (again || two) count = 3;
    other = again || two || (argc > 1 && !strcmp(argv[1], "other"));
    if (argc > 1 && !strcmp(argv[1], "below")) wc.hbrBackground = GetStockObject(WHITE_BRUSH);
    RegisterClassA(&wc);
    if (argc > 1 && !strcmp(argv[1], "below"))
    {
        DWORD start_time = GetTickCount();
        MSG msg;
        CreateWindowA("drag-release", "below", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE, 0, 0, 1000, 700, 0, 0, 0, 0);
        while (GetTickCount() - start_time < 60000)
        {
            while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
            Sleep(5);
        }
        return 0;
    }
    if (other)
    {
        char path[MAX_PATH], command[MAX_PATH + 16];
        STARTUPINFOA si = {sizeof(si)};
        GetModuleFileNameA(NULL, path, MAX_PATH);
        sprintf(command, "\"%s\" below", path);
        CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
        Sleep(2000);
        CloseHandle(CreateThread(NULL, 0, hook_thread, NULL, 0, NULL));
    }
    hwnd = CreateWindowA("drag-release", "drag-release", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 400, 300, 0, 0, 0, 0);
    if (!hwnd) { printf("INVALID no window\n"); return 2; }
    SetForegroundWindow(hwnd);
    printf("states: first letter GetAsyncKeyState, second GetKeyState, D is down\nCASES %d\n", count);
    for (i = 0; i < count; i++)
    {
        RECT before, after, client;
        char last[8];
        BOOL dragged, bad;
        int j;

        if ((again || two) && i) /* the second press has put the other one above */
        {
            DestroyWindow(hwnd);
            hwnd = CreateWindowA("drag-release", "drag-release", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 400, 300, 0, 0, 0, 0);
            SetForegroundWindow(hwnd);
        }
        SetWindowPos(hwnd, 0, 200, 200, 400, 300, SWP_NOZORDER);
        GetWindowRect(hwnd, &before);
        GetClientRect(hwnd, &client);
        MapWindowPoints(hwnd, 0, (POINT *)&client, 2);
        hook_down = hook_up = events = 0;
        buttonup = nc_buttonup = moves_down = moves_up = 0;
        strcpy(enter, "--"); strcpy(during, "--"); strcpy(leave, "--"); strcpy(returned, "--");
        dir_x = dirs[i][0]; dir_y = dirs[i][1];
        start.x = dir_x < 0 ? client.left - 2 : dir_x > 0 ? client.right + 1 : (client.left + client.right) / 2;
        start.y = i == 3 ? client.top - 12 : dir_y > 0 ? client.bottom + 1 : (client.top + client.bottom) / 2;
        if (!self)
        {
            if (i == 3) printf("DRAG 0 -1 0 12 0 0");
            else printf("DRAG %d %d 2 2 2 2", dir_x, dir_y);
            printf(again ? " again\n" : two ? " two\n" : "\n");
            fflush(stdout);
        }
        if (!wait_end(self)) { printf("INVALID no answer\n"); return 2; }
        get_state(last);
        GetWindowRect(hwnd, &after);
        /* WM_SYSCOMMAND shows that the edge was hit, and the size that it was dragged. Without that the button proves nothing. */
        dragged = returned[0] != '-' && (!again || enter[0] != '-') && (i == 3 || other || after.right - after.left > 400 || after.bottom - after.top > 300);
        bad = strcmp(last, "uu") || hook_up != hook_down;
        if (again) /* two presses, each with its release, and the second as long as it was */
        {
            for (j = 0; j < events; j++) if (event[j].what != (j & 1 ? 'u' : 'D')) bad = TRUE;
            if (events != 4 || event[3].time - event[2].time < 1300) bad = TRUE;
        }
        if (again || two)
        {
            printf("ms:");
            for (j = 0; j < events; j++) printf(" %c%lu", event[j].what, event[j].time - event[0].time);
            printf("\n");
        }
        printf("RESULT %d %s %-13s size %+ld x %+ld, enter %s, during %s, exit %s, WM_SYSCOMMAND returned %s, after %s; WM_LBUTTONUP %d, WM_NCLBUTTONUP %d, WM_MOUSEMOVE with the button %d, without %s\n",
               i + 1, !dragged || (other && !hook_down) ? "invalid" : bad ? "bad" : "good", names[i], after.right - after.left - 400, after.bottom - after.top - 300, enter, during, leave, returned, last, buttonup, nc_buttonup, moves_down, moves_up ? "yes" : "no");
        if (other) printf("the hook saw %d presses and %d releases\n", hook_down, hook_up);
        fflush(stdout);
        if (!dragged || (other && !hook_down)) invalid++;
        else if (bad) down++;
    }
    if (pi.hProcess) TerminateProcess(pi.hProcess, 0);
    printf("%d drags, %d of them didn't happen, the button stays down or isn't released once after %d\n", count, invalid, down);
    return invalid ? 2 : !!down;
}
