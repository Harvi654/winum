/* Two owned windows without a caption change places: the owner becomes the owned one.
 *
 * Both are subsurfaces in winewayland, one on the other. In between, before the other one is updated, each of them
 * would lie on the other, which is a protocol error and ends the program.
 *
 * owner-circle.exe NUMBER puts so many small windows between the two, each one owned by the one before.
 *
 * owner-circle.py looks at the screen: red and green overlap by a half, and the one on top is seen in full.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static DWORD WINAPI read_line(void *arg)
{
    char line[16];
    return fgets(line, sizeof(line), stdin) != NULL;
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

static BOOL look(int number, const char *top, const char *name)
{
    HANDLE thread;
    DWORD code = 0;
    int i;

    pump(400);
    printf("LOOK %d %s %s\n", number, top, name);
    fflush(stdout);
    thread = CreateThread(NULL, 0, read_line, NULL, 0, NULL);
    for (i = 0; i < 200 && WaitForSingleObject(thread, 0); i++) pump(50);
    GetExitCodeThread(thread, &code);
    CloseHandle(thread);
    return code == 1;
}

static HWND create(const char *name, COLORREF color, DWORD style, HWND owner, int x, int y, int cx, int cy)
{
    WNDCLASSA wc = {0, DefWindowProcA, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW),
                    CreateSolidBrush(color), 0, name};
    RegisterClassA(&wc);
    return CreateWindowA(name, name, style | WS_VISIBLE, x, y, cx, cy, owner, 0, 0, 0);
}

/* window gets the main window as its owner, and becomes the owner of other */
static void exchange(HWND main, HWND window, HWND other)
{
    SetWindowLongPtrA(window, GWLP_HWNDPARENT, (LONG_PTR)main);
    SetWindowLongPtrA(other, GWLP_HWNDPARENT, (LONG_PTR)window);
}

int main(int argc, char **argv)
{
    const UINT stay = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
    int i, between = argc > 1 ? atoi(argv[1]) : 0;
    HWND main, red, green, owner;
    RECT r;
    BOOL ok;

    main = create("owner-circle", RGB(200, 200, 200), WS_OVERLAPPEDWINDOW, 0, 100, 100, 600, 400);
    GetWindowRect(main, &r);
    red = create("red", RGB(220, 0, 0), WS_POPUP, main, r.left + 100, r.top + 100, 200, 150);
    for (i = 0, owner = red; i < between; i++)
        owner = create("between", RGB(200, 200, 200), WS_POPUP, owner, r.left + 20 + i % 40, r.top + 60, 4, 4);
    green = create("green", RGB(0, 160, 0), WS_POPUP, owner, r.left + 200, r.top + 100, 200, 150);

    printf("CASES 5\n");
    ok = look(1, "green", "green is owned by red");
    exchange(main, green, red);
    SetWindowPos(red, HWND_TOP, 0, 0, 0, 0, stay);
    ok = ok && look(2, "red", "exchanged, red is updated first");
    exchange(main, red, green);
    SetWindowPos(red, 0, 0, 0, 0, 0, stay | SWP_NOZORDER | SWP_FRAMECHANGED);
    SetWindowPos(green, HWND_TOP, 0, 0, 0, 0, stay);
    ok = ok && look(3, "green", "exchanged again, the new owner is updated first");
    exchange(main, green, red);
    SetWindowPos(red, HWND_TOP, 0, 0, 0, 0, stay);
    exchange(main, red, green);
    SetWindowPos(green, HWND_TOP, 0, 0, 0, 0, stay);
    ok = ok && look(4, "green", "exchanged twice at once");
    exchange(main, green, red);
    SetWindowPos(red, HWND_TOP, 0, 0, 0, 0, stay);
    DestroyWindow(red);
    ok = ok && look(5, "green alone", "exchanged, and the owned one is destroyed");
    if (!ok) printf("INVALID no answer\n");
    return ok ? 0 : 2;
}
