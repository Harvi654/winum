/* The owner of a window is a child, and lies in the window itself or in a window that it owns.
 *
 * Whoever goes from a window to its owner, and from there to the toplevel, comes back to the same window then. The
 * first test of user32's win.c does it with a window that is never shown.
 *
 * Do not run it on Windows: Windows 11 did not come to an end, and the watchdog could not end the program.
 *
 * child-owner.exe [CASE]       prints what is accepted and ends by itself. "INVALID, not finished" is a hang.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/watchdog.h"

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

static HWND create(DWORD style, HWND parent, int x)
{
    return CreateWindowA("static", "child-owner", style, x, 100, 120, 80, parent, 0, 0, 0);
}

static void set_owner(const char *name, HWND window, HWND owner)
{
    SetLastError(0);
    SetWindowLongPtrA(window, GWLP_HWNDPARENT, (LONG_PTR)owner);
    printf("  %s: error %lu, owner %s, root of the owner %s\n", name, GetLastError(),
           GetWindow(window, GW_OWNER) == owner ? "as set" : "another",
           GetAncestor(GetWindow(window, GW_OWNER), GA_ROOT) == window ? "is the window" : "is another window");
    fflush(stdout);
}

/* everything that asks the driver where a window belongs */
static void use(HWND window)
{
    SetWindowPos(window, 0, 20, 20, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(window, SW_SHOWNA);
    pump(100);
    SetWindowPos(window, HWND_TOP, 40, 40, 130, 90, 0);
    pump(100);
}

int main(int argc, char **argv)
{
    int i, only = argc > 1 ? atoi(argv[1]) : 0;
    HWND main, a, b, c, child_a, child_b, child_c, other;

    start_watchdog(30);
    main = create(WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 300);
    for (i = 1; i <= 5; i++)
    {
        if (only && i != only) continue;
        a = create(WS_POPUP, 0, 100);
        b = create(WS_POPUP, 0, 150);
        c = create(WS_POPUP, 0, 200);
        other = create(WS_POPUP, 0, 250);
        child_a = create(WS_CHILD | WS_VISIBLE, a, 0);
        child_b = create(WS_CHILD | WS_VISIBLE, b, 0);
        child_c = create(WS_CHILD | WS_VISIBLE, c, 0);
        switch (i)
        {
        case 1:
            printf("case 1, the owner is a child of the window\n");
            set_owner("a", a, child_a);
            use(a);
            break;
        case 2:
            printf("case 2, two windows, the owner of each is a child of the other\n");
            set_owner("a", a, child_b);
            set_owner("b", b, child_a);
            use(a);
            use(b);
            break;
        case 3:
            printf("case 3, three windows\n");
            set_owner("a", a, child_b);
            set_owner("b", b, child_c);
            set_owner("c", c, child_a);
            use(a);
            use(b);
            use(c);
            break;
        case 4:
            printf("case 4, a window outside of the circle\n");
            set_owner("a", a, child_b);
            set_owner("b", b, child_a);
            set_owner("other", other, a);
            use(other);
            break;
        case 5:
            printf("case 5, the main window is hidden and shown while they are visible\n");
            set_owner("a", a, child_b);
            set_owner("b", b, child_a);
            set_owner("other", other, a);
            use(a);
            use(other);
            use(b);
            ShowWindow(main, SW_HIDE);
            pump(100);
            ShowWindow(main, SW_SHOW);
            pump(100);
            break;
        }
        DestroyWindow(other);
        DestroyWindow(c);
        DestroyWindow(b);
        DestroyWindow(a);
        pump(50);
        printf("  finished\n");
        fflush(stdout);
    }
    DestroyWindow(main);
    printf("END\n");
    return 0;
}
